#include "kaf.h"

#include "KafCore_Object.h"
#include "KafCore_BiaseRefCount.h"
#include "KafCore_Eval.h"
#include "KafCore_LList.h"
#include "KafCore_State.h"













static BRCBucket* get_bucket(KafInterpreter* _interp, uintptr_t _threadID) { // 29
	return &_interp->brc.table[_threadID % KAF_BRC_NUM_BUCKETS];
}


static KafThreadImpl* find_threadState(BRCBucket* _bucket, uintptr_t _threadID) { // 36
	LListNode* node{};
	LLIST_FOR_EACH(node, &_bucket->root) {
		KafThreadImpl* ts = LLIST_DATA(node, KafThreadImpl, brc.bucketNode);
		if (ts->brc.threadID == _threadID) {
			return ts;
		}
	}
	return nullptr;
}



void kafBRC_queueObject(KafObject* ob) { // 53
	KafInterpreter* interp = _kafInterpreter_get();

	uintptr_t threadID = kafAtomic_loadUintptr(&ob->threadID);
	if (threadID == 0) {
		KAF_DECREF(ob);
		return;
	}

	BRCBucket* bucket = get_bucket(interp, threadID);
	KAFMUTEX_LOCK(&bucket->mutex);
	KafThreadImpl* tstate = find_threadState(bucket, threadID);
	if (tstate == nullptr) {
		KafSizeT refcount = kaf_explicitMergeRefcount(ob, -1);
		KAFMUTEX_UNLOCK(&bucket->mutex);
		if (refcount == 0) {
			kaf_dealloc(ob);
		}
		return;
	}

	if (_kafObjectStack_push(&tstate->brc.objectsToMerge, ob) < 0) {
		KAFMUTEX_UNLOCK(&bucket->mutex);

		_kafEval_stopTheWorld(interp);
		KafSizeT refcount = kaf_explicitMergeRefcount(ob, -1);
		_kafEval_startTheWorld(interp);

		if (refcount == 0) {
			kaf_dealloc(ob);
		}
		return;
	}

	kafSet_evalBreakerBit(&tstate->base, KAF_EVAL_EXPLICIT_MERGE_BIT);

	KAFMUTEX_UNLOCK(&bucket->mutex);
}


void kafBRC_initState(KafInterpreter* _interp) { // 134
	BRCState* brc = &_interp->brc;
	for (KafSizeT i = 0; i < KAF_BRC_NUM_BUCKETS; i++) {
		llist_init(&brc->table[i].root);
	}
}



void kafBRC_initThread(KafThread* _thread) { // 143
	BRCThreadState* brc = &((KafThreadImpl*)_thread)->brc;
	uintptr_t threadID = kaf_threadID();

	BRCBucket* bucket = get_bucket(_thread->interpreter, threadID);
	KAFMUTEX_LOCK(&bucket->mutex);
	brc->threadID = threadID;
	llist_insertTail(&bucket->root, &brc->bucketNode);
	KAFMUTEX_UNLOCK(&bucket->mutex);
}















KafSizeT kaf_explicitMergeRefcount(KafObject* op, KafSizeT extra) { // 405

	KafSizeT local = (KafSizeT)op->refLocal;
	kafAtomic_storeUint32Relaxed(&op->refLocal, 0);
	kafAtomic_storeUintptrRelaxed(&op->threadID, 0);

	KafSizeT refcnt{};
	KafSizeT new_shared{};
	KafSizeT shared = kafAtomic_loadSizeRelaxed(&op->refShared);
	do {
		refcnt = KAF_ARITHMETIC_RIGHT_SHIFT(KafSizeT, shared, KAF_REF_SHARED_SHIFT);
		refcnt += local;
		refcnt += extra;

		new_shared = KAF_REF_SHARED(refcnt, KAF_REF_MERGED);
	} while (!kafAtomic_compareExchangeSize(&op->refShared,
		&shared, new_shared));
	return refcnt;
}
