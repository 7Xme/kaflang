#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Audit.h"
#include "KafCore_Eval.h"
#include "KafCore_Code.h"
#include "KafCore_CriticalSection.h"
#include "KafCore_Frame.h"
#include "KafCore_FreeList.h"
#include "KafCore_InitConfig.h"
#include "KafCore_ParkingLot.h"
#include "KafCore_Errors.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_Memory.h"
#include "KafCore_State.h"
#include "KafCore_RuntimeInit.h"



#ifdef HAVE_LOCAL_THREAD
KAF_LOCAL_THREAD KafThread* _kafTSSThread_ = nullptr; // 68
#endif

static inline KafThread* current_fastGet() { // 71
#ifdef HAVE_LOCAL_THREAD
	return _kafTSSThread_;
#else
#  error "خطأ ممر"
#endif
}

static inline void current_fastSet(KafThread* _thread) { // 82
#ifdef HAVE_LOCAL_THREAD
	_kafTSSThread_ = _thread;
#else
	error "خطأ ممر"
	#endif
}

static inline void current_fastClear() { // 94
#ifdef HAVE_LOCAL_THREAD
	_kafTSSThread_ = nullptr;
#else
	error "خطأ ممر"
	#endif
}

// 105
#define THREAD_VERIFY_NOT_ACTIVE(_thread) \
    if (_thread == current_fastGet()) { \
        _kaf_fatalErrorFormat(__func__, "الممر %p لا يزال الحالي (لم يتغير)", _thread); \
    }

KafThread* kafThread_getCurrent() { // 110
	return current_fastGet();
}

//	-------------------------------------------------
//	 the thread state bound to the current OS thread
//	-------------------------------------------------


static inline KafIntT threadTSS_init(KafTssT* _key) { // 127
	return kafThreadTSS_create(_key);
}

static inline KafThread* threadTSS_get(KafTssT* _key) { // 141
	return (KafThread*)kafThreadTSS_get(_key);
}

static inline KafIntT threadTSS_set(KafTssT* _key, KafThread* _thread) { // 148
	return kafThreadTSS_set(_key, (void*)_thread);
}




//#define GILSTATE_TSS_INITIALIZED(runtime) \
//    threadTSS_initialized(&(runtime)->autoTSSKey)
#define GILSTATE_TSS_INIT(runtime) \
    threadTSS_init(&(runtime)->autoTSSKey)
//#define GILSTATE_TSS_FINI(runtime) \
//    threadTSS_fini(&(runtime)->autoTSSKey)
#define GILSTATE_TSS_GET(runtime) \
    threadTSS_get(&(runtime)->autoTSSKey)
#define _GILSTATE_TSS_SET(runtime, thread) \
    threadTSS_set(&(runtime)->autoTSSKey, thread)
//#define _GILSTATE_TSS_CLEAR(runtime) \
//    threadTSS_clear(&(runtime)->autoTSSKey)
//#define GILSTATE_TSS_REINIT(runtime) \
//    threadTSS_reinit(&(runtime)->autoTSSKey)


static void thread_mimallocBind(KafThread*); // 243

static void bind_thread(KafThread* _thread) { // 245

	_thread->threadID = kafThread_getThreadID();
#ifdef KAF_HAVE_THREAD_NATIVE_ID
	_thread->nativeThreadID = kafThread_getThreadNativeID();
#endif

	kafBRC_initThread(_thread);

	thread_mimallocBind(_thread);

	_thread->status.bound = 1;
}



static void unbind_thread(KafThread* _thread) { // 277
	_thread->status.unbound = 1;
}


static void bind_gilStateThread(KafThread* tstate) { // 318

	KafRuntime* runtime = tstate->interpreter->runtime;
	KafThread* tcur = threadTSS_get(&runtime->autoTSSKey);

	if (tcur != nullptr) {
		tcur->status.boundGILState = 0;
	}
	threadTSS_set(&runtime->autoTSSKey, tstate);
	tstate->status.boundGILState = 1;
}





/* ------------------------------ KafCycle ------------------------------- */


static const KafRuntime _initial_ = KAF_RUNTIMESTATE_INIT(_kafRuntime_); // 393



static void init_runtime(KafRuntime* _runtime, KafOpenCodeHookFunction _openCodeHook, void* _openCodeUserdata,
	KafAuditHookEntry* _auditHookHead, KafSizeT _unicodeNextIndex) { // 411

	_runtime->openCodeHook = _openCodeHook;
	_runtime->openCodeUserdata = _openCodeUserdata;
	_runtime->auditHooks.head = _auditHookHead;

	kafPreConfig_initKafConfig(&_runtime->preConfig);

	_runtime->mainThreadID = kafThread_getThreadID();

	_runtime->unicodeState.ids.nextIndex = _unicodeNextIndex;

	_runtime->selfInitialized = 1;
}

KafStatus _kafRuntimeState_init(KafRuntime* _runtime) { // 441

	KafOpenCodeHookFunction openCodeHook = _runtime->openCodeHook;
	void* openCodeUserdata = _runtime->openCodeUserdata;
	KafAuditHookEntry* auditHookHead = _runtime->auditHooks.head;
	KafSizeT unicodeNextIndex = _runtime->unicodeState.ids.nextIndex;

	if (_runtime->selfInitialized) {
		memcpy(_runtime, &_initial_, sizeof(*_runtime));
		//memcpy(_runtime->debugOffsets.cookie, KAF_DEBUG_COOKIE, 8);

	}

	if (GILSTATE_TSS_INIT(_runtime) != 0) {
		_kafRuntimeState_fini(_runtime);
		return KAFSTATUS_NO_MEMORY();
	}
	if (kafThreadTSS_create(&_runtime->trashTSSKey) != 0) {
		_kafRuntimeState_fini(_runtime);
		return KAFSTATUS_NO_MEMORY();
	}

	init_runtime(_runtime, openCodeHook, openCodeUserdata, auditHookHead,
		unicodeNextIndex);

	return KAFSTATUS_OK();
}


void _kafRuntimeState_fini(KafRuntime* _Runtime) { // 477
	if (kafThreadTSS_isCreated(&_Runtime->autoTSSKey)) {
		kafThreadTSS_delete(&_Runtime->autoTSSKey);
	}

	if (kafThreadTSS_isCreated(&_Runtime->trashTSSKey)) {
		kafThreadTSS_delete(&_Runtime->trashTSSKey);
	}
}



// --------------------
//		lifecycle
// --------------------

KafStatus kafInterpreter_enable(KafRuntime* _Runtime) { // 559
	KafRuntime::KafInterpreters* interpreters = &_Runtime->interpreters;
	interpreters->nextID = 0;
	return KAFSTATUS_OK();
}



static KafStatus init_interpreter(KafInterpreter* _interpreter,
	KafRuntime* _Runtime, KafIntT _id, KafInterpreter* _next) { // 612

	if (_interpreter->initialized) {
		return KAFSTATUS_ERR("interpreter already initialized");
	}

	_interpreter->runtime = _Runtime;
	_interpreter->id_ = _id;
	_interpreter->next = _next;

	_interpreter->threads.preallocated = &_interpreter->initialThread;

	kafGC_initState(&_interpreter->gc);
	kafConfig_initKafConfig(&_interpreter->config);

	kafBRC_initState(_interpreter);
	llist_init(&_interpreter->memFreeQueue.head);

	_interpreter->initialized = 1;
	return KAFSTATUS_OK();
}

KafStatus _kafInterpreterState_new(KafThread* _thread, KafInterpreter** _interpreterP) { // 674

	*_interpreterP = nullptr;

	KafRuntime* runtime = &_kafRuntime_;

	if (_thread != nullptr) {
		//error
		return KAFSTATUS_ERR("sys.audit failed");
	}

	KafRuntime::KafInterpreters* interpreters = &runtime->interpreters;
	KafIntT id_ = interpreters->nextID;
	interpreters->nextID += 1;

	// حجز المفسر وإضافته الى وقت التشغيل
	KafInterpreter* interpreter{};
	KafStatus status{};
	KafInterpreter* oldHead = interpreters->head;

	if (oldHead == nullptr) {
		interpreter = &runtime->mainInterpreter;
		interpreters->main = interpreter;
	}
	else {
		interpreter = (KafInterpreter*)kafMem_dataAlloc(sizeof(KafInterpreter));
		if (interpreter == nullptr) {
			status = KAFSTATUS_NO_MEMORY();
			goto error;
		}

		memcpy(interpreter, &_initial_.mainInterpreter, sizeof(*interpreter));

		if (id_ < 0) {
			status = KAFSTATUS_ERR("failed to get an interpreter ID");
			goto error;
		}
	}
	interpreters->head = interpreter;

	status = init_interpreter(interpreter, runtime, id_, oldHead);
	if (KAFSTATUS_EXCEPTION(status)) {
		goto error;
	}

	*_interpreterP = interpreter;
	return KAFSTATUS_OK();

error:
	if (interpreter != nullptr) {
		//free_interpreter(interpreter);
	}
	return status;
}


static inline void set_mainThread(KafInterpreter* _interp,
	KafThread* _thread) { // 1044
	kafAtomic_storePtrRelaxed(&_interp->threads.main, _thread);
}

static inline KafThread* get_mainThread(KafInterpreter* _interp) { // 1044
	return (KafThread*)kafAtomic_loadPtrRelaxed(&_interp->threads.main);
}

void _kafErr_setInterpreterAlreadyRunning(void) { // 1050
	//kafErr_setString(_kafExcInterpreterError_, "المفسر يعمل بالفعل");
}

KafIntT _kafInterpreter_setRunningMain(KafInterpreter* _interp) { // 1056
	if (get_mainThread(_interp) != nullptr) {
		_kafErr_setInterpreterAlreadyRunning();
		return -1;
	}
	KafThread* tstate = current_fastGet();
	KAF_ENSURETHREADNOTNULL(tstate);
	if (tstate->interpreter != _interp) {
		kafErr_setString(_kafExcRuntimeError_,
			"الخيط الحالي او القناة الحالية 'thread' يحتوي على المفسر الخاطئ");
		return -1;
	}
	set_mainThread(_interp, tstate);

	return 0;
}

void _kafInterpreter_setNotRunningMain(KafInterpreter* _interp) { // 1074
	set_mainThread(_interp, nullptr);
}

KafIntT _kafThread_isRunningMain(KafThread* _thread) { // 1097
	KafInterpreter* interp = _thread->interpreter;
	return get_mainThread(interp) == _thread;
}


int64_t kafInterpreter_getID(KafInterpreter* _interp) { // 1226
	if (_interp == nullptr) {
		kafErr_setString(_kafExcRuntimeError_, "متغير المفسر فارغ");
		return -1;
	}
	return _interp->id_;
}


KafInterpreter* kafInterpreter_get() { // 1331
	KafThread* tstate = current_fastGet();
	KAF_ENSURETHREADNOTNULL(tstate);
	KafInterpreter* interp = tstate->interpreter;
	if (interp == nullptr) {
		kaf_fatalError("لا يوجد مفسر");
	}
	return interp;
}

#define DATA_STACK_CHUNK_SIZE (16*1024) // 1414

static KafStackChunk* allocate_chunk(KafIntT _sizeInBytes,
	KafStackChunk* _previous) { // 1417
	KafStackChunk* res_ = (KafStackChunk*)kafMem_dataAlloc(_sizeInBytes); //* kaf
	if (res_ == nullptr) {
		return nullptr;
	}
	res_->previous = _previous;
	res_->size = _sizeInBytes;
	res_->top = 0;
	return res_;
}


static void reset_thread(KafThreadImpl* _thread) { // 1393
	memcpy(_thread,
		&_initial_.mainInterpreter.initialThread,
		sizeof(*_thread));
}

static KafThreadImpl* alloc_thread(KafInterpreter* _interp) { // 1402
	KafThreadImpl* thread{};

	// Try the preallocated thread first.
	thread = (KafThreadImpl*)kafAtomic_exchangePtr(&_interp->threads.preallocated, nullptr);

	// Fall back to the allocator.
	if (thread == nullptr) {
		thread = (KafThreadImpl*)kafMem_dataAlloc(sizeof(KafThreadImpl));
		if (thread == nullptr) {
			return nullptr;
		}
		reset_thread(thread);
	}
	return thread;
}

static void free_thread(KafThreadImpl* _thread) { // 1421
	KafInterpreter* interp = _thread->base.interpreter;
	if (_thread == &interp->initialThread) {
		reset_thread(_thread);
		kafAtomic_storePtr(&interp->threads.preallocated, _thread);
	}
	else {
		kafMem_dataFree(_thread);
	}
}

static void init_thread(KafThreadImpl* _thread,
	KafInterpreter* _interpreter, KafUSizeT _id) { // 1460
	KafThread* thread = (KafThread*)_thread;
	if (thread->status.initialized) {
		// error
		return;
	}

	thread->interpreter = _interpreter;

	thread->id = _id;

	thread->kafRecursionLimit = _interpreter->eval.recursionLimit,
		thread->kafRecursionRemaining = _interpreter->eval.recursionLimit,
		thread->cppRecursionRemaining = KAFCPP_RECURSION_LIMIT;

	thread->excInfo = &thread->excState;

	thread->currentFrame = nullptr;
	thread->dataStackChunk = nullptr;
	thread->dataStackTop = nullptr;
	thread->dataStackLimit = nullptr;


	llist_init(&_thread->memFreeQueue);

	thread->status.initialized = 1;
}

static void add_thread(KafInterpreter* _interpreter,
	KafThread* _thread, KafThread* next) { // 1519
	if (next != nullptr) {
		next->prev = _thread;
	}
	_thread->next = next;
	_interpreter->threads.head = _thread;
}

static KafThread* new_thread(KafInterpreter* _interpreter) { // 1533

	KafThreadImpl* thread = alloc_thread(_interpreter);
	if (thread == nullptr) {
		return nullptr;
	}

	KafSizeT qsbrIDx = kafQSBR_reserve(_interpreter);
	if (qsbrIDx < 0) {
		free_thread(thread);
		return nullptr;
	}
	int32_t tlbcIdx = _kaf_reserveTLBCIndex(_interpreter);
	if (tlbcIdx < 0) {
		free_thread(thread);
		return nullptr;
	}

	HEAD_LOCK(_interpreter->runtime);

	_interpreter->threads.nextUniquID += 1;
	KafSizeT id = _interpreter->threads.nextUniquID;
	init_thread(thread, _interpreter, id);

	KafThread* oldHead = _interpreter->threads.head;
	add_thread(_interpreter, (KafThread*)thread, oldHead);

	HEAD_UNLOCK(_interpreter->runtime);

	// Must be called with lock unlocked to avoid lock ordering deadlocks.
	kafQSBR_register(thread, _interpreter, qsbrIDx);
	thread->tlbcIndex = tlbcIdx;

	return (KafThread*)thread;
}


KafThread* kafThreadState_new(KafInterpreter* interp) { // 1564
	return _kafThreadState_newBound(interp);
}

KafThread* _kafThreadState_newBound(KafInterpreter* interp) { // 1570
	KafThread* tstate = new_thread(interp);
	if (tstate) {
		bind_thread(tstate);
		if (GILSTATE_TSS_GET(tstate->interpreter->runtime) == nullptr) {
			bind_gilStateThread(tstate);
		}
	}
	return tstate;
}

static void clear_dataStack(KafThread* _thread) { // 1608
	KafStackChunk* chunk = _thread->dataStackChunk;
	_thread->dataStackChunk = nullptr;
	while (chunk != nullptr) {
		KafStackChunk* prev = chunk->previous;
		//_kafMem_virtualMemFree(chunk, chunk->size);
		chunk = prev;
	}
}

KafThread* _kafThreadState_new(KafInterpreter* _interpreter) { // 1622
	return new_thread(_interpreter);
}


static void thread_deleteCommon(KafThread* _thread,
	KafIntT _releaseGIL) { // 1736
	THREAD_VERIFY_NOT_ACTIVE(_thread);

	KafInterpreter* interp = _thread->interpreter;
	if (interp == nullptr) {
		kaf_fatalError("مفسر فارغ");
	}
	KafRuntime* runtime = interp->runtime;

	HEAD_LOCK(runtime);
	if (_thread->prev) {
		_thread->prev->next = _thread->next;
	}
	else {
		interp->threads.head = _thread->next;
	}
	if (_thread->next) {
		_thread->next->prev = _thread->prev;
	}
	//if (_thread->state != KAF_THREAD_SUSPENDED) {
	//	if (interp->stopTheWorld.requested) {
	//		decrement_stopTheWorldCountdown(&interp->stopTheWorld);
	//	}
	//	if (runtime->stopTheWorld.requested) {
	//		decrement_stopTheWorldCountdown(&runtime->stopTheWorld);
	//	}
	//}

//#if defined(KAF_REF_DEBUG)
//	KafThreadImpl* threadImpl = (KafThreadImpl*)_thread;
//	_thread->interpreter->objectState.refTotal += threadImpl->refTotal;
//	threadImpl->refTotal = 0;
//#endif

	HEAD_UNLOCK(runtime);

	//if (_thread->status.boundGILState) {
	//	unbind_gilStateThread(_thread);
	//}
	unbind_thread(_thread);

	//clear_dataStack(_thread);

	if (_releaseGIL) {
		kafEval_releaseLock(_thread->interpreter, _thread, 1);
	}

	_kafQSBR_unregister(_thread);

	_thread->status.finalized = 1;
}


void kafThreadState_clear(KafThread* tstate) { // 1920
	tstate->status.finalizing = 1; 

	int verbose = _kafInterpreterState_getConfig(tstate->interpreter)->verbose;

	if (verbose && tstate->currentFrame != nullptr) {
		fprintf(stderr,
			"kafThreadState_clear: تحذير: الممر لا يزال يمتلك إطار\n");
	}

	if (verbose && tstate->currentException != NULL) {
		fprintf(stderr, "kafThreadState_clear: تحذير: الممر لا يمتلك ضابط خلل\n");
		_kafErr_print(tstate);
	}

	//KAF_CLEAR(tstate->threadingLocalKey);
	//KAF_CLEAR(tstate->threadingLocalSentinel);

	//KAF_CLEAR(((KafThreadImpl*)tstate)->asyncIORunningLoop);

	KAF_CLEAR(tstate->dict);
	//KAF_CLEAR(tstate->asyncExc);

	KAF_CLEAR(tstate->currentException);

	KAF_CLEAR(tstate->excState.excValue);

	if (verbose and tstate->excInfo != &tstate->excState) {
		fprintf(stderr,
			"kafThreadState_clear: تحذير: الممر لا يزال يملك مولد\n");
	}

	//if (tstate->cppProfileFunc != nullptr) {
	//	tstate->interpreter->sysProfilingThreads--;
	//	tstate->cppProfileFunc = nullptr;
	//}
	//if (tstate->cppTraceFunc != nullptr) {
	//	tstate->interpreter->sysTracingThreads--;
	//	tstate->cppTraceFunc = nullptr;
	//}
	//KAF_CLEAR(tstate->cppProfileObj);
	//KAF_CLEAR(tstate->cppTraceObj);

	//KAF_CLEAR(tstate->asyncGenFirstiter);
	//KAF_CLEAR(tstate->asyncGenFinalizer);

	//KAF_CLEAR(tstate->context);

	KafFreeLists* freelists = _kafFreeLists_get();
	//_kafObject_clearFreeLists(freelists, 1);

	//_kafObject_finalizePerThreadRefCounts((KafThreadImpl*)tstate);

	//_kafBRC_removeThread(tstate);

	_kaf_clearTLBCIndex((KafThreadImpl*)tstate);

	//_kafMem_abandonDelayed(tstate);

	//_kafThreadState_clearMimallocHeaps(tstate);

	tstate->status.cleared = 1;
}



void kafThreadState_delete(KafThread* _thread) { // 1815
	KAF_ENSURETHREADNOTNULL(_thread);
	THREAD_VERIFY_NOT_ACTIVE(_thread);
	thread_deleteCommon(_thread, 0);
	free_thread((KafThreadImpl*)_thread);
}



KafObject* _kafThreadState_getDict(KafThread* _thread) { // 1941
	if (_thread->dict == nullptr) {
		_thread->dict = kafDict_new();
		if (_thread->dict == nullptr) {
			_kafErr_clear(_thread);
		}
	}
	return _thread->dict;
}

KafObject* kafThreadState_getDict() { // 1955
	KafThread* thread = current_fastGet();
	if (thread == nullptr) {
		return nullptr;
	}
	return _kafThreadState_getDict(thread);
}


static inline void thread_activate(KafThread* _thread) { // 1998
	if (!_thread->status.boundGILState) {
		bind_gilStateThread(_thread);
	}

	_thread->status.active = 1;
}

static inline void thread_deactivate(KafThread* _thread) { // 2015
	_thread->status.active = 0;
}

static KafIntT thread_tryAttach(KafThread* tstate) { // 2029
	KafIntT expected = KAF_THREAD_DETACHED;
	return kafAtomic_compareExchangeInt(&tstate->state,
		&expected, KAF_THREAD_ATTACHED);
}


static void thread_waitAttach(KafThread* _thread) { // 2055
	do {
		KafIntT expected = KAF_THREAD_SUSPENDED;

		_kafParkingLot_park(&_thread->state, &expected, sizeof(_thread->state),
			/*timeout=*/-1, nullptr, /*detach=*/0);

	}
	while (!thread_tryAttach(_thread));
}

static void thread_setDetached(KafThread* _thread, KafIntT _detachedState) { // 2044
	kafAtomic_storeInt(&_thread->state, _detachedState);
}


void _kafThread_attach(KafThread* _thread) { // 2070
	KAF_ENSURETHREADNOTNULL(_thread);
	if (current_fastGet() != nullptr) {
		//kaf_fatalError("non-nullptr old thread state");
		return; // temp
	}


	while (1) {
		kafEval_acquireLock(_thread);

		current_fastSet(_thread);
		thread_activate(_thread);

		if (!thread_tryAttach(_thread)) {
			thread_waitAttach(_thread);
		}

		if (kafEval_isGILEnabled(_thread) and !_thread->status.holdsGIL) {
			thread_setDetached(_thread, KAF_THREAD_DETACHED);
			thread_deactivate(_thread);
			current_fastClear();
			continue;
		}
		kafQSBR_attach(((KafThreadImpl*)_thread)->qsbr);
		break;
	}

	if (_thread->criticalSection != 0) {
		_kafCriticalSection_resume(_thread);
	}
}

static void detach_thread(KafThread* _thread, KafIntT detachedState) { // 2122

	if (_thread->criticalSection != 0) {
		kafCriticalSection_suspendAll(_thread);
	}

	kafQSBR_detach(((KafThreadImpl*)_thread)->qsbr);

	thread_deactivate(_thread);
	thread_setDetached(_thread, detachedState);
	current_fastClear();
	kafEval_releaseLock(_thread->interpreter, _thread, 0);
}

void _kafThread_detach(KafThread* _thread) { // 2140
	detach_thread(_thread, KAF_THREAD_DETACHED);
}

static KafInterpreter* interp_forStopTheWorld(StopTheWorldState* _stw) { // 2196
	return (_stw->isGlobal
		? kafInterpreter_head()
		: KAF_CONTAINER_OF(_stw, KafInterpreter, stopTheWorld));
}

#define KAF_FOR_EACH_THREAD(stw, i, t)                                       \
    for (i = interp_forStopTheWorld((stw));                              \
            i != nullptr; i = ((stw->isGlobal) ? i->next : nullptr))             \
        for (t = i->threads.head; t; t = t->next) // 2206


static bool park_detachedThreads(StopTheWorldState* stw) { // 2214
	KafIntT numParked = 0;
	KafInterpreter* i{};
	KafThread* t{};
	KAF_FOR_EACH_THREAD(stw, i, t) {
		KafIntT state = kafAtomic_loadIntRelaxed(&t->state);
		if (state == KAF_THREAD_DETACHED) {
			if (kafAtomic_compareExchangeInt(&t->state,
				&state, KAF_THREAD_SUSPENDED)) {
				numParked++;
			}
		}
		else if (state == KAF_THREAD_ATTACHED and t != stw->requester) {
			kafSet_evalBreakerBit(t, KAF_EVAL_PLEASE_STOP_BIT);
		}
	}
	stw->threadCountDown -= numParked;
	return numParked > 0 and stw->threadCountDown == 0;
}


static void stop_theWorld(StopTheWorldState* _stw) { // 2239
	KafRuntime* runtime = &_kafRuntime_;

	KAFMUTEX_LOCK(&_stw->mutex);
	if (_stw->isGlobal) {
		_kafRWMutex_lock(&runtime->stopTheWorldMutex);
	}
	else {
		_kafRWMutex_rLock(&runtime->stopTheWorldMutex);
	}

	HEAD_LOCK(runtime);
	_stw->requested = 1;
	_stw->threadCountDown = 0;
	_stw->stopEvent = KafEvent();
	_stw->requester = _kafThread_get();

	KafInterpreter* i{};
	KafThread* t{};
	KAF_FOR_EACH_THREAD(_stw, i, t) {
		if (t != _stw->requester) {
			_stw->threadCountDown++;
		}
	}

	if (_stw->threadCountDown == 0) {
		HEAD_UNLOCK(runtime);
		_stw->worldStopped = 1;
		return;
	}

	for (;;) {
		bool stoppedAllThreads = park_detachedThreads(_stw);
		HEAD_UNLOCK(runtime);

		if (stoppedAllThreads) {
			break;
		}

		KafTimeT waitNS = 1000 * 1000;
		int detach = 0;
		if (kafEvent_waitTimed(&_stw->stopEvent, waitNS, detach)) {
			break;
		}

		HEAD_LOCK(runtime);
	}
	_stw->worldStopped = 1;
}


static void start_theWorld(class StopTheWorldState* _stw) { // 2294
	KafRuntime* runtime = &_kafRuntime_;
	HEAD_LOCK(runtime);
	_stw->requested = 0;
	_stw->worldStopped = 0;
	KafInterpreter* i{};
	KafThread* t{};
	KAF_FOR_EACH_THREAD(_stw, i, t) {
		if (t != _stw->requester) {
			kafAtomic_storeInt(&t->state, KAF_THREAD_DETACHED);
			_kafParkingLot_unparkAll(&t->state);
		}
	}
	_stw->requester = nullptr;
	HEAD_UNLOCK(runtime);
	if (_stw->isGlobal) {
		_kafRWMutex_unlock(&runtime->stopTheWorldMutex);
	}
	else {
		_kafRWMutex_rUnlock(&runtime->stopTheWorldMutex);
	}
	kafMutex_unlock(&_stw->mutex);
}


void _kafEval_stopTheWorld(KafInterpreter* _interp) { // 2342
	stop_theWorld(&_interp->stopTheWorld);
}

void _kafEval_startTheWorld(KafInterpreter* _interp) { // 2350
	start_theWorld(&_interp->stopTheWorld);
}


KafThread* kafThread_get() { // 2419
	KafThread* thread = current_fastGet();
	KAF_ENSURETHREADNOTNULL(thread);
	return thread;
}

KafThread* _kafThreadState_swap(KafRuntime* runtime, KafThread* newts) { // 2400
	KafThread* oldts = current_fastGet();
	if (oldts != NULL) {
		_kafThread_detach(oldts);
	}
	if (newts != NULL) {
		_kafThread_attach(newts);
	}
	return oldts;
}

KafThread* kafThreadState_swap(KafThread* newts) { // 2413
	return _kafThreadState_swap(&_kafRuntime_, newts);
}

void kafThread_bind(KafThread* _thread) { // 2447

	bind_thread(_thread);

	if (threadTSS_get(&_thread->interpreter->runtime->autoTSSKey) == nullptr) {
		bind_gilStateThread(_thread);
	}
}

uintptr_t kaf_getThreadLocalAddr(void) { // 2463
#ifdef HAVE_LOCAL_THREAD
	return (uintptr_t)&_kafTSSThread_;
#else
#  error "no supported thread-local variable storage classifier"
#endif
}


KafInterpreter* kafInterpreter_head() { // 2485
	return _kafRuntime_.interpreters.head;
}


KafInterpreter* kafInterpreterState_main(void) { // 2463
	return _kafInterpreterState_main();
}


KafStatus kafGILState_init(KafInterpreter* _interp) { // 2652
	if (!kaf_isMainInterpreter(_interp)) {
		return KAFSTATUS_OK();
	}
	KafRuntime* runtime = _interp->runtime;
	runtime->gilState.autoInterpreterState = _interp;
	return KAFSTATUS_OK();
}








const KafConfig* _kafInterpreterState_getConfig(KafInterpreter* _interpreter) { // 2881
	return &_interpreter->config;
}


const KafConfig* _kaf_getConfig() { // 2903
	KafThread* threadState = current_fastGet();
	KAF_ENSURETHREADNOTNULL(threadState);
	return _kafInterpreterState_getConfig(threadState->interpreter);
}


KafIntT _kafInterpreterState_hasFeature(KafInterpreter* _interp,
	unsigned long _feature) {
	return ((_interp->featureFlags & _feature) != 0);
}


#define MINIMUM_OVERHEAD 1000 // 2919

static KafObject** push_chunk(KafThread* _tState, KafIntT _size) { // 2922
	KafIntT allocateSize = DATA_STACK_CHUNK_SIZE;
	while (allocateSize < (KafIntT)sizeof(KafObject*) * (_size + MINIMUM_OVERHEAD)) {
		allocateSize *= 2;
	}
	KafStackChunk* new_ = allocate_chunk(allocateSize, _tState->dataStackChunk);
	if (new_ == nullptr) {
		return nullptr;
	}
	if (_tState->dataStackChunk) {
		_tState->dataStackChunk->top = _tState->dataStackTop -
			&_tState->dataStackChunk->data[0];
	}
	_tState->dataStackChunk = new_;
	_tState->dataStackLimit = (KafObject**)(((char*)new_) + allocateSize);
	KafObject** res_ = &new_->data[new_->previous == nullptr];
	_tState->dataStackTop = res_ + _size;
	return res_;
}

KafInterpreterFrame* _kafThreadState_pushFrame(KafThread* _thread, KafUSizeT _size) { // 2946
	if (_kafThreadState_hasStackSpace(_thread, (KafIntT)_size)) {
		KafInterpreterFrame* res = (KafInterpreterFrame*)_thread->dataStackTop;
		_thread->dataStackTop += _size;
		return res;
	}
	return (KafInterpreterFrame*)push_chunk(_thread, (KafIntT)_size);
}


void _kafThreadState_popFrame(KafThread* tstate, KafInterpreterFrame* _frame) { // 2958
	KafObject** base = (KafObject**)_frame;
	if (base == &tstate->dataStackChunk->data[0]) {
		KafStackChunk* chunk = tstate->dataStackChunk;
		KafStackChunk* previous = chunk->previous;

		tstate->dataStackTop = &previous->data[previous->top];
		tstate->dataStackChunk = previous;
		kafMem_dataFree(chunk); //* kaf
		tstate->dataStackLimit = (KafObject**)(((char*)previous) + previous->size);
	}
	else {
		tstate->dataStackTop = base;
	}
}



KafIntT kafThreadState_mustExit(KafThread* _thread) { // 3004
	unsigned long finalizing_id = kafRuntimeState_getFinalizingID(&_kafRuntime_);
	KafThread* finalizing = kafRuntimeState_getFinalizing(&_kafRuntime_);

	if (finalizing == nullptr) {
		finalizing = kafInterpreterState_getFinalizing(_thread->interpreter);
		finalizing_id = kafInterpreterState_getFinalizingID(_thread->interpreter);
	}
	if (finalizing == nullptr) return 0;
	else if (finalizing == _thread) return 0;
	else if (finalizing_id == kafThread_getThreadID()) return 0;
	return 1;
}




/* mimalloc memory support */

static void thread_mimallocBind(KafThread* _thread) { // 3037
	MimallocThreadState* mts = &((KafThreadImpl*)_thread)->mimalloc;

	mi_tld_t* tld = &mts->tld;
	_mi_tld_init(tld, &mts->heaps[KafMimallocHeapID_::Kaf_Mimalloc_Heap_Mem]);
	llist_init(&mts->pageList);

	tld->segments.abandoned = &_thread->interpreter->mimalloc.abandonedPool;

	KafUSizeT baseOffset = offsetof(KafObject, type);
	//if (kafMem_debugEnabled()) {
	//	baseOffset += 2 * sizeof(KafUSizeT);
	//}
	KafUSizeT debug_offsets[KafMimallocHeapID_::Kaf_Mimalloc_Heap_Count] = {
		{},
		baseOffset,
		baseOffset,
		static_cast<KafUSizeT>(baseOffset + 2 * sizeof(KafObject*)),
	};

	// Initialize each heap
	for (uint8_t i = 0; i < KafMimallocHeapID_::Kaf_Mimalloc_Heap_Count; i++) {
		_mi_heap_init_ex(&mts->heaps[i], tld, _mi_arena_id_none(), false, i);
		mts->heaps[i].debug_offset = (uint8_t)debug_offsets[i];
	}

	mts->heaps[KafMimallocHeapID_::Kaf_Mimalloc_Heap_Object].page_use_qsbr = true;
	mts->heaps[KafMimallocHeapID_::Kaf_Mimalloc_Heap_GC].page_use_qsbr = true;
	mts->heaps[KafMimallocHeapID_::Kaf_Mimalloc_Heap_GCPre].page_use_qsbr = true;

	mts->currentObjectHeap = &mts->heaps[KafMimallocHeapID_::Kaf_Mimalloc_Heap_Object];

	kafAtomic_storeInt(&mts->initialized, 1);
}
