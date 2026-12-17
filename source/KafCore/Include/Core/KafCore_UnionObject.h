#pragma once






KAFAPI_DATA(KafTypeObject) _kafUnionType_; // 12

#define KAFUNION_CHECK(_op) KAF_IS_TYPE(_op, &_kafUnionType_) // 15


extern KafObject* _kafUnion_args(KafObject*); // 20
