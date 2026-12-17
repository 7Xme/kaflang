#pragma once


#include "KafCore_Interpreter.h"
#include "KafCore_State.h"










KAFAPI_FUNC(KafIntT) _kafEval_makePendingCalls(KafThread*); // 37


#define KAF_DEFAULT_RECURSION_LIMIT 1000 // 40

// 48
#define KAF_PENDING_MAINTHREADONLY 1
#define KAF_PENDING_RAWFREE 2




extern KafObject* _kafEval_getBuiltins(KafThread*); // 85



static inline KafObject* kafEval_evalFrame(KafThread* _tstate,
	class KafInterpreterFrame* _frame, KafIntT _throwflag) { // 114
	if (_tstate->interpreter->evalFrame == nullptr) {
		return kafEval_evalFrameDefault(_tstate, _frame, _throwflag);
	}
	return _tstate->interpreter->evalFrame(_tstate, _frame, _throwflag);
}




extern KafObject* _kafEval_vector(KafThread*, KafFunctionObject*,
	KafObject*, KafObject* const*, KafUSizeT, KafObject*); // 125



extern void kafEval_initGIL(KafThread*, KafIntT); // 131
extern void kafEval_finiGIL(KafInterpreter*); // 132

extern void kafEval_acquireLock(KafThread*); // 134

extern void kafEval_releaseLock(KafInterpreter*, KafThread*, KafIntT); // 136





static inline KafIntT kafEval_isGILEnabled(KafThread* _thread) { // 145
	GILRuntimeState* gil = _thread->interpreter->eval.gil_;
	return kafAtomic_loadIntRelaxed(&gil->enabled) != 0;
}


static inline KafCodeUnit* _kafEval_getExecutableCode(KafThread* _thread,
	KafCodeObject* _co) { // 179
	KafCodeUnit* bc = _kafCode_getTLBCFast(_thread, _co);
	if (bc != nullptr) {
		return bc;
	}
	return _kafCode_getTLBC(_co);
}


#ifdef USE_STACKCHECK // 187
static inline KafIntT kaf_makeRecCheck(KafThread* _thread) {
	return (_thread->cppRecursionRemaining-- < 0
		or (_thread->cppRecursionRemaining & 63) == 0);
}
#else
static inline KafIntT kaf_makeRecCheck(KafThread* _thread) {
	return _thread->cppRecursionRemaining-- < 0;
}
#endif

KAFAPI_FUNC(KafIntT) _kaf_checkRecursiveCall(KafThread*, const char*); // 202

KafIntT _kaf_checkRecursiveCallKaf(KafThread*); // 206

static inline KafIntT _kaf_enterRecursiveCallThread(KafThread* _thread,
	const char* where) { // 209
	return (kaf_makeRecCheck(_thread) and _kaf_checkRecursiveCall(_thread, where));
}

static inline KafIntT _kaf_enterRecursiveCall(const char* _where) { // 219
	KafThread* thread = _kafThread_get();
	return _kaf_enterRecursiveCallThread(thread, _where);
}

static inline void _kaf_leaveRecursiveCallThread(KafThread* _thread) { // 224
	_thread->cppRecursionRemaining++;
}

static inline void _kaf_leaveRecursiveCall(void) { // 228
	KafThread* thread = _kafThread_get();
	_kaf_leaveRecursiveCallThread(thread);
}



KAFAPI_FUNC(KafObject*) _kaf_makeCoro(KafFunctionObject*); // 244


extern KafObject* _kafEval_getFrameLocals(void); // 250


class KafSpecialMethod { // 257
public:
	KafObject* name{};
	const char* error{};
};

KAFAPI_DATA(const KafSpecialMethod) _kafSpecialMethods_[]; // 262


KAFAPI_FUNC(KafIntT) _kafEval_checkExceptStarTypeValid(KafThread*, KafObject*); // 265
KAFAPI_FUNC(KafIntT) _kafEval_checkExceptTypeValid(KafThread*, KafObject*); // 267
KAFAPI_FUNC(KafIntT) _kafEval_exceptionGroupMatch(KafObject*, KafObject*, KafObject**, KafObject**); // 258

KAFAPI_FUNC(KafObject*) _kafEval_importFrom(KafThread*, KafObject*, KafObject*); // 262
KAFAPI_FUNC(KafObject*) _kafEval_importName(KafThread*, KafInterpreterFrame*, KafObject*, KafObject*, KafObject*); // 263
KAFAPI_FUNC(KafIntT) _kafEval_unpackIterableStackRef(KafThread*, KafStackRef, KafIntT, KafIntT, KafStackRef*); // 267
KAFAPI_FUNC(void) _kafEval_frameClearAndPop(KafThread* _thread, KafInterpreterFrame*); // 268
KAFAPI_FUNC(void) _kafEval_formatExcCheckArg(KafThread*, KafObject*, const char*, KafObject*); // 269
KAFAPI_FUNC(KafObject**) _kafObjectArray_fromStackRefArray(KafStackRef*, KafSizeT, KafObject**); // 269


KAFAPI_FUNC(void) _kafObjectArray_free(KafObject**, KafObject**); // 271

KAFAPI_FUNC(void) _kafEval_loadGlobalStackRef(KafObject*, KafObject*, KafObject*, KafStackRef*); // 274

KAFAPI_FUNC(KafObject*) _kafEval_loadName(KafThread*, KafInterpreterFrame*, KafObject*); // 276

KAFAPI_FUNC(KafIntT) _kafCheck_argsIterable(KafThread*, KafObject*, KafObject*); // 279

// 282
#define KAF_GIL_DROP_REQUEST_BIT (1U << 0)
#define KAF_SIGNALS_PENDING_BIT (1U << 1)
#define KAF_CALLS_TO_DO_BIT (1U << 2)
#define KAF_ASYNC_EXCEPTION_BIT (1U << 3)
#define KAF_GC_SCHEDULED_BIT (1U << 4)
#define KAF_EVAL_PLEASE_STOP_BIT (1U << 5)
#define KAF_EVAL_EXPLICIT_MERGE_BIT (1U << 6)

#define KAF_EVAL_EVENTS_BITS 8
#define KAF_EVAL_EVENTS_MASK ((1 << KAF_EVAL_EVENTS_BITS)-1)


static inline void kafSet_evalBreakerBit(KafThread* _thread, uintptr_t _bit) { // 291
	kafAtomic_orUintptr(&_thread->evalBreaker, _bit);
}

static inline void kafUnset_evalBreakerBit(KafThread* _thread, uintptr_t _bit) { // 297
	kafAtomic_andUintptr(&_thread->evalBreaker, ~_bit);
}

static inline KafIntT kafEval_breakerBitIsSet(KafThread* _thread, uintptr_t _bit) { // 303
	uintptr_t b = kafAtomic_loadUintptrRelaxed(&_thread->evalBreaker);
	return (b & _bit) != 0;
}



void kafSet_evalBreakerBitAll(KafInterpreter*, uintptr_t); // 312
void kafUnset_evalBreakerBitAll(KafInterpreter*, uintptr_t); // 313



KAFAPI_FUNC(KafObject*) _kafFloat_fromDoubleConsumeInputs(KafStackRef, KafStackRef, double); // 328
