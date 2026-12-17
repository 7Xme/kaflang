#pragma once


#define KAFBOOL_CHECK(_x) KAF_IS_TYPE((_x), &_kafBoolType_) // 12


KAFAPI_DATA(KafLongObject) _kafFalseClass_; // 17
KAFAPI_DATA(KafLongObject) _kafTrueClass_; // 18



#define KAF_FALSE KAFOBJECT_CAST(&_kafFalseClass_) // 25
#define KAF_TRUE KAFOBJECT_CAST(&_kafTrueClass_) // 26






 // 38
#define KAF_RETURN_TRUE return KAF_TRUE
#define KAF_RETURN_FALSE return KAF_FALSE



KAFAPI_FUNC(KafObject*)  kafBool_fromLong(long); // 42




