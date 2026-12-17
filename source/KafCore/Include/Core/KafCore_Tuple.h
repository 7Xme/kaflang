#pragma once









#define KAFTUPLE_ITEMS(_op) KAF_RVALUE(KAFTUPLE_CAST(_op)->item) // 21


KAFAPI_FUNC(KafObject*) _kafTuple_fromArray(KafObject* const*, KafSizeT); // 23
KAFAPI_FUNC(KafObject*) _kafTuple_fromStackRefSteal(const KafStackRef* , KafSizeT); // 24


class KafTupleIterObject { // 27
public:
	KAFOBJECT_HEAD{};
	KafSizeT index{};
	KafTupleObject* seq{};
};
