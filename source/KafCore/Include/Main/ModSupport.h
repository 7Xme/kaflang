#pragma once




KAFAPI_FUNC(KafIntT)kafArg_parseTuple(KafObject*, const char*, ...); // 10
KAFAPI_FUNC(KafIntT) kafArg_parseTupleAndKeywords(KafObject*, KafObject*, const char*, const char* const *, ...); // 11
KAFAPI_FUNC(KafIntT) kafArg_unpackTuple(KafObject*, const char*, KafSizeT, KafSizeT, ...); // 18
KAFAPI_FUNC(KafObject*) kaf_buildValue(const char*, ...); // 19


KAFAPI_FUNC(KafIntT) kafModule_addObjectRef(KafObject*, const char*, KafObject*); // 26


KAFAPI_FUNC(KafIntT) kafModule_add(KafObject*, const char*, KafObject*); // 31


KAFAPI_FUNC(KafIntT) kafModule_addIntConstant(KafObject*, const char*, long); // 39

KAFAPI_FUNC(KafIntT) kafModule_addType(KafObject*, KafTypeObject*); // 44


#define KAFMODULE_ADDINTMACRO(_m, _name, _c) kafModule_addIntConstant((_m), #_name, (_c)) // 47


KAFAPI_FUNC(KafIntT) kafModule_addFunctions(KafObject*, KafMethodDef*); // 53
KAFAPI_FUNC(KafIntT) kafModule_execDef(KafObject*, KafModuleDef*); // 54

#define KAF_CLEANUP_SUPPORTED 0x20000 // 57

 // 59
// we chose random version
#define KAF_API_VERSION 104
#define KAF_API_STRING "104"






 /* The KAF_ABI_VERSION for the lifetime of
 Kaf 5, it will stay at the value of 5; changes to the limited API
 must be performed in a strictly backwards-compatible manner. */
 // 108
#define KAF_ABI_VERSION 5
#define KAF_ABI_STRING "5"


KAFAPI_FUNC(KafObject*) kafModule_fromDefAndSpec2(KafModuleDef*, KafObject*, KafIntT); // 123

// 131
#define KAFMODULE_FROMDEFANDSPEC(_module, _spec) \
    kafModule_fromDefAndSpec2((_module), (_spec), KAF_API_VERSION)


/* ----------------------------------------------------------------------------------------------------------- */


class KafOnceFlag { // 7
public:
	uint8_t v{};
};

class KafArgParser { // 11
public:
	const char* format{};
	const char* const* keywords{};
	const char* fname{};
	const char* customMsg{};
	KafOnceFlag once{};
	KafIntT isKwTupleOwned{};
	KafIntT pos{};
	KafIntT min{};
	KafIntT max{};
	KafObject* kwTuple{};
	KafArgParser* next{};
};
