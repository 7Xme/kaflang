#pragma once











KAFAPI_FUNC(KafInterpreter*) kafInterpreter_get(); // 26

KAFAPI_FUNC(int64_t) kafInterpreter_getID(KafInterpreter*); // 36


KAFAPI_FUNC(KafThread*) kafThreadState_new(KafInterpreter*); // 48
KAFAPI_FUNC(void) kafThreadState_clear(KafThread*);
KAFAPI_FUNC(void) kafThreadState_delete(KafThread*); // 50

KAFAPI_FUNC(KafThread*) kafThread_get(); // 60

#define KAFTHREADSTATE_GET() kafThread_get() // 63

KAFAPI_FUNC(KafThread*) kafThreadState_swap(KafThread*); // 65

KAFAPI_FUNC(KafObject*) kafThreadState_getDict(); // 66




/* ----------------------------------------------------------------------------------------------------------- */



class KafErrStackItem { // 32
public:
	KafObject* excValue{};
	KafErrStackItem* previousItem{};
};



class KafStackChunk { // 52
public:
	KafStackChunk* previous{};
	KafUSizeT size{};
	KafUSizeT top{};
	KafObject* data[1]{}; /* Variable sized */
};



class KafThread { // 59
public:
	KafThread* prev{};
	KafThread* next{};
	KafInterpreter* interpreter{};

	uintptr_t evalBreaker{};

	class {
	public:
		KafUIntT initialized : 1;

		KafUIntT bound : 1;
		KafUIntT unbound : 1;
		KafUIntT boundGILState : 1;
		KafUIntT active : 1;

		KafUIntT finalizing : 1;
		KafUIntT cleared : 1;
		KafUIntT finalized : 1;
		KafUIntT holdsGIL : 1;
		/* padding to align to 4 bytes */
		KafUIntT : 23;
	} status{};

	KafIntT state{};

	class KafInterpreterFrame* currentFrame{};

	KafIntT kafRecursionRemaining{};
	KafIntT kafRecursionLimit{};

	KafIntT cppRecursionRemaining{};
	KafIntT recursionHeadroom{}; /* Allow 50 more calls to handle any errors. */

	KafIntT tracing{};


	KafObject* currentException{};

	KafErrStackItem* excInfo{};

	KafObject* dict{};

	KafUSizeT threadID{};

	unsigned long nativeThreadID{};

	KafObject* deleteLater{};

	uintptr_t criticalSection{};

	KafIntT coroutineOriginTrackingDepth{};

	KafSizeT id{};

	KafStackChunk* dataStackChunk{};
	KafObject** dataStackTop{};
	KafObject** dataStackLimit{};

	KafErrStackItem excState{};

	uint64_t dictGlobalVersion{};
};











#define KAFCPP_RECURSION_LIMIT 3000 // 214


KAFAPI_FUNC(KafInterpreter*) kafInterpreterState_main(void); // 268
KAFAPI_FUNC(KafInterpreter*) kafInterpreter_head(); // 269

typedef KafObject* (*KafFrameEvalFunction)(KafThread*,
	class KafInterpreterFrame*, KafIntT); // 271
