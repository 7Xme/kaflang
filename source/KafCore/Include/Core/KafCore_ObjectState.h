#pragma once


#include "KafCore_FreeListState.h"
#include "KafCore_HashTable.h" 

/* Reference tracer state */
class RefTracerRuntimeState { // 198
public:
	KafRefTracer tracerFunc{};
	void* tracerData{};
};
