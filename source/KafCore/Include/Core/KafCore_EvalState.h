#pragma once

#include "KafCore_Lock.h"
#include "KafCore_GIL.h"





typedef KafIntT(*KafPendingCallFunc)(void*); // 15

class PendingCall { // 17
public:
	KafPendingCallFunc func{};
	void* arg{};
	KafIntT flags{};
};

#define PENDINGCALLSARRAYSIZE 300 // 23



class PendingCalls { // 43
public:
	KafThread* handlingThread{};
	KafMutex mutex{};
	int32_t npending;
	int32_t max{};
	int32_t maxLoop{};
	PendingCall calls[PENDINGCALLSARRAYSIZE]{};
	KafIntT first{};
	KafIntT next{};
};









class EvalRuntimeState { // 83
public:
	class {
	public:
	#ifdef KAF_HAVE_PERF_TRAMPOLINE
		PerfStatusT status{};
		KafIntT perfTrampolineType{};
		KafSizeT extraCodeIndex{};
		CodeArenaST* codeArena{};
		TrampolineApiST trampolineAPI{};
		FILE* mapFile{};
		KafSizeT persistAfterFork{};
	#else
		KafIntT notUsed{};
	#endif
	} perf;

	PendingCalls pendingMainThread{};
	KafMutex sysTraceProfileMutex{};
};






class KafEval { // 119
public:
	uintptr_t instrumentationVersion{};
	KafIntT recursionLimit{};
	GILRuntimeState* gil_{};
	KafIntT ownGIL{};
	PendingCalls pending{};
};
