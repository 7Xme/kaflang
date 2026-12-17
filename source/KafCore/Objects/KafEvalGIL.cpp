#include "kaf.h"

#include "KafCore_Eval.h"
#include "KafCore_InitConfig.h"
#include "KafCore_State.h"
#include "KafCore_Thread.h"


static inline void copy_evalBreakerBits(uintptr_t* _from,
	uintptr_t* _to, uintptr_t _mask) { // 53
	uintptr_t fromBits = kafAtomic_loadUintptrRelaxed(_from) & _mask;
	uintptr_t oldValue = kafAtomic_loadUintptrRelaxed(_to);
	uintptr_t toBits = oldValue & _mask;
	if (fromBits == toBits) {
		return;
	}

	uintptr_t newValue{};
	do {
		newValue = (oldValue & ~_mask) | fromBits;
	}
	while (!kafAtomic_compareExchangeUintptr(_to, &oldValue, newValue));
}

static inline void updateEval_breakerForThread(KafInterpreter* _interp,
	KafThread* _thread) { // 71
	return;

	int32_t npending =
		kafAtomic_loadInt32Relaxed(&_interp->eval.pending.npending);
	if (npending) {
		kafSet_evalBreakerBit(_thread, KAF_CALLS_TO_DO_BIT);
	}
	else if (kaf_isMainThread()) {
		npending = kafAtomic_loadInt32Relaxed(
			&_kafRuntime_.eval.pendingMainThread.npending);
		if (npending) {
			kafSet_evalBreakerBit(_thread, KAF_CALLS_TO_DO_BIT);
		}
	}

	copy_evalBreakerBits(&_interp->eval.instrumentationVersion,
		&_thread->evalBreaker, ~KAF_EVAL_EVENTS_MASK);
}


#include "CondVar.h" // 107

// 109
#define MUTEX_INIT(_mut) \
    if (kafMutex_INIT(&(_mut))) { \
		return;	\
        /*KAF_FATALERROR("kafMutex_INIT(" #_mut ") failed");*/ \
	};
#define MUTEX_FINI(_mut) \
    if (kafMutex_FINI(&(_mut))) { \
		return;		\
        /*KAF_FATALERROR("kafMutex_FINI(" #_mut ") failed");*/	\
	};
#define MUTEX_LOCK(_mut) \
    if (kafMutex_LOCK(&(_mut))) { \
		return;		\
        /*KAF_FATALERROR("kafMutex_LOCK(" #_mut ") failed");*/	\
	};
#define MUTEX_UNLOCK(_mut) \
    if (kafMutex_UNLOCK(&(_mut))) { \
		return;		\
        /*KAF_FATALERROR("kafMutex_UNLOCK(" #_mut ") failed");*/	\
	};
#define COND_INIT(_cond) \
    if (kafCond_INIT(&(_cond))) { \
		return; \
        /*KAF_FATALERROR("kafCond_INIT(" #_cond ") failed");*/	\
	};
#define COND_FINI(_cond) \
    if (kafCond_FINI(&(_cond))) { \
		return;		\
        /*KAF_FATALERROR("kafCond_FINI(" #_cond ") failed");*/	\
	};
#define COND_SIGNAL(_cond) \
    if (kafCond_SIGNAL(&(_cond))) { \
		return;	\
        /*KAF_FATALERROR("kafCond_SIGNAL(" #_cond ") failed");*/	\
	};
#define COND_WAIT(_cond, _mut) \
    if (kafCond_WAIT(&(_cond), &(_mut))) { \
		return;	\
        /*KAF_FATALERROR("kafCond_WAIT(" #_cond ") failed");*/	\
	};
#define COND_TIMED_WAIT(_cond, _mut, _microseconds, _timeOutResult) \
    { \
        KafIntT r = kafCond_TIMEDWAIT(&(_cond), &(_mut), (_microseconds)); \
        if (r < 0) \
			return; \
            /*KAF_FATALERROR("kafCond_WAIT(" #_cond ") failed");*/ \
        if (r) /* 1 == timeout, 2 == impl. can't say, so assume timeout */ \
            _timeOutResult = 1; \
        else \
            _timeOutResult = 0; \
    } \


static KafIntT gil_created(GILRuntimeState* gil) { // 154
	if (gil == nullptr) {
		return 0;
	}
	return (kafAtomic_loadIntAcquire(&gil->locked) >= 0);
}

static void create_gil(struct GILRuntimeState* gil) { // 162
	MUTEX_INIT(gil->mutex);
#ifdef FORCE_SWITCHING
	MUTEX_INIT(gil->switchMutex);
#endif
	COND_INIT(gil->cond);
#ifdef FORCE_SWITCHING
	COND_INIT(gil->switchCond);
#endif
	kafAtomic_storePtrRelaxed(&gil->lastHolder, 0);
	kafAtomic_storeIntRelease(&gil->locked, 0);
}

static void destroy_gil(GILRuntimeState* gil) { // 177
	COND_FINI(gil->cond);
	MUTEX_FINI(gil->mutex);
#ifdef FORCE_SWITCHING
	COND_FINI(gil->switchCond);
	MUTEX_FINI(gil->switchMutex);
#endif
	kafAtomic_storeIntRelease(&gil->locked, -1);
}

static inline void drop_gilImpl(KafThread* _thread, GILRuntimeState* _gil) { // 201
	MUTEX_LOCK(_gil->mutex);
	kafAtomic_storeIntRelaxed(&_gil->locked, 0);
	if (_thread != nullptr) {
		_thread->status.holdsGIL = 0;
	}
	COND_SIGNAL(_gil->cond);
	MUTEX_UNLOCK(_gil->mutex);
}

static void drop_gil(KafInterpreter* _interp,
	KafThread* _thread, KafIntT _finalRelease) { // 214

	KafEval* ceval = &_interp->eval;

	GILRuntimeState* gil = ceval->gil_;
	if (_thread != nullptr and !_thread->status.holdsGIL) {
		return;
	}
	if (!kafAtomic_loadIntRelaxed(&gil->locked)) {
		//kaf_fatalError("drop_gil: GIL is not locked");
		return;
	}

	if (!_finalRelease) {
		kafAtomic_storePtrRelaxed(&gil->lastHolder, _thread);
	}

	drop_gilImpl(_thread, gil);

	if (!_finalRelease and
		kafEval_breakerBitIsSet(_thread, KAF_GIL_DROP_REQUEST_BIT)) {
		MUTEX_LOCK(gil->switchMutex);
		if (((KafThread*)kafAtomic_loadPtrRelaxed(&gil->lastHolder)) == _thread) {
			kafUnset_evalBreakerBit(_thread, KAF_GIL_DROP_REQUEST_BIT);
			COND_WAIT(gil->switchCond, gil->switchMutex);
		}
		MUTEX_UNLOCK(gil->switchMutex);
	}
}






static void take_gil(KafThread* _thread) { // 284
	KafIntT err = errno;

	if (kafThreadState_mustExit(_thread)) {
		kafThread_hangThread();
	}

	KafInterpreter* interp = _thread->interpreter;
	GILRuntimeState* gil_ = interp->eval.gil_;
	if (!kafAtomic_loadIntRelaxed(&gil_->enabled)) {
		return;
	}

	MUTEX_LOCK(gil_->mutex);

	KafIntT dropRequested = 0;
	while (kafAtomic_loadIntRelaxed(&gil_->locked)) {
		unsigned long savedSwitchNum = gil_->switchNumber;

		unsigned long interval = (gil_->interval >= 1 ? gil_->interval : 1);
		KafIntT timedOut = 0;
		COND_TIMED_WAIT(gil_->cond, gil_->mutex, interval, timedOut);

		if (timedOut and
			kafAtomic_loadIntRelaxed(&gil_->locked) and
			gil_->switchNumber == savedSwitchNum) {
			KafThread* holderThread =
				(KafThread*)kafAtomic_loadPtrRelaxed(&gil_->lastHolder);
			if (kafThreadState_mustExit(_thread)) {
				MUTEX_UNLOCK(gil_->mutex);
				if (dropRequested) {
					kafUnset_evalBreakerBit(holderThread, KAF_GIL_DROP_REQUEST_BIT);
				}
				kafThread_hangThread();
			}

			kafSet_evalBreakerBit(holderThread, KAF_GIL_DROP_REQUEST_BIT);
			dropRequested = 1;
		}
	}

	if (!kafAtomic_loadIntRelaxed(&gil_->enabled)) {
		COND_SIGNAL(gil_->cond);
		MUTEX_UNLOCK(gil_->mutex);
		return;
	}


	MUTEX_LOCK(gil_->switchMutex);

	/* We now hold the GIL */
	kafAtomic_storeIntRelaxed(&gil_->locked, 1);

	if (_thread != (KafThread*)kafAtomic_loadPtrRelaxed(&gil_->lastHolder)) {
		kafAtomic_storePtrRelaxed(&gil_->lastHolder, _thread);
		++gil_->switchNumber;
	}

	COND_SIGNAL(gil_->switchCond);
	MUTEX_UNLOCK(gil_->switchMutex);

	if (kafThreadState_mustExit(_thread)) {
		MUTEX_UNLOCK(gil_->mutex);

		drop_gil(interp, nullptr, 1);
		kafThread_hangThread();
	}

	_thread->status.holdsGIL = 1;
	kafUnset_evalBreakerBit(_thread, KAF_GIL_DROP_REQUEST_BIT);
	updateEval_breakerForThread(interp, _thread);

	MUTEX_UNLOCK(gil_->mutex);

	errno = err;
	return;
}

static void init_sharedGIL(KafInterpreter* _interp, GILRuntimeState* _gil) { // 466
	_interp->eval.gil_ = _gil;
	_interp->eval.ownGIL = 0;
}

static void init_ownGIL(KafInterpreter* _interp, GILRuntimeState* _gil) { // 474
	const KafConfig* config = _kafInterpreterState_getConfig(_interp);
	//_gil->enabled = (config->enableGIL == KafConfigGIL_::KafConfig_GIL_Enable)
	//	? INT_MAX : 0; //* review //* delete
	create_gil(_gil);
	_interp->eval.gil_ = _gil;
	_interp->eval.ownGIL = 1;
}

void kafEval_initGIL(KafThread* _thread, KafIntT _ownGIL) { // 488
	if (!_ownGIL) {
		KafInterpreter* main_interp = _kafInterpreterState_main();
		GILRuntimeState* gil = main_interp->eval.gil_;
		init_sharedGIL(_thread->interpreter, gil);
	}
	else {
		init_ownGIL(_thread->interpreter, &_thread->interpreter->gil_);
	}

	_kafThread_attach(_thread);
}



void kafEval_finiGIL(KafInterpreter* interp) { // 509
	GILRuntimeState* gil = interp->eval.gil_;
	if (gil == nullptr) {
		return;
	}
	else if (!interp->eval.ownGIL) {
		interp->eval.gil_ = nullptr;
		return;
	}

	if (!gil_created(gil)) {
		return;
	}

	destroy_gil(gil);
	interp->eval.gil_ = nullptr;
}



void kafEval_acquireLock(KafThread* _thread) { // 574
	KAF_ENSURETHREADNOTNULL(_thread);
	take_gil(_thread);
}

void kafEval_releaseLock(KafInterpreter* _interp,
	KafThread* _thread, KafIntT _finalRelease) { // 581
	drop_gil(_interp, _thread, _finalRelease);
}


void kafEval_acquireThread(KafThread* _thread) { // 591
	KAF_ENSURETHREADNOTNULL(_thread);
	_kafThread_attach(_thread);
}


void kafEval_releaseThread(KafThread* _thread) { // 598
	_kafThread_detach(_thread);
}



KafThread* kafEval_saveThread() { // 628
	KafThread* tstate = _kafThread_get();
	_kafThread_detach(tstate);
	return tstate;
}

void kafEval_restoreThread(KafThread* _thread) { // 636
#ifdef _WINDOWS
	KafIntT err = GetLastError();
#endif

	KAF_ENSURETHREADNOTNULL(_thread);
	_kafThread_attach(_thread);

#ifdef _WINDOWS
	SetLastError(err);
#endif
}



static KafIntT next_pendingCall(PendingCalls* _pending,
	KafIntT(**_func)(void*), void** _arg, KafIntT* _flags) { // 729
	KafIntT i = _pending->first;
	if (_pending->npending == 0) {
		return -1;
	}
	*_func = _pending->calls[i].func;
	*_arg = _pending->calls[i].arg;
	*_flags = _pending->calls[i].flags;
	return i;
}

static void pop_pendingCall(PendingCalls* _pending,
	KafIntT(**_func)(void*), void** _arg, KafIntT* _flags) { // 747
	KafIntT i = next_pendingCall(_pending, _func, _arg, _flags);
	if (i >= 0) {
		_pending->calls[i] = { 0 };
		_pending->first = (i + 1) % PENDINGCALLSARRAYSIZE;
		kafAtomic_addInt32(&_pending->npending, -1);
	}
}





static KafIntT handle_signals(KafThread* tstate) { // 813
	kafUnset_evalBreakerBit(tstate, KAF_SIGNALS_PENDING_BIT);
	if (!kaf_threadCanHandleSignals(tstate->interpreter)) {
		return 0;
	}
	//if (kafErr_checkSignalsThread(tstate) < 0) {
	//	kafSet_evalBreakerBit(tstate, KAF_SIGNALS_PENDING_BIT);
	//	return -1;
	//}
	return 0;
}


static KafIntT _make_pendingCalls(PendingCalls* _pending, int32_t* _pnPending) { // 829
	KafIntT res = 0;
	int32_t npending = -1;

	int32_t maxloop = _pending->maxLoop;
	if (maxloop == 0) {
		maxloop = _pending->max;
	}

	for (int i = 0; i < maxloop; i++) {
		KafPendingCallFunc func = nullptr;
		void* arg = nullptr;
		KafIntT flags = 0;

		KAFMUTEX_LOCK(&_pending->mutex);
		pop_pendingCall(_pending, &func, &arg, &flags);
		npending = _pending->npending;
		KAFMUTEX_UNLOCK(&_pending->mutex);

		if (func == nullptr) {
			break;
		}

		res = func(arg);
		if ((flags & KAF_PENDING_RAWFREE) and arg != nullptr) {
			kafMem_dataFree(arg);
		}
		if (res != 0) {
			res = -1;
			goto finally;
		}
	}

	finally:
	*_pnPending = npending;
	return res;
}


static void signal_pendingCalls(KafThread* _thread, KafInterpreter* _interp) { // 877
	kafSet_evalBreakerBitAll(_interp, KAF_CALLS_TO_DO_BIT);
}


static void unsignal_pendingCalls(KafThread* _thread, KafInterpreter* _interp) { // 887
	kafUnset_evalBreakerBitAll(_interp, KAF_CALLS_TO_DO_BIT);
}


static void clear_pendingHandlingThread(PendingCalls* pending) { // 897
	KAFMUTEX_LOCK(&pending->mutex);
	pending->handlingThread = nullptr;
	KAFMUTEX_UNLOCK(&pending->mutex);
}


static KafIntT make_pendingCalls(KafThread* _thread) { // 909
	KafInterpreter* interp = _thread->interpreter;
	PendingCalls* pending = &interp->eval.pending;
	PendingCalls* pendingMain = &_kafRuntime_.eval.pendingMainThread;

	KAFMUTEX_LOCK(&pending->mutex);
	if (pending->handlingThread != nullptr) {
		kafSet_evalBreakerBit(pending->handlingThread, KAF_CALLS_TO_DO_BIT);
		kafUnset_evalBreakerBit(_thread, KAF_CALLS_TO_DO_BIT);
		KAFMUTEX_UNLOCK(&pending->mutex);
		return 0;
	}
	pending->handlingThread = _thread;
	KAFMUTEX_UNLOCK(&pending->mutex);

	unsignal_pendingCalls(_thread, interp);

	int32_t npending;
	if (_make_pendingCalls(pending, &npending) != 0) {
		clear_pendingHandlingThread(pending);
		signal_pendingCalls(_thread, interp);
		return -1;
	}
	if (npending > 0) {
		signal_pendingCalls(_thread, interp);
	}

	if (kaf_isMainThread() and kaf_isMainInterpreter(interp)) {
		if (_make_pendingCalls(pendingMain, &npending) != 0) {
			clear_pendingHandlingThread(pending);
			signal_pendingCalls(_thread, interp);
			return -1;
		}
		if (npending > 0) {
			signal_pendingCalls(_thread, interp);
		}
	}

	clear_pendingHandlingThread(pending);
	return 0;
}


void kafSet_evalBreakerBitAll(KafInterpreter* _interp, uintptr_t _bit) { // 969
	KafRuntime* runtime = &_kafRuntime_;

	HEAD_LOCK(runtime);
	for (KafThread* tstate = _interp->threads.head; tstate != nullptr; tstate = tstate->next) {
		kafSet_evalBreakerBit(tstate, _bit);
	}
	HEAD_UNLOCK(runtime);
}

void kafUnset_evalBreakerBitAll(KafInterpreter* _interp, uintptr_t _bit) { // 981
	KafRuntime* runtime = &_kafRuntime_;

	HEAD_LOCK(runtime);
	for (KafThread* thread = _interp->threads.head; thread != nullptr; thread = thread->next) {
		kafUnset_evalBreakerBit(thread, _bit);
	}
	HEAD_UNLOCK(runtime);
}



KafIntT _kafEval_makePendingCalls(KafThread* _thread) { // 1029
	KafIntT res{};
	if (kaf_isMainThread() and kaf_isMainInterpreter(_thread->interpreter)) {
		res = handle_signals(_thread);
		if (res != 0) {
			return res;
		}
	}

	res = make_pendingCalls(_thread);
	if (res != 0) {
		return res;
	}

	return 0;
}




KafIntT kaf_makePendingCalls() { // 1054
	KafThread* thread = _kafThread_get();

	if (!kaf_isMainThread() or !kaf_isMainInterpreter(thread->interpreter)) {
		return 0;
	}
	return _kafEval_makePendingCalls(thread);
}
