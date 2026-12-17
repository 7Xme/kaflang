#pragma once

#include "KafCore_Audit.h"
#include "KafCore_ObjectState.h"
#include "KafCore_Interpreter.h"
#include "KafCore_FloatObject.h"
#include "KafCore_Parser.h"
#include "KafCore_Hash.h"
#include "KafCore_Thread.h"
#include "KafCore_Signal.h"
#include "KafCore_Import.h"
#include "KafCore_UStrObject.h"







class KafRuntime { // 159
public:
	KafIntT selfInitialized{};
	KafIntT preinitializing{};
	KafIntT preinitialized{};
	KafIntT coreInitialized{};

	KafIntT initialized{};

	KafThread* finalizing_{};

	unsigned long finalizingID{};

	class KafInterpreters {
	public:
		KafMutex mutex{};
		KafInterpreter* head{};
		KafInterpreter* main{};
		KafIntT nextID{};
	}interpreters;

	KafIntT mainThreadID{};
	KafThread* mainThread{};

	KafHashRuntimeState kafHashState{};
	KafThreadRuntimeState threads{};
	SignalsRuntimeState signals{};



	KafTssT autoTSSKey{};
	KafTssT trashTSSKey{};

	KafWStringList origArgv{};

	KafParserRuntimeState parser{};
	ImportRuntimeState imports{};
	EvalRuntimeState eval{};
	class GITStateRuntimeState {
	public:
		KafIntT checkEnabled{};
		KafInterpreter* autoInterpreterState;
	}gilState;
	class GetArgsRuntimeState {
	public:
		KafArgParser* staticParsers{};
	}getArgs;
	RefTracerRuntimeState refTracer{};

	KafRWMutex stopTheWorldMutex{};
	StopTheWorldState stopTheWorld{};

	KafPreConfig preConfig{};

	KafOpenCodeHookFunction openCodeHook{};
	void* openCodeUserdata{};
	struct {
		KafMutex mutex{};
		KafAuditHookEntry* head{};
	} auditHooks{};

	KafFloatRuntimeState floatState{};
	KafUnicodeRuntimeState unicodeState{};
	TypesRuntimeState types{};

	KafCachedObjects cachedObjects{};
	KafStaticObjects staticObjects{};

	KafInterpreter mainInterpreter{};
};

KAFAPI_DATA(KafRuntime) _kafRuntime_; // 318

extern KafStatus _kafRuntimeState_init(KafRuntime*); // 320
extern void _kafRuntimeState_fini(KafRuntime*); // 321


extern KafStatus _kafRuntime_initialize(); // 329




extern void _kafRuntime_finalize(void); // 220

static inline KafThread* kafRuntimeState_getFinalizing(KafRuntime* _runtime) { // 383
	return (KafThread*)kafAtomic_loadPtrRelaxed(&_runtime->finalizing_);
}

static inline unsigned long kafRuntimeState_getFinalizingID(KafRuntime* _runtime) { // 388
	return KAFATOMIC_LOAD_ULONG_RELAXED(&_runtime->finalizingID);
}
