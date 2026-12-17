#include "kaf.h"

#include "KafCore_InitConfig.h"
#include "KafCore_Lock.h"
#include "KafCore_QSBR.h"
#include "KafCore_State.h"




#define MIN_ARRAY_SIZE 8 // 42

#define QSBR_DEFERRED_LIMIT 10 // 47


static QSBRThreadState* qsbr_allocate(QSBRShared* _shared) { // 49
	QSBRThreadState* qsbr = _shared->freeList;
	if (qsbr == nullptr) {
		return nullptr;
	}
	_shared->freeList = qsbr->freeListNext;
	qsbr->freeListNext = nullptr;
	qsbr->shared = _shared;
	qsbr->allocated = true;
	return qsbr;
}



static void initialize_newArray(QSBRShared* _shared) { // 64
	for (KafSizeT i = 0; i != _shared->size; i++) {
		QSBRThreadState* qsbr = &_shared->array[i].qsbr;
		if (qsbr->thread != nullptr) {
			KafThreadImpl* tstate = (KafThreadImpl*)qsbr->thread;
			tstate->qsbr = qsbr;
		}
		if (!qsbr->allocated) {
			// Push to freelist
			qsbr->freeListNext = _shared->freeList;
			_shared->freeList = qsbr;
		}
	}
}


static KafIntT grow_threadArray(QSBRShared* _shared) { // 83
	KafSizeT newSize = _shared->size * 2;
	if (newSize < MIN_ARRAY_SIZE) {
		newSize = MIN_ARRAY_SIZE;
	}

	QSBRPad* array = (QSBRPad*)kafMem_dataAlloc(newSize * sizeof(*array)); // need review
	if (array == nullptr) {
		return -1;
	}

	QSBRPad* old = _shared->array;
	if (old != nullptr) {
		memcpy(array, _shared->array, _shared->size * sizeof(*array));
	}

	_shared->array = array;
	_shared->size = newSize;
	_shared->freeList = nullptr;
	initialize_newArray(_shared);

	kafMem_dataFree(old);
	return 0;
}



uint64_t kafQSBR_advance(QSBRShared* _shared) { // 111
	return kafAtomic_addUint64(&_shared->wrSeq, QSBR_INCR) + QSBR_INCR;
}

uint64_t kafQSBR_deferredAdvance(QSBRThreadState* _qsbr) { // 120
	if (++_qsbr->deferrals < QSBR_DEFERRED_LIMIT) {
		return kafQSBR_sharedCurrent(_qsbr->shared) + QSBR_INCR;
	}
	_qsbr->deferrals = 0;
	return kafQSBR_advance(_qsbr->shared);
}

static uint64_t qsbr_pollScan(QSBRShared* _shared) { // 130

	kafAtomic_fenceSeqCst();

	uint64_t minSeq = kafAtomic_loadUint64(&_shared->wrSeq);
	QSBRPad* array = _shared->array;
	for (KafSizeT i = 0, size = _shared->size; i != size; i++) {
		class QSBRThreadState* qsbr = &array[i].qsbr;

		uint64_t seq = kafAtomic_loadUint64(&qsbr->seq);
		if (seq != QSBR_OFFLINE && QSBR_LT(seq, minSeq)) {
			minSeq = seq;
		}
	}

	uint64_t rdSeq = kafAtomic_loadUint64(&_shared->rdSeq);
	if (QSBR_LT(rdSeq, minSeq)) {
		(void)kafAtomic_compareExchangeUint64(&_shared->rdSeq, &rdSeq, minSeq);
		rdSeq = minSeq;
	}

	return rdSeq;
}


bool kafQSBR_poll(QSBRThreadState* _qsbr, uint64_t _goal) { // 161

	if (kafQSBR_goalReached(_qsbr, _goal)) {
		return true;
	}

	uint64_t rdSeq = qsbr_pollScan(_qsbr->shared);
	return QSBR_LEQ(_goal, rdSeq);
}





void kafQSBR_attach(QSBRThreadState* _qsbr) { // 173
	uint64_t seq = kafQSBR_sharedCurrent(_qsbr->shared);
	kafAtomic_storeUint64(&_qsbr->seq, seq);  // needs seq_cst
}

void kafQSBR_detach(QSBRThreadState* _qsbr) { // 182
	kafAtomic_storeUint64Release(&_qsbr->seq, QSBR_OFFLINE);
}




KafSizeT kafQSBR_reserve(KafInterpreter* _interp) { // 190
	QSBRShared* shared = &_interp->qsbr;

	KAFMUTEX_LOCK(&shared->mutex);
	QSBRThreadState* qsbr = qsbr_allocate(shared);

	if (qsbr == nullptr) {
		_kafEval_stopTheWorld(_interp);
		if (grow_threadArray(shared) == 0) {
			qsbr = qsbr_allocate(shared);
		}
		_kafEval_startTheWorld(_interp);
	}
	KAFMUTEX_UNLOCK(&shared->mutex);

	if (qsbr == nullptr) {
		return -1;
	}

	return (QSBRPad*)qsbr - shared->array;
}





void kafQSBR_register(KafThreadImpl* _thread,
	KafInterpreter* _interp, KafSizeT _index) { // 219
	QSBRShared* shared = &_interp->qsbr;

	KAFMUTEX_LOCK(&shared->mutex);
	QSBRThreadState* qsbr = &_interp->qsbr.array[_index].qsbr;
	qsbr->thread = (KafThread*)_thread;
	_thread->qsbr = qsbr;
	KAFMUTEX_UNLOCK(&shared->mutex);
}



void _kafQSBR_unregister(KafThread* _thread) { // 234
	QSBRShared* shared = &_thread->interpreter->qsbr;
	KafThreadImpl* threadImp = (KafThreadImpl*)_thread;

	KAFMUTEX_LOCK(&shared->mutex);
	QSBRThreadState* qsbr = threadImp->qsbr;

	threadImp->qsbr = nullptr;
	qsbr->thread = nullptr;
	qsbr->allocated = false;
	qsbr->freeListNext = shared->freeList;
	shared->freeList = qsbr;
	KAFMUTEX_UNLOCK(&shared->mutex);
}
