#pragma once

KAFAPI_DATA(KafTypeObject) _kafTupleType_; // 23

// 26
#define KAFTUPLE_CHECK(_op) \
                 KAFTYPE_FASTSUBCLASS(KAF_TYPE(_op), KAF_TPFLAGS_TUPLE_SUBCLASS)
#define KAFTUPLE_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafTupleType_)


KAFAPI_FUNC(KafObject*) kafTuple_new(KafSizeT ); // 30
KAFAPI_FUNC(KafSizeT) kafTuple_size(KafObject*); // 31
KAFAPI_FUNC(KafObject*) kafTuple_getItem(KafObject*, KafSizeT); // 32
KAFAPI_FUNC(KafObject*) kafTuple_getSlice(KafObject*, KafSizeT, KafSizeT); // 34
KAFAPI_FUNC(KafObject*) kafTuple_pack(KafSizeT , ...); // 35


/* ------------------------------------------------------------------------------------------------------------*/

class KafTupleObject{ // 5
public:
	KAFOBJECT_VAR_HEAD;
	KafObject* item[1]{};
};


KAFAPI_FUNC(KafIntT) _kafTuple_resize(KafObject**, KafSizeT); // 13

// 16
#define KAFTUPLE_CAST(_op) KAF_CAST(KafTupleObject*, (_op))


static inline KafSizeT _kafTuple_getSize(KafObject* _op) { // 21
	KafTupleObject* tuple = KAFTUPLE_CAST(_op);
	return KAF_SIZE(tuple);
}
#define KAFTUPLE_GET_SIZE(_op) _kafTuple_getSize(KAFOBJECT_CAST(_op))

#define KAFTUPLE_GET_ITEM(_op, _index) (KAFTUPLE_CAST(_op)->item[(_index)]) // 27

static inline void kafTuple_setItem(KafObject* _op, KafSizeT _index, KafObject* _value) { // 31
	KafTupleObject* tuple = KAFTUPLE_CAST(_op);
	tuple->item[_index] = _value;
}
#define KAFTUPLE_SET_ITEM(_op, _index, _value) \
    kafTuple_setItem(KAFOBJECT_CAST(_op), (_index), KAFOBJECT_CAST(_value))
