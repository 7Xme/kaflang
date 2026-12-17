#pragma once





 // 5
#define KAFLONG_CAST(_op) \
    (KAF_CAST(KafLongObject*, _op))


 // 12
#define KAFLONG_CHECK(_op) \
        KAFTYPE_FASTSUBCLASS(KAF_TYPE(_op), KAF_TPFLAGS_LONG_SUBCLASS)
#define KAFLONG_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafLongType_)


KAFAPI_FUNC(KafObject*)kafLong_fromLong(long); // 16
KAFAPI_FUNC(KafObject*) kafLong_fromUnsignedLong(unsigned long); // 17

KAFAPI_FUNC(KafObject*) kafLong_fromSizeT(KafSizeT); // 19
KAFAPI_FUNC(KafObject*) kafLong_fromDouble(double); // 20

KAFAPI_FUNC(long) kafLong_asLong(KafObject* ); // 22
KAFAPI_FUNC(long) kafLong_asLongAndOverflow(KafObject*, KafIntT*); // 23

KAFAPI_FUNC(KafSizeT) kafLong_asSizeT(KafObject*); // 24

KAFAPI_FUNC(unsigned long) kafLong_asUnsignedLong(KafObject*); // 26
KAFAPI_FUNC(unsigned long) kafLong_asUnsignedLongMask(KafObject*); // 27

KAFAPI_FUNC(KafIntT) kafLong_asInt(KafObject*); // 30


KAFAPI_FUNC(KafObject*) kafLong_fromInt64(int64_t); // 36

KAFAPI_FUNC(KafIntT) kafLong_asInt64(KafObject*, int64_t*); // 41

KAFAPI_FUNC(double) kafLong_asDouble(KafObject*); // 86
KAFAPI_FUNC(KafObject*) kafLong_fromVoidPtr(void*); // 87
KAFAPI_FUNC(KafObject*) kafLong_fromUnsignedLongLong(unsigned long long); // 91
KAFAPI_FUNC(long long) kafLong_asLongLong(KafObject*); // 92
KAFAPI_FUNC(unsigned long long) kafLong_asUnsignedLongLongMask(KafObject*); // 94
KAFAPI_FUNC(KafObject*) kafLong_fromString(const char*, char**, KafIntT); // 97

KAFAPI_FUNC(KafObject*) kafLong_fromLongLong(long long); // 102


KAFAPI_FUNC(unsigned long long) kafLong_asUnsignedLongLong(KafObject*); // 105


KAFAPI_FUNC(unsigned long) kafOS_strToULong(const char*, char**, KafIntT); // 102
KAFAPI_FUNC(long) kafOS_strToLong(const char*, char**, KafIntT); // 103





/* -------------------------------------------------------------------------------------------------------------------------------------- */




KAFAPI_FUNC(KafObject*) kafLong_fromUStrObject(KafObject*, KafIntT); // 5

 // 7
#define KAF_ASNATIVEBYTES_DEFAULTS -1
#define KAF_ASNATIVEBYTES_BIG_ENDIAN 0
#define KAF_ASNATIVEBYTES_LITTLE_ENDIAN 1
#define KAF_ASNATIVEBYTES_NATIVE_ENDIAN 3
#define KAF_ASNATIVEBYTES_UNSIGNED_BUFFER 4
#define KAF_ASNATIVEBYTES_REJECT_NEGATIVE 8
#define KAF_ASNATIVEBYTES_ALLOW_INDEX 16



KAFAPI_FUNC(KafObject*) kafLong_fromNativeBytes(const void*, KafUSizeT, KafIntT); // 56


KAFAPI_FUNC(KafIntT) _kafLong_sign(KafObject*); // 89


KAFAPI_FUNC(int64_t) _kafLong_numBits(KafObject*); // 97



KAFAPI_FUNC(KafObject*) _kafLong_fromByteArray(const unsigned char*, KafUSizeT, KafIntT, KafIntT); // 94
KAFAPI_FUNC(KafIntT) _kafLong_asByteArray(KafLongObject*, unsigned char*,
	KafUSizeT, KafIntT, KafIntT, KafIntT); // 117

KAFAPI_FUNC(KafObject*) kafLong_gcd(KafObject*, KafObject*); // 122
