#pragma once

KAFAPI_DATA(KafTypeObject) _kafListType_; // 20


// 24
#define KAFLIST_CHECK(_op) \
    KAFTYPE_FASTSUBCLASS(KAF_TYPE(_op), KAF_TPFLAGS_LIST_SUBCLASS)
#define KAFLIST_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafListType_)



KAFAPI_FUNC(KafObject*) kafList_new(KafSizeT); // 28
KAFAPI_FUNC(KafSizeT) kafList_size(KafObject*); // 29

KAFAPI_FUNC(KafObject*) kafList_getItem(KafObject*, KafSizeT); // 31

KAFAPI_FUNC(KafObject*) kafList_getItemRef(KafObject*, KafSizeT); // 33

KAFAPI_FUNC(KafIntT) kafList_setItem(KafObject*, KafSizeT, KafObject*); // 35
KAFAPI_FUNC(KafIntT) kafList_insert(KafObject*, KafSizeT, KafObject*); // 36
KAFAPI_FUNC(KafIntT) kafList_append(KafObject*, KafObject*); // 37

KAFAPI_FUNC(KafIntT) kafList_setSlice(KafObject* , KafSizeT , KafSizeT , KafObject*); // 40
KAFAPI_FUNC(KafIntT) kafList_sort(KafObject*); // 42
KAFAPI_FUNC(KafIntT) kafList_reverse(KafObject*); // 43
KAFAPI_FUNC(KafObject*) kafList_asTuple(KafObject*); // 44

/* -------------------------------------------------------------------------------------- */



class KafListObject { //  5
public:
	KAFOBJECT_VAR_HEAD{};
	KafObject** item{};

	KafSizeT allocated{};
};


#define KAFLIST_CAST(_op) \
    (KAF_CAST(KafListObject*, (_op))) // 25


static inline KafSizeT _kafList_getSize(KafObject* _op) { // 30
	KafListObject* list = KAFLIST_CAST(_op);
	return kafAtomic_loadSizeRelaxed(&(KAFVAROBJECT_CAST(list)->objSize));
}
#define KAFLIST_GET_SIZE(_op) _kafList_getSize(KAFOBJECT_CAST(_op)) 

#define KAFLIST_GET_ITEM(_op, _index) (KAFLIST_CAST(_op)->item[(_index)])



static inline void _kafList_setItem(KafObject* _op,
	KafSizeT _index, KafObject* _value) { // 42
	KafListObject* list = KAFLIST_CAST(_op);
	list->item[_index] = _value;
}
#define KAFLIST_SET_ITEM(_op, _index, _value) \
    _kafList_setItem(KAFOBJECT_CAST(_op), (_index), KAFOBJECT_CAST(_value))

