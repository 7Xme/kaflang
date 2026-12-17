#pragma once


KAFAPI_DATA(KafTypeObject) _kafCPPFunctionType_; // 14


typedef KafObject* (*KafCPPFunction)(KafObject*, KafObject*); // 19
typedef KafObject* (*KafCPPFunctionFast) (KafObject*, KafObject* const*, KafSizeT); // 20
typedef KafObject* (*KafCPPFunctionWithKeywords)(KafObject*, KafObject*, KafObject*); // 21
typedef KafObject* (*KafCPPFunctionFastWithKeywords)(KafObject*, KafObject* const*, KafSizeT, KafObject*); // 23

typedef KafObject* (*KafCPPMethod)(KafObject*,
	KafTypeObject*, KafObject* const*, KafUSizeT, KafObject*); // 26


// 52
#define KAF_CPPFUNCTION_CAST(_func) \
    KAF_CAST(KafCPPFunction, KAF_CAST(void(*)(void), (_func)))


class KafMethodDef { // 59
public:
	const char* name{};
	KafCPPFunction method{};
	KafIntT flags{};
};


// 78
#define KAFCPPFUNCTION_NEWEX(_ml, _self, _mod) kafCPPMethod_new((_ml), (_self), (_mod), nullptr)
KAFAPI_FUNC(KafObject*) kafCPPMethod_new(KafMethodDef*, KafObject*, KafObject*, KafTypeObject*);



#define METHOD_VARARGS  0x0001 // 86
#define METHOD_KEYWORDS 0x0002 // 87

#define METHOD_NOARGS   0x0004 // 89
#define METHOD_O        0x0008 // 90

#define METHOD_CLASS    0x0010 // 95
#define METHOD_STATIC   0x0020


#define METHOD_COEXIST   0x0040 // 103

#define METHOD_FASTCALL 0x0080 // 106


#define METHOD_METHOD 0x0200 // 124





/* ------------------------------------------------------------------------------------------------------- */




class KafCPPFunctionObject { // 7
public:
	KAFOBJECT_HEAD;
	KafMethodDef* ml_{};
	KafObject* self{};
	KafObject* module_{};
	KafObject* weakRefList{};
	VectorCallFunc vectorCall{};
};

 // 16
#define KAFCPPFUNCTIONOBJECT_CAST(_func) KAF_CAST(KafCPPFunctionObject*, (_func))


class KafCPPMethodObject { // 23
public:
	KafCPPFunctionObject func{};
	KafTypeObject* class_{};
};

 // 28
#define _KAFCPPMETHODOBJECT_CAST(_func) \
    (KAF_CAST(KafCPPMethodObject*, (_func)))


KAFAPI_DATA(KafTypeObject) _kafCPPMethodType_; // 32

#define KAFCPPMETHOD_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafCPPMethodType_) // 34
#define KAFCPPMETHOD_CHECK(_op) KAFOBJECT_TYPECHECK((_op), &_kafCPPMethodType_)



static inline KafCPPFunction kafCPPFunction_getFunction(KafObject* _func) { // 40
	return KAFCPPFUNCTIONOBJECT_CAST(_func)->ml_->method;
}
#define KAFCPPFUNCTION_GET_FUNCTION(_func) kafCPPFunction_getFunction(KAFOBJECT_CAST(_func))



static inline KafObject* kafCPPFunction_getSelf(KafObject* _funcObj) { // 45
	KafCPPFunctionObject* func = KAFCPPFUNCTIONOBJECT_CAST(_funcObj);
	if (func->ml_->flags & METHOD_STATIC) {
		return nullptr;
	}
	return func->self;
}
#define KAFCPPFUNCTION_GET_SELF(_func) kafCPPFunction_getSelf(KAFOBJECT_CAST(_func))


static inline KafIntT _kafCPPFunction_getFlags(KafObject* func) { // 54
	return KAFCPPFUNCTIONOBJECT_CAST(func)->ml_->flags;
}
#define KAFCPPFUNCTION_GET_FLAGS(func) _kafCPPFunction_getFlags(KAFOBJECT_CAST(func))


static inline KafTypeObject* _kafCPPFunction_getClass(KafObject* _funcObj) { // 59
	KafCPPFunctionObject* func = KAFCPPFUNCTIONOBJECT_CAST(_funcObj);
	if (func->ml_->flags & METHOD_METHOD) {
		return _KAFCPPMETHODOBJECT_CAST(func)->class_;
	}
	return nullptr;
}
#define KAFCPPFUNCTION_GET_CLASS(_func) _kafCPPFunction_getClass(KAFOBJECT_CAST(_func))
