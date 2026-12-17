#pragma once







class KafMethodObject { // 12
public:
	KAFOBJECT_HEAD{};
	KafObject* func{};   /* The callable object implementing the method */
	KafObject* self{};   /* The instance it is bound to */
	KafObject* weakRefList{}; /* List of weak references */
	VectorCallFunc vectorCall{};
};


KAFAPI_DATA(KafTypeObject) _kafMethodType_; // 20

#define KAFMETHOD_CHECK(_op) KAF_IS_TYPE((_op), &_kafMethodType_) // 22

KAFAPI_FUNC(KafObject*) kafMethod_new(KafObject*, KafObject*); // 24

// 29
#define KAFMETHOD_CAST(_meth) \
    KAF_CAST(KafMethodObject*, _meth)


static inline KafObject* _kafMethod_getFunction(KafObject* _meth) { // 34
	return KAFMETHOD_CAST(_meth)->func;
}
#define KAFMETHOD_GET_FUNCTION(_meth) _kafMethod_getFunction(KAFOBJECT_CAST(_meth))

static inline KafObject* _kafMethod_getSelf(KafObject* _meth) { // 39
	return KAFMETHOD_CAST(_meth)->self;
}
#define KAFMETHOD_GET_SELF(_meth) _kafMethod_getSelf(KAFOBJECT_CAST(_meth))
