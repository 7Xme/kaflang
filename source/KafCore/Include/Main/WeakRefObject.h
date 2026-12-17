#pragma once




KAFAPI_DATA(KafTypeObject) _kafWeakrefRefType_;
KAFAPI_DATA(KafTypeObject) _kafWeakrefProxyType_;
KAFAPI_DATA(KafTypeObject) _kafWeakrefCallableProxyType_;

 // 15
#define KAFWEAKREF_CHECKREF(_op) KAFOBJECT_TYPECHECK((_op), &_kafWeakrefRefType_)
#define KAFWEAKREF_CHECKREFEXACT(_op) \
        KAF_IS_TYPE((_op), &_kafWeakrefRefType_)
#define KAFWEAKREF_CHECKPROXY(_op) \
        (KAF_IS_TYPE((_op), &_kafWeakrefProxyType_) \
         or KAF_IS_TYPE((_op), &_kafWeakrefCallableProxyType_))





KAFAPI_FUNC(KafObject*) kafWeakRef_newRef(KafObject*, KafObject*); // 26








/* ------------------------------------------------------------------------------------- */

class KafWeakReference { // 8
public:
	KAFOBJECT_HEAD{};

	KafObject* object{};
	KafObject* callback{};
	KafHashT hash{};

	KafWeakReference* prev{};
	KafWeakReference* next{};
	VectorCallFunc vectorCall{};

	KafMutex* weakRefsLock{};
};
