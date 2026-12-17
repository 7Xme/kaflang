#pragma once



KAFAPI_DATA(KafTypeObject) _kafCapsuleType_;

typedef void (*KafCapsuleDestructor)(KafObject*); // 23

#define KAFCAPSULE_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafCapsuleType_) // 25

KAFAPI_FUNC(KafObject*) kafCapsule_new(void*, const char*, KafCapsuleDestructor); // 28


KAFAPI_FUNC(void*) kafCapsule_getPointer(KafObject*, const char*); // 33
