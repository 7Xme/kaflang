#pragma once


KAFAPI_DATA(KafObject) _kafEllipsisObject_; // 9


#define KAF_ELLIPSIS (&_kafEllipsisObject_) // 14



class KafSliceObject { // 26
public:
	KAFOBJECT_HEAD{};
	KafObject* start{}, * stop{}, * step{};
};

KAFAPI_DATA(KafTypeObject) _kafSliceType_; // 32

#define KAFSLICE_CHECK(_op) KAF_IS_TYPE((_op), &_kafSliceType_) // 35

KAFAPI_FUNC(KafObject*) kafSlice_new(KafObject*, KafObject*, KafObject*); // 37



KAFAPI_FUNC(KafIntT) kafSlice_unpack(KafObject*, KafSizeT*, KafSizeT*, KafSizeT*); // 59
KAFAPI_FUNC(KafSizeT) kafSlice_adjustIndices(KafSizeT, KafSizeT*, KafSizeT*, KafSizeT);
