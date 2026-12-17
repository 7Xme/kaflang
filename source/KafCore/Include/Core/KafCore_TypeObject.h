#pragma once


#include "KafCore_ModuleObject.h"
#include "KafCore_Lock.h"


#define _KAF_TYPE_VERSION_INT 1
#define _KAF_TYPE_VERSION_FLOAT 2
#define _KAF_TYPE_VERSION_LIST 3
#define _KAF_TYPE_VERSION_TUPLE 4
#define _KAF_TYPE_VERSION_STR 5
#define _KAF_TYPE_VERSION_SET 6
#define _KAF_TYPE_VERSION_FROZEN_SET 7
#define _KAF_TYPE_VERSION_DICT 8
#define _KAF_TYPE_VERSION_BYTEARRAY 9
#define _KAF_TYPE_VERSION_BYTES 10
#define _KAF_TYPE_VERSION_COMPLEX 11

#define _KAF_TYPE_VERSION_NEXT 16

// 32
#define _KAF_TYPE_BASE_VERSION_TAG (2<<16)
#define KAF_MAX_GLOBAL_TYPE_VERSION_TAG (_KAF_TYPE_BASE_VERSION_TAG - 1)

#define KAFMAX_MANAGED_STATIC_BUILTIN_TYPES 200 // 22
#define KAFMAX_MANAGED_STATIC_EXT_TYPES 10 // 23
#define KAF_MAX_MANAGED_STATIC_TYPES \
    (KAFMAX_MANAGED_STATIC_BUILTIN_TYPES + KAFMAX_MANAGED_STATIC_EXT_TYPES)


class TypesRuntimeState { // 27
public:
	KafUIntT nextVersionTag{};
	class {
	public:
		class {
		public:
			KafTypeObject* type{};
			int64_t interpCount{};
		} types[KAF_MAX_MANAGED_STATIC_TYPES];
	} managedStatic;
};

class TypeCacheEntry { // 45
public:
	KafUIntT version{};
	KafSeqLock sequence{};
	KafObject* name{};        // reference to exactly a str or None
	KafObject* value{};       // borrowed reference or nullptr
};

#define MCACHE_SIZE_EXP 12

class TypeCache { // 56
public:
	TypeCacheEntry hashTable[1 << MCACHE_SIZE_EXP]{};
};





class ManagedStaticTypeState { // 60
public:
	KafTypeObject* type{};
	KafIntT isBuiltin{};
	KafIntT readying{};
	KafIntT ready{};

	KafObject* dict{};
	KafObject* subclasses{};
	KafObject* weakList{};
};

class TypesState { // 78
public:
	unsigned int nextVersionTag{};
	TypeCache typeCache{};
	class {
	public:
		KafUSizeT numInitialized{};
		ManagedStaticTypeState initialized[KAFMAX_MANAGED_STATIC_BUILTIN_TYPES]{};
	} builtins;
	class {
	public:
		KafUSizeT numInitialized{};
		KafUSizeT nextIndex{};
		ManagedStaticTypeState initialized[KAFMAX_MANAGED_STATIC_EXT_TYPES]{};
	} forExtensions;
	KafMutex mutex{};
};



extern KafStatus kafTypes_initTypes(KafInterpreter*); // 144


#define MAX_EQUIV 10

typedef class WrapperBase KafTypeSlotDef; // 158

static inline KafObject** _kafStaticType_getWeakRefsListPtr(ManagedStaticTypeState* _state) { // 161
	return &_state->weakList;
}

extern KafIntT kafStaticType_initBuiltin(KafInterpreter*, KafTypeObject*); // 168


extern ManagedStaticTypeState* _kafStaticType_getState(KafInterpreter*, KafTypeObject*); // 177


static inline void* _kafType_getModuleState(KafTypeObject* _type) { // 191
	KafHeapTypeObject* et = (KafHeapTypeObject*)_type;
	KafModuleObject* mod = (KafModuleObject*)(et->module_);
	return mod->state;
}


KAFAPI_FUNC(KafObject*) _kafType_getDict(KafTypeObject*); // 207

static inline KafIntT kafType_isReady(KafTypeObject* _type) { // 221
	return _kafType_getDict(_type) != nullptr;
}

extern KafObject* _kafType_getAttroImpl(KafTypeObject*, KafObject*, KafIntT*); // 226

extern KafObject* _kafType_getAttro(KafObject*, KafObject*); // 228



KAFAPI_FUNC(void) _kafType_setVersion(KafTypeObject*, KafUIntT); // 269
