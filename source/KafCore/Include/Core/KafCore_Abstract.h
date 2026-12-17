#pragma once



static inline KafIntT _kafIndex_check(KafObject* _obj) { // 13
	KafNumberMethods* asNumber = KAF_TYPE(_obj)->asNumber;
	return (asNumber != nullptr and asNumber->index != nullptr);
}



KafObject* _kafNumber_powerNoMod(KafObject*, KafObject*); // 19
KafObject* _kafNumber_inPlacePowerNoMod(KafObject*, KafObject*); // 20


extern KafIntT kafObject_hasLen(KafObject*); // 22






#define KAF_ITERSEARCH_COUNT    1
#define KAF_ITERSEARCH_INDEX    2
#define KAF_ITERSEARCH_CONTAINS 3


KAFAPI_FUNC(KafIntT) _kafConvertOptional_toSizeT(KafObject*, void*); // 52

KAFAPI_FUNC(KafObject*) _kafNumber_index(KafObject*); // 56
