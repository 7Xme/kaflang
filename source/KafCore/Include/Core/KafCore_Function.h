#pragma once


extern KafObject* kafFunction_vectorCall(KafObject*, KafObject* const* ,
	KafUSizeT , KafObject* ); // 13

// 19
#define FUNC_MAX_WATCHERS 8

// 21
#define FUNC_VERSION_UNSET 0
#define FUNC_VERSION_CLEARED 1
#define FUNC_VERSION_FIRST_VALID 2

// 25
#define FUNC_VERSION_CACHE_SIZE (1<<12)  /* Must be a power of 2 */


class FuncVersionCacheItem { // 27
public:
	KafFunctionObject* func{};
	KafObject* code{};
};

class KafFuncState { // 32
	public:
	KafMutex mutex{};


	uint32_t nextVersion{};
	FuncVersionCacheItem funcVersionCache[FUNC_VERSION_CACHE_SIZE]{};
};





extern KafFunctionObject* _kafFunction_fromConstructor(KafFrameConstructor*); // 54

KAFAPI_FUNC(void) _kafFunction_setVersion(KafFunctionObject*, uint32_t); // 55



