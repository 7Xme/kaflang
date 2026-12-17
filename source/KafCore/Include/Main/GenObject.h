#pragma once




typedef class KafGenObject KafGenObject; // 12

KAFAPI_DATA(KafTypeObject) _kafGenType_;

#define KAFGEN_CHECK(_op) KAFOBJECT_TYPECHECK((_op), &_kafGenType_)
#define KAFGEN_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafGenType_)






typedef class KafCoroObject KafCoroObject; // 27

KAFAPI_DATA(KafTypeObject) _kafCoroType_;

#define KAFCORO_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafCoroType_)





typedef class KafAsyncGenObject KafAsyncGenObject; // 38

KAFAPI_DATA(KafTypeObject) _kafAsyncGenType_;

#define KAFASYNCGEN_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafAsyncGenType_)
