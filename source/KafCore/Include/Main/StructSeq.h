#pragma once





class KafStructSequenceField { // 10
public:
	const char* name{};
	const char* doc{};
};

class KafStructSequenceDesc { // 15
public:
	const char* name{};
	const char* doc{};
	KafStructSequenceField* fields{};
	KafIntT nInSequence{};
};

KAFAPI_DATA(const char* const) _kafStructSequenceUnnamedField_; // 22


KAFAPI_FUNC(KafTypeObject*) kafStructSequence_newType(KafStructSequenceDesc*); // 30

KAFAPI_FUNC(KafObject*) kafStructSequence_new(KafTypeObject*); // 32

KAFAPI_FUNC(void) kafStructSequence_setItem(KafObject*, KafSizeT, KafObject*); // 34
KAFAPI_FUNC(KafObject*) kafStructSequence_getItem(KafObject*, KafSizeT);



typedef KafTupleObject KafStructSequence; // 38
#define KAFSTRUCTSEQUENCE_SET_ITEM kafStructSequence_setItem
#define KAFSTRUCTSEQUENCE_GET_ITEM kafStructSequence_getItem
