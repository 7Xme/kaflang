#pragma once

//#include "KafCore_FreeList.h"
#include "KafCore_Runtime.h"
#include "KafCore_ThreadState.h"


// 40
#define KAF_THREAD_DETACHED     0
#define KAF_THREAD_ATTACHED     1
#define KAF_THREAD_SUSPENDED    2


static inline KafIntT kaf_isMainThread(void) { // 47
	unsigned long thread = kafThread_getThreadID();
	return (thread == _kafRuntime_.mainThreadID);
}


static inline KafInterpreter* _kafInterpreterState_main(void) { // 55
	return _kafRuntime_.interpreters.main;
}

static inline KafIntT kaf_isMainInterpreter(KafInterpreter* _interpreter) { // 61
	return (_interpreter == _kafInterpreterState_main());
}


KAFAPI_FUNC(KafIntT) _kafInterpreter_setRunningMain(KafInterpreter*); // 82
KAFAPI_FUNC(void) _kafInterpreter_setNotRunningMain(KafInterpreter*); // 83
KAFAPI_FUNC(void) _kafErr_setInterpreterAlreadyRunning(void); // 85


extern KafIntT _kafThread_isRunningMain(KafThread*); // 87

static inline KafIntT kaf_threadCanHandleSignals(KafInterpreter* _interp) { // 103
	return (kaf_isMainThread() and kaf_isMainInterpreter(_interp));
}


// 113
#if defined(HAVE_LOCAL_THREAD)
extern KAF_LOCAL_THREAD KafThread* _kafTSSThread_;
#endif

KafIntT kafThreadState_mustExit(KafThread*); // 121

KAFAPI_FUNC(KafThread*) kafThread_getCurrent(); // 125

static inline KafThread* _kafThread_get() { // 134
#ifdef HAVE_LOCAL_THREAD
	return _kafTSSThread_;
#else
	return kafThread_getCurrent();
#endif // HAVE_LOCAL_THREAD
}



static inline KafIntT _kafThreadState_isAttached(KafThread* _thread) { // 144
	return (kafAtomic_loadIntRelaxed(&_thread->state) == KAF_THREAD_ATTACHED);
}


extern void _kafThread_attach(KafThread*); // 157

extern void _kafThread_detach(KafThread*); // 163


extern void _kafEval_stopTheWorld(KafInterpreter*); // 179
extern void _kafEval_startTheWorld(KafInterpreter*); // 180



static inline void kaf_ensureFuncTstateNotNULL(const char* _func, KafThread* _tstate) { // 183
	if (_tstate == nullptr) {
		//kaf_fatalErrorFunc(func,
		//	"the function must be called with the GIL held, "
		//	"after Kaf initialization and before Kaf finalization, "
		//	"but the GIL is released (the current Kaf thread state is NULL)");
		return;
	}
}


#define KAF_ENSURETHREADNOTNULL(_thread) \
    kaf_ensureFuncTstateNotNULL(__func__, (_thread)) // 195


static inline KafInterpreter* _kafInterpreter_get() { // 207
	KafThread* tstate = _kafThread_get();
	return tstate->interpreter;
}


KAFAPI_FUNC(KafThread*) _kafThreadState_new(KafInterpreter*); // 219
extern void kafThread_bind(KafThread*); // 222

KAFAPI_FUNC(KafThread*) _kafThreadState_newBound(KafInterpreter*); // 229

KAFAPI_FUNC(KafObject*) _kafThreadState_getDict(KafThread*); // 231

extern KafStatus kafInterpreter_enable(KafRuntime*); // 245


// 261
#define HEAD_LOCK(_runtime) \
    kafMutex_lockFlags(&(_runtime)->interpreters.mutex, KafLockFlags_::Kaf_Lock_Dont_Detach)
#define HEAD_UNLOCK(_runtime) \
    KAFMUTEX_UNLOCK(&(_runtime)->interpreters.mutex)

KAFAPI_FUNC(const KafConfig*) _kaf_getConfig(); // 269
