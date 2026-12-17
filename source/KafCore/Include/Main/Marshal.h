#pragma once







KAFAPI_FUNC(KafObject*) kafMarshal_readObjectFromString(const char*, KafSizeT); // 12
KAFAPI_FUNC(KafObject*) kafMarshal_writeObjectToString(KafObject*, KafIntT); // 14


#define KAF_MARSHAL_VERSION 5
