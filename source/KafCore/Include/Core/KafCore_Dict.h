#pragma once

#include "KafCore_Object.h"
#include "KafCore_StackRef.h"


extern KafObject* _kafDict_getItemWithError(KafObject*, KafObject*); // 15


KAFAPI_FUNC(KafIntT) kafDict_delItemKnownHash(KafObject*, KafObject*, KafHashT); // 29

extern KafIntT kafDict_containsKnownHash(KafObject*, KafObject*, KafHashT); // 31


extern KafIntT _kafDict_next(KafObject*, KafSizeT*, KafObject**, KafObject**, KafHashT*); // 40


extern KafIntT _kafDict_hasOnlyStringKeys(KafObject*); // 43


#define KAFDICT_HASSPLITTABLE(_d) ((_d)->values != nullptr) // 50


KAFAPI_FUNC(KafIntT) _kafDict_mergeEx(KafObject*, KafObject*, KafIntT); // 58


class KafDictViewObject { // 64
public:
	KAFOBJECT_HEAD;
	KafDictObject* dict{};
};



class KafDictKeyEntry { // 74
public:
	KafHashT hash{};
	KafObject* key{};
	KafObject* value{};
};

class KafDictUStrEntry { // 81
public:
	KafObject* key{};
	KafObject* value{};
};



extern KafDictKeysObject* _kafDict_newKeysForClass(KafHeapTypeObject*); // 86

extern KafUSizeT _kafDict_keysSize(KafDictKeysObject*); // 94

extern void kafDictKeys_decRef(KafDictKeysObject*); // 96

KAFAPI_FUNC(KafObject*) _kafDict_loadGlobal(KafDictObject*, KafDictObject*, KafObject*); // 106
KAFAPI_FUNC(void) _kafDict_loadGlobalStackRef(KafDictObject*, KafDictObject*, KafObject*, KafStackRef*); // 109

extern KafObject* _kafDict_loadBuiltinsFromGlobals(KafObject*); // 112

extern KafIntT kafDict_setItemLockHeld(KafDictObject*, KafObject*, KafObject*); // 116

extern KafIntT kafDict_getItemRefKnownHash(KafDictObject*, KafObject*, KafHashT, KafObject**); // 122

extern KafIntT kafObjectDict_setItem(KafTypeObject*, KafObject*, KafObject**, KafObject*, KafObject*); // 124

extern KafIntT kafDict_popKnownHash(KafDictObject*, KafObject*, KafHashT, KafObject**); // 126


// 126
#define DKIX_EMPTY (-1)
#define DKIX_DUMMY (-2)
#define DKIX_ERROR (-3)
#define DKIX_KEY_CHANGED (-4)


enum DictKeysKind_ { // 131
	Dict_Keys_General = 0,
	Dict_Keys_UStr = 1,
	Dict_Keys_Split = 2
};

class DictKeysObject { // 138
public:
	KafSizeT refCnt{};
	uint8_t log2Size{};
	uint8_t log2IndexBytes{};
	uint8_t kind{};
	KafMutex mutex{};
	uint32_t version{};
	KafSizeT usable{};
	KafSizeT nentries{};
	int8_t indices[8]{};
};


#define SHARED_KEYS_MAX_SIZE 30
#define NEXT_LOG2_SHARED_KEYS_MAX_SIZE 6



class DictValues { // 194
public:
	uint8_t capacity{};
	uint8_t size{};
	uint8_t embedded{};
	uint8_t valid{};
	KafObject* values[1]{};
};

#define DK_LOG_SIZE(_dk)  KAF_RVALUE((_dk)->log2Size) // 202
#if SIZEOF_VOID_P > 4
#define DK_SIZE(_dk) (((int64_t)1)<<DK_LOG_SIZE(_dk)) // 204
#else
#define DK_SIZE(dk)      (1<<DK_LOG_SIZE(dk))
#endif


static inline void* _dk_entries(KafDictKeysObject* _dk) { // 209
	int8_t* indices = (int8_t*)(_dk->indices);
	KafUSizeT index = (KafUSizeT)1 << _dk->log2IndexBytes;
	return (&indices[index]);
}

static inline KafDictKeyEntry* dk_entries(KafDictKeysObject* _dk) { // 215
	return (KafDictKeyEntry*)_dk_entries(_dk);
}
static inline KafDictUStrEntry* dk_uStrEntries(KafDictKeysObject* _dk) { // 219
	return (KafDictUStrEntry*)_dk_entries(_dk);
}

#define DK_IS_USTR(_dk) ((_dk)->kind != DictKeysKind_::Dict_Keys_General) // 224

// 226
#define DICT_VERSION_INCREMENT (1 << (DICT_MAX_WATCHERS + DICT_WATCHED_MUTATION_BITS))
#define DICT_WATCHER_MASK ((1 << DICT_MAX_WATCHERS) - 1)
#define DICT_WATCHER_AND_MODIFICATION_MASK ((1 << (DICT_MAX_WATCHERS + DICT_WATCHED_MUTATION_BITS)) - 1)
#define DICT_UNIQUE_ID_SHIFT (32)
#define DICT_UNIQUE_ID_MAX ((UINT64_C(1) << (64 - DICT_UNIQUE_ID_SHIFT)) - 1)





KAFAPI_FUNC(void) _kafDict_sendEvent(KafIntT, KafDictWatchEvent_,
	KafDictObject*, KafObject*, KafObject*); // 256


static inline void _kafDict_notifyEvent(KafInterpreter* _interp,
	KafDictWatchEvent_ _event, KafDictObject* _mp, KafObject* _key,
	KafObject* _value) { // 264
	KafIntT watcherBits = _mp->watcherTag & DICT_WATCHER_MASK;
	if (watcherBits) {
		_kafDict_sendEvent(watcherBits, _event, _mp, _key, _value);
	}
}


extern KafDictObject* _kafObject_materializeManagedDict(KafObject*); // 279

KAFAPI_FUNC(KafObject*) _kafDict_fromItems(KafObject* const*, KafSizeT,
	KafObject* const*, KafSizeT, KafSizeT); // 281

static inline uint8_t* getInsertion_orderArray(KafDictValues* _values) { // 287
	return (uint8_t*)&_values->values[_values->capacity];
}

static inline void kafDictValues_addToInsertionOrder(KafDictValues* _values,
	KafSizeT _ix) { // 292
	KafIntT size = _values->size;
	uint8_t* array = getInsertion_orderArray(_values);
	array[size] = (uint8_t)_ix;
	_values->size = size + 1;
}

static inline KafUSizeT sharedKeys_usableSize(KafDictKeysObject* _keys) { // 305
	KafSizeT dkUsable = kafAtomic_loadSizeAcquire(&_keys->usable);
	KafSizeT dkNentries = kafAtomic_loadSizeAcquire(&_keys->nentries);
	return dkNentries + dkUsable;
}


static inline KafUSizeT kafInline_valuesSize(KafTypeObject* _tp) { // 299
	KafDictKeysObject* keys = ((KafHeapTypeObject*)_tp)->cachedKeys;
	KafUSizeT size = sharedKeys_usableSize(keys);
	KafUSizeT prefixSize = KAF_SIZE_ROUND_UP(size, sizeof(KafObject*));
	return prefixSize + (size + 1) * sizeof(KafObject*);
}

// Enables per-thread ref counting on this dict in the free threading build
extern void _kafDict_enablePerThreadRefcounting(KafObject*); // 312

static inline KafSizeT _kafDict_uniqueId(KafDictObject* _mp) {
	// Offset by one so that watcherTag=0 represents an unassigned id
	return (KafSizeT)(_mp->watcherTag >> DICT_UNIQUE_ID_SHIFT) - 1;
}

static inline void _kaf_increfDict(KafObject* _op) {
	KafSizeT id = _kafDict_uniqueId((KafDictObject*)_op);
	_kaf_threadIncRefObject(_op, id);
}

static inline void _kaf_decrefDict(KafObject* _op) {
	KafSizeT id = _kafDict_uniqueId((KafDictObject*)_op);
	_kaf_threadDecRefObject(_op, id);
}

static inline void _kaf_increfBuiltins(KafObject* _op) { // 352
	if (KAFDICT_CHECKEXACT(_op)) {
		_kaf_increfDict(_op);
	}
	else {
		KAF_INCREF(_op);
	}
}

static inline void _kaf_decrefBuiltins(KafObject* _op) {
	if (KAFDICT_CHECKEXACT(_op)) {
		_kaf_decrefDict(_op);
	}
	else {
		KAF_DECREF(_op);
	}
}
