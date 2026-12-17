#pragma once

#include "KafCore_ASTState.h"
#include "KafCore_DictState.h"
#include "KafCore_EvalState.h"
#include "KafCore_Code.h"
#include "KafCore_Codecs.h"
#include "KafCore_GC.h"
#include "KafCore_UniqueID.h"
#include "KafCore_DoubleToASCII.h"
#include "KafCore_Function.h"
#include "KafCore_GenObject.h"
#include "KafCore_List.h"
#include "KafCore_Memory.h"
#include "KafCore_Optimizer.h"
#include "KafCore_ThreadState.h"
#include "KafCore_GlobalObjects.h"
#include "KafCore_Import.h"
#include "KafCore_IndexPool.h"
#include "KafCore_Tuple.h"
#include "KafCore_TypeObject.h"
#include "KafCore_Exceptions.h"
#include "KafCore_UStrObject.h"





class KafLongState { // 44
public:
	KafIntT maxStrDigits{};
};


class StopTheWorldState { // 50
public:
	KafMutex mutex{};
	bool requested{};
	bool worldStopped{};
	bool isGlobal{};

	KafEvent stopEvent{};
	KafSizeT threadCountDown{};

	KafThread* requester{};
};

// 65
#  define NUM_WEAKREF_LIST_LOCKS 127


class RareEvents { // 75
public:
	uint8_t setClass{};
	uint8_t setBases{};
	uint8_t setEvalFrameFunc{};
	uint8_t builtinDict{};
	uint8_t funcModification{};
};

class KafInterpreter { // 95
public:

	KafEval eval{};

	KafInterpreter* next{};

	KafIntT id_{};

	KafIntT initialized{};
	KafIntT ready{};
	KafIntT finalizing{};

	class KafThreads {
	public:
		KafUSizeT nextUniquID{};
		KafThread* head{};
		KafThreadImpl *preallocated{};
		KafThread* main{};
		KafUSizeT count{};

		KafSizeT stackSize{};
	} threads;

	class KafRuntime* runtime{};

	KafThread* finalizing_{};
	unsigned long finalizingID{};

	KafConfig config{};
	unsigned long featureFlags{};

	KafFrameEvalFunction evalFrame{};

	KafFunctionWatchCallback funcWatchers[FUNC_MAX_WATCHERS]{};

	uint8_t activeFuncWatchers{};

	GCRuntimeState gc{};

	KafObject* sysDict{};

	KafObject* builtins{};

	ImportState imports{};

	GILRuntimeState gil_{};

	CodecsState codecs{};

	KafObject* sysdictCopy{};
	KafObject* builtinsCopy{};


	QSBRShared qsbr{};

	MimallocInterpState mimalloc{};
	BRCState brc{};  // biased reference counting state
	KafUniqueIDPool uniqueIDs{};
	KafMutex weakrefLocks[NUM_WEAKREF_LIST_LOCKS]{};
	KafIndexPool tlbcIndices{}; // thread-local bytecode

	StopTheWorldState stopTheWorld{};

	KafMemory* memory_{};


	//KafTypeWatchCallback typeWatchers[TYPE_MAX_WATCHERS]{};
	KafCodeWatchCallback codeWatchers[CODE_MAX_WATCHERS]{};
	uint8_t activeCodeWatchers{};

	//KafObjectState objectState{};
	KafUnicodeState unicode{};
	KafLongState longState{};
	DToAState dtoa{};
	KafFuncState funcState{};
	KafCodeState codeState{};

	KafDictState dictState{};
	KafExcState excState{};
	KafMemInterpFreeQueue memFreeQueue{};

	ASTState ast{};
	TypesState types{};


	RareEvents rareEvents{};


	KafInterpCachedObjects cachedObjects{};
	KafSizeT _interactiveSrcCount{};

	KafThreadImpl initialThread{};
};



static inline KafThread* kafInterpreterState_getFinalizing(KafInterpreter* _interp) { // 288
	return (KafThread*)kafAtomic_loadPtrRelaxed(&_interp->finalizing_);
}

static inline unsigned long kafInterpreterState_getFinalizingID(KafInterpreter* _interp) { // 293
	return KAFATOMIC_LOAD_ULONG_RELAXED(&_interp->finalizingID);
}



extern const KafConfig* _kafInterpreterState_getConfig(KafInterpreter*); // 329

// 379
#define KAF_RTFLAGS_USE_KAFMEM (1UL << 5)
#define KAF_RTFLAGS_MULTI_INTERP_EXTENSIONS (1UL << 8)
#define KAF_RTFLAGS_THREADS (1UL << 10)
#define KAF_RTFLAGS_DAEMON_THREADS (1UL << 11)
#define KAF_RTFLAGS_FORK (1UL << 15)
#define KAF_RTFLAGS_EXEC (1UL << 16)


static inline KafThread* kafInterpreter_getFinalizing(KafInterpreter* _interp) { //  289
	return (KafThread*)kafAtomic_loadPtrRelaxed(&_interp->finalizing);
}

extern KafIntT _kafInterpreterState_hasFeature(KafInterpreter*, unsigned long); // 399

KAFAPI_FUNC(KafStatus) _kafInterpreterState_new(KafThread*, KafInterpreter**); // 402

// 407
#define RARE_EVENT_INTERP_INC(_interp, _name) \
    do { \
        KafIntT val_ = kafAtomic_loadUint8Relaxed(&_interp->rareEvents._name); \
        if (val_ < UINT8_MAX) { \
            kafAtomic_storeUint8(&_interp->rareEvents._name, val_ + 1); \
        } \
    } while (0);
