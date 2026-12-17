#pragma once

#include "KafCore_BytesObject.h"
#include "KafCore_GlobalObjects.h"
#include "KafCore_Runtime.h"



#define KAF_LONG_DEFAULT_MAX_STR_DIGITS 4300

#define KAF_LONG_MAX_STR_DIGITS_THRESHOLD 640 // 43

#define KAFLONG_SMALL_INTS KAF_SINGLETON(smallInts) // 58


static inline KafObject* _kafLong_getZero() { // 68
	return (KafObject*)&KAFLONG_SMALL_INTS[KAF_NSMALLNEGINTS];
}

static inline KafObject* _kafLong_getOne(void) { // 73
	return (KafObject*)&KAFLONG_SMALL_INTS[KAF_NSMALLNEGINTS + 1];
}

static inline KafObject* _kafLong_fromUnsignedChar(unsigned char i) { // 76
	return (KafObject*)&KAFLONG_SMALL_INTS[KAF_NSMALLNEGINTS+i];
}

KAFAPI_DATA(double) _kafLong_frexp(KafLongObject*, int64_t*); // 88


extern KafObject* _kafLong_fromBytes(const char*, KafSizeT, KafIntT); // 91

KAFAPI_DATA(KafObject*) _kafLong_format(KafObject*, KafIntT, KafIntT); // 104

KAFAPI_DATA(KafObject*) _kafLong_rShift(KafObject*, int64_t); // 107

KAFAPI_DATA(KafObject*) _kafLong_lShift(KafObject*, int64_t); // 111


KAFAPI_FUNC(KafObject*) _kafLong_add(KafLongObject*, KafLongObject*); // 112
KAFAPI_FUNC(KafObject*) _kafLong_multiply(KafLongObject*, KafLongObject*); // 113
KAFAPI_FUNC(KafObject*) _kafLong_subtract(KafLongObject*, KafLongObject*); // 114

KAFAPI_DATA(unsigned char) _kafLongDigitValue_[256]; // 118


extern KafIntT _kafLong_formatAdvancedWriter(KafUStrWriter*,
	KafObject*, KafObject*, KafSizeT, KafSizeT); // 121

extern KafIntT _kafLong_formatWriter(KafUStrWriter*, KafObject*, KafIntT, KafIntT); // 128



 // 164
#define SIGN_MASK 3
#define SIGN_ZERO 1
#define SIGN_NEGATIVE 2
#define NON_SIZE_BITS 3

static inline KafIntT _kafLong_isNonNegativeCompact(const KafLongObject* _op) { // 192
	return _op->longValue.tag <= (1 << NON_SIZE_BITS);
}

static inline KafIntT _kafLong_bothAreCompact(const KafLongObject* _a,
	const KafLongObject* _b) { // 198
	return (_a->longValue.tag | _b->longValue.tag) < (2 << NON_SIZE_BITS);
}


static inline bool _kafLong_isZero(const KafLongObject* _op) { // 205
	return (_op->longValue.tag & SIGN_MASK) == SIGN_ZERO;
}

static inline bool _kafLong_isNegative(const KafLongObject* op) { // 211
	return (op->longValue.tag & SIGN_MASK) == SIGN_NEGATIVE;
}

static inline bool _kafLong_isPositive(const KafLongObject* op) { // 217
	return (op->longValue.tag & SIGN_MASK) == 0;
}

static inline KafSizeT _kafLong_digitCount(const KafLongObject* _op) { // 223
	return (KafSizeT)(_op->longValue.tag >> NON_SIZE_BITS);
}

static inline KafSizeT _kafLong_signedDigitCount(const KafLongObject* _op) { // 232
	KafSizeT sign = 1 - (_op->longValue.tag & SIGN_MASK);
	return sign * (KafSizeT)(_op->longValue.tag >> NON_SIZE_BITS);
}

static inline KafIntT _kafLong_compactSign(const KafLongObject* _op) { // 239
	return 1 - (_op->longValue.tag & SIGN_MASK);
}

static inline KafIntT kafLong_nonCompactSign(const KafLongObject* _op) { // 247
	return 1 - (_op->longValue.tag & SIGN_MASK);
}

static inline KafIntT _kafLong_sameSign(const KafLongObject* _a,
	const KafLongObject* _b) { // 256
	return (_a->longValue.tag & SIGN_MASK) == (_b->longValue.tag & SIGN_MASK);
}


#define TAG_FROM_SIGN_AND_SIZE(_sign, _size) ((uintptr_t)(1 - (_sign)) | ((uintptr_t)(_size) << NON_SIZE_BITS)) // 262

static inline void _kafLong_setSignAndDigitCount(KafLongObject* _op,
	KafIntT _sign, KafSizeT _size) { // 264
	_op->longValue.tag = TAG_FROM_SIGN_AND_SIZE(_sign, _size);
}

static inline void _kafLong_setDigitCount(KafLongObject* _op, KafSizeT _size) { // 273
	_op->longValue.tag = (((KafUSizeT)_size) << NON_SIZE_BITS) | (_op->longValue.tag & SIGN_MASK);
}


#define NON_SIZE_MASK ~(uintptr_t)((1 << NON_SIZE_BITS) - 1) // 280

static inline void _kafLong_flipSign(KafLongObject* op) { // 282
	KafUIntT flippedSign = 2 - (op->longValue.tag & SIGN_MASK);
	op->longValue.tag &= NON_SIZE_MASK;
	op->longValue.tag |= flippedSign;
}


#define KAFLONG_DIGIT_INIT(val) \
    { \
        .objBase = KAFOBJECT_HEAD_INIT(&_kafLongType_), \
        .longValue  = { \
            .tag = TAG_FROM_SIGN_AND_SIZE( \
                (val) == 0 ? 0 : ((val) < 0 ? -1 : 1), \
                (val) == 0 ? 0 : 1), \
            .digit = { ((val) >= 0 ? (val) : -(val)) }, \
        } \
    }

#define KAFLONG_FALSE_TAG TAG_FROM_SIGN_AND_SIZE(0, 0) // 300
#define KAFLONG_TRUE_TAG TAG_FROM_SIGN_AND_SIZE(1, 1) // 301
