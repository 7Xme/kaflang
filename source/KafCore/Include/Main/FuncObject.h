#pragma once


// kaf
// 11
#define KAF_COMMON_FIELDS() \
    KafObject *globals{}; \
    KafObject *builtins{}; \
    KafObject *name{}; \
    KafObject *qualname{}; \
    KafObject *code{};         \
    KafObject *defaults{};   \
    KafObject *kwDefaults{};  \
    KafObject *closure{};     

class KafFrameConstructor { // 21
public:
	KAF_COMMON_FIELDS()
};

class KafFunctionObject { // 36
public:
	KAFOBJECT_HEAD{};
	KAF_COMMON_FIELDS()
		KafObject* doc{};
	KafObject* dict{};
	KafObject* weakRefList{};
	KafObject* module{};
	KafObject* annotations{};
	KafObject* annotate{};
	KafObject* typeParams{};
	VectorCallFunc vectorCall{};
	uint32_t version{};
};










KAFAPI_DATA(KafTypeObject) _kafFunctionType_; // 66

#define KAFFUNCTION_CHECK(_op) KAF_IS_TYPE(_op, &_kafFunctionType_) // 68


KAFAPI_FUNC(KafObject*) kafFunction_new(KafObject*, KafObject*); // 70





#define KAFFUNCTION_CAST(_func) \
    (KAF_CAST(KafFunctionObject*, _func)) // 85

static inline KafObject* kafFunction_getCode(KafObject* _func) { // 90
	return KAFFUNCTION_CAST(_func)->code;
}
#define KAFFUNCTION_GET_CODE(_func) kafFunction_getCode(KAFOBJECT_CAST(_func))


static inline KafObject* kafFunction_getGlobals(KafObject* _func) { // 95
	return KAFFUNCTION_CAST(_func)->globals;
}
#define KAFFUNCTION_GET_GLOBALS(_func) kafFunction_getGlobals(KAFOBJECT_CAST(_func))


KAFAPI_DATA(KafTypeObject) _kafClassMethodType_; // 126
KAFAPI_DATA(KafTypeObject) _kafStaticMethodType_; // 127

KAFAPI_FUNC(KafObject*) kafClassMethod_new(KafObject*); // 129


KAFAPI_FUNC(KafObject*) kafStaticMethod_new(KafObject*); // 130

// 132
#define KAF_FOREACH_FUNC_EVENT(_v) \
    _v(Create)                    \
    _v(Destroy)                   \
    _v(Modify_Code)               \
    _v(Modify_Defaults)           \
    _v(Modify_KWDefaults)

enum KafFunctionWatchEvent { // 139
#define KAF_DEF_EVENT(_Event) KafFunction_Event_##_Event,
	KAF_FOREACH_FUNC_EVENT(KAF_DEF_EVENT)
#undef KAF_DEF_EVENT
};



typedef KafIntT (*KafFunctionWatchCallback)(KafFunctionWatchEvent,
	KafFunctionObject* , KafObject* ); // 160
