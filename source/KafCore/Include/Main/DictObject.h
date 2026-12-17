#pragma once


KAFAPI_DATA(KafTypeObject) _kafDictType_; // 15


// 17
#define KAFDICT_CHECK(_op) \
                 KAFTYPE_FASTSUBCLASS(KAF_TYPE(_op), KAF_TPFLAGS_DICT_SUBCLASS)
//19
#define KAFDICT_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafDictType_)


KAFAPI_FUNC(KafObject*) kafDict_new(); // 21
KAFAPI_FUNC(KafObject*) kafDict_getItem(KafObject*, KafObject*); // 22
KAFAPI_FUNC(KafObject*) kafDict_getItemWithError(KafObject*, KafObject*); // 23
KAFAPI_FUNC(KafIntT) kafDict_setItem(KafObject*, KafObject*, KafObject*); // 24
KAFAPI_FUNC(KafIntT) kafDict_delItem(KafObject*, KafObject*); // 25
KAFAPI_FUNC(KafIntT) kafDict_next(KafObject* , KafSizeT* , KafObject** , KafObject** ); // 27

KAFAPI_FUNC(KafObject*) kafDict_keys(KafObject*); // 29
KAFAPI_FUNC(KafSizeT) kafDict_size(KafObject*); // 32
KAFAPI_FUNC(KafObject*) kafDict_copy(KafObject*); // 33
KAFAPI_FUNC(KafIntT) kafDict_contains(KafObject*, KafObject*); // 34

KAFAPI_FUNC(KafIntT) kafDict_update(KafObject*, KafObject*); // 37

KAFAPI_FUNC(KafIntT) kafDict_setItemString(KafObject*, const char*, KafObject*); // 58
KAFAPI_FUNC(KafIntT) kafDict_delItemString(KafObject*, const char* ); // 59

KAFAPI_FUNC(KafIntT) kafDict_getItemRef(KafObject* , KafObject* , KafObject** ); // 67

KAFAPI_FUNC(KafIntT) kafDict_getItemStringRef(KafObject* , const char* , KafObject** ); // 68


KAFAPI_FUNC(KafObject*) kafObject_genericGetDict(KafObject*, void*); // 72




KAFAPI_DATA(KafTypeObject) _kafDictKeysType_; // 77
KAFAPI_DATA(KafTypeObject) _kafDictValuesType_;
KAFAPI_DATA(KafTypeObject) _kafDictItemsType_;


KAFAPI_DATA(KafTypeObject) _kafDictIterKeyType_; // 90

KAFAPI_DATA(KafTypeObject) _kafDictIterItemType_; // 92

KAFAPI_DATA(KafTypeObject) _kafDictRevIterKeyType_; // 94
KAFAPI_DATA(KafTypeObject) _kafDictRevIterItemType_; // 95
KAFAPI_DATA(KafTypeObject) _kafDictRevIterValueType_; // 96

/* ---------------------------------------------------------------------------------------------------------------- */











typedef class DictKeysObject KafDictKeysObject; // 5
typedef class DictValues KafDictValues; // 6


class KafDictObject { // 11
public:
	KAFOBJECT_HEAD{};
	KafSizeT used{};
	uint64_t watcherTag{};
	KafDictKeysObject* keys{};
	KafDictValues* values{};
};




KAFAPI_FUNC(KafObject*) _kafDict_getItemKnownHash(KafObject*, KafObject*, KafHashT); // 38


KAFAPI_FUNC(KafIntT) kafDict_setDefaultRef(KafObject*, KafObject*, KafObject*, KafObject**); // 53

static inline KafSizeT _kafDict_getSize(KafObject* _op) { // 56
	KafDictObject* mp_{};
	mp_ = KAF_CAST(KafDictObject*, _op);
	return kafAtomic_loadSizeRelaxed(&mp_->used);
}
#define KAFDICT_GET_SIZE(_op) _kafDict_getSize(KAFOBJECT_CAST(_op))


KAFAPI_FUNC(KafIntT) kafDict_containsString(KafObject*, const char*); // 68

KAFAPI_FUNC(KafIntT) kafDict_pop(KafObject*, KafObject*, KafObject**); // 72
KAFAPI_FUNC(KafIntT) kafDict_popString(KafObject*, const char*, KafObject**); // 73


// 78
#define KAF_FOREACH_DICT_EVENT(V) \
    V(Added)                     \
    V(Modified)                  \
    V(Deleted)                   \
    V(Cloned)                    \
    V(Cleared)                   \
    V(Deallocated)

enum KafDictWatchEvent_ { // 86
#define KAF_DEF_EVENT(_event) KafDict_Event_##_event,
	KAF_FOREACH_DICT_EVENT(KAF_DEF_EVENT)
#undef KAF_DEF_EVENT
};


typedef KafIntT(*KafDictWatchCallback)(KafDictWatchEvent_ _event,
	KafObject* _dict, KafObject* _key, KafObject* _newValue); // 95
