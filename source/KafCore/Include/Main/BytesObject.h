#pragma once




KAFAPI_DATA(KafTypeObject) _kafBytesType_; // 24
KAFAPI_DATA(KafTypeObject) _kafBytesIterType_;
// 27
#define KAFBYTES_CHECK(op) \
                 KAFTYPE_FASTSUBCLASS(KAF_TYPE(op), KAF_TPFLAGS_BYTES_SUBCLASS)
#define KAFBYTES_CHECKEXACT(op) KAF_IS_TYPE((op), &_kafBytesType_)


KAFAPI_FUNC(KafObject*) kafBytes_fromStringAndSize(const char*, KafSizeT); // 31
KAFAPI_FUNC(KafObject*) kafBytes_fromString(const char*);
KAFAPI_FUNC(KafObject*) kafBytes_fromObject(KafObject*); // 33

KAFAPI_FUNC(KafSizeT) kafBytes_size(KafObject*); // 38
KAFAPI_FUNC(char*) kafBytes_asString(KafObject*); // 39

KAFAPI_FUNC(void) kafBytes_concat(KafObject**, KafObject*); // 41

KAFAPI_FUNC(KafIntT) kafBytes_asStringAndSize(KafObject*, char**, KafSizeT*); // 51

/* ------------------------------------------------------------------------------------------- */



class KafBytesObject { // 5
public:
	KAFOBJECT_VAR_HEAD;
	KafHashT hash{}; // Deprecated
	char val[1]{};

	/* Invariants:
	 *     val contains space for 'ob_size+1' elements.
	 *     val[size] == 0.
	 *     hash is the hash of the byte string or -1 if not computed yet.
	 */
};

KAFAPI_FUNC(KafIntT) _kafBytes_resize(KafObject**, KafSizeT); // 17

// 20
#define KAFBYTES_CAST(op) \
    (KAF_CAST(KafBytesObject*, op))

static inline char* _kafBytes_asString(KafObject* _op) { // 23
	return KAFBYTES_CAST(_op)->val;
}
#define KAFBYTES_AS_STRING(op) _kafBytes_asString(KAFOBJECT_CAST(op))


static inline KafSizeT kafBytes_getSize(KafObject* op) { // 29
	KafBytesObject* self = KAFBYTES_CAST(op);
	return KAF_SIZE(self);
}
#define KAFBYTES_GET_SIZE(self) kafBytes_getSize(KAFOBJECT_CAST(self))
