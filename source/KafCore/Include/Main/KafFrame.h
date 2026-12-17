#pragma once





KAFAPI_FUNC(KafCodeObject*) kafFrame_getCode(KafFrameObject*);



/* --------------------------------------------------------------------------------- */



KAFAPI_DATA(KafTypeObject) _kafFrameType_; // 5
KAFAPI_DATA(KafTypeObject) _kafFrameLocalsProxyType_;

#define KAFFRAME_CHECK(op) KAF_IS_TYPE((op), &_kafFrameType_) // 8
#define KAFFRAMELOCALSPROXY_CHECK(op) KAF_IS_TYPE((op), &_kafFrameLocalsProxyType_)






KAFAPI_FUNC(KafIntT) kafUnstable_interpreterFrameGetLine(class KafInterpreterFrame*); // 37
