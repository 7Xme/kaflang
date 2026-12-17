#include "kaf.h"

#include "KafCore_Object.h"
#include "KafCore_Memory.h"
#include "KafCore_State.h"


/*
سيتم عمل الاصدار الجديد من الذاكرة يستعمل خيوط متعددة لتسريع عمليات الذاكرة
*/



static void kafMemMiPage_clearQSBR(mi_page_t*); // 16
static bool kafMemMiPage_isSafeToFree(mi_page_t*); // 17
static bool kafMemMiPage_maybeFree(mi_page_t*, mi_page_queue_t*, bool); // 18
static void kafMemMiPage_reclaimed(mi_page_t*); // 19
static void kafMemMiHeap_collectQSBR(mi_heap_t*); // 20


#include "KafCore_Mimalloc.h"
#include "mimalloc/static.c"
#include "mimalloc/mimalloc/internal.h"  // for stats



#ifdef WITH_MIMALLOC // 93

static void kafMemMiPage_clearQSBR(mi_page_t* page) { // 95 
	page->qsbr_goal = 0;
	if (page->qsbr_node.next != nullptr) {
		llist_remove(&page->qsbr_node);
	}
}

static bool kafMemMiPage_isSafeToFree(mi_page_t* page) { // 108
	if (page->use_qsbr and page->qsbr_goal != 0) {
		KafThreadImpl* tstate = (KafThreadImpl*)_kafThread_get();
		if (tstate == nullptr) {
			return false;
		}
		return kafQSBR_goalReached(tstate->qsbr, page->qsbr_goal);
	}
	return true;

}

static bool kafMemMiPage_maybeFree(mi_page_t* page, mi_page_queue_t* pq, bool force) { // 126
	if (page->use_qsbr) {
		KafThreadImpl* tstate = (KafThreadImpl*)kafThread_get();
		if (page->qsbr_goal != 0 and kafQSBR_goalReached(tstate->qsbr, page->qsbr_goal)) {
			kafMemMiPage_clearQSBR(page);
			_mi_page_free(page, pq, force);
			return true;
		}

		kafMemMiPage_clearQSBR(page);
		page->retire_expire = 0;
		page->qsbr_goal = kafQSBR_deferredAdvance(tstate->qsbr);
		llist_insertTail(&tstate->mimalloc.pageList, &page->qsbr_node);
		return false;
	}
	_mi_page_free(page, pq, force);
	return true;
}

static void kafMemMiPage_reclaimed(mi_page_t* page) { // 150
	if (page->qsbr_goal != 0) {
		if (mi_page_all_free(page)) {
			KafThreadImpl* tstate = (KafThreadImpl*)kafThread_get();
			page->retire_expire = 0;
			llist_insertTail(&tstate->mimalloc.pageList, &page->qsbr_node);
		}
		else {
			page->qsbr_goal = 0;
		}
	}
}

static void kafMemMiHeap_collectQSBR(mi_heap_t* heap) { // 169
	if (!heap->page_use_qsbr) {
		return;
	}

	KafThreadImpl* thread = (KafThreadImpl*)_kafThread_get();
	LListNode* head = &thread->mimalloc.pageList;
	if (llist_empty(head)) {
		return;
	}

	LListNode* node{};
	LLIST_FOR_EACH_SAFE(node, head) {
		mi_page_t* page = LLIST_DATA(node, mi_page_t, qsbr_node);
		if (!mi_page_all_free(page)) {
			kafMemMiPage_clearQSBR(page);
			continue;
		}

		if (!kafQSBR_poll(thread->qsbr, page->qsbr_goal)) {
			return;
		}

		kafMemMiPage_clearQSBR(page);
		_mi_page_free(page, mi_page_queue_of(page), false);
	}
}


#endif // 287

#define WORK_ITEMS_PER_CHUNK 254 // 1077

class MemWorkItem { // 1080
public:
	uintptr_t ptr{};
	uint64_t qsbrGoal{};
};

class MemWorkChunk { // 1086
public:
	class LListNode node {};

	KafSizeT rdIDx{};
	KafSizeT wrIDx{};
	class MemWorkItem array[WORK_ITEMS_PER_CHUNK]{};
};

static void free_workItem(KafUSizeT _ptr) {  // 1096
	if (_ptr & 0x01) {
		kafMem_objFree((char*)(_ptr - 1));
	}
	else {
		kafMem_dataFree((void*)_ptr);
	}
}

static void free_delayed(uintptr_t _ptr) { // 1107
	KafInterpreter* interp = _kafInterpreter_get();
	if (kafInterpreter_getFinalizing(interp) != nullptr or
		interp->stopTheWorld.worldStopped) {

		free_workItem(_ptr);
		return;
	}

	KafThreadImpl* tstate = (KafThreadImpl*)_kafThread_get();
	LListNode* head = &tstate->memFreeQueue;

	class MemWorkChunk* buf = nullptr;
	if (!llist_empty(head)) {
		buf = LLIST_DATA(head->prev, MemWorkChunk, node);
		if (buf->wrIDx == WORK_ITEMS_PER_CHUNK) {
			buf = nullptr;
		}
	}

	if (buf == nullptr) {
		buf = (MemWorkChunk*)kafMem_dataAlloc(1 * sizeof(*buf));
		if (buf != nullptr) {
			llist_insertTail(head, &buf->node);
		}
	}

	if (buf == nullptr) {
		_kafEval_stopTheWorld(tstate->base.interpreter);
		free_workItem(_ptr);
		_kafEval_startTheWorld(tstate->base.interpreter);
		return;
	}

	uint64_t seq = kafQSBR_deferredAdvance(tstate->qsbr);
	buf->array[buf->wrIDx].ptr = _ptr;
	buf->array[buf->wrIDx].qsbrGoal = seq;
	buf->wrIDx++;

	if (buf->wrIDx == WORK_ITEMS_PER_CHUNK) {
		kafMem_processDelayed((KafThread*)tstate);
	}
}

void _kafMem_freeDelayed(void* _ptr) { // 1163
	free_delayed((uintptr_t)_ptr);
}


void kafObject_freeDelayed(void* _ptr) { // 1169
	free_delayed(((uintptr_t)_ptr) | 0x01);
}

static class MemWorkChunk* work_queueFirst(class LListNode* _head) {  // 1177
	return LLIST_DATA(_head->next, class MemWorkChunk, node);
}

static void process_queue(class LListNode* _head, class QSBRThreadState* _qsbr,
	bool _keepEmpty) { // 1183
	while (!llist_empty(_head)) {
		class MemWorkChunk* buf = work_queueFirst(_head);

		while (buf->rdIDx < buf->wrIDx) {
			class MemWorkItem* item = &buf->array[buf->rdIDx];
			if (!kafQSBR_poll(_qsbr, item->qsbrGoal)) {
				return;
			}

			free_workItem(item->ptr);
			buf->rdIDx++;
		}

		if (_keepEmpty and buf->node.next == _head) {
			buf->rdIDx = buf->wrIDx = 0;
			return;
		}

		llist_remove(&buf->node);
		kafMem_dataFree(buf);
	}
}

static void process_interpQueue(class KafMemInterpFreeQueue* _queue,
	class QSBRThreadState* _qsbr) {  // 1212
	if (!kafAtomic_loadIntRelaxed(&_queue->hasWork)) {
		return;
	}

	if (kafMutex_lockTimed(&_queue->mutex, 0, (KafLockFlags_)0) == Kaf_Lock_Acquired) {
		process_queue(&_queue->head, _qsbr, false);

		KafIntT moreWork = !llist_empty(&_queue->head);
		kafAtomic_storeIntRelaxed(&_queue->hasWork, moreWork);

		kafMutex_unlock(&_queue->mutex);
	}
}

void kafMem_processDelayed(KafThread* _thread) {  // 1231

	KafInterpreter* interp = _thread->interpreter;
	KafThreadImpl* tStateImpl = (KafThreadImpl*)_thread;

	process_queue(&tStateImpl->memFreeQueue, tStateImpl->qsbr, true);

	process_interpQueue(&interp->memFreeQueue, tStateImpl->qsbr);
}
