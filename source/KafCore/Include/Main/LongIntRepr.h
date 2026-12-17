#pragma once



 // 42
#if KAFLONG_BITS_IN_DIGIT == 30
typedef uint32_t digit;
typedef int32_t sdigit;
typedef uint64_t twodigits;
typedef int64_t stwodigits;
#define KAFLONG_SHIFT    30
#define KAFLONG_DECIMAL_SHIFT   9 /* max(e such that 10**e fits in a digit) */
#define KAFLONG_DECIMAL_BASE    ((digit)1000000000) /* 10 ** DECIMAL_SHIFT */
#elif KAFLONG_BITS_IN_DIGIT == 15
typedef unsigned short digit;
typedef short sdigit;
typedef unsigned long twodigits;
typedef long stwodigits;
#define KAFLONG_SHIFT    15
#define KAFLONG_DECIMAL_SHIFT   4 /* max(e such that 10**e fits in a digit) */
#define KAFLONG_DECIMAL_BASE    ((digit)10000) /* 10 ** DECIMAL_SHIFT */
#else
#error "KAFLONG_BITS_IN_DIGIT should be 15 or 30"
#endif
#define KAFLONG_BASE     ((digit)1 << KAFLONG_SHIFT)
#define KAFLONG_MASK     ((digit)(KAFLONG_BASE - 1))







class KafLongValue { // 93
public:
	uintptr_t tag{};
	uint32_t digit[1]{};
};

class KafLongObject { // 98
public:
	KAFOBJECT_HEAD;
	KafLongValue longValue{};
};


KAFAPI_FUNC(KafLongObject*) _kafLong_new(KafSizeT); // 103

KAFAPI_FUNC(KafObject*) _kafLong_copy(KafLongObject*); // 106


 // 117
#define KAFLONG_SIGN_MASK 3
#define KAFLONG_NON_SIZE_BITS 3

static inline KafIntT kafLong_isCompact(const KafLongObject* _op) { // 121
	return _op->longValue.tag < (2 << KAFLONG_NON_SIZE_BITS);
}


static inline KafSizeT kafLong_compactValue(const KafLongObject* _op) { // 129
	KafSizeT sign{};
	sign = 1 - (_op->longValue.tag & KAFLONG_SIGN_MASK);
	return sign * (KafSizeT)_op->longValue.digit[0];
}
