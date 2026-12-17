#pragma once




KAFAPI_DATA(KafTypeObject) _kafByteArrayType_; // 20
KAFAPI_DATA(KafTypeObject) _kafByteArrayIterType_;


#define KAFBYTEARRAY_CHECK(_self) KAFOBJECT_TYPECHECK((_self), &_kafByteArrayType_)
#define KAFBYTEARRAY_CHECKEXACT(_self) KAF_IS_TYPE((_self), &_kafByteArrayType_)


KAFAPI_FUNC(KafObject*) kafByteArray_fromStringAndSize(const char*, KafSizeT); // 30

KAFAPI_FUNC(KafIntT) kafByteArray_resize(KafObject*, KafSizeT); // 33



/* -------------------------------------------------------------------------------------------- */


class KafByteArrayObject { // 6
public:
	KAFOBJECT_VAR_HEAD;
	KafSizeT alloc{};   /* How many bytes allocated in ob_bytes */
	char* bytes{};        /* Physical backing buffer */
	char* start{};        /* Logical start inside ob_bytes */
	KafSizeT exports{}; /* How many buffer exports */
};

KAFAPI_DATA(char) _kafByteArrayEmptyString_[]; // 14

/* Macros and static inline functions, trading safety for speed */
#define KAFBYTEARRAY_CAST(op) KAF_CAST(KafByteArrayObject*, op)

static inline char* kafByteArray_asString(KafObject* op) { // 20
	KafByteArrayObject* self = KAFBYTEARRAY_CAST(op);
	if (KAF_SIZE(self)) {
		return self->start;
	}
	return _kafByteArrayEmptyString_;
}
#define KAFBYTEARRAY_AS_STRING(self) kafByteArray_asString(KAFOBJECT_CAST(self))

static inline KafSizeT kafByteArray_getSize(KafObject* op) { // 30
	KafByteArrayObject* self = KAFBYTEARRAY_CAST(op);
	return KAF_SIZE(self);
}
#define KAFBYTEARRAY_GET_SIZE(self) kafByteArray_getSize(KAFOBJECT_CAST(self))
