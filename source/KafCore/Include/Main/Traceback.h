#pragma once





KAFAPI_FUNC(KafIntT) kafTraceBack_here(KafFrameObject*); // 9

 // 13
KAFAPI_DATA(KafTypeObject) _kafTraceBackType_;
#define KAFTRACEBACK_CHECK(_v) KAF_IS_TYPE(_v, &_kafTraceBackType_)



/* ------------------------------------------------------------------------------ */




class KafTracebackObject { // 7
public:
	KAFOBJECT_HEAD;
	KafTracebackObject* next{};
	KafFrameObject* frame{};
	KafIntT lasti{};
	KafIntT lineno{};
};
