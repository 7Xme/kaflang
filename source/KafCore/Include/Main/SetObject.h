#pragma once


KAFAPI_DATA(KafTypeObject) _kafSetType_; // 9
KAFAPI_DATA(KafTypeObject) _kafFrozenSetType_; // 10


KAFAPI_FUNC(KafObject*) kafSet_new(KafObject*); // 13
KAFAPI_FUNC(KafObject*) kafFrozenSet_new(KafObject*); // 14

KAFAPI_FUNC(KafIntT) kafSet_add(KafObject* ,KafObject* ); // 16
KAFAPI_FUNC(KafIntT) kafSet_contains(KafObject* ,KafObject*); // 18
KAFAPI_FUNC(KafIntT) kafSet_discard(KafObject* ,KafObject* ); // 19
KAFAPI_FUNC(KafObject*) kafSet_pop(KafObject*); // 20
KAFAPI_FUNC(KafSizeT) kafSet_size(KafObject*); // 21


#define KAFFROZENSET_CHECKEXACT(_ob) KAF_IS_TYPE((_ob), &_kafFrozenSetType_) // 23
// 24
#define KAFFROZENSET_CHECK(_ob) \
    (KAF_IS_TYPE((_ob), &_kafFrozenSetType_) or \
      kafType_isSubType(KAF_TYPE(_ob), &_kafFrozenSetType_))

//28
#define KAFANYSET_CHECKEXACT(_ob) \
    (KAF_IS_TYPE((_ob), &_kafSetType_) or KAF_IS_TYPE((_ob), &_kafFrozenSetType_))
// 30
#define KAFANYSET_CHECK(_ob) \
(KAF_IS_TYPE((_ob), &_kafSetType_) or KAF_IS_TYPE((_ob), &_kafFrozenSetType_) or \
	kafType_isSubType(KAF_TYPE(_ob), &_kafSetType_) or \
	kafType_isSubType(KAF_TYPE(_ob), &_kafFrozenSetType_))

// 35
#define KAFSET_CHECKEXACT(_op) KAF_IS_TYPE(_op, &_kafSetType_)
// 36
#define KAFSET_CHECK(_ob) \
    (KAF_IS_TYPE((_ob), &_kafSetType_) or \
    kafType_isSubType(KAF_TYPE(_ob), &_kafSetType_))



/*-------------------------------------------------------------------------------------------------------------------------------------*/


#define KAFSET_MINSIZE 8 // 18

class SetEntry{ // 20
public:
	KafObject* key{};
	KafHashT hash{};         
};


class KafSetObject{ // 36
public:
	KAFOBJECT_HEAD;
	KafSizeT fill{};          
	KafSizeT used{};
	KafSizeT mask{};
	SetEntry* table{};
	KafHashT hash{};
	KafSizeT finger{};
	SetEntry smallTable[KAFSET_MINSIZE]{};
	KafObject* weakRefList{};
};


#define KAFSET_CAST(_so) KAF_CAST(KafSetObject*, _so) // 61

static inline KafSizeT _kafSet_GetSize(KafObject* so) { // 64
	return kafAtomic_loadSizeRelaxed(&(KAFSET_CAST(so)->used));
}
#define KAFSET_GET_SIZE(so) _kafSet_GetSize(KAFOBJECT_CAST(so))
