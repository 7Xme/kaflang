#include "kaf.h"

#include "KafCore_Abstract.h" //* kaf
#include "KafCore_BitUtils.h"
#include "KafCore_InitConfig.h"
#include "KafCore_Call.h"
#include "KafCore_Long.h"
#include "KafCore_Object.h"
#include "KafCore_Runtime.h"

#include <float.h>

#include "clinic/LongObject.cpp.h"


#define MEDIUM_VALUE(_x) ((stwodigits)kafLong_compactValue(_x)) // 23

#define IS_SMALL_INT(_iVal) (-KAF_NSMALLNEGINTS <= (_iVal) and (_iVal) < KAF_NSMALLPOSINTS) // 25
#define IS_SMALL_UINT(_iVal) ((_iVal) < KAF_NSMALLPOSINTS)


#define WITH_KAFLONG_MODULE 1 // 32

static KafLongObject* long_neg(KafLongObject*); // 35
static KafLongObject* x_divrem(KafLongObject*, KafLongObject*, KafLongObject**);
static KafObject* long_long(KafObject*);
static KafObject* long_lShiftInt64(KafLongObject*, int64_t);

static inline void _kaf_decrefInt(KafLongObject* _op) { // 41
	_kaf_decrefSpecialized((KafObject*)_op, (Destructor)kafMem_objFree);
}

static inline KafIntT is_mediumInt(stwodigits _x) { // 48
	/* Take care that we are comparing unsigned values. */
	twodigits xPlusMask = ((twodigits)_x) + KAFLONG_MASK;
	return xPlusMask < ((twodigits)KAFLONG_MASK) + KAFLONG_BASE;
}


static KafObject* get_smallInt(sdigit _iVal) { // 50
	return (KafObject*)&KAFLONG_SMALL_INTS[KAF_NSMALLNEGINTS + _iVal];
}

static KafLongObject* maybe_smallLong(KafLongObject* _v) { // 56
	if (_v and kafLong_isCompact(_v)) {
		stwodigits ival = MEDIUM_VALUE(_v);
		if (IS_SMALL_INT(ival)) {
			KAF_DECREF(_v); //_KAF_DECREF_INT(_v);
			return (KafLongObject*)get_smallInt((sdigit)ival);
		}
	}
	return _v;
}


#define KARATSUBA_CUTOFF 70 // 73
#define KARATSUBA_SQUARE_CUTOFF (2 * KARATSUBA_CUTOFF) // 74


#define SIGCHECK(_kafTryBlock)							\
    do {												\
        /*if (kafErr_checkSignals()) _kafTryBlock*/		\
    } while(0)

#define EXP_WINDOW_SIZE 5 // 82
#define EXP_TABLE_LEN (1 << (EXP_WINDOW_SIZE - 1)) // 83

#define HUGE_EXP_CUTOFF 60 // 103


static KafLongObject* long_normalize(KafLongObject* _v) { // 114
	KafSizeT j = _kafLong_digitCount(_v);
	KafSizeT i_ = j;

	while (i_ > 0 and _v->longValue.digit[i_ - 1] == 0)
		--i_;
	if (i_ != j) {
		if (i_ == 0) {
			_kafLong_setSignAndDigitCount(_v, 0, 0);
		}
		else {
			_kafLong_setDigitCount(_v, i_);
		}
	}
	return _v;
}

// 136
#if SIZEOF_SIZE_T < 8
#define MAX_LONG_DIGITS \
		((KAF_SIZET_MAX - offsetof(KafLongObject, longValue.digit))/sizeof(digit))
#else
#define MAX_LONG_DIGITS ((INT64_MAX-1) / KAFLONG_SHIFT)
#endif

KafLongObject* _kafLong_new(KafSizeT _size) { // 139
	KafLongObject* result{};
	if (_size > (KafSizeT)MAX_LONG_DIGITS) {
		kafErr_setString(_kafExcOverflowError_,
			"إنشاء عدد صحيح مع تمرير الكثير من الأرقام");
		return nullptr;
	}
	/* Fast operations for single digit integers (including zero)
	 * assume that there is always at least one digit present. */
	KafSizeT ndigits = _size ? _size : 1;
	/* Number of bytes needed is: offsetof(KafLongObject, digit) +
	   sizeof(digit)*size.  Previous incarnations of this code used
	   sizeof() instead of the offsetof, but this risks being
	   incorrect in the presence of padding between the header
	   and the digits. */
	result = (KafLongObject*)kafMem_objAlloc(offsetof(KafLongObject, longValue.digit) +
		ndigits * sizeof(digit));
	if (!result) {
		//kafErr_noMemory();
		return nullptr;
	}
	_kafLong_setSignAndDigitCount(result, _size != 0, _size);
	_kafObject_init((KafObject*)result, &_kafLongType_);
	/* The digit has to be initialized explicitly to avoid
	 * use-of-uninitialized-value. */
	result->longValue.digit[0] = 0;
	return result;
}

KafLongObject* _kafLong_fromDigits(KafIntT _negative,
	KafSizeT _digitCount, digit* _digits) { // 172
	if (_digitCount == 0) {
		return (KafLongObject*)_kafLong_getZero();
	}
	KafLongObject* result = _kafLong_new(_digitCount);
	if (result == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	_kafLong_setSignAndDigitCount(result, _negative ? -1 : 1, _digitCount);
	memcpy(result->longValue.digit, _digits, _digitCount * sizeof(digit));
	return result;
}

KafObject* _kafLong_copy(KafLongObject* _src) { // 189
	if (kafLong_isCompact(_src)) {
		stwodigits iVal = MEDIUM_VALUE(_src);
		if (IS_SMALL_INT(iVal)) {
			return get_smallInt((sdigit)iVal);
		}
	}
	KafSizeT size = _kafLong_digitCount(_src);
	return (KafObject*)_kafLong_fromDigits(_kafLong_isNegative(_src), size, _src->longValue.digit);
}



static KafObject* _kafLong_fromMedium(sdigit _x) { // 203
	/* We could use a freelist here */
	KafLongObject* v_ = (KafLongObject*)kafMem_objAlloc(sizeof(KafLongObject));
	if (v_ == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	digit abs_x = _x < 0 ? -_x : _x;
	_kafLong_setSignAndDigitCount(v_, _x < 0 ? -1 : 1, 1);
	_kafObject_init((KafObject*)v_, &_kafLongType_);
	v_->longValue.digit[0] = abs_x;
	return (KafObject*)v_;
}

static KafObject* _kafLong_fromLarge(stwodigits _iVal) { // 221
	twodigits absIVal{};
	KafIntT sign{};

	if (_iVal < 0) {
		/* negate: can't write this as abs_ival = -ival since that
		   invokes undefined behaviour when ival is LONG_MIN */
		absIVal = 0U - (twodigits)_iVal;
		sign = -1;
	}
	else {
		absIVal = (twodigits)_iVal;
		sign = 1;
	}
	/* Must be at least two digits */
	twodigits t = absIVal >> (KAFLONG_SHIFT * 2);
	KafSizeT ndigits = 2;
	while (t) {
		++ndigits;
		t >>= KAFLONG_SHIFT;
	}
	KafLongObject* v_ = _kafLong_new(ndigits);
	if (v_ != nullptr) {
		digit* p = v_->longValue.digit;
		_kafLong_setSignAndDigitCount(v_, sign, ndigits);
		t = absIVal;
		while (t) {
			*p++ = KAF_SAFE_DOWNCAST(
				t & KAFLONG_MASK, twodigits, digit);
			t >>= KAFLONG_SHIFT;
		}
	}
	return (KafObject*)v_;
}

static inline KafLongObject* _kafLong_fromSTwoDigits(stwodigits _x) { // 261
	if (IS_SMALL_INT(_x)) {
		return (KafLongObject*)get_smallInt((sdigit)_x);
	}
	if (is_mediumInt(_x)) {
		return (KafLongObject*)_kafLong_fromMedium((sdigit)_x);
	}
	return (KafLongObject*)_kafLong_fromLarge(_x);
}


KAF_LOCAL_INLINE(void) _kafLong_negate(KafLongObject** _xP) { // 276
	KafLongObject* x{};

	x = (KafLongObject*)*_xP;
	if (KAF_REFCNT(x) == 1) {
		_kafLong_flipSign(x);
		return;
	}

	*_xP = _kafLong_fromSTwoDigits(-MEDIUM_VALUE(x));
	KAF_DECREF(x);
}


KafObject* kafLong_fromLong(long _iVal) { // 293
	KafLongObject* v_{};
	unsigned long absIVal{}, t_{};
	KafIntT ndigits{};

	/* Handle small and medium cases. */
	if (IS_SMALL_INT(_iVal)) {
		return get_smallInt((sdigit)_iVal);
	}
	if (-(long)KAFLONG_MASK <= _iVal and _iVal <= (long)KAFLONG_MASK) {
		return _kafLong_fromMedium((sdigit)_iVal);
	}

	/* Count digits (at least two - smaller cases were handled above). */
	absIVal = _iVal < 0 ? 0U - (unsigned long)_iVal : (unsigned long)_iVal;
	/* Do shift in two steps to avoid possible undefined behavior. */
	t_ = absIVal >> KAFLONG_SHIFT >> KAFLONG_SHIFT;
	ndigits = 2;
	while (t_) {
		++ndigits;
		t_ >>= KAFLONG_SHIFT;
	}

	/* Construct output value. */
	v_ = _kafLong_new(ndigits);
	if (v_ != nullptr) {
		digit* p = v_->longValue.digit;
		_kafLong_setSignAndDigitCount(v_, _iVal < 0 ? -1 : 1, ndigits);
		t_ = absIVal;
		while (t_) {
			*p++ = (digit)(t_ & KAFLONG_MASK);
			t_ >>= KAFLONG_SHIFT;
		}
	}
	return (KafObject*)v_;
}


// 332
#define KAFLONG_FROM_UINT(_intType, _iVal) \
    do { \
        if (IS_SMALL_UINT(_iVal)) { \
            return get_smallInt((sdigit)(_iVal)); \
        } \
        /* Count the number of Kaf digits. */ \
        KafSizeT ndigits = 0; \
        _intType t = (_iVal); \
        while (t) { \
            ++ndigits; \
            t >>= KAFLONG_SHIFT; \
        } \
        KafLongObject *v_ = _kafLong_new(ndigits); \
        if (v_ == nullptr) { \
            return nullptr; \
        } \
        digit *p = v_->longValue.digit; \
        while ((_iVal)) { \
            *p++ = (digit)((_iVal) & KAFLONG_MASK); \
            (_iVal) >>= KAFLONG_SHIFT; \
        } \
        return (KafObject *)v_; \
    } while(0)


KafObject* kafLong_fromUnsignedLong(unsigned long _ival) { // 358
	KAFLONG_FROM_UINT(unsigned long, _ival);
}

KafObject* kafLong_fromUnsignedLongLong(unsigned long long _ival) { // 366
	KAFLONG_FROM_UINT(unsigned long long, _ival);
}





KafObject* kafLong_fromDouble(double _dVal) { // 382
	const double intMax = (unsigned long)LONG_MAX + 1;
	if (-intMax < _dVal and _dVal < intMax) {
		return kafLong_fromLong((long)_dVal);
	}

	KafLongObject* v{};
	double frac{};
	KafIntT i{}, ndig{}, expo{}, neg{};
	neg = 0;
	if (isinf(_dVal)) {
		kafErr_setString(_kafExcOverflowError_,
			"لا يمكن تحويل عدد عشري لا نهائي إلى عدد صحيح");
		return nullptr;
	}
	if (isnan(_dVal)) {
		kafErr_setString(_kafExcValueError_,
			"لا يمكن تحويل عدد عشري (ليس عدد) لعدد صحيح");
		return nullptr;
	}
	if (_dVal < 0.0) {
		neg = 1;
		_dVal = -_dVal;
	}
	frac = frexp(_dVal, (int*)&expo); /* dval = frac*2**expo; 0.0 <= frac < 1.0 */
	ndig = (expo - 1) / KAFLONG_SHIFT + 1; /* Number of 'digits' in result */
	v = _kafLong_new(ndig);
	if (v == nullptr) return nullptr;
	frac = ldexp(frac, (expo - 1) % KAFLONG_SHIFT + 1);
	for (i = ndig; --i >= 0; ) {
		digit bits = (digit)frac;
		v->longValue.digit[i] = bits;
		frac = frac - (double)bits;
		frac = ldexp(frac, KAFLONG_SHIFT);
	}
	if (neg) {
		_kafLong_flipSign(v);
	}
	return (KafObject*)v;
}





// 446
#define KAF_ABS_LONG_MIN       (0-(unsigned long)LONG_MIN)
#define KAF_ABS_SIZET_MIN      (0-(KafUSizeT)KAF_SIZET_MIN)


long kafLong_asLongAndOverflow(KafObject* _vv, KafIntT* _overflow) { // 460
	KafLongObject* v_{};
	unsigned long x_{}, prev{};
	long res_{};
	KafSizeT i_{};
	KafIntT sign{};
	KafIntT doDecref = 0;

	*_overflow = 0;
	if (_vv == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	if (KAFLONG_CHECK(_vv)) {
		v_ = (KafLongObject*)_vv;
	}
	else {
		v_ = (KafLongObject*)_kafNumber_index(_vv);
		if (v_ == nullptr)
			return -1;
		doDecref = 1;
	}
	if (kafLong_isCompact(v_)) {
	#if SIZEOF_LONG < SIZEOF_SIZE_T
		KafSizeT tmp = kafLong_compactValue(v_);
		if (tmp < LONG_MIN) {
			*_overflow = -1;
			res_ = -1;
		}
		else if (tmp > LONG_MAX) {
			*_overflow = 1;
			res_ = -1;
		}
		else {
			res_ = (long)tmp;
		}
	#else
		res_ = kafLong_compactValue(v_);
	#endif
	}
	else {
		res_ = -1;
		i_ = _kafLong_digitCount(v_);
		sign = kafLong_nonCompactSign(v_);
		x_ = 0;
		while (--i_ >= 0) {
			prev = x_;
			x_ = (x_ << KAFLONG_SHIFT) | v_->longValue.digit[i_];
			if ((x_ >> KAFLONG_SHIFT) != prev) {
				*_overflow = sign;
				goto exit;
			}
		}

		if (x_ <= (unsigned long)LONG_MAX) {
			res_ = (long)x_ * sign;
		}
		else if (sign < 0 and x_ == KAF_ABS_LONG_MIN) {
			res_ = LONG_MIN;
		}
		else {
			*_overflow = sign;
		}
	}
exit:
	if (doDecref) {
		KAF_DECREF(v_);
	}
	return res_;
}

long kafLong_asLong(KafObject* _obj) { // 540
	KafIntT overflow{};
	long result = kafLong_asLongAndOverflow(_obj, &overflow);
	if (overflow) {
		kafErr_setString(_kafExcOverflowError_,
			"نوع العدد الصحيح الخاص بلغة كاف كبير جداً ولا يمكن تحويله لـ cpp long");
	}
	return result;
}

KafIntT kafLong_asInt(KafObject* _obj) { // 557
	KafIntT overflow{};
	long result = kafLong_asLongAndOverflow(_obj, &overflow);
	if (overflow or result > INT_MAX or result < INT_MIN) {
		/* XXX: could be cute and give a different
		   message for overflow == -1 */
		kafErr_setString(_kafExcOverflowError_,
			"نوع العدد الصحيح الخاص بلغة كاف كبير جداً ولا يمكن تحويله لـ cpp int");
		return -1;
	}
	return (KafIntT)result;
}


KafSizeT kafLong_asSizeT(KafObject* _vv) { // 575
	KafLongObject* v_{};
	KafUSizeT x_{}, prev{};
	KafSizeT i_;
	KafIntT sign{};

	if (_vv == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	if (!KAFLONG_CHECK(_vv)) {
		kafErr_setString(_kafExcTypeError_, "يتطلب وجود عدد صحيح");
		return -1;
	}

	v_ = (KafLongObject*)_vv;
	if (kafLong_isCompact(v_)) {
		return kafLong_compactValue(v_);
	}
	i_ = _kafLong_digitCount(v_);
	sign = kafLong_nonCompactSign(v_);
	x_ = 0;
	while (--i_ >= 0) {
		prev = x_;
		x_ = (x_ << KAFLONG_SHIFT) | v_->longValue.digit[i_];
		if ((x_ >> KAFLONG_SHIFT) != prev)
			goto overflow;
	}
	if (x_ <= (KafUSizeT)KAF_SIZET_MAX) {
		return (KafSizeT)x_ * sign;
	}
	else if (sign < 0 and x_ == KAF_ABS_SIZET_MIN) {
		return KAF_SIZET_MIN;
	}
	/* else overflow */

overflow:
	kafErr_setString(_kafExcOverflowError_,
		"نوع العدد الصحيح الخاص بلغة كاف كبير جداً ولا يمكن تحويله لـ cpp ssize_t");
	return -1;
}


unsigned long kafLong_asUnsignedLong(KafObject* vv) { // 639
	KafLongObject* v{};
	unsigned long x{}, prev{};
	KafSizeT i{};

	if (vv == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return (unsigned long)-1;
	}
	if (!KAFLONG_CHECK(vv)) {
		kafErr_setString(_kafExcTypeError_, "يتطلب وجود عدد صحيح");
		return (unsigned long)-1;
	}

	v = (KafLongObject*)vv;
	if (_kafLong_isNonNegativeCompact(v)) {
	#if SIZEOF_LONG < SIZEOF_SIZE_T
		KafUSizeT tmp = (KafUSizeT)kafLong_compactValue(v);
		unsigned long res = (unsigned long)tmp;
		if (res != tmp) {
			goto overflow;
		}
		return res;
	#else
		return (unsigned long)(KafUSizeT)kafLong_compactValue(v);
	#endif
	}
	if (_kafLong_isNegative(v)) {
		kafErr_setString(_kafExcOverflowError_,
			"لا يمكن تحويل قيمة سالبة لعدد صحيح بدون إشارة");
		return (unsigned long)-1;
	}
	i = _kafLong_digitCount(v);
	x = 0;
	while (--i >= 0) {
		prev = x;
		x = (x << KAFLONG_SHIFT) | v->longValue.digit[i];
		if ((x >> KAFLONG_SHIFT) != prev) {
			goto overflow;
		}
	}
	return x;
overflow:
	kafErr_setString(_kafExcOverflowError_,
		"نوع العدد الصحيح الخاص بلغة كاف كبير جداً ولا يمكن تحويله "
		"لـ cpp unsigned long");
	return (unsigned long)-1;
}


static unsigned long _kafLong_asUnsignedLongMask(KafObject* _vv) { // 721
	KafLongObject* v_{};
	unsigned long x_{};
	KafSizeT i_{};

	if (_vv == nullptr or !KAFLONG_CHECK(_vv)) {
		//KAFERR_BADINTERNALCALL();
		return (unsigned long)-1;
	}
	v_ = (KafLongObject*)_vv;
	if (kafLong_isCompact(v_)) {
	#if SIZEOF_LONG < SIZEOF_SIZE_T
		return (unsigned long)(KafUSizeT)kafLong_compactValue(v_);
	#else
		return (unsigned long)(long)kafLong_compactValue(v_);
	#endif
	}
	i_ = _kafLong_digitCount(v_);
	KafIntT sign = kafLong_nonCompactSign(v_);
	x_ = 0;
	while (--i_ >= 0) {
		x_ = (x_ << KAFLONG_SHIFT) | v_->longValue.digit[i_];
	}
	return x_ * sign;
}

unsigned long kafLong_asUnsignedLongMask(KafObject* _op) { // 748
	KafLongObject* lo{};
	unsigned long val{};

	if (_op == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return (unsigned long)-1;
	}

	if (KAFLONG_CHECK(_op)) {
		return _kafLong_asUnsignedLongMask(_op);
	}

	lo = (KafLongObject*)_kafNumber_index(_op);
	if (lo == nullptr)
		return (unsigned long)-1;

	val = _kafLong_asUnsignedLongMask((KafObject*)lo);
	KAF_DECREF(lo);
	return val;
}



KafIntT _kafLong_sign(KafObject* _vv) { // 772
	KafLongObject* v = (KafLongObject*)_vv;

	if (kafLong_isCompact(v)) {
		return _kafLong_compactSign(v);
	}
	return kafLong_nonCompactSign(v);
}

static KafIntT bit_lengthDigit(digit _x) { // 813
	static_assert(KAFLONG_SHIFT <= sizeof(unsigned long) * 8,
		"الرقم أكبر من قيمة unsigned long");
	return kafBit_length((unsigned long)_x);
}

int64_t _kafLong_numBits(KafObject* _vv) { // 823
	KafLongObject* v = (KafLongObject*)_vv;
	int64_t result = 0;
	KafSizeT ndigits{};
	KafIntT msdBits{};

	ndigits = _kafLong_digitCount(v);
	if (ndigits > 0) {
		digit msd = v->longValue.digit[ndigits - 1];
		result = (int64_t)(ndigits - 1) * KAFLONG_SHIFT;
		msdBits = bit_lengthDigit(msd);
		result += msdBits;
	}
	return result;
}

KafObject* _kafLong_fromByteArray(const unsigned char* _bytes, KafUSizeT _n,
	KafIntT _littleEndian, KafIntT _isSigned) { // 844
	const unsigned char* pstartbyte{};    /* LSB of bytes */
	KafIntT incr{};                           /* direction to move pstartbyte */
	const unsigned char* pendbyte;      /* MSB of bytes */
	KafUSizeT numsignificantbytes;         /* number of bytes that matter */
	KafSizeT ndigits{};                 /* number of Kaf int digits */
	KafLongObject* v{};                    /* result */
	KafSizeT idigit = 0;              /* next free index in v->longValue.digit */

	if (_n == 0)
		return kafLong_fromLong(0L);

	if (_littleEndian) {
		pstartbyte = _bytes;
		pendbyte = _bytes + _n - 1;
		incr = 1;
	}
	else {
		pstartbyte = _bytes + _n - 1;
		pendbyte = _bytes;
		incr = -1;
	}

	if (_isSigned)
		_isSigned = *pendbyte >= 0x80;

	/* Compute numsignificantbytes.  This consists of finding the most
	   significant byte.  Leading 0 bytes are insignificant if the number
	   is positive, and leading 0xff bytes if negative. */
	{
		KafUSizeT i;
		const unsigned char* p = pendbyte;
		const KafIntT pincr = -incr;  /* search MSB to LSB */
		const unsigned char insignificant = _isSigned ? 0xff : 0x00;

		for (i = 0; i < _n; ++i, p += pincr) {
			if (*p != insignificant)
				break;
		}
		numsignificantbytes = _n - i;
		/* 2's-comp is a bit tricky here, e.g. 0xff00 == -0x0100, so
		   actually has 2 significant bytes.  OTOH, 0xff0001 ==
		   -0x00ffff, so we wouldn't *need* to bump it there; but we
		   do for 0xffff = -0x0001.  To be safe without bothering to
		   check every case, bump it regardless. */
		if (_isSigned and numsignificantbytes < _n)
			++numsignificantbytes;
	}

	/* How many Kaf int digits do we need?  We have
	   8*numsignificantbytes bits, and each Kaf int digit has
	   KAFLONG_SHIFT bits, so it's the ceiling of the quotient. */
	   /* catch overflow before it happens */
	if (numsignificantbytes > (KAF_SIZET_MAX - KAFLONG_SHIFT) / 8) {
		kafErr_setString(_kafExcOverflowError_,
			"مصفوفة-ثمانيات طويلة جداً ولا يمكن تحويلها إلى نوع عدد صحيح");
		return nullptr;
	}
	ndigits = (numsignificantbytes * 8 + KAFLONG_SHIFT - 1) / KAFLONG_SHIFT;
	v = _kafLong_new(ndigits);
	if (v == nullptr)
		return nullptr;

	/* Copy the bits over.  The tricky parts are computing 2's-comp on
	   the fly for signed numbers, and dealing with the mismatch between
	   8-bit bytes and (probably) 15-bit Kaf digits.*/
	{
		KafUSizeT i{};
		twodigits carry = 1;                    /* for 2's-comp calculation */
		twodigits accum = 0;                    /* sliding register */
		KafUIntT accumbits = 0;             /* number of bits in accum */
		const unsigned char* p = pstartbyte;

		for (i = 0; i < numsignificantbytes; ++i, p += incr) {
			twodigits thisbyte = *p;
			/* Compute correction for 2's comp, if needed. */
			if (_isSigned) {
				thisbyte = (0xff ^ thisbyte) + carry;
				carry = thisbyte >> 8;
				thisbyte &= 0xff;
			}
			/* Because we're going LSB to MSB, thisbyte is
			   more significant than what's already in accum,
			   so needs to be prepended to accum. */
			accum |= thisbyte << accumbits;
			accumbits += 8;
			if (accumbits >= KAFLONG_SHIFT) {
				/* There's enough to fill a Kaf digit. */
				v->longValue.digit[idigit] = (digit)(accum & KAFLONG_MASK);
				++idigit;
				accum >>= KAFLONG_SHIFT;
				accumbits -= KAFLONG_SHIFT;
			}
		}
		if (accumbits) {
			v->longValue.digit[idigit] = (digit)accum;
			++idigit;
		}
	}

	int sign = _isSigned ? -1 : 1;
	if (idigit == 0) {
		sign = 0;
	}
	_kafLong_setSignAndDigitCount(v, sign, idigit);
	return (KafObject*)maybe_smallLong(long_normalize(v));
}

KafIntT _kafLong_asByteArray(KafLongObject* _v,
	unsigned char* _bytes, KafUSizeT _n,
	KafIntT _littleEndian, KafIntT _isSigned,
	KafIntT _withExceptions) { // 953
	KafSizeT i_{};               /* index into v->longValue.digit */
	KafSizeT nDigits{};         /* number of digits */
	twodigits accum{};            /* sliding register */
	KafUIntT accumBits{};     /* # bits in accum */
	KafIntT doTwosComp{};           /* store 2's-comp?  is_signed and v < 0 */
	digit carry{};                /* for computing 2's-comp */
	KafUSizeT j_{};                   /* # bytes filled */
	unsigned char* p_{};           /* pointer to next byte in bytes */
	KafIntT pincr{};                  /* direction to move p */


	nDigits = _kafLong_digitCount(_v);
	if (_kafLong_isNegative(_v)) {
		if (!_isSigned) {
			if (_withExceptions) {
				kafErr_setString(_kafExcOverflowError_,
					"لا يمكن تحويل عدد صحيح سالب إلى عدد صحيح بدون إشارة");
			}
			return -1;
		}
		doTwosComp = 1;
	}
	else {
		doTwosComp = 0;
	}

	if (_littleEndian) {
		p_ = _bytes;
		pincr = 1;
	}
	else {
		p_ = _bytes + _n - 1;
		pincr = -1;
	}

	j_ = 0;
	accum = 0;
	accumBits = 0;
	carry = doTwosComp ? 1 : 0;
	for (i_ = 0; i_ < nDigits; ++i_) {
		digit thisdigit = _v->longValue.digit[i_];
		if (doTwosComp) {
			thisdigit = (thisdigit ^ KAFLONG_MASK) + carry;
			carry = thisdigit >> KAFLONG_SHIFT;
			thisdigit &= KAFLONG_MASK;
		}
		accum |= (twodigits)thisdigit << accumBits;

		if (i_ == nDigits - 1) {

			digit s = doTwosComp ? thisdigit ^ KAFLONG_MASK : thisdigit;
			while (s != 0) {
				s >>= 1;
				accumBits++;
			}
		}
		else
			accumBits += KAFLONG_SHIFT;

		while (accumBits >= 8) {
			if (j_ >= _n)
				goto Overflow;
			++j_;
			*p_ = (unsigned char)(accum & 0xff);
			p_ += pincr;
			accumBits -= 8;
			accum >>= 8;
		}
	}

	if (accumBits > 0) {
		if (j_ >= _n)
			goto Overflow;
		++j_;
		if (doTwosComp) {
			accum |= (~(twodigits)0) << accumBits;
		}
		*p_ = (unsigned char)(accum & 0xff);
		p_ += pincr;
	}
	else if (j_ == _n and _n > 0 and _isSigned) {
		unsigned char msb_ = *(p_ - pincr);
		KafIntT signBitSet = msb_ >= 0x80;
		if (signBitSet == doTwosComp)
			return 0;
		else
			goto Overflow;
	}

	{
		unsigned char signbyte = doTwosComp ? 0xffU : 0U;
		for (; j_ < _n; ++j_, p_ += pincr)
			*p_ = signbyte;
	}

	return 0;

Overflow:
	if (_withExceptions) {
		//kafErr_setString((kafExcOverflowError_, "int too big to convert");
	}
	return -1;

}


static inline KafIntT fits_inNBits(KafSizeT v, KafSizeT n) { // 1095
	if (n >= (KafSizeT)sizeof(KafSizeT) * 8) {
		return 1;
	}
	KafSizeT v_extended = v >> ((int)n - 1);
	return v_extended == 0 or v_extended == -1;
}

static inline KafIntT _resolve_endianness(KafIntT* endianness) { // 1107
	if (*endianness == -1 || (*endianness & 2)) {
		*endianness = KAF_LITTLE_ENDIAN;
	}
	else {
		*endianness &= 1;
	}
	return 0;
}

KafSizeT kafLong_asNativeBytes(KafObject* vv,
	void* buffer, KafSizeT n, KafIntT flags) { // 1119
	KafLongObject* v{};
	union {
		KafSizeT v;
		unsigned char b[sizeof(KafSizeT)];
	} cv{};
	KafIntT do_decref = 0;
	KafSizeT res = 0;

	if (vv == nullptr or n < 0) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	KafIntT little_endian = flags;
	if (_resolve_endianness(&little_endian) < 0) {
		return -1;
	}

	if (KAFLONG_CHECK(vv)) {
		v = (KafLongObject*)vv;
	}
	else if (flags != -1 and (flags & KAF_ASNATIVEBYTES_ALLOW_INDEX)) {
		v = (KafLongObject*)_kafNumber_index(vv);
		if (v == nullptr) {
			return -1;
		}
		do_decref = 1;
	}
	else {
		//kafErr_format(_kafExcTypeError_, "expect int, got %T", vv);
		return -1;
	}

	if ((flags != -1 and (flags & KAF_ASNATIVEBYTES_REJECT_NEGATIVE))
		and _kafLong_isNegative(v)) {
		//kafErr_setString(_kafExcValueError_, "Cannot convert negative int");
		if (do_decref) {
			KAF_DECREF(v);
		}
		return -1;
	}

	if (kafLong_isCompact(v)) {
		res = 0;
		cv.v = kafLong_compactValue(v);
		res = sizeof(cv.b);
		if (n <= 0) {
			// nothing to do!
		}
		else if (n <= (KafSizeT)sizeof(cv.b)) {
		#if KAF_LITTLE_ENDIAN
			if (little_endian) {
				memcpy(buffer, cv.b, n);
			}
			else {
				for (KafSizeT i = 0; i < n; ++i) {
					((unsigned char*)buffer)[n - i - 1] = cv.b[i];
				}
			}
		#else
			if (little_endian) {
				for (KafSizeT i = 0; i < n; ++i) {
					((unsigned char*)buffer)[i] = cv.b[sizeof(cv.b) - i - 1];
				}
			}
			else {
				memcpy(buffer, &cv.b[sizeof(cv.b) - n], n);
			}
		#endif

			/* If we fit, return the requested number of bytes */
			if (fits_inNBits(cv.v, n * 8)) {
				res = n;
			}
			else if (cv.v > 0 and fits_inNBits(cv.v, n * 8 + 1)) {
				if (flags == -1 or (flags & KAF_ASNATIVEBYTES_UNSIGNED_BUFFER)) {
					res = n;
				}
				else {
					res = n + 1;
				}
			}
		}
		else {
			unsigned char fill = cv.v < 0 ? 0xFF : 0x00;
		#if KAF_LITTLE_ENDIAN
			if (little_endian) {
				memcpy(buffer, cv.b, sizeof(cv.b));
				memset((char*)buffer + sizeof(cv.b), fill, n - sizeof(cv.b));
			}
			else {
				unsigned char* b = (unsigned char*)buffer;
				for (KafSizeT i = 0; i < n - (int)sizeof(cv.b); ++i) {
					*b++ = fill;
				}
				for (KafSizeT i = sizeof(cv.b); i > 0; --i) {
					*b++ = cv.b[i - 1];
				}
			}
		#else
			if (little_endian) {
				unsigned char* b = (unsigned char*)buffer;
				for (KafSizeT i = sizeof(cv.b); i > 0; --i) {
					*b++ = cv.b[i - 1];
				}
				for (KafSizeT i = 0; i < n - (int)sizeof(cv.b); ++i) {
					*b++ = fill;
				}
			}
			else {
				memset(buffer, fill, n - sizeof(cv.b));
				memcpy((char*)buffer + n - sizeof(cv.b), cv.b, sizeof(cv.b));
			}
		#endif
		}
	}
	else {
		if (n > 0) {
			_kafLong_asByteArray(v, (unsigned char*)buffer, (KafUSizeT)n, little_endian, 1, 0);
		}

		int64_t nb = _kafLong_numBits((KafObject*)v);
		res = (KafSizeT)(nb / 8) + 1;

		if (n > 0 && res == n + 1 && nb % 8 == 0) {
			if (_kafLong_isNegative(v)) {
				int is_edge_case = 1;
				unsigned char* b = (unsigned char*)buffer;
				for (KafSizeT i = 0; i < n && is_edge_case; ++i, ++b) {
					if (i == 0) {
						is_edge_case = (*b == (little_endian ? 0 : 0x80));
					}
					else if (i < n - 1) {
						is_edge_case = (*b == 0);
					}
					else {
						is_edge_case = (*b == (little_endian ? 0x80 : 0));
					}
				}
				if (is_edge_case) {
					res = n;
				}
			}
			else {
				unsigned char* b = (unsigned char*)buffer;
				if (b[little_endian ? n - 1 : 0] & 0x80) {
					if (flags == -1 or (flags & KAF_ASNATIVEBYTES_UNSIGNED_BUFFER)) {
						res = n;
					}
					else {
						res = n + 1;
					}
				}
			}
		}
	}

	if (do_decref) {
		KAF_DECREF(v);
	}

	return res;
}


KafObject* kafLong_fromNativeBytes(const void* _buffer,
	KafUSizeT _n, KafIntT _flags) { // 1344
	if (!_buffer) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}

	KafIntT littleEndian = _flags;
	if (_resolve_endianness(&littleEndian) < 0) {
		return nullptr;
	}

	return _kafLong_fromByteArray(
		(const unsigned char*)_buffer,
		_n,
		littleEndian,
		(_flags == -1 or !(_flags & KAF_ASNATIVEBYTES_UNSIGNED_BUFFER)) ? 1 : 0
	);
}



KafObject* kafLong_fromVoidPtr(void* _p) { // 1349
#if SIZEOF_VOID_P <= SIZEOF_LONG
	return kafLong_fromUnsignedLong((unsigned long)(uintptr_t)_p);
#else

#if SIZEOF_LONG_LONG < SIZEOF_VOID_P
#   error "kafLong_fromVoidPtr: sizeof(long long) < sizeof(void*)"
#endif
	return kafLong_fromUnsignedLongLong((unsigned long long)(uintptr_t)_p);
#endif /* SIZEOF_VOID_P <= SIZEOF_LONG */

}



KafObject* kafLong_fromLongLong(long long ival) { // 1410
	KafLongObject* v{};
	unsigned long long abs_ival{}, t{};
	KafIntT ndigits{};

	/* Handle small and medium cases. */
	if (IS_SMALL_INT(ival)) {
		return get_smallInt((sdigit)ival);
	}
	if (-(long long)KAFLONG_MASK <= ival && ival <= (long long)KAFLONG_MASK) {
		return _kafLong_fromMedium((sdigit)ival);
	}

	/* Count digits (at least two - smaller cases were handled above). */
	abs_ival = ival < 0 ? 0U - (unsigned long long)ival : (unsigned long long)ival;
	/* Do shift in two steps to avoid possible undefined behavior. */
	t = abs_ival >> KAFLONG_SHIFT >> KAFLONG_SHIFT;
	ndigits = 2;
	while (t) {
		++ndigits;
		t >>= KAFLONG_SHIFT;
	}

	/* Construct output value. */
	v = _kafLong_new(ndigits);
	if (v != nullptr) {
		digit* p = v->longValue.digit;
		_kafLong_setSignAndDigitCount(v, ival < 0 ? -1 : 1, ndigits);
		t = abs_ival;
		while (t) {
			*p++ = (digit)(t & KAFLONG_MASK);
			t >>= KAFLONG_SHIFT;
		}
	}
	return (KafObject*)v;
}


KafObject* kafLong_fromSizeT(KafSizeT _iVal) { // 1447
	KafLongObject* v{};
	KafUSizeT absIVal{};
	KafUSizeT t{};  /* unsigned so >> doesn't propagate sign bit */
	KafIntT ndigits = 0;
	KafIntT negative = 0;

	if (IS_SMALL_INT(_iVal)) {
		return get_smallInt((sdigit)_iVal);
	}

	if (_iVal < 0) {
		/* avoid signed overflow when ival = SIZE_T_MIN */
		absIVal = (KafUSizeT)(-1 - _iVal) + 1;
		negative = 1;
	}
	else {
		absIVal = (KafUSizeT)_iVal;
	}

	/* Count the number of Kaf digits. */
	t = absIVal;
	while (t) {
		++ndigits;
		t >>= KAFLONG_SHIFT;
	}
	v = _kafLong_new(ndigits);
	if (v != nullptr) {
		digit* p = v->longValue.digit;
		_kafLong_setSignAndDigitCount(v, negative ? -1 : 1, ndigits);
		t = absIVal;
		while (t) {
			*p++ = (digit)(t & KAFLONG_MASK);
			t >>= KAFLONG_SHIFT;
		}
	}
	return (KafObject*)v;
}




long long kafLong_asLongLong(KafObject* vv) { // 1491
	KafLongObject* v{};
	long long bytes{};
	KafIntT res{};
	KafIntT do_decref = 0; /* if kafNumber_Index was called */

	if (vv == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	if (KAFLONG_CHECK(vv)) {
		v = (KafLongObject*)vv;
	}
	else {
		v = (KafLongObject*)_kafNumber_index(vv);
		if (v == nullptr)
			return -1;
		do_decref = 1;
	}

	if (kafLong_isCompact(v)) {
		res = 0;
		bytes = kafLong_compactValue(v);
	}
	else {
		res = _kafLong_asByteArray((KafLongObject*)v, (unsigned char*)&bytes,
			SIZEOF_LONG_LONG, KAF_LITTLE_ENDIAN, 1, 1);
	}
	if (do_decref) {
		KAF_DECREF(v);
	}

	/* Plan 9 can't handle long long in ? : expressions */
	if (res < 0)
		return (long long)-1;
	else
		return bytes;
}

KafObject* kafNumber_long(KafObject* o) { // 1505
	KafObject* result{};
	KafNumberMethods* m;
	KafBuffer view{};

	if (o == nullptr) {
		//return null_error();
		return nullptr; //* kaf
	}

	if (KAFLONG_CHECKEXACT(o)) {
		return KAF_NEWREF(o);
	}
	m = KAF_TYPE(o)->asNumber;
	if (m and m->int_) { /* This should include subclasses of int */
		result = m->int_(o);
		if (!result or KAFLONG_CHECKEXACT(result)) {
			return result;
		}

		if (!KAFLONG_CHECK(result)) {
			//kafErr_format(_kafExc_typeError,
			//	"__int__ returned non-int (type %.200s)",
			//	KAF_TYPE(result)->name);
			KAF_DECREF(result);
			return nullptr;
		}
		//if (kafErr_warnFormat(_kafExcDeprecationWarning_, 1,
		//	"__int__ returned non-int (type %.200s).  "
		//	"The ability to return an instance of a strict subclass of int "
		//	"is deprecated, and may be removed in a future version of Kaf.",
		//	KAF_TYPE(result)->name)) {
		//	KAF_DECREF(result);
		//	return nullptr;
		//}
		KAF_SETREF(result, _kafLong_copy((KafLongObject*)result));
		return result;
	}
	if (m and m->index) {
		return kafNumber_index(o);
	}

	if (KAFUSTR_CHECK(o))
		return kafLong_fromUStrObject(o, 10);

	if (KAFBYTES_CHECK(o))
		return _kafLong_fromBytes(KAFBYTES_AS_STRING(o),
			KAFBYTES_GET_SIZE(o), 10);

	if (KAFBYTEARRAY_CHECK(o))
		return _kafLong_fromBytes(KAFBYTEARRAY_AS_STRING(o),
			KAFBYTEARRAY_GET_SIZE(o), 10);

	if (kafObject_getBuffer(o, &view, KAFBUF_SIMPLE) == 0) {
		KafObject* bytes{};

		/* Copy to NUL-terminated buffer. */
		bytes = kafBytes_fromStringAndSize((const char*)view.buf, view.len);
		if (bytes == nullptr) {
			kafBuffer_release(&view);
			return nullptr;
		}
		result = _kafLong_fromBytes(KAFBYTES_AS_STRING(bytes),
			KAFBYTES_GET_SIZE(bytes), 10);
		KAF_DECREF(bytes);
		kafBuffer_release(&view);
		return result;
	}

	//return type_error("int() argument must be a string, a bytes-like object "
	//	"or a real number, not '%.200s'", o);
	return nullptr; //* kaf
}

unsigned long long kafLong_asUnsignedLongLong(KafObject* vv) { // 1540
	KafLongObject* v{};
	unsigned long long bytes{};
	KafIntT res{};

	if (vv == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return (unsigned long long) - 1;
	}
	if (!KAFLONG_CHECK(vv)) {
		kafErr_setString(_kafExcTypeError_, "يتطلب وجود عدد صحيح");
		return (unsigned long long) - 1;
	}

	v = (KafLongObject*)vv;
	if (_kafLong_isNonNegativeCompact(v)) {
		res = 0;
	#if SIZEOF_LONG_LONG < SIZEOF_SIZE_T
		KafUSizeT tmp = (KafUSizeT)kafLong_compactValue(v);
		bytes = (unsigned long long)tmp;
		if (bytes != tmp) {
			kafErr_setString(_kafExcOverflowError_,
				"نوع العدد الصحيح الخاص بلغة كاف كبير جداً "
				"ولا يمكن تحويله لـ cpp unsigned long long");
			res = -1;
		}
	#else
		bytes = (unsigned long long)(KafUSizeT)kafLong_compactValue(v);
	#endif
	}
	else {
		res = _kafLong_asByteArray((KafLongObject*)vv, (unsigned char*)&bytes,
			SIZEOF_LONG_LONG, KAF_LITTLE_ENDIAN, 0, 1);
	}

	/* Plan 9 can't handle long long in ? : expressions */
	if (res < 0)
		return (unsigned long long)res;
	else
		return bytes;
}

static unsigned long long _kafLong_asUnsignedLongLongMask(KafObject* _vv) { // 1583
	KafLongObject* v_{};
	unsigned long long x_{};
	KafSizeT i_{};
	KafIntT sign{};

	if (_vv == nullptr or !KAFLONG_CHECK(_vv)) {
		//KAFERR_BADINTERNALCALL();
		return (unsigned long long) - 1;
	}
	v_ = (KafLongObject*)_vv;
	if (kafLong_isCompact(v_)) {
	#if SIZEOF_LONG_LONG < SIZEOF_SIZE_T
		return (unsigned long long)(KafUSizeT)kafLong_compactValue(v_);
	#else
		return (unsigned long long)(long long)kafLong_compactValue(v_);
	#endif
	}
	i_ = _kafLong_digitCount(v_);
	sign = kafLong_nonCompactSign(v_);
	x_ = 0;
	while (--i_ >= 0) {
		x_ = (x_ << KAFLONG_SHIFT) | v_->longValue.digit[i_];
	}
	return x_ * sign;
}

unsigned long long kafLong_asUnsignedLongLongMask(KafObject* _op) { // 1612
	KafLongObject* lo{};
	unsigned long long val{};

	if (_op == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return (unsigned long long) - 1;
	}

	if (KAFLONG_CHECK(_op)) {
		return _kafLong_asUnsignedLongLongMask(_op);
	}

	lo = (KafLongObject*)_kafNumber_index(_op);
	if (lo == nullptr)
		return (unsigned long long) - 1;

	val = _kafLong_asUnsignedLongLongMask((KafObject*)lo);
	KAF_DECREF(lo);
	return val;
}








// 1820
#define CHECK_BINOP(_v,_w)									\
    do {													\
        if (!KAFLONG_CHECK(_v) or !KAFLONG_CHECK(_w))     \
            return KAF_NOTIMPLEMENTED;						\
    } while(0)


static digit v_iadd(digit* _x, KafSizeT _m, digit* _y, KafSizeT _n) { // 1830
	KafSizeT i_{};
	digit carry = 0;

	for (i_ = 0; i_ < _n; ++i_) {
		carry += _x[i_] + _y[i_];
		_x[i_] = carry & KAFLONG_MASK;
		carry >>= KAFLONG_SHIFT;
	}
	for (; carry and i_ < _m; ++i_) {
		carry += _x[i_];
		_x[i_] = carry & KAFLONG_MASK;
		carry >>= KAFLONG_SHIFT;
	}
	return carry;
}

static digit v_isub(digit* _x, KafSizeT _m, digit* _y, KafSizeT _n) { // 1856
	KafSizeT i_{};
	digit borrow = 0;

	for (i_ = 0; i_ < _n; ++i_) {
		borrow = _x[i_] - _y[i_] - borrow;
		_x[i_] = borrow & KAFLONG_MASK;
		borrow >>= KAFLONG_SHIFT;
		borrow &= 1;            /* keep only 1 sign bit */
	}
	for (; borrow and i_ < _m; ++i_) {
		borrow = _x[i_] - borrow;
		_x[i_] = borrow & KAFLONG_MASK;
		borrow >>= KAFLONG_SHIFT;
		borrow &= 1;
	}
	return borrow;
}

static digit v_lShift(digit* _z, digit* _a, KafSizeT _m, KafIntT _d) { // 1882
	KafSizeT i_{};
	digit carry = 0;

	for (i_ = 0; i_ < _m; i_++) {
		twodigits acc_ = (twodigits)_a[i_] << _d | carry;
		_z[i_] = (digit)acc_ & KAFLONG_MASK;
		carry = (digit)(acc_ >> KAFLONG_SHIFT);
	}
	return carry;
}

static digit v_rShift(digit* _z, digit* _a, KafSizeT _m, KafIntT _d) { // 1900
	KafSizeT i_{};
	digit carry = 0;
	digit mask = ((digit)1 << _d) - 1U;

	for (i_ = _m; i_-- > 0;) {
		twodigits acc_ = (twodigits)carry << KAFLONG_SHIFT | _a[i_];
		carry = (digit)acc_ & mask;
		_z[i_] = (digit)(acc_ >> _d);
	}
	return carry;
}

static digit inplace_divrem1(digit* _pOut, digit* _pin, KafSizeT _size, digit _n) { // 1937
	digit remainder = 0;

	while (--_size >= 0) {
		twodigits dividend{};
		dividend = ((twodigits)remainder << KAFLONG_SHIFT) | _pin[_size];
		digit quotient{};
		quotient = (digit)(dividend / _n);
		remainder = dividend % _n;
		_pOut[_size] = quotient;
	}
	return remainder;
}


static KafLongObject* divrem1(KafLongObject* _a, digit _n, digit* _pRem) { // 1959
	const KafSizeT size = _kafLong_digitCount(_a);
	KafLongObject* z_{};

	z_ = _kafLong_new(size);
	if (z_ == nullptr)
		return nullptr;
	*_pRem = inplace_divrem1(z_->longValue.digit, _a->longValue.digit, size, _n);
	return long_normalize(z_);
}

static digit inplace_rem1(digit* _pin, KafSizeT _size, digit _n) { // 1975
	twodigits rem = 0;

	while (--_size >= 0)
		rem = ((rem << KAFLONG_SHIFT) | _pin[_size]) % _n;
	return (digit)rem;
}

static KafLongObject* rem1(KafLongObject* _a, digit _n) { // 1990
	const KafSizeT size = _kafLong_digitCount(_a);

	return (KafLongObject*)kafLong_fromLong(
		(long)inplace_rem1(_a->longValue.digit, size, _n));
}

#ifdef WITH_KAFLONG_MODULE
static KafIntT kafLong_intToDecimalString(KafObject* _aa,
	KafObject** _pOutput, KafUStrWriter* _writer,
	KafBytesWriter* _bytesWriter, char** _bytesStr) { // 2003
	KafObject* s_ = nullptr;
	//KafObject* mod_ = kafImport_importModule("kafLong");
	//if (mod_ == nullptr) {
	//	return -1;
	//}
	//s_ = kafObject_callMethod(mod_, "intToDecimalString", "O", _aa);
	//if (s_ == nullptr) {
	//	goto error;
	//}
	if (!KAFUSTR_CHECK(s_)) {
		//kafErr_setString(_kafExcTypeError_,
			//"kaflong.intToDecimalString did not return a str");
		goto error;
	}
	if (_writer) {
		KafSizeT size = KAFUSTR_GET_LENGTH(s_);
		if (KAFUSTRWRITER_PREPARE(_writer, size, '9') == -1) {
			goto error;
		}
		if (_kafUStrWriter_writeStr(_writer, s_) < 0) {
			goto error;
		}
		goto success;
	}
	else if (_bytesWriter) {
		KafSizeT size = KAFUSTR_GET_LENGTH(s_);
		const void* data = KAFUSTR_DATA(s_);
		KafIntT kind = KAFUSTR_KIND(s_);
		*_bytesStr = (char*)_kafBytesWriter_prepare(_bytesWriter, *_bytesStr, size);
		if (*_bytesStr == nullptr) {
			goto error;
		}
		char* p_ = *_bytesStr;
		for (KafSizeT i = 0; i < size; i++) {
			KafUCS4 ch_ = KAFUSTR_READ(kind, data, i);
			*p_++ = (char)ch_;
		}
		(*_bytesStr) = p_;
		goto success;
	}
	else {
		// *_pOutput = KAF_NEWREF(s_);
		goto success;
	}

error:
	//KAF_DECREF(mod_);
	// KAF_XDECREF(s_);
	return -1;

success:
	//KAF_DECREF(mod_);
	// KAF_XDECREF(s_);
	return 0;
}
#endif /* WITH_KAFLONG_MODULE */


static KafIntT long_toDecimalStringInternal(KafObject* _aa,
	KafObject** _pOutput, KafUStrWriter* _writer,
	KafBytesWriter* _bytesWriter, char** _bytesStr) { // 2072
	KafLongObject* scratch{}, * a_{};
	KafObject* str_ = nullptr;
	KafSizeT size{}, strLen{}, sizeA{}, i_{}, j_{};
	digit* pOut{}, * pin_{}, rem_{}, tenPow{};
	KafIntT negative{};
	KafIntT d_{};

	a_ = (KafLongObject*)_aa;
	if (a_ == nullptr or !KAFLONG_CHECK(a_)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	sizeA = _kafLong_digitCount(a_);
	negative = _kafLong_isNegative(a_);

	if (sizeA >= 10 * KAF_LONG_MAX_STR_DIGITS_THRESHOLD
		/ (3 * KAFLONG_SHIFT) + 2) {
		KafInterpreter* interp = _kafInterpreter_get();
		KafIntT maxStrDigits = interp->longState.maxStrDigits;
		if ((maxStrDigits > 0) and
			(maxStrDigits / (3 * KAFLONG_SHIFT) <= (sizeA - 11) / 10)) {
			//kafErr_format(_kafExcValueError_, _MAX_STR_DIGITS_ERROR_FMT_TO_STR,
				//max_str_digits);
			return -1;
		}
	}

#if WITH_KAFLONG_MODULE
	if (sizeA > 1000) {
		return kafLong_intToDecimalString(_aa,
			_pOutput,
			_writer,
			_bytesWriter,
			_bytesStr);
	}
#endif
	d_ = (33 * KAFLONG_DECIMAL_SHIFT) /
		(10 * KAFLONG_SHIFT - 33 * KAFLONG_DECIMAL_SHIFT);
	size = 1 + sizeA + sizeA / d_;
	scratch = _kafLong_new(size);
	if (scratch == nullptr)
		return -1;

	pin_ = a_->longValue.digit;
	pOut = scratch->longValue.digit;
	size = 0;
	for (i_ = sizeA; --i_ >= 0; ) {
		digit hi = pin_[i_];
		for (j_ = 0; j_ < size; j_++) {
			twodigits z = (twodigits)pOut[j_] << KAFLONG_SHIFT | hi;
			hi = (digit)(z / KAFLONG_DECIMAL_BASE);
			pOut[j_] = (digit)(z - (twodigits)hi *
				KAFLONG_DECIMAL_BASE);
		}
		while (hi) {
			pOut[size++] = hi % KAFLONG_DECIMAL_BASE;
			hi /= KAFLONG_DECIMAL_BASE;
		}
		SIGCHECK({
				KAF_DECREF(scratch);
				return -1;
			});
	}

	if (size == 0)
		pOut[size++] = 0;

	strLen = negative + 1 + (size - 1) * KAFLONG_DECIMAL_SHIFT;
	tenPow = 10;
	rem_ = pOut[size - 1];
	while (rem_ >= tenPow) {
		tenPow *= 10;
		strLen++;
	}
	if (strLen > KAF_LONG_MAX_STR_DIGITS_THRESHOLD) {
		KafInterpreter* interp = _kafInterpreter_get();
		KafIntT maxStrDigits = interp->longState.maxStrDigits;
		KafSizeT strLenNoSign = strLen - negative;
		if ((maxStrDigits > 0) and (strLenNoSign > maxStrDigits)) {
			KAF_DECREF(scratch);
			//kafErr_format(_kafExcValueError_, _MAX_STR_DIGITS_ERROR_FMT_TO_STR,
				//max_str_digits);
			return -1;
		}
	}
	if (_writer) {
		if (KAFUSTRWRITER_PREPARE(_writer, strLen, '9') == -1) {
			KAF_DECREF(scratch);
			return -1;
		}
	}
	else if (_bytesWriter) {
		*_bytesStr = (char*)_kafBytesWriter_prepare(_bytesWriter, *_bytesStr, strLen);
		if (*_bytesStr == nullptr) {
			KAF_DECREF(scratch);
			return -1;
		}
	}
	else {
		str_ = kafUStr_new(strLen, '9');
		if (str_ == nullptr) {
			KAF_DECREF(scratch);
			return -1;
		}
	}

#define WRITE_DIGITS(p)                                               \
    do {                                                              \
        for (i_=0; i_ < size - 1; i_++) {                                \
            rem_ = pOut[i_];                                            \
            for (j_ = 0; j_ < KAFLONG_DECIMAL_SHIFT; j_++) {             \
                *--p = '0' + rem_ % 10;                                \
                rem_ /= 10;                                            \
            }                                                         \
        }                                                             \
        rem_ = pOut[i_];                                                \
        do {                                                          \
            *--p = '0' + rem_ % 10;                                    \
            rem_ /= 10;                                                \
        } while (rem_ != 0);                                           \
        if (negative)                                                 \
            *--p = '-';                                               \
    } while (0)

#define WRITE_UNICODE_DIGITS(_type)                                    \
    do {                                                              \
        if (_writer)                                                   \
            p = (_type*)KAFUSTR_DATA(_writer->buffer) + _writer->pos + strLen; \
        else                                                          \
            p = (_type*)KAFUSTR_DATA(str_) + strLen;                  \
        WRITE_DIGITS(p);                                              \
    } while (0)
	if (_bytesWriter) {
		char* p = *_bytesStr + strLen;
		WRITE_DIGITS(p);
	}
	else {
		KafIntT kind = _writer ? _writer->kind : KAFUSTR_KIND(str_);
		if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
			KafUCS1* p;
			WRITE_UNICODE_DIGITS(KafUCS1);
		}
		else if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
			KafUCS2* p;
			WRITE_UNICODE_DIGITS(KafUCS2);
		}
		else {
			KafUCS4* p;
			WRITE_UNICODE_DIGITS(KafUCS4);
		}
	}

#undef WRITE_DIGITS
#undef WRITE_UNICODE_DIGITS

	_kaf_decrefInt(scratch);
	if (_writer) {
		_writer->pos += strLen;
	}
	else if (_bytesWriter) {
		(*_bytesStr) += strLen;
	}
	else {
		*_pOutput = (KafObject*)str_;
	}
	return 0;
}


static KafObject* longTo_decimalString(KafObject* _aa) { // 2294
	KafObject* v{};
	if (long_toDecimalStringInternal(_aa, &v, nullptr, nullptr, nullptr) == -1)
		return nullptr;
	return v;
}

static KafSizeT count_arabicDigits(KafLongObject* _a,
	KafSizeT _size_a, KafSizeT _ndigits) { //* kaf

	const digit* digits = _a->longValue.digit;
	KafSizeT count{};
	KafSizeT internalIndex{};
	KafIntT offset{};

	for (KafSizeT i = 0; i < _ndigits; i++) {
		KafUIntT digitVal{};

		if (offset <= KAFLONG_SHIFT - 4) {
			/* Nibble lies entirely inside one internal digit. */
			digitVal = (digits[internalIndex] >> offset) & 0xF;
		}
		else {
			/* Nibble spans two internal digits. */
			KafUIntT low = digits[internalIndex] >> offset;
			KafUIntT high = (internalIndex + 1 < _size_a)
				? digits[internalIndex + 1]
				: 0;
			digitVal = (low | (high << (KAFLONG_SHIFT - offset))) & 0xF;
		}

		if (digitVal >= 10) {
			count++;
		}

		/* Advance to the next nibble. */
		offset += 4;
		if (offset >= KAFLONG_SHIFT) {
			offset -= KAFLONG_SHIFT;
			internalIndex++;
		}
	}

	return count;
}

static KafIntT long_formatBinary(KafObject* _aa, KafIntT _base,
	KafIntT _alternate, KafObject** _pOutput, KafUStrWriter* _writer,
	KafBytesWriter* _bytesWriter, char** _bytesStr, KafIntT _isAscii) { // 2345
	KafLongObject* a = (KafLongObject*)_aa;
	KafObject* v = nullptr;
	KafSizeT sz{};
	KafSizeT size_a{};
	KafIntT negative{};
	KafIntT bits{};

	if (a == nullptr or !KAFLONG_CHECK(a)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	size_a = _kafLong_digitCount(a);
	negative = _kafLong_isNegative(a);

	/* Compute a rough upper bound for the length of the string */
	switch (_base) {
	case 16:
		bits = 4;
		break;
	case 8:
		bits = 3;
		break;
	case 2:
		bits = 1;
		break;
	default:
		KAF_UNREACHABLE();
	}

	/* Compute exact length 'sz' of output string. */
	if (size_a == 0) {
		sz = 1;
	}
	else {
		KafSizeT size_a_in_bits{};
		/* Ensure overflow doesn't occur during computation of sz. */
		if (size_a > (KAF_SIZET_MAX - 3) / KAFLONG_SHIFT) {
			kafErr_setString(_kafExcOverflowError_,
				"لا يمكن تنسيق العدد الصحيح لأنه كبير جداً");
			return -1;
		}
		size_a_in_bits = (size_a - 1) * KAFLONG_SHIFT +
			bit_lengthDigit(a->longValue.digit[size_a - 1]);

		/* Allow 1 character for a '-' sign. */
		sz = negative + (size_a_in_bits + (bits - 1)) / bits;

		if (!_isAscii and bits == 4) { //* review
			sz += count_arabicDigits(a, size_a, sz);
		}
	}
	if (_alternate) {
		/* 2 characters for prefix  */
		sz += 2;
		if (!_isAscii) sz += 1; //* kaf
	}

	if (_writer) {
		if (KAFUSTRWRITER_PREPARE(_writer, sz, 'x') == -1)
			return -1;
	}
	else if (_bytesWriter) {
		*_bytesStr = (char*)_kafBytesWriter_prepare(_bytesWriter, *_bytesStr, sz);
		if (*_bytesStr == nullptr)
			return -1;
	}
	else {
		v = kafUStr_new(sz, 'x');
		if (v == nullptr)
			return -1;
	}

#define WRITE_DIGITS(p)                                                 \
    do {                                                                \
        if (size_a == 0) {                                              \
            *--p = '0';                                                 \
        }                                                               \
        else {                                                          \
            /* JRH: special case for power-of-2 bases */                \
            twodigits accum = 0;                                        \
            KafIntT accumbits = 0;   /* # of bits in accum */               \
            KafSizeT i{};                                               \
            for (i = 0; i < size_a; ++i) {                              \
                accum |= (twodigits)a->longValue.digit[i] << accumbits;        \
                accumbits += KAFLONG_SHIFT;                              \
                do {                                                    \
                    char cdigit;                                        \
                    cdigit = (char)(accum & (_base - 1));                \
                    cdigit += (cdigit < 10) ? '0' : 'a'-10;             \
                    *--p = cdigit;                                      \
                    accumbits -= bits;                                  \
                    accum >>= bits;                                     \
                } while (i < size_a-1 ? accumbits >= bits : accum > 0); \
            }                                                           \
        }                                                               \
                                                                        \
        if (_alternate) {                                                \
            if (_base == 16)                                             \
                *--p = 'x';                                             \
            else if (_base == 8)                                         \
                *--p = 'o';                                             \
            else /* (_base == 2) */                                      \
                *--p = 'b';                                             \
            *--p = '0';                                                 \
        }                                                               \
        if (negative)                                                   \
            *--p = '-';                                                 \
    } while (0)

//* kaf
#define WRITE_ARABIC_DIGITS(p)                                             \
	static const uint8_t arabicLowSurrogates[6] = {167/*ا*/, 168/*ب*/, 170/*ت*/, 171/*ث*/, 172/*ج*/, 173/*ح*/}; \
    do {                                                                \
        if (size_a == 0) {                                              \
            *--p = '0';                                                 \
        }                                                               \
        else {                                                          \
            /* JRH: special case for power-of-2 bases */                \
            twodigits accum = 0;                                        \
            KafIntT accumbits = 0;   /* # of bits in accum */               \
            KafSizeT i{};                                               \
            for (i = 0; i < size_a; ++i) {                              \
                accum |= (twodigits)a->longValue.digit[i] << accumbits;        \
                accumbits += KAFLONG_SHIFT;                              \
                do {                                                    \
                    char cdigit;                                        \
                    cdigit = (char)(accum & (_base - 1));                \
					if (cdigit < 10) {                                    \
	                    cdigit += '0';                                    \
	                    *--p = cdigit;                                    \
					}                                                      \
					else {                                                  \
						cdigit += arabicLowSurrogates[cdigit - 10] - cdigit; \
						*--p = cdigit;                                       \
						*--p = 216;                                          \
					}                                                        \
                    accumbits -= bits;                                  \
                    accum >>= bits;                                     \
                } while (i < size_a-1 ? accumbits >= bits : accum > 0); \
            }                                                           \
        }                                                               \
                                                                        \
        if (_alternate) {                                                \
            if (_base == 16) {                                           \
                *--p = 179; /*س*/                                        \
                *--p = 216;                                              \
			}                                                            \
            else if (_base == 8) {                                       \
                *--p = 133; /*م*/                                        \
                *--p = 217;                                             \
			}                                                            \
            else { /* (_base == 2) */                                    \
                *--p = 171; /*ث*/                                        \
                *--p = 216;                                             \
			}                                                            \
            *--p = '0';                                                 \
        }                                                               \
        if (negative)                                                   \
            *--p = '-';                                                 \
    } while (0)

#define WRITE_UNICODE_DIGITS(_type)                                      \
    do {                                                                \
        if (_writer)                                                     \
            p = (_type*)KAFUSTR_DATA(_writer->buffer) + _writer->pos + sz; \
        else                                                            \
            p = (_type*)KAFUSTR_DATA(v) + sz;                          \
                                                                        \
        if (_isAscii) {  /* //* kaf*/                                   \
	        WRITE_DIGITS(p);                                             \
		}                                                                \
		else {                                                           \
            WRITE_ARABIC_DIGITS(p);                                      \
		}                                                                \
    } while (0)

	if (_bytesWriter) {
		char* p = *_bytesStr + sz;
		if (_isAscii) {  //* kaf
			WRITE_DIGITS(p);
		}
		else {
			WRITE_ARABIC_DIGITS(p);
		}  
	}
	else {
		KafIntT kind = _writer ? _writer->kind : KAFUSTR_KIND(v);
		if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
			KafUCS1* p{};
			WRITE_UNICODE_DIGITS(KafUCS1);
		}
		else if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
			KafUCS2* p{};
			WRITE_UNICODE_DIGITS(KafUCS2);
		}
		else {
			KafUCS4* p{};
			WRITE_UNICODE_DIGITS(KafUCS4);
		}
	}

#undef WRITE_ARABIC_DIGITS
#undef WRITE_DIGITS
#undef WRITE_UNICODE_DIGITS

	if (_writer) {
		_writer->pos += sz;
	}
	else if (_bytesWriter) {
		(*_bytesStr) += sz;
	}
	else {
		*_pOutput = v;
	}
	return 0;
}


KafObject* _kafLong_format(KafObject* _obj,
	KafIntT _base, KafIntT _isAscii) { // 2477
	KafObject* str{};
	KafIntT err{};
	if (_base == 10)
		err = long_toDecimalStringInternal(_obj, &str, nullptr, nullptr, nullptr);
	else
		err = long_formatBinary(_obj, _base, 1, &str, nullptr, nullptr, nullptr, _isAscii);
	if (err == -1)
		return NULL;
	return str;
}


KafIntT _kafLong_formatWriter(KafUStrWriter* _writer, KafObject* _obj,
	KafIntT _base, KafIntT _alternate) { // 2491
	if (_base == 10)
		return long_toDecimalStringInternal(_obj, nullptr, _writer,
			nullptr, nullptr);
	else
		return long_formatBinary(_obj, _base, _alternate, nullptr, _writer,
			nullptr, nullptr,
			0 /* هذا المعامل يحدد طباعة النظام العددي بالأحرف العربية أم اللاتينية */); //* kaf //* todo
}


unsigned char _kafLongDigitValue_[256] = { // 2527
	37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
	37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
	37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
	0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  37, 37, 37, 37, 37, 37,
	37, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24,
	25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 37, 37, 37, 37, 37,
	37, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24,
	25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 37, 37, 37, 37, 37,
	37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
	37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
	//* kaf // للأحرف العربية أ --- ا - ب -- ت - ث - ج - ح
	37, 37, 37, 10, 37, 37, 37, 10, 11, 37, 12, 13, 14, 15, 37, 37,
	//* kaf
	37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
	37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
	37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
	37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
	37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
};


static KafIntT long_fromBinaryBase(const char* _start,
	const char* _end, KafSizeT _digits, KafIntT _base, KafLongObject** _res) { // 2559
	const char* p_{};
	KafIntT bitsPerChar{};
	KafSizeT n_{};
	KafLongObject* z_{};
	twodigits accum{};
	KafIntT bitsInAccum{};
	digit* pDigit{};

	n_ = _base;
	for (bitsPerChar = -1; n_; ++bitsPerChar) {
		n_ >>= 1;
	}

	/* n <- the number of kaf digits needed,
			= ceiling((digits * bits_per_char) / KAFLONG_SHIFT). */
	if (_digits > (KAF_SIZET_MAX - (KAFLONG_SHIFT - 1)) / bitsPerChar) {
		//kafErr_setString(_kafExcValueError_,
		//	"KafIntT string too large to convert");
		*_res = nullptr;
		return 0;
	}
	n_ = (_digits * bitsPerChar + KAFLONG_SHIFT - 1) / KAFLONG_SHIFT;
	z_ = _kafLong_new(n_);
	if (z_ == nullptr) {
		*_res = nullptr;
		return 0;
	}
	/* Read string from right, and fill in KafIntT from left; i.e.,
	 * from least to most significant in both.
	 */
	accum = 0;
	bitsInAccum = 0;
	pDigit = z_->longValue.digit;
	p_ = _end;
	while (--p_ >= _start) {
		if ((unsigned char)*p_ == 216
			or (unsigned char)*p_ == 217) { //* kaf // هذه تقوم بتخطي الثمانية العلوية من الحرف العربي
			continue;
		}

		KafIntT k_{};
		if (*p_ == '_') {
			continue;
		}
		k_ = (KafIntT)_kafLongDigitValue_[KAF_CHARMASK(*p_)];
		accum |= (twodigits)k_ << bitsInAccum;
		bitsInAccum += bitsPerChar;
		if (bitsInAccum >= KAFLONG_SHIFT) {
			*pDigit++ = (digit)(accum & KAFLONG_MASK);
			accum >>= KAFLONG_SHIFT;
			bitsInAccum -= KAFLONG_SHIFT;
		}
	}
	if (bitsInAccum) {
		*pDigit++ = (digit)accum;
	}
	while (pDigit - z_->longValue.digit < n_) *pDigit++ = 0;
	*_res = z_;
	return 0;
}


#ifdef WITH_KAFLONG_MODULE
static KafIntT kafLong_intFromString(const char* _start,
	const char* _end, KafLongObject** _res) { // 2629
	//	KafObject* mod = kafImport_importModule("_kaflong");
	//	if (mod == nullptr) {
	//		goto error;
	//	}
	//	KafObject* s = kafUStr_fromStringAndSize(_start, _end - _start);
	//	if (s == nullptr) {
	//		KAF_DECREF(mod);
	//		goto error;
	//	}
	//	KafObject* result = kafObject_callMethod(mod, "int_from_string", "O", s);
	//	KAF_DECREF(s);
	//	KAF_DECREF(mod);
	//	if (result == nullptr) {
	//		goto error;
	//	}
	//	if (!KAFLONG_CHECK(result)) {
	//		KAF_DECREF(result);
	//		kafErr_setString(_kafExcTypeError_,
	//			"_kaflong.int_from_string did not return an KafIntT");
	//		goto error;
	//	}
	//	*_res = (KafLongObject*)result;
	//	return 0;
	//error:
	*_res = nullptr;
	return 0;
}
#endif /* WITH_KAFLONG_MODULE */


static KafIntT long_fromNonBinaryBase(const char* _start,
	const char* _end, KafSizeT _digits, KafIntT _base, KafLongObject** _res) { // 2749
	twodigits c_{};           /* current input character */
	KafSizeT sizeZ{};
	KafIntT i_{};
	KafIntT convwidth{};
	twodigits convmultmax, convmult;
	digit* pz{}, * pzstop{};
	KafLongObject* z_{};
	const char* p_{};

	static double log_base_BASE[37] = { 0.0e0, };
	static KafIntT convwidth_base[37] = { 0, };
	static twodigits convmultmax_base[37] = { 0, };

	if (log_base_BASE[_base] == 0.0) {
		twodigits convmax = _base;
		KafIntT i_ = 1;

		log_base_BASE[_base] = (log((double)_base) /
			log((double)KAFLONG_BASE));
		for (;;) {
			twodigits next = convmax * _base;
			if (next > KAFLONG_BASE) {
				break;
			}
			convmax = next;
			++i_;
		}
		convmultmax_base[_base] = convmax;
		convwidth_base[_base] = i_;
	}

	double fsize_z = (double)_digits * log_base_BASE[_base] + 1.0;
	if (fsize_z > (double)MAX_LONG_DIGITS) {
		/* The same exception as in _kafLong_new(). */
		kafErr_setString(_kafExcOverflowError_,
			"إنشاء عدد صحيح مع تمرير الكثير من الأرقام");
		*_res = nullptr;
		return 0;
	}
	sizeZ = (KafSizeT)fsize_z;
	/* Uncomment next line to test exceedingly rare copy code */
	/* size_z = 1; */
	z_ = _kafLong_new(sizeZ);
	if (z_ == nullptr) {
		*_res = nullptr;
		return 0;
	}
	_kafLong_setSignAndDigitCount(z_, 0, 0);

	/* `convwidth` consecutive input digits are treated as a single
	 * digit in base `convmultmax`.
	 */
	convwidth = convwidth_base[_base];
	convmultmax = convmultmax_base[_base];

	/* Work ;-) */
	p_ = _start;
	while (p_ < _end) {
		if (*p_ == '_') {
			p_++;
			continue;
		}
		/* grab up to convwidth digits from the input string */
		c_ = (digit)_kafLongDigitValue_[KAF_CHARMASK(*p_++)];
		for (i_ = 1; i_ < convwidth and p_ != _end; ++p_) {
			if (*p_ == '_') {
				continue;
			}
			i_++;
			c_ = (twodigits)(c_ * _base +
				(KafIntT)_kafLongDigitValue_[KAF_CHARMASK(*p_)]);
		}

		convmult = convmultmax;
		/* Calculate the shift only if we couldn't get
		 * convwidth digits.
		 */
		if (i_ != convwidth) {
			convmult = _base;
			for (; i_ > 1; --i_) {
				convmult *= _base;
			}
		}

		/* Multiply z by convmult, and add c. */
		pz = z_->longValue.digit;
		pzstop = pz + _kafLong_digitCount(z_);
		for (; pz < pzstop; ++pz) {
			c_ += (twodigits)*pz * convmult;
			*pz = (digit)(c_ & KAFLONG_MASK);
			c_ >>= KAFLONG_SHIFT;
		}
		/* carry off the current end? */
		if (c_) {
			if (_kafLong_digitCount(z_) < sizeZ) {
				*pz = (digit)c_;
				_kafLong_setSignAndDigitCount(z_, 1, _kafLong_digitCount(z_) + 1);
			}
			else {
				KafLongObject* tmp{};
				/* Extremely rare.  Get more space. */
				tmp = _kafLong_new(sizeZ + 1);
				if (tmp == nullptr) {
					KAF_DECREF(z_);
					*_res = nullptr;
					return 0;
				}
				memcpy(tmp->longValue.digit,
					z_->longValue.digit,
					sizeof(digit) * sizeZ);
				KAF_SETREF(z_, tmp);
				z_->longValue.digit[sizeZ] = (digit)c_;
				++sizeZ;
			}
		}
	}
	*_res = z_;
	return 0;
}


static KafIntT long_fromStringBase(const char** _str,
	KafIntT _base, KafLongObject** _res) { // 2902
	const char* start{}, * end{}, * p{};
	char prev = 0;
	KafSizeT digits = 0;
	KafIntT isBinaryBase = (_base & (_base - 1)) == 0;

	/* Here we do four things:
	 *
	 * - Find the `end` of the string.
	 * - Validate the string.
	 * - Count the number of `digits` (rather than underscores)
	 * - Point *str to the end-of-string or first invalid character.
	 */
	start = p = *_str;
	/* Leading underscore not allowed. */
	if (*start == '_') {
		return -1;
	}

	// تخطي الثمانية العلوية من الحرف العربي
	if ((unsigned char)*p == 216 or (unsigned char)*p == 217) ++p; //* kaf

	/* Verify all characters are digits and underscores. */
	while (_kafLongDigitValue_[KAF_CHARMASK(*p)] < _base or *p == '_') {
		if (*p == '_') {
			/* Double underscore not allowed. */
			if (prev == '_') {
				*_str = p - 1;
				return -1;
			}
		}
		else {
			++digits;
		}
		prev = *p;
		++p;

		// تخطي الثمانية العلوية من الحرف العربي
		if ((unsigned char)*p == 216 or (unsigned char)*p == 217) ++p; //* kaf
	}
	/* Trailing underscore not allowed. */
	if (prev == '_') {
		*_str = p - 1;
		return -1;
	}
	*_str = end = p;
	/* Reject empty strings */
	if (start == end) {
		return -1;
	}
	/* Allow only trailing whitespace after `end` */
	while (*p and KAF_ISSPACE(*p)) {
		p++;
	}
	*_str = p;
	if (*p != '\0') {
		return -1;
	}

	/*
	 * Pass a validated string consisting of only valid digits and underscores
	 * to long_from_xxx_base.
	 */
	if (isBinaryBase) {
		/* Use the linear algorithm for binary bases. */
		return long_fromBinaryBase(start, end, digits, _base, _res);
	}
	else {
		/* Limit the size to avoid excessive computation attacks exploiting the
		 * quadratic algorithm. */
		if (digits > KAF_LONG_MAX_STR_DIGITS_THRESHOLD) {
			KafInterpreter* interp = _kafInterpreter_get();
			KafIntT maxStrDigits = interp->longState.maxStrDigits;
			if ((maxStrDigits > 0) and (digits > maxStrDigits)) {
				//kafErr_format(_kafExcValueError_, _MAX_STR_DIGITS_ERROR_FMT_TO_INT,
				//	max_str_digits, digits);
				*_res = nullptr;
				return 0;
			}
		}
	#if WITH_KAFLONG_MODULE
		if (digits > 6000 and _base == 10) {
			/* Switch to kafLong_intFromString() */
			return kafLong_intFromString(start, end, _res);
		}
	#endif
		/* Use the quadratic algorithm for non binary bases. */
		return long_fromNonBinaryBase(start, end, digits, _base, _res);
	}
}



KafObject* kafLong_fromString(const char* _str, char** _pend, KafIntT _base) { // 2995
	KafIntT sign = 1, errorIfNonZero = 0;
	const char* orig_str = _str;
	KafLongObject* z_ = nullptr;
	KafObject* strObj{};
	KafSizeT slen{};

	if ((_base != 0 and _base < 2) or _base > 36) {
		//kafErr_setString(_kafExcValueError_,
		//	"KafIntT() arg 2 must be >= 2 and <= 36");
		return nullptr;
	}
	while (*_str != '\0' and KAF_ISSPACE(*_str)) {
		++_str;
	}
	if (*_str == '+') {
		++_str;
	}
	else if (*_str == '-') {
		++_str;
		sign = -1;
	}
	if (_base == 0) {
		if (_str[0] != '0') {
			_base = 10;
		}
		else if ((_str[1] == "س"[0] and _str[2] == "س"[1])
			or _str[1] == 'x' or _str[1] == 'X') {
			_base = 16;
		}
		else if ((_str[1] == "م"[0] and _str[2] == "م"[1])
			or _str[1] == 'o' or _str[1] == 'O') {
			_base = 8;
		}
		else if ((_str[1] == "ث"[0] and _str[2] == "ث"[1])
			or _str[1] == 'b' or _str[1] == 'B') {
			_base = 2;
		}
		else {
			/* "old" (C-style) octal literal, now invalid.
			   it might still be zero though */
			errorIfNonZero = 1;
			_base = 10;
		}
	}
	if (_str[0] == '0' and
		((_base == 16 and (_str[1] == 'x' or _str[1] == 'X')) or
			(_base == 8  and (_str[1] == 'o' or _str[1] == 'O')) or
			(_base == 2  and (_str[1] == 'b' or _str[1] == 'B')))) {
		_str += 2;
		/* One underscore allowed here. */
		if (*_str == '_') {
			++_str;
		}
	} else if (_str[0] == '0' and
		((_base == 16 and _str[1] == "س"[0] and _str[2] == "س"[1])
			or (_base == 8 and _str[1] == "م"[0] and _str[2] == "م"[1])
			or (_base == 2 and _str[1] == "ث"[0] and _str[2] == "ث"[1]))) {
		_str += 3;
		/* One underscore allowed here. */
		if (*_str == '_') {
			++_str;
		}
	}

	/* long_fromStringBase is the main workhorse here. */
	KafIntT ret_ = long_fromStringBase(&_str, _base, &z_);
	if (ret_ == -1) {
		/* Syntax error. */
		goto onError;
	}
	if (z_ == nullptr) {
		/* Error. exception already set. */
		return nullptr;
	}

	if (errorIfNonZero) {
		/* reset the base to 0, else the exception message
		   doesn't make too much sense */
		_base = 0;
		if (!_kafLong_isZero(z_)) {
			goto onError;
		}
		/* there might still be other problems, therefore base
		   remains zero here for the same reason */
	}

	/* Set sign and normalize */
	if (sign < 0) {
		_kafLong_flipSign(z_);
	}
	long_normalize(z_);
	z_ = maybe_smallLong(z_);

	if (_pend != nullptr) {
		*_pend = (char*)_str;
	}
	return (KafObject*)z_;

onError:
	if (_pend != nullptr) {
		*_pend = (char*)_str;
	}
	KAF_XDECREF(z_);
	slen = strlen(orig_str) < 200 ? strlen(orig_str) : 200;
	strObj = kafUStr_fromStringAndSize(orig_str, slen);
	if (strObj == nullptr) {
		return nullptr;
	}
	kafErr_format(_kafExcValueError_,
		"قيمة غير صحيحة لـ KafIntT() للأساس %d: %.200R",
		_base, strObj);
	KAF_DECREF(strObj);
	return nullptr;
}



KafObject* _kafLong_fromBytes(const char* s, KafSizeT len, KafIntT base) { // 3106
	KafObject* result{}, * strobj{};
	char* end{};

	result = kafLong_fromString(s, &end, base);
	if (end == nullptr || (result != nullptr && end == s + len))
		return result;
	KAF_XDECREF(result);
	strobj = kafBytes_fromStringAndSize(s, KAF_MIN(len, 200));
	if (strobj != nullptr) {
		//kafErr_format(_kafExcValueError_,
		//	"invalid literal for int() with base %d: %.200R",
		//	base, strobj);
		KAF_DECREF(strobj);
	}
	return nullptr;
}



KafObject* kafLong_fromUStrObject(KafObject* u, KafIntT base) { // 3126
	KafObject* result{}, * asciidig{};
	const char* buffer{};
	char* end = nullptr;
	KafSizeT buflen{};

	asciidig = _kafUStr_transformDecimalAndSpaceToASCII(u);
	if (asciidig == nullptr)
		return nullptr;
	/* Simply get a pointer to existing ASCII characters. */
	buffer = kafUStr_asUTF8AndSize(asciidig, &buflen);

	result = kafLong_fromString(buffer, &end, base);
	if (end == nullptr or (result != nullptr and end == buffer + buflen)) {
		KAF_DECREF(asciidig);
		return result;
	}
	KAF_DECREF(asciidig);
	KAF_XDECREF(result);
	//kafErr_format(_kafExcValueError_,
	//	"invalid literal for int() with base %d: %.200R",
	//	base, u);
	return nullptr;
}


/* forward */
static KafLongObject* x_divrem(KafLongObject*, KafLongObject*, KafLongObject**); // 3155
static KafObject* long_long(KafObject*);

static KafIntT long_divrem(KafLongObject* _a, KafLongObject* _b,
	KafLongObject** _pDiv, KafLongObject** _pRem) { // 3163
	KafSizeT sizeA = _kafLong_digitCount(_a), sizeB = _kafLong_digitCount(_b);
	KafLongObject* z_{};

	if (sizeB == 0) {
		//kafErr_setString(_kafExcZeroDivisionError_, "division by zero");
		return -1;
	}
	if (sizeA < sizeB or
		(sizeA == sizeB and
			_a->longValue.digit[sizeA - 1] < _b->longValue.digit[sizeB - 1])) {
		*_pRem = (KafLongObject*)long_long((KafObject*)_a);
		if (*_pRem == nullptr) {
			return -1;
		}
		*_pDiv = (KafLongObject*)_kafLong_getZero();
		return 0;
	}
	if (sizeB == 1) {
		digit rem = 0;
		z_ = divrem1(_a, _b->longValue.digit[0], &rem);
		if (z_ == nullptr)
			return -1;
		*_pRem = (KafLongObject*)kafLong_fromLong((long)rem);
		if (*_pRem == nullptr) {
			KAF_DECREF(z_);
			return -1;
		}
	}
	else {
		z_ = x_divrem(_a, _b, _pRem);
		*_pRem = maybe_smallLong(*_pRem);
		if (z_ == nullptr)
			return -1;
	}
	if ((_kafLong_isNegative(_a)) != (_kafLong_isNegative(_b))) {
		_kafLong_negate(&z_);
		if (z_ == nullptr) {
			KAF_CLEAR(*_pRem);
			return -1;
		}
	}
	if (_kafLong_isNegative(_a) and !_kafLong_isZero(*_pRem)) {
		_kafLong_negate(_pRem);
		if (*_pRem == nullptr) {
			KAF_DECREF(z_);
			KAF_CLEAR(*_pRem);
			return -1;
		}
	}
	*_pDiv = maybe_smallLong(z_);
	return 0;
}

static KafIntT long_rem(KafLongObject* _a, KafLongObject* _b, KafLongObject** _prem) { // 3226
	KafSizeT sizeA = _kafLong_digitCount(_a), sizeB = _kafLong_digitCount(_b);

	if (sizeB == 0) {
		//kafErr_setString(_kafExcZeroDivisionError_,
		//	"division by zero");
		return -1;
	}
	if (sizeA < sizeB or
		(sizeA == sizeB and
			_a->longValue.digit[sizeA - 1] < _b->longValue.digit[sizeB - 1])) {
		/* |a| < |b|. */
		*_prem = (KafLongObject*)long_long((KafObject*)_a);
		return -(*_prem == nullptr);
	}
	if (sizeB == 1) {
		*_prem = rem1(_a, _b->longValue.digit[0]);
		if (*_prem == nullptr)
			return -1;
	}
	else {
		/* Slow path using divrem. */
		KAF_XDECREF(x_divrem(_a, _b, _prem));
		*_prem = maybe_smallLong(*_prem);
		if (*_prem == nullptr)
			return -1;
	}
	/* Set the sign. */
	if (_kafLong_isNegative(_a) and !_kafLong_isZero(*_prem)) {
		_kafLong_negate(_prem);
		if (*_prem == nullptr) {
			KAF_CLEAR(*_prem);
			return -1;
		}
	}
	return 0;
}

static KafLongObject* x_divrem(KafLongObject* _v1,
	KafLongObject* _w1, KafLongObject** _pRem) { // 3270
	KafLongObject* v_{}, * w_{}, * a_{};
	KafSizeT i_{}, k_{}, sizeV{}, sizeW{};
	KafIntT d_{};
	digit wm1_{}, wm2_{}, carry{}, q_{}, r_{}, vTop{}, * v0_{}, * vk_{}, * w0_{}, * ak_{};
	twodigits vv_{};
	sdigit zhi_{};
	stwodigits z_{};

	sizeV = _kafLong_digitCount(_v1);
	sizeW = _kafLong_digitCount(_w1);
	v_ = _kafLong_new(sizeV + 1);
	if (v_ == nullptr) {
		*_pRem = nullptr;
		return nullptr;
	}
	w_ = _kafLong_new(sizeW);
	if (w_ == nullptr) {
		KAF_DECREF(v_);
		*_pRem = nullptr;
		return nullptr;
	}
	d_ = KAFLONG_SHIFT - bit_lengthDigit(_w1->longValue.digit[sizeW - 1]);
	carry = v_lShift(w_->longValue.digit, _w1->longValue.digit, sizeW, d_);
	carry = v_lShift(v_->longValue.digit, _v1->longValue.digit, sizeV, d_);
	if (carry != 0 or v_->longValue.digit[sizeV - 1] >= w_->longValue.digit[sizeW - 1]) {
		v_->longValue.digit[sizeV] = carry;
		sizeV++;
	}

	k_ = sizeV - sizeW;
	a_ = _kafLong_new(k_);
	if (a_ == nullptr) {
		KAF_DECREF(w_);
		KAF_DECREF(v_);
		*_pRem = nullptr;
		return nullptr;
	}
	v0_ = v_->longValue.digit;
	w0_ = w_->longValue.digit;
	wm1_ = w0_[sizeW - 1];
	wm2_ = w0_[sizeW - 2];
	for (vk_ = v0_ + k_, ak_ = a_->longValue.digit + k_; vk_-- > v0_;) {


		//SIGCHECK({
		//		KAF_DECREF(a_);
		//		KAF_DECREF(w_);
		//		KAF_DECREF(v_);
		//		*_pRem = nullptr;
		//		return nullptr;
		//});

		vTop = vk_[sizeW];
		vv_ = ((twodigits)vTop << KAFLONG_SHIFT) | vk_[sizeW - 1];

		q_ = (digit)(vv_ / wm1_);
		r_ = (digit)(vv_ % wm1_);
		while ((twodigits)wm2_ * q_ > (((twodigits)r_ << KAFLONG_SHIFT)
			| vk_[sizeW - 2])) {
			--q_;
			r_ += wm1_;
			if (r_ >= KAFLONG_BASE)
				break;
		}

		zhi_ = 0;
		for (i_ = 0; i_ < sizeW; ++i_) {

			z_ = (sdigit)vk_[i_] + zhi_ -
				(stwodigits)q_ * (stwodigits)w0_[i_];
			vk_[i_] = (digit)z_ & KAFLONG_MASK;
			zhi_ = (sdigit)KAF_ARITHMETIC_RIGHT_SHIFT(stwodigits,
				z_, KAFLONG_SHIFT);
		}

		if ((sdigit)vTop + zhi_ < 0) {
			carry = 0;
			for (i_ = 0; i_ < sizeW; ++i_) {
				carry += vk_[i_] + w0_[i_];
				vk_[i_] = carry & KAFLONG_MASK;
				carry >>= KAFLONG_SHIFT;
			}
			--q_;
		}

		*--ak_ = q_;
	}

	carry = v_rShift(w0_, v0_, sizeW, d_);
	KAF_DECREF(v_);

	*_pRem = long_normalize(w_);
	return long_normalize(a_);
}

// 3408
#if DBL_MANT_DIG == 53
#define EXP2_DBL_MANT_DIG 9007199254740992.0
#else
#define EXP2_DBL_MANT_DIG (ldexp(1.0, DBL_MANT_DIG))
#endif

double _kafLong_frexp(KafLongObject* a, int64_t* e) { // 3414
	KafSizeT aSize{}, shiftDigits{}, xSize{};
	KafIntT shiftBits{};
	int64_t aBits{};
	digit rem{};
	digit xDigits[2 + (DBL_MANT_DIG + 1) / KAFLONG_SHIFT] = { 0, };
	double dx{};
	static const KafIntT halfEvenCorrection[8] = { 0, -1, -2, 1, 0, -1, 2, 1 };

	aSize = _kafLong_digitCount(a);
	if (aSize == 0) {
		*e = 0;
		return 0.0;
	}
	aBits = _kafLong_numBits((KafObject*)a);

	if (aBits <= DBL_MANT_DIG + 2) {
		shiftDigits = (DBL_MANT_DIG + 2 - (KafSizeT)aBits) / KAFLONG_SHIFT;
		shiftBits = (DBL_MANT_DIG + 2 - (KafIntT)aBits) % KAFLONG_SHIFT;
		xSize = shiftDigits;
		rem = v_lShift(xDigits + xSize, a->longValue.digit, aSize,
			shiftBits);
		xSize += aSize;
		xDigits[xSize++] = rem;
	}
	else {
		shiftDigits = (KafSizeT)(aBits - DBL_MANT_DIG - 2) / KAFLONG_SHIFT;
		shiftBits = (KafIntT)(aBits - DBL_MANT_DIG - 2) % KAFLONG_SHIFT;
		rem = v_rShift(xDigits, a->longValue.digit + shiftDigits,
			aSize - shiftDigits, shiftBits);
		xSize = aSize - shiftDigits;
		if (rem)
			xDigits[0] |= 1;
		else
			while (shiftDigits > 0)
				if (a->longValue.digit[--shiftDigits]) {
					xDigits[0] |= 1;
					break;
				}
	}

	/* Round, and convert to double. */
	xDigits[0] += halfEvenCorrection[xDigits[0] & 7];
	dx = xDigits[--xSize];
	while (xSize > 0)
		dx = dx * KAFLONG_BASE + xDigits[--xSize];

	/* Rescale;  make correction if result is 1.0. */
	dx /= 4.0 * EXP2_DBL_MANT_DIG;
	if (dx == 1.0) {
		dx = 0.5;
		aBits += 1;
	}

	*e = aBits;
	return _kafLong_isNegative(a) ? -dx : dx;
}




double kafLong_asDouble(KafObject* _v) { // 3526
	int64_t exponent{};
	double x{};

	if (_v == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return -1.0;
	}
	if (!KAFLONG_CHECK(_v)) {
		kafErr_setString(_kafExcTypeError_, "يتطلب وجود عدد صحيح");
		return -1.0;
	}
	if (kafLong_isCompact((KafLongObject*)_v)) {
		/* Fast path; single digit long (31 bits) will cast safely
		   to double.  This improves performance of FP/long operations
		   by 20%.
		*/
		return (double)MEDIUM_VALUE((KafLongObject*)_v);
	}
	x = _kafLong_frexp((KafLongObject*)_v, &exponent);
	if (exponent > DBL_MAX_EXP) {
		kafErr_setString(_kafExcOverflowError_,
			"العدد الصحيح كبير جداً ولا يمكن تحويله إلى عدد عشري");
		return -1.0;
	}
	return ldexp(x, (KafIntT)exponent);
}

static KafSizeT long_compare(KafLongObject* _a, KafLongObject* _b) { // 3563
	if (_kafLong_bothAreCompact(_a, _b)) {
		return kafLong_compactValue(_a) - kafLong_compactValue(_b);
	}
	KafSizeT sign = _kafLong_signedDigitCount(_a) - _kafLong_signedDigitCount(_b);
	if (sign == 0) {
		KafSizeT i_ = _kafLong_digitCount(_a);
		sdigit diff = 0;
		while (--i_ >= 0) {
			diff = (sdigit)_a->longValue.digit[i_] - (sdigit)_b->longValue.digit[i_];
			if (diff) {
				break;
			}
		}
		sign = _kafLong_isNegative(_a) ? -diff : diff;
	}
	return sign;
}

static KafObject* long_richCompare(KafObject* _self, KafObject* _other, KafIntT _op) { // 3583
	KafSizeT result{};
	CHECK_BINOP(_self, _other);
	if (_self == _other)
		result = 0;
	else
		result = long_compare((KafLongObject*)_self, (KafLongObject*)_other);
	KAF_RETURN_RICHCOMPARE(result, 0, _op);
}

static void long_dealloc(KafObject* _self) { // 3595
	KafLongObject* kafLong = (KafLongObject*)_self;
	if (kafLong and kafLong_isCompact(kafLong)) {
		stwodigits ival = MEDIUM_VALUE(kafLong);
		if (IS_SMALL_INT(ival)) {
			KafLongObject* smallKafLong = (KafLongObject*)get_smallInt((sdigit)ival);
			if (kafLong == smallKafLong) {
				_kaf_setImmortal(_self);
				return;
			}
		}
	}
	KAF_TYPE(_self)->free(_self);
}

static KafHashT long_hash(KafObject* _obj) { // 3616
	KafLongObject* v = (KafLongObject*)_obj;
	KafUHashT x{};
	KafSizeT i{};
	KafIntT sign{};

	if (kafLong_isCompact(v)) {
		x = (KafUHashT)kafLong_compactValue(v);
		if (x == (KafUHashT)-1) {
			x = (KafUHashT)-2;
		}
		return x;
	}
	i = _kafLong_digitCount(v);
	sign = kafLong_nonCompactSign(v);
	x = 0;
	while (--i >= 0) {
		x = ((x << KAFLONG_SHIFT) & KAFHASH_MODULUS) |
			(x >> (KAFHASH_BITS - KAFLONG_SHIFT));
		x += v->longValue.digit[i];
		if (x >= KAFHASH_MODULUS)
			x -= KAFHASH_MODULUS;
	}
	x = x * sign;
	if (x == (KafUHashT)-1) x = (KafUHashT)-2;
	return (KafHashT)x;
}

static KafLongObject* x_add(KafLongObject* _a, KafLongObject* _b) { // 3675
	KafSizeT sizeA = _kafLong_digitCount(_a), sizeB = _kafLong_digitCount(_b);
	KafLongObject* z{};
	KafSizeT i_{};
	digit carry = 0;

	/* Ensure a is the larger of the two: */
	if (sizeA < sizeB) {
		{ KafLongObject* temp = _a; _a = _b; _b = temp; }
		{
			KafSizeT size_temp = sizeA;
			sizeA = sizeB;
			sizeB = size_temp;
		}
	}
	z = _kafLong_new(sizeA + 1);
	if (z == nullptr) return nullptr;
	for (i_ = 0; i_ < sizeB; ++i_) {
		carry += _a->longValue.digit[i_] + _b->longValue.digit[i_];
		z->longValue.digit[i_] = carry & KAFLONG_MASK;
		carry >>= KAFLONG_SHIFT;
	}
	for (; i_ < sizeA; ++i_) {
		carry += _a->longValue.digit[i_];
		z->longValue.digit[i_] = carry & KAFLONG_MASK;
		carry >>= KAFLONG_SHIFT;
	}
	z->longValue.digit[i_] = carry;
	return long_normalize(z);
}

static KafLongObject* x_sub(KafLongObject* _a, KafLongObject* _b) { // 3709
	KafSizeT sizeA = _kafLong_digitCount(_a), sizeB = _kafLong_digitCount(_b);
	KafLongObject* z{};
	KafSizeT i_{};
	KafIntT sign = 1;
	digit borrow = 0;

	/* Ensure a is the larger of the two: */
	if (sizeA < sizeB) {
		sign = -1;
		{ KafLongObject* temp = _a; _a = _b; _b = temp; }
		{
			KafSizeT size_temp = sizeA;
			sizeA = sizeB;
			sizeB = size_temp;
		}
	}
	else if (sizeA == sizeB) {
		/* Find highest digit where a and b differ: */
		i_ = sizeA;
		while (--i_ >= 0 and _a->longValue.digit[i_] == _b->longValue.digit[i_])
			;
		if (i_ < 0)
			return (KafLongObject*)kafLong_fromLong(0);
		if (_a->longValue.digit[i_] < _b->longValue.digit[i_]) {
			sign = -1;
			{ KafLongObject* temp = _a; _a = _b; _b = temp; }
		}
		sizeA = sizeB = i_ + 1;
	}
	z = _kafLong_new(sizeA);
	if (z == nullptr) return nullptr;
	for (i_ = 0; i_ < sizeB; ++i_) {
		/* The following assumes unsigned arithmetic
		   works module 2**N for some N>KAFLONG_SHIFT. */
		borrow = _a->longValue.digit[i_] - _b->longValue.digit[i_] - borrow;
		z->longValue.digit[i_] = borrow & KAFLONG_MASK;
		borrow >>= KAFLONG_SHIFT;
		borrow &= 1; /* Keep only one sign bit */
	}
	for (; i_ < sizeA; ++i_) {
		borrow = _a->longValue.digit[i_] - borrow;
		z->longValue.digit[i_] = borrow & KAFLONG_MASK;
		borrow >>= KAFLONG_SHIFT;
		borrow &= 1; /* Keep only one sign bit */
	}
	if (sign < 0) {
		_kafLong_flipSign(z);
	}
	return maybe_smallLong(long_normalize(z));
}


static KafLongObject* long_add(KafLongObject* _a, KafLongObject* _b) { // 3763
	if (_kafLong_bothAreCompact(_a, _b)) {
		stwodigits z = MEDIUM_VALUE(_a) + MEDIUM_VALUE(_b);
		return _kafLong_fromSTwoDigits(z);
	}

	KafLongObject* z{};
	if (_kafLong_isNegative(_a)) {
		if (_kafLong_isNegative(_b)) {
			z = x_add(_a, _b);
			if (z != nullptr) {
				/* x_add received at least one multiple-digit KafIntT,
				   and thus z must be a multiple-digit KafIntT.
				   That also means z is not an element of
				   small_ints, so negating it in-place is safe. */
				_kafLong_flipSign(z);
			}
		}
		else
			z = x_sub(_b, _a);
	}
	else {
		if (_kafLong_isNegative(_b))
			z = x_sub(_a, _b);
		else
			z = x_add(_a, _b);
	}
	return z;
}

KafObject* _kafLong_add(KafLongObject* _a, KafLongObject* _b) { // 3782
	return (KafObject*)long_add(_a, _b);
}

static KafObject* long_addMethod(KafObject* _a, KafObject* _b) { // 3795
	CHECK_BINOP(_a, _b);
	return (KafObject*)long_add((KafLongObject*)_a, (KafLongObject*)_b);
}

static KafLongObject* long_sub(KafLongObject* _a, KafLongObject* _b) { // 3802
	if (_kafLong_bothAreCompact(_a, _b)) {
		return _kafLong_fromSTwoDigits(MEDIUM_VALUE(_a) - MEDIUM_VALUE(_b));
	}

	KafLongObject* z_{};
	if (_kafLong_isNegative(_a)) {
		if (_kafLong_isNegative(_b)) {
			z_ = x_sub(_b, _a);
		}
		else {
			z_ = x_add(_a, _b);
			if (z_ != nullptr) {
				_kafLong_flipSign(z_);
			}
		}
	}
	else {
		if (_kafLong_isNegative(_b))
			z_ = x_add(_a, _b);
		else
			z_ = x_sub(_a, _b);
	}
	return z_;
}

static KafObject* long_subMethod(KafObject* _a, KafObject* _b) { // 3832
	CHECK_BINOP(_a, _b);
	return (KafObject*)long_sub((KafLongObject*)_a, (KafLongObject*)_b);
}


KafObject* _kafLong_subtract(KafLongObject* _a, KafLongObject* _b) { // 3858
	return (KafObject*)long_sub(_a, _b);
}

static KafLongObject* x_mul(KafLongObject* a, KafLongObject* b) { // 3842
	KafLongObject* z{};
	KafSizeT sizeA = _kafLong_digitCount(a);
	KafSizeT sizeB = _kafLong_digitCount(b);
	KafSizeT i_{};

	z = _kafLong_new(sizeA + sizeB);
	if (z == nullptr) return nullptr;

	memset(z->longValue.digit, 0, _kafLong_digitCount(z) * sizeof(digit));
	if (a == b) {

		digit* paend = a->longValue.digit + sizeA;
		for (i_ = 0; i_ < sizeA; ++i_) {
			twodigits carry{};
			twodigits f = a->longValue.digit[i_];
			digit* pz = z->longValue.digit + (i_ << 1);
			digit* pa = a->longValue.digit + i_ + 1;

			//SIGCHECK({
			//	KAF_DECREF(z);
			//	return nullptr;
			//});

			carry = *pz + f * f;
			*pz++ = (digit)(carry & KAFLONG_MASK);
			carry >>= KAFLONG_SHIFT;
			f <<= 1;
			while (pa < paend) {
				carry += *pz + *pa++ * f;
				*pz++ = (digit)(carry & KAFLONG_MASK);
				carry >>= KAFLONG_SHIFT;
			}
			if (carry) {
				carry += *pz;
				*pz = (digit)(carry & KAFLONG_MASK);
				carry >>= KAFLONG_SHIFT;
				if (carry) {

					pz[1] = (digit)carry;
				}
			}
		}
	}
	else {      /* a is not the same as b -- gradeschool KafIntT mult */
		for (i_ = 0; i_ < sizeA; ++i_) {
			twodigits carry = 0;
			twodigits f = a->longValue.digit[i_];
			digit* pz = z->longValue.digit + i_;
			digit* pb = b->longValue.digit;
			digit* pbend = b->longValue.digit + sizeB;

			//SIGCHECK({
			//		KAF_DECREF(z);
			//		return nullptr;
			//	});

			while (pb < pbend) {
				carry += *pz + *pb++ * f;
				*pz++ = (digit)(carry & KAFLONG_MASK);
				carry >>= KAFLONG_SHIFT;
			}
			if (carry)
				*pz += (digit)(carry & KAFLONG_MASK);
		}
	}
	return long_normalize(z);
}


static KafIntT kMul_split(KafLongObject* _n, KafSizeT _size,
	KafLongObject** _high, KafLongObject** _low) { // 3946
	KafLongObject* hi{}, * lo{};
	KafSizeT sizeLo{}, sizeHi{};
	const KafSizeT size_n = _kafLong_digitCount(_n);

	sizeLo = KAF_MIN(size_n, _size);
	sizeHi = size_n - sizeLo;

	if ((hi = _kafLong_new(sizeHi)) == nullptr)
		return -1;
	if ((lo = _kafLong_new(sizeLo)) == nullptr) {
		KAF_DECREF(hi);
		return -1;
	}

	memcpy(lo->longValue.digit, _n->longValue.digit, sizeLo * sizeof(digit));
	memcpy(hi->longValue.digit, _n->longValue.digit + sizeLo, sizeHi * sizeof(digit));

	*_high = long_normalize(hi);
	*_low = long_normalize(lo);
	return 0;
}

static KafLongObject* kLopsided_mul(KafLongObject*, KafLongObject*); // 3974

static KafLongObject* k_mul(KafLongObject* _a, KafLongObject* _b) { // 3981
	KafSizeT aSize = _kafLong_digitCount(_a);
	KafSizeT bSize = _kafLong_digitCount(_b);
	KafLongObject* ah_ = nullptr;
	KafLongObject* al_ = nullptr;
	KafLongObject* bh_ = nullptr;
	KafLongObject* bl_ = nullptr;
	KafLongObject* ret_ = nullptr;
	KafLongObject* t1_{}, * t2_{}, * t3_{};
	KafSizeT shift{};
	KafSizeT i_{};


	if (aSize > bSize) {
		t1_ = _a;
		_a = _b;
		_b = t1_;

		i_ = aSize;
		aSize = bSize;
		bSize = i_;
	}

	i_ = _a == _b ? KARATSUBA_SQUARE_CUTOFF : KARATSUBA_CUTOFF;
	if (aSize <= i_) {
		if (aSize == 0)
			return (KafLongObject*)kafLong_fromLong(0);
		else
			return x_mul(_a, _b);
	}

	if (2 * aSize <= bSize)
		return kLopsided_mul(_a, _b);

	shift = bSize >> 1;
	if (kMul_split(_a, shift, &ah_, &al_) < 0) goto fail;

	if (_a == _b) {
		bh_ = (KafLongObject*)KAF_NEWREF(ah_);
		bl_ = (KafLongObject*)KAF_NEWREF(al_);
	}
	else if (kMul_split(_b, shift, &bh_, &bl_) < 0) goto fail;

	ret_ = _kafLong_new(aSize + bSize);
	if (ret_ == nullptr) goto fail;

	if ((t1_ = k_mul(ah_, bh_)) == nullptr) goto fail;
	memcpy(ret_->longValue.digit + 2 * shift, t1_->longValue.digit,
		_kafLong_digitCount(t1_) * sizeof(digit));

	/* Zero-out the digits higher than the ah_*bh_ copy. */
	i_ = _kafLong_digitCount(ret_) - 2 * shift - _kafLong_digitCount(t1_);
	if (i_)
		memset(ret_->longValue.digit + 2 * shift + _kafLong_digitCount(t1_), 0,
			i_ * sizeof(digit));

	if ((t2_ = k_mul(al_, bl_)) == nullptr) {
		KAF_DECREF(t1_);
		goto fail;
	}
	memcpy(ret_->longValue.digit, t2_->longValue.digit, _kafLong_digitCount(t2_) * sizeof(digit));

	i_ = 2 * shift - _kafLong_digitCount(t2_);          /* number of uninitialized digits */
	if (i_)
		memset(ret_->longValue.digit + _kafLong_digitCount(t2_), 0, i_ * sizeof(digit));

	i_ = _kafLong_digitCount(ret_) - shift;  /* # digits after shift */
	(void)v_isub(ret_->longValue.digit + shift, i_, t2_->longValue.digit, _kafLong_digitCount(t2_));
	_kaf_decrefInt(t2_);

	(void)v_isub(ret_->longValue.digit + shift, i_, t1_->longValue.digit, _kafLong_digitCount(t1_));
	_kaf_decrefInt(t1_);

	/* 6. t3_ <- (ah_+al_)(bh_+bl_), and add into result. */
	if ((t1_ = x_add(ah_, al_)) == nullptr) goto fail;
	_kaf_decrefInt(ah_);
	_kaf_decrefInt(al_);
	ah_ = al_ = nullptr;

	if (_a == _b) {
		t2_ = (KafLongObject*)KAF_NEWREF(t1_);
	}
	else if ((t2_ = x_add(bh_, bl_)) == nullptr) {
		KAF_DECREF(t1_);
		goto fail;
	}
	_kaf_decrefInt(bh_);
	_kaf_decrefInt(bl_);
	bh_ = bl_ = nullptr;

	t3_ = k_mul(t1_, t2_);
	_kaf_decrefInt(t1_);
	_kaf_decrefInt(t2_);
	if (t3_ == nullptr) goto fail;
	(void)v_iadd(ret_->longValue.digit + shift, i_, t3_->longValue.digit, _kafLong_digitCount(t3_));
	_kaf_decrefInt(t3_);

	return long_normalize(ret_);

fail:
	KAF_XDECREF(ret_);
	KAF_XDECREF(ah_);
	KAF_XDECREF(al_);
	KAF_XDECREF(bh_);
	KAF_XDECREF(bl_);
	return nullptr;
}


static KafLongObject* kLopsided_mul(KafLongObject* _a, KafLongObject* _b) { // 4198
	const KafSizeT asize = _kafLong_digitCount(_a);
	KafSizeT bsize = _kafLong_digitCount(_b);
	KafSizeT nbdone{};          /* # of b digits already multiplied */
	KafLongObject* ret{};
	KafLongObject* bslice = nullptr;

	/* Allocate result space, and zero it out. */
	ret = _kafLong_new(asize + bsize);
	if (ret == nullptr) return nullptr;
	memset(ret->longValue.digit, 0, _kafLong_digitCount(ret) * sizeof(digit));

	/* Successive slices of b are copied into bslice. */
	bslice = _kafLong_new(asize);
	if (bslice == nullptr) goto fail;

	nbdone = 0;
	while (bsize > 0) {
		KafLongObject* product{};
		const KafSizeT nbtouse = KAF_MIN(bsize, asize);

		/* Multiply the next slice of b by a. */
		memcpy(bslice->longValue.digit, _b->longValue.digit + nbdone,
			nbtouse * sizeof(digit));
		_kafLong_setSignAndDigitCount(bslice, 1, nbtouse);
		product = k_mul(_a, bslice);
		if (product == nullptr) goto fail;

		/* Add into result. */
		(void)v_iadd(ret->longValue.digit + nbdone, _kafLong_digitCount(ret) - nbdone,
			product->longValue.digit, _kafLong_digitCount(product));
		_kaf_decrefInt(product);

		bsize -= nbtouse;
		nbdone += nbtouse;
	}

	_kaf_decrefInt(bslice);
	return long_normalize(ret);

fail:
	KAF_DECREF(ret);
	KAF_XDECREF(bslice);
	return nullptr;
}


static KafLongObject* long_mul(KafLongObject* _a, KafLongObject* _b) { // 4254
	if (_kafLong_bothAreCompact(_a, _b)) {
		stwodigits v_ = MEDIUM_VALUE(_a) * MEDIUM_VALUE(_b);
		return _kafLong_fromSTwoDigits(v_);
	}

	KafLongObject* z_ = k_mul(_a, _b);
	if (!_kafLong_sameSign(_a, _b) and z_) {
		_kafLong_negate(&z_);
		if (z_ == nullptr)
			return nullptr;
	}
	return z_;
}

KafObject* _kafLong_multiply(KafLongObject* _a, KafLongObject* _b) { // 4272
	return (KafObject*)long_mul(_a, _b);
}

static KafObject* long_mulMethod(KafObject* _a, KafObject* _b) { // 4275
	CHECK_BINOP(_a, _b);
	return (KafObject*)long_mul((KafLongObject*)_a, (KafLongObject*)_b);
}


static KafObject* fast_mod(KafLongObject* _a, KafLongObject* _b) { // 4282
	sdigit left = _a->longValue.digit[0];
	sdigit right = _b->longValue.digit[0];
	sdigit mod_{};

	sdigit sign = _kafLong_compactSign(_b);
	if (_kafLong_sameSign(_a, _b)) {
		mod_ = left % right;
	}
	else {
		/* Either 'a' or 'b' is negative. */
		mod_ = right - 1 - (left - 1) % right;
	}

	return kafLong_fromLong(mod_ * sign);
}

static KafObject* fast_floorDiv(KafLongObject* _a, KafLongObject* _b) { // 4305
	sdigit left = _a->longValue.digit[0];
	sdigit right = _b->longValue.digit[0];
	sdigit div_{};

	if (_kafLong_sameSign(_a, _b)) {
		div_ = left / right;
	}
	else {
		div_ = -1 - (left - 1) / right;
	}

	return kafLong_fromLong(div_);
}

#ifdef WITH_KAFLONG_MODULE
static KafIntT kafLong_intDivmod(KafLongObject* _v, KafLongObject* _w,
	KafLongObject** _pdiv, KafLongObject** _pmod) { // 4325
	//KafObject* mod = kafImport_importModule("_kaflong");
	//if (mod == nullptr) {
	//	return -1;
	//}
	//KafObject* result = kafObject_callMethod(mod, "int_divmod", "OO", _v, _w);
	//KAF_DECREF(mod);
	//if (result == nullptr) {
	//	return -1;
	//}
	//if (!KAFTUPLE_CHECK(result)) {
	//	KAF_DECREF(result);
	//	kafErr_setString(_kafExcValueError_,
	//		"tuple is required from int_divmod()");
	//	return -1;
	//}
	//KafObject* q = KAFTUPLE_GET_ITEM(result, 0);
	//KafObject* r = KAFTUPLE_GET_ITEM(result, 1);
	//if (!KAFLONG_CHECK(q) or !KAFLONG_CHECK(r)) {
	//	KAF_DECREF(result);
	//	kafErr_setString(_kafExcValueError_,
	//		"tuple of KafIntT is required from int_divmod()");
	//	return -1;
	//}
	//if (_pdiv != nullptr) {
	//	*_pdiv = (KafLongObject*)KAF_NEWREF(q);
	//}
	//if (_pmod != nullptr) {
	//	*_pmod = (KafLongObject*)KAF_NEWREF(r);
	//}
	//KAF_DECREF(result);
	//return 0;

	return -1; //* kaf
}
#endif /* WITH_KAFLONG_MODULE */

static KafIntT l_divmod(KafLongObject* _v, KafLongObject* _w,
	KafLongObject** _pDiv, KafLongObject** _pMod) { // 4387
	KafLongObject* div_{}, * mod_{};

	if (_kafLong_digitCount(_v) == 1 and _kafLong_digitCount(_w) == 1) {
		div_ = nullptr;
		if (_pDiv != nullptr) {
			div_ = (KafLongObject*)fast_floorDiv(_v, _w);
			if (div_ == nullptr) {
				return -1;
			}
		}
		if (_pMod != nullptr) {
			mod_ = (KafLongObject*)fast_mod(_v, _w);
			if (mod_ == nullptr) {
				KAF_XDECREF(div_);
				return -1;
			}
			*_pMod = mod_;
		}
		if (_pDiv != nullptr) {
			*_pDiv = div_;
		}
		return 0;
	}
#if WITH_KAFLONG_MODULE
	KafSizeT sizeV = _kafLong_digitCount(_v); /* digits in numerator */
	KafSizeT sizeW = _kafLong_digitCount(_w); /* digits in denominator */
	if (sizeW > 300 and (sizeV - sizeW) > 150) {
		return kafLong_intDivmod(_v, _w, _pDiv, _pMod);
	}
#endif
	if (long_divrem(_v, _w, &div_, &mod_) < 0)
		return -1;
	if ((_kafLong_isNegative(mod_) and _kafLong_isPositive(_w)) or
		(_kafLong_isPositive(mod_) and _kafLong_isNegative(_w))) {
		KafLongObject* temp{};
		temp = long_add(mod_, _w);
		KAF_SETREF(mod_, temp);
		if (mod_ == nullptr) {
			KAF_DECREF(div_);
			return -1;
		}
		temp = long_sub(div_, (KafLongObject*)_kafLong_getOne());
		if (temp == nullptr) {
			KAF_DECREF(mod_);
			KAF_DECREF(div_);
			return -1;
		}
		KAF_SETREF(div_, temp);
	}
	if (_pDiv != nullptr)
		*_pDiv = div_;
	else
		KAF_DECREF(div_);

	if (_pMod != nullptr)
		*_pMod = mod_;
	else
		KAF_DECREF(mod_);

	return 0;
}

static KafIntT l_mod(KafLongObject* _v, KafLongObject* _w, KafLongObject** _pmod) { // 4464
	KafLongObject* mod_{};

	if (_kafLong_digitCount(_v) == 1 and _kafLong_digitCount(_w) == 1) {
		/* Fast path for single-digit longs */
		*_pmod = (KafLongObject*)fast_mod(_v, _w);
		return -(*_pmod == nullptr);
	}
	if (long_rem(_v, _w, &mod_) < 0)
		return -1;
	if ((_kafLong_isNegative(mod_) and _kafLong_isPositive(_w)) or
		(_kafLong_isPositive(mod_) and _kafLong_isNegative(_w))) {
		KafLongObject* temp{};
		temp = long_add(mod_, _w);
		KAF_SETREF(mod_, temp);
		if (mod_ == nullptr) return -1;
	}
	*_pmod = mod_;

	return 0;
}

static KafObject* long_div(KafObject* _a, KafObject* _b) { // 4490
	KafLongObject* div_{};

	CHECK_BINOP(_a, _b);

	if (_kafLong_digitCount((KafLongObject*)_a) == 1
		and _kafLong_digitCount((KafLongObject*)_b) == 1) {
		return fast_floorDiv((KafLongObject*)_a, (KafLongObject*)_b);
	}

	if (l_divmod((KafLongObject*)_a, (KafLongObject*)_b, &div_, nullptr) < 0) div_ = nullptr;
	return (KafObject*)div_;
}

#define MANT_DIG_DIGITS (DBL_MANT_DIG / KAFLONG_SHIFT) // 4508
#define MANT_DIG_BITS (DBL_MANT_DIG % KAFLONG_SHIFT) // 4509


static KafObject* long_trueDivide(KafObject* _v, KafObject* _w) { // 4512
	KafLongObject* a_{}, * b_{}, * x_{};
	KafSizeT aSize{}, bSize{}, shift{}, extraBits{}, diff{}, xSize{}, xBits{};
	digit mask{}, low_{};
	KafIntT inexact{}, negate{}, aIsSmall{}, bIsSmall{};
	double dx_{}, result{};

	CHECK_BINOP(_v, _w);
	a_ = (KafLongObject*)_v;
	b_ = (KafLongObject*)_w;
	aSize = _kafLong_digitCount(a_);
	bSize = _kafLong_digitCount(b_);
	negate = (_kafLong_isNegative(a_)) != (_kafLong_isNegative(b_));
	if (bSize == 0) {
		//kafErr_setString(_kafExcZeroDivisionError_,
			//"division by zero");
		goto error;
	}
	if (aSize == 0)
		goto underflow_or_zero;

	aIsSmall = aSize <= MANT_DIG_DIGITS or
		(aSize == MANT_DIG_DIGITS + 1 and
			a_->longValue.digit[MANT_DIG_DIGITS] >> MANT_DIG_BITS == 0);
	bIsSmall = bSize <= MANT_DIG_DIGITS or
		(bSize == MANT_DIG_DIGITS + 1 and
			b_->longValue.digit[MANT_DIG_DIGITS] >> MANT_DIG_BITS == 0);
	if (aIsSmall and bIsSmall) {
		double da_{}, db_{};
		da_ = a_->longValue.digit[--aSize];
		while (aSize > 0)
			da_ = da_ * KAFLONG_BASE + a_->longValue.digit[--aSize];
		db_ = b_->longValue.digit[--bSize];
		while (bSize > 0)
			db_ = db_ * KAFLONG_BASE + b_->longValue.digit[--bSize];
		result = da_ / db_;
		goto success;
	}

	diff = aSize - bSize;
	if (diff > KAF_SIZET_MAX / KAFLONG_SHIFT - 1)
		goto overflow;
	else if (diff < 1 - KAF_SIZET_MAX / KAFLONG_SHIFT)
		goto underflow_or_zero;
	diff = diff * KAFLONG_SHIFT + bit_lengthDigit(a_->longValue.digit[aSize - 1]) -
		bit_lengthDigit(b_->longValue.digit[bSize - 1]);
	if (diff > DBL_MAX_EXP)
		goto overflow;
	else if (diff < DBL_MIN_EXP - DBL_MANT_DIG - 1)
		goto underflow_or_zero;

	shift = KAF_MAX(diff, DBL_MIN_EXP) - DBL_MANT_DIG - 2;

	inexact = 0;

	if (shift <= 0) {
		KafSizeT i_{}, shiftDigits = -shift / KAFLONG_SHIFT;
		digit rem_{};
		if (aSize >= KAF_SIZET_MAX - 1 - shiftDigits) {

			kafErr_setString(_kafExcOverflowError_,
				"التجاوز المتوسط أثناء القسمة");
			goto error;
		}
		x_ = _kafLong_new(aSize + shiftDigits + 1);
		if (x_ == nullptr)
			goto error;
		for (i_ = 0; i_ < shiftDigits; i_++)
			x_->longValue.digit[i_] = 0;
		rem_ = v_lShift(x_->longValue.digit + shiftDigits, a_->longValue.digit,
			aSize, -shift % KAFLONG_SHIFT);
		x_->longValue.digit[aSize + shiftDigits] = rem_;
	}
	else {
		KafSizeT shiftDigits = shift / KAFLONG_SHIFT;
		digit rem_{};
		x_ = _kafLong_new(aSize - shiftDigits);
		if (x_ == nullptr)
			goto error;
		rem_ = v_rShift(x_->longValue.digit, a_->longValue.digit + shiftDigits,
			aSize - shiftDigits, shift % KAFLONG_SHIFT);
		if (rem_)
			inexact = 1;
		while (!inexact and shiftDigits > 0)
			if (a_->longValue.digit[--shiftDigits])
				inexact = 1;
	}
	long_normalize(x_);
	xSize = _kafLong_signedDigitCount(x_);

	if (bSize == 1) {
		digit rem_ = inplace_divrem1(x_->longValue.digit, x_->longValue.digit, xSize,
			b_->longValue.digit[0]);
		long_normalize(x_);
		if (rem_)
			inexact = 1;
	}
	else {
		KafLongObject* div_{}, * rem_{};
		div_ = x_divrem(x_, b_, &rem_);
		KAF_SETREF(x_, div_);
		if (x_ == nullptr)
			goto error;
		if (!_kafLong_isZero(rem_))
			inexact = 1;
		KAF_DECREF(rem_);
	}
	xSize = _kafLong_digitCount(x_);
	xBits = (xSize - 1) * KAFLONG_SHIFT + bit_lengthDigit(x_->longValue.digit[xSize - 1]);

	extraBits = KAF_MAX(xBits, DBL_MIN_EXP - shift) - DBL_MANT_DIG;

	mask = (digit)1 << (extraBits - 1);
	low_ = x_->longValue.digit[0] | inexact;
	if ((low_ & mask) and (low_ & (3U * mask - 1U)))
		low_ += mask;
	x_->longValue.digit[0] = low_ & ~(2U * mask - 1U);

	dx_ = x_->longValue.digit[--xSize];
	while (xSize > 0)
		dx_ = dx_ * KAFLONG_BASE + x_->longValue.digit[--xSize];
	KAF_DECREF(x_);

	if (shift + xBits >= DBL_MAX_EXP and
		(shift + xBits > DBL_MAX_EXP or dx_ == ldexp(1.0, (KafIntT)xBits)))
		goto overflow;
	result = ldexp(dx_, (KafIntT)shift);

success:
	return kafFloat_fromDouble(negate ? -result : result);

underflow_or_zero:
	return kafFloat_fromDouble(negate ? -0.0 : 0.0);

overflow:
	kafErr_setString(_kafExcOverflowError_,
		"نتيجة قسمة عدد صحيح أكبر بكثير من القيمة التي يمكن أن يخزنها عدد عشري");
error:
	return nullptr;
}

static KafObject* long_mod(KafObject* _a, KafObject* _b) { // 4768
	KafLongObject* mod_{};

	CHECK_BINOP(_a, _b);

	if (l_mod((KafLongObject*)_a, (KafLongObject*)_b, &mod_) < 0) mod_ = nullptr;
	return (KafObject*)mod_;
}

static KafObject* long_divmod(KafObject* _a, KafObject* _b) { // 4781
	KafLongObject* div_{}, * mod_{};
	KafObject* z_{};

	CHECK_BINOP(_a, _b);

	if (l_divmod((KafLongObject*)_a, (KafLongObject*)_b, &div_, &mod_) < 0) {
		return nullptr;
	}
	z_ = kafTuple_new(2);
	if (z_ != nullptr) {
		KAFTUPLE_SET_ITEM(z_, 0, (KafObject*)div_);
		KAFTUPLE_SET_ITEM(z_, 1, (KafObject*)mod_);
	}
	else {
		KAF_DECREF(div_);
		KAF_DECREF(mod_);
	}
	return z_;
}

static KafLongObject* long_invmod(KafLongObject* _a, KafLongObject* _n) { // 4825

	KAF_INCREF(_a);
	KafLongObject* b = (KafLongObject*)KAF_NEWREF(_kafLong_getOne());
	KafLongObject* c = (KafLongObject*)KAF_NEWREF(_kafLong_getZero());
	KAF_INCREF(_n);

	while (!_kafLong_isZero(_n)) {
		KafLongObject* q_{}, * r_{}, * s_{}, * t_{};

		if (l_divmod(_a, _n, &q_, &r_) == -1) {
			goto Error;
		}
		KAF_SETREF(_a, _n);
		_n = r_;
		t_ = (KafLongObject*)long_mul(q_, c);
		KAF_DECREF(q_);
		if (t_ == nullptr) {
			goto Error;
		}
		s_ = long_sub(b, t_);
		KAF_DECREF(t_);
		if (s_ == nullptr) {
			goto Error;
		}
		KAF_SETREF(b, c);
		c = s_;
	}

	KAF_DECREF(c);
	KAF_DECREF(_n);
	if (long_compare(_a, (KafLongObject*)_kafLong_getOne())) {
		KAF_DECREF(_a);
		KAF_DECREF(b);
		//kafErr_setString(_kafExcValueError_,
			//"base is not invertible for the given modulus");
		return nullptr;
	}
	else {
		KAF_DECREF(_a);
		return b;
	}

Error:
	KAF_DECREF(_a);
	KAF_DECREF(b);
	KAF_DECREF(c);
	KAF_DECREF(_n);
	return nullptr;
}

static KafObject* long_pow(KafObject* _v, KafObject* _w, KafObject* _x) { // 4895
	KafLongObject* a_{}, * b_{}, * c_{};
	KafIntT negativeOutput = 0;

	KafLongObject* z_ = nullptr;
	KafSizeT i_{}, j_{};
	KafLongObject* temp = nullptr;
	KafLongObject* a2_ = nullptr;

	KafLongObject* table[EXP_TABLE_LEN];
	KafSizeT numTableEntries = 0;

	digit bi_{};
	digit bit_{};

	CHECK_BINOP(_v, _w);
	a_ = (KafLongObject*)KAF_NEWREF(_v);
	b_ = (KafLongObject*)KAF_NEWREF(_w);
	if (KAFLONG_CHECK(_x)) {
		c_ = (KafLongObject*)KAF_NEWREF(_x);
	}
	else if (_x == KAF_NONE)
		c_ = nullptr;
	else {
		KAF_DECREF(a_);
		KAF_DECREF(b_);
		return KAF_NOTIMPLEMENTED;
	}

	if (_kafLong_isNegative(b_) and c_ == nullptr) {
		KAF_DECREF(a_);
		KAF_DECREF(b_);
		return _kafFloatType_.asNumber->power(_v, _w, _x);
	}

	if (c_) {

		if (_kafLong_isZero(c_)) {
			//_kafErr_setString(_kafExcValueError_,
				//"pow() 3rd argument cannot be 0");
			goto error;
		}

		if (_kafLong_isNegative(c_)) {
			negativeOutput = 1;
			temp = (KafLongObject*)_kafLong_copy(c_);
			if (temp == nullptr)
				goto error;
			KAF_SETREF(c_, temp);
			temp = nullptr;
			_kafLong_negate(&c_);
			if (c_ == nullptr)
				goto error;
		}
		if (_kafLong_isNonNegativeCompact(c_) and (c_->longValue.digit[0] == 1)) {
			z_ = (KafLongObject*)kafLong_fromLong(0L);
			goto done;
		}

		if (_kafLong_isNegative(b_)) {
			temp = (KafLongObject*)_kafLong_copy(b_);
			if (temp == nullptr)
				goto error;
			KAF_SETREF(b_, temp);
			temp = nullptr;
			_kafLong_negate(&b_);
			if (b_ == nullptr)
				goto error;

			temp = long_invmod(a_, c_);
			if (temp == nullptr)
				goto error;
			KAF_SETREF(a_, temp);
			temp = nullptr;
		}
		if (_kafLong_isNegative(a_) or _kafLong_digitCount(a_) > _kafLong_digitCount(c_)) {
			if (l_mod(a_, c_, &temp) < 0)
				goto error;
			KAF_SETREF(a_, temp);
			temp = nullptr;
		}
	}

	z_ = (KafLongObject*)kafLong_fromLong(1L);
	if (z_ == nullptr)
		goto error;


#define REDUCE(_x)                                       \
    do {                                                \
        if (c_ != nullptr) {                                \
            if (l_mod(_x, c_, &temp) < 0)                 \
                goto error;                             \
            KAF_XDECREF(_x);                              \
            _x = temp;                                   \
            temp = nullptr;                                \
        }                                               \
    } while(0)

#define MULT(_x, _y, _result)                      \
    do {                                        \
        temp = (KafLongObject *)long_mul(_x, _y);  \
        if (temp == nullptr)                       \
            goto error;                         \
        KAF_XDECREF(_result);                     \
        _result = temp;                          \
        temp = nullptr;                            \
        REDUCE(_result);                         \
    } while(0)

	i_ = _kafLong_signedDigitCount(b_);
	bi_ = i_ ? b_->longValue.digit[i_ - 1] : 0;
	if (i_ <= 1 and bi_ <= 3) {
		if (bi_ >= 2) {
			MULT(a_, a_, z_);
			if (bi_ == 3) {
				MULT(z_, a_, z_);
			}
		}
		else if (bi_ == 1) {

			MULT(a_, z_, z_);
		}
	}
	else if (i_ <= HUGE_EXP_CUTOFF / KAFLONG_SHIFT) {
		KAF_SETREF(z_, (KafLongObject*)KAF_NEWREF(a_));
		for (bit_ = 2; ; bit_ <<= 1) {
			if (bit_ > bi_) {
				bit_ >>= 1;
				break;
			}
		}
		for (--i_, bit_ >>= 1;;) {
			for (; bit_ != 0; bit_ >>= 1) {
				MULT(z_, z_, z_);
				if (bi_ & bit_) {
					MULT(z_, a_, z_);
				}
			}
			if (--i_ < 0) {
				break;
			}
			bi_ = b_->longValue.digit[i_];
			bit_ = (digit)1 << (KAFLONG_SHIFT - 1);
		}
	}
	else {

		table[0] = (KafLongObject*)KAF_NEWREF(a_);
		numTableEntries = 1;
		MULT(a_, a_, a2_);
		for (i_ = 1; i_ < EXP_TABLE_LEN; ++i_) {
			table[i_] = nullptr;
			MULT(table[i_ - 1], a2_, table[i_]);
			++numTableEntries;
		}
		KAF_CLEAR(a2_);

		KafIntT pending = 0, bLen = 0;
	#define ABSORB_PENDING  do { \
            KafIntT ntz_ = 0;  \
            while ((pending & 1) == 0) { \
                ++ntz_; \
                pending >>= 1; \
            } \
            bLen -= ntz_; \
            do { \
                MULT(z_, z_, z_); \
            } while (--bLen); \
            MULT(z_, table[pending >> 1], z_); \
            while (ntz_-- > 0) \
                MULT(z_, z_, z_); \
            pending = 0; \
        } while(0)

		for (i_ = _kafLong_signedDigitCount(b_) - 1; i_ >= 0; --i_) {
			const digit bi_ = b_->longValue.digit[i_];
			for (j_ = KAFLONG_SHIFT - 1; j_ >= 0; --j_) {
				const KafIntT bit_ = (bi_ >> j_) & 1;
				pending = (pending << 1) | bit_;
				if (pending) {
					++bLen;
					if (bLen == EXP_WINDOW_SIZE)
						ABSORB_PENDING;
				}
				else
					MULT(z_, z_, z_);
			}
		}
		if (pending)
			ABSORB_PENDING;
	}

	if (negativeOutput and !_kafLong_isZero(z_)) {
		temp = long_sub(z_, c_);
		if (temp == nullptr)
			goto error;
		KAF_SETREF(z_, temp);
		temp = nullptr;
	}
	goto done;

error:
	KAF_CLEAR(z_);
done:
	for (i_ = 0; i_ < numTableEntries; ++i_)
		KAF_DECREF(table[i_]);
	KAF_DECREF(a_);
	KAF_DECREF(b_);
	KAF_XDECREF(c_);
	KAF_XDECREF(a2_);
	KAF_XDECREF(temp);
	return (KafObject*)z_;
}


static KafObject* long_invert(KafObject* _self) { // 5175
	KafLongObject* v = KAFLONG_CAST(_self);

	/* Implement ~x as -(x+1) */
	if (kafLong_isCompact(v))
		return (KafObject*)_kafLong_fromSTwoDigits(~MEDIUM_VALUE(v));

	KafLongObject* x = long_add(v, (KafLongObject*)_kafLong_getOne());
	if (x == nullptr) return nullptr;
	_kafLong_negate(&x);
	/* No need for maybe_small_long here, since any small longs
	   will have been caught in the kafLong_isCompact() fast path. */
	return (KafObject*)x;
}

static KafLongObject* long_neg(KafLongObject* _v) { // 5191

	if (kafLong_isCompact(_v))
		return _kafLong_fromSTwoDigits(-MEDIUM_VALUE(_v));

	KafLongObject* z = (KafLongObject*)_kafLong_copy(_v);
	if (z != nullptr) _kafLong_flipSign(z);
	return z;
}

static KafObject* long_negMethod(KafObject* _v) { // 5211
	return (KafObject*)long_neg(KAFLONG_CAST(_v));
}

static KafLongObject* long_abs(KafLongObject* _v) { // 5203
	if (_kafLong_isNegative(_v))
		return long_neg(_v);
	else
		return (KafLongObject*)long_long((KafObject*)_v);
}

static KafObject* long_absMethod(KafObject* _v) { // 5226
	return (KafObject*)long_abs(KAFLONG_CAST(_v));
}

static KafIntT long_bool(KafObject* _v) { // 5212
	return !_kafLong_isZero(KAFLONG_CAST(_v));
}



static KafObject* long_rShift1(KafLongObject* _a,
	KafSizeT _wordShift, digit _remShift) { // 5256
	KafLongObject* z_ = nullptr;
	KafSizeT newSize{}, hiShift{}, sizeA{};
	twodigits accum{};
	KafIntT aNegative{};

	if (kafLong_isCompact(_a)) {
		stwodigits m_{}, x_{};
		digit shift{};
		m_ = MEDIUM_VALUE(_a);
		shift = _wordShift == 0 ? _remShift : KAFLONG_SHIFT;
		x_ = m_ < 0 ? ~(~m_ >> shift) : m_ >> shift;
		return (KafObject*)_kafLong_fromSTwoDigits(x_);
	}

	aNegative = _kafLong_isNegative(_a);
	sizeA = _kafLong_digitCount(_a);

	if (aNegative) {

		if (_remShift == 0) {
			if (_wordShift == 0) {
				return long_long((KafObject*)_a);
			}
			_remShift = KAFLONG_SHIFT;
			--_wordShift;
		}
	}

	newSize = sizeA - _wordShift;
	if (newSize <= 0) {
		return kafLong_fromLong(-aNegative);
	}
	z_ = _kafLong_new(newSize);
	if (z_ == nullptr) {
		return nullptr;
	}
	hiShift = KAFLONG_SHIFT - _remShift;

	accum = _a->longValue.digit[_wordShift];
	if (aNegative) {

		_kafLong_setSignAndDigitCount(z_, -1, newSize);

		digit sticky = 0;
		for (KafSizeT j = 0; j < _wordShift; j++) {
			sticky |= _a->longValue.digit[j];
		}
		accum += (KAFLONG_MASK >> hiShift) + (digit)(sticky != 0);
	}

	accum >>= _remShift;
	for (KafSizeT i = 0, j = _wordShift + 1; j < sizeA; i++, j++) {
		accum += (twodigits)_a->longValue.digit[j] << hiShift;
		z_->longValue.digit[i] = (digit)(accum & KAFLONG_MASK);
		accum >>= KAFLONG_SHIFT;
	}
	z_->longValue.digit[newSize - 1] = (digit)accum;

	z_ = maybe_smallLong(long_normalize(z_));
	return (KafObject*)z_;
}

static KafObject* long_rShift(KafObject* _a, KafObject* _b) { // 5294
	int64_t shiftBy{};

	CHECK_BINOP(_a, _b);

	if (_kafLong_isNegative((KafLongObject*)_b)) {
		//kafErr_setString(_kafExcValueError, "negative shift count");
		return nullptr;
	}
	if (_kafLong_isZero((KafLongObject*)_a)) {
		return kafLong_fromLong(0);
	}
	if (kafLong_asInt64(_b, &shiftBy) < 0) {
		if (!kafErr_exceptionMatches(_kafExcOverflowError_)) {
			return nullptr;
		}
		kafErr_clear();
		if (_kafLong_isNegative((KafLongObject*)_a)) {
			return kafLong_fromLong(-1);
		}
		else {
			return kafLong_fromLong(0);
		}
	}
	return _kafLong_rShift(_a, shiftBy);
}

KafObject* _kafLong_rShift(KafObject* _a, int64_t _shiftBy) { // 5324
	KafSizeT wordshift{};
	digit remshift{};

	if (_kafLong_isZero((KafLongObject*)_a)) {
		return kafLong_fromLong(0);
	}
#if KAF_SIZET_MAX <= INT64_MAX / KAFLONG_SHIFT
	if (_shiftBy > (int64_t)KAF_SIZET_MAX * KAFLONG_SHIFT) {
		if (_kafLong_isNegative((KafLongObject*)_a)) {
			return kafLong_fromLong(-1);
		}
		else {
			return kafLong_fromLong(0);
		}
	}
#endif
	wordshift = (KafSizeT)(_shiftBy / KAFLONG_SHIFT);
	remshift = (digit)(_shiftBy % KAFLONG_SHIFT);
	return long_rShift1((KafLongObject*)_a, wordshift, remshift);
}

static KafObject* long_lShift1(KafLongObject* _a, KafSizeT _wordShift, digit _remShift) { // 5377
	KafLongObject* z_ = nullptr;
	KafSizeT oldSize{}, newSize{}, i_{}, j_{};
	twodigits accum{};

	if (_wordShift == 0 and kafLong_isCompact(_a)) {
		stwodigits m_ = MEDIUM_VALUE(_a);
		stwodigits x_ = m_ < 0 ? -(-m_ << _remShift) : m_ << _remShift;
		return (KafObject*)_kafLong_fromSTwoDigits(x_);
	}

	oldSize = _kafLong_digitCount(_a);
	newSize = oldSize + _wordShift;
	if (_remShift)
		++newSize;
	z_ = _kafLong_new(newSize);
	if (z_ == nullptr)
		return nullptr;
	if (_kafLong_isNegative(_a)) {
		_kafLong_flipSign(z_);
	}
	for (i_ = 0; i_ < _wordShift; i_++)
		z_->longValue.digit[i_] = 0;
	accum = 0;
	for (j_ = 0; j_ < oldSize; i_++, j_++) {
		accum |= (twodigits)_a->longValue.digit[j_] << _remShift;
		z_->longValue.digit[i_] = (digit)(accum & KAFLONG_MASK);
		accum >>= KAFLONG_SHIFT;
	}
	if (_remShift)
		z_->longValue.digit[newSize - 1] = (digit)accum;
	else
		z_ = long_normalize(z_);
	return (KafObject*)maybe_smallLong(z_);
}

static KafObject* long_lShiftMethod(KafObject* _aa, KafObject* _bb) { // 5419

	CHECK_BINOP(_aa, _bb);
	KafLongObject* a = (KafLongObject*)_aa;
	KafLongObject* b = (KafLongObject*)_bb;

	if (_kafLong_isNegative(b)) {
		//kafErr_setString(_kafExcValueError_, "negative shift count");
		return nullptr;
	}
	if (_kafLong_isZero(a)) {
		return kafLong_fromLong(0);
	}

	int64_t shiftBy{};
	if (kafLong_asInt64(_bb, &shiftBy) < 0) {
		if (kafErr_exceptionMatches(_kafExcOverflowError_)) {
			kafErr_setString(_kafExcOverflowError_,
				"إنشاء عدد صحيح مع تمرير الكثير من الأرقام");
		}
		return nullptr;
	}
	return long_lShiftInt64(a, shiftBy);
}

static KafObject* long_lShiftInt64(KafLongObject* _a, int64_t _shiftby) { // 5439

	if (_kafLong_isZero(_a)) {
		return kafLong_fromLong(0);
	}
#if KAF_SIZET_MAX <= INT64_MAX / KAFLONG_SHIFT
	if (_shiftby > (int64_t)KAF_SIZET_MAX * KAFLONG_SHIFT) {
		kafErr_setString(_kafExcOverflowError_,
			"إنشاء عدد صحيح مع تمرير الكثير من الأرقام");
		return nullptr;
	}
#endif
	KafSizeT wordshift = (KafSizeT)(_shiftby / KAFLONG_SHIFT);
	digit remshift = (digit)(_shiftby % KAFLONG_SHIFT);
	return long_lShift1(_a, wordshift, remshift);
}

KafObject* _kafLong_lShift(KafObject* _a, int64_t _shiftby) { // 5473
	return long_lShiftInt64(KAFLONG_CAST(_a), _shiftby);
}

static void v_complement(digit* _z, digit* _a, KafSizeT _m) { // 5458
	KafSizeT i{};
	digit carry = 1;
	for (i = 0; i < _m; ++i) {
		carry += _a[i] ^ KAFLONG_MASK;
		_z[i] = carry & KAFLONG_MASK;
		carry >>= KAFLONG_SHIFT;
	}
}

static KafObject* long_bitwise(KafLongObject* _a,
	char _op,  /* '&', '|', '^' */ KafLongObject* _b) { // 5473
	KafIntT nega{}, negb{}, negz{};
	KafSizeT sizeA{}, sizeB{}, sizeZ{}, i_{};
	KafLongObject* z{};

	/* If a is negative, replace it by its two's complement. */
	sizeA = _kafLong_digitCount(_a);
	nega = _kafLong_isNegative(_a);
	if (nega) {
		z = _kafLong_new(sizeA);
		if (z == nullptr) return nullptr;
		v_complement(z->longValue.digit, _a->longValue.digit, sizeA);
		_a = z;
	}
	else
		/* Keep reference count consistent. */
		KAF_INCREF(_a);

	/* Same for b. */
	sizeB = _kafLong_digitCount(_b);
	negb = _kafLong_isNegative(_b);
	if (negb) {
		z = _kafLong_new(sizeB);
		if (z == nullptr) {
			KAF_DECREF(_a);
			return nullptr;
		}
		v_complement(z->longValue.digit, _b->longValue.digit, sizeB);
		_b = z;
	}
	else KAF_INCREF(_b);

	/* Swap a and b if necessary to ensure size_a >= size_b. */
	if (sizeA < sizeB) {
		z = _a; _a = _b; _b = z;
		sizeZ = sizeA; sizeA = sizeB; sizeB = sizeZ;
		negz = nega; nega = negb; negb = negz;
	}

	switch (_op) {
	case '^':
		negz = nega ^ negb;
		sizeZ = sizeA;
		break;
	case '&':
		negz = nega & negb;
		sizeZ = negb ? sizeA : sizeB;
		break;
	case '|':
		negz = nega | negb;
		sizeZ = negb ? sizeB : sizeA;
		break;
	default:
		KAF_UNREACHABLE();
	}

	z = _kafLong_new(sizeZ + negz);
	if (z == nullptr) {
		KAF_DECREF(_a);
		KAF_DECREF(_b);
		return nullptr;
	}

	/* Compute digits for overlap of a and b. */
	switch (_op) {
	case '&':
		for (i_ = 0; i_ < sizeB; ++i_)
			z->longValue.digit[i_] = _a->longValue.digit[i_] & _b->longValue.digit[i_];
		break;
	case '|':
		for (i_ = 0; i_ < sizeB; ++i_)
			z->longValue.digit[i_] = _a->longValue.digit[i_] | _b->longValue.digit[i_];
		break;
	case '^':
		for (i_ = 0; i_ < sizeB; ++i_)
			z->longValue.digit[i_] = _a->longValue.digit[i_] ^ _b->longValue.digit[i_];
		break;
	default:
		KAF_UNREACHABLE();
	}

	/* Copy any remaining digits of a, inverting if necessary. */
	if (_op == '^' and negb)
		for (; i_ < sizeZ; ++i_)
			z->longValue.digit[i_] = _a->longValue.digit[i_] ^ KAFLONG_MASK;
	else if (i_ < sizeZ)
		memcpy(&z->longValue.digit[i_], &_a->longValue.digit[i_],
			(sizeZ - i_) * sizeof(digit));

	/* Complement result if negative. */
	if (negz) {
		_kafLong_flipSign(z);
		z->longValue.digit[sizeZ] = KAFLONG_MASK;
		v_complement(z->longValue.digit, z->longValue.digit, sizeZ + 1);
	}

	KAF_DECREF(_a);
	KAF_DECREF(_b);
	return (KafObject*)maybe_smallLong(long_normalize(z));
}

static KafObject* long_and(KafObject* _a, KafObject* _b) { // 5594
	CHECK_BINOP(_a, _b);
	KafLongObject* x = (KafLongObject*)_a;
	KafLongObject* y = (KafLongObject*)_b;
	if (kafLong_isCompact(x) and kafLong_isCompact(y)) {
		return (KafObject*)_kafLong_fromSTwoDigits(MEDIUM_VALUE(x) & MEDIUM_VALUE(y));
	}
	return long_bitwise(x, '&', y);
}

static KafObject* long_xor(KafObject* _a, KafObject* _b) { // 5606
	CHECK_BINOP(_a, _b);
	KafLongObject* x = (KafLongObject*)_a;
	KafLongObject* y = (KafLongObject*)_b;
	if (kafLong_isCompact(x) and kafLong_isCompact(y)) {
		return (KafObject*)_kafLong_fromSTwoDigits(MEDIUM_VALUE(x) ^ MEDIUM_VALUE(y));
	}
	return long_bitwise(x, '^', y);
}

static KafObject* long_or(KafObject* _a, KafObject* _b) { // 5618
	CHECK_BINOP(_a, _b);
	KafLongObject* x = (KafLongObject*)_a;
	KafLongObject* y = (KafLongObject*)_b;
	if (kafLong_isCompact(x) and kafLong_isCompact(y)) {
		return (KafObject*)_kafLong_fromSTwoDigits(MEDIUM_VALUE(x) | MEDIUM_VALUE(y));
	}
	return long_bitwise(x, '|', y);
}


static KafObject* long_long(KafObject* _v) { // 5630
	if (KAFLONG_CHECKEXACT(_v)) {
		return KAF_NEWREF(_v);
	}
	else {
		return _kafLong_copy((KafLongObject*)_v);
	}
}

KafObject* kafLong_gcd(KafObject* _aArg, KafObject* _bArg) { // 5668
	KafLongObject* a{}, * b{}, * c = nullptr, * d = nullptr, * r;
	stwodigits x{}, y{}, q{}, s{}, t{}, cCarry{}, dCarry{};
	stwodigits A{}, B{}, C{}, D{}, T{};
	KafIntT nBits{}, k{};
	digit* aDigit{}, * bDigit{}, * cDigit{}, * dDigit{}, * aEnd{}, * bEnd{};
	KafSizeT sizeA{}, sizeB{}, allocA{}, allocB{};

	a = (KafLongObject*)_aArg;
	b = (KafLongObject*)_bArg;
	if (_kafLong_digitCount(a) <= 2 and _kafLong_digitCount(b) <= 2) {
		KAF_INCREF(a);
		KAF_INCREF(b);
		goto simple;
	}

	/* Initial reduction: make sure that 0 <= b <= a. */
	a = long_abs(a);
	if (a == nullptr)
		return nullptr;
	b = long_abs(b);
	if (b == nullptr) {
		KAF_DECREF(a);
		return nullptr;
	}
	if (long_compare(a, b) < 0) {
		r = a;
		a = b;
		b = r;
	}
	/* We now own references to a and b */

	allocA = _kafLong_digitCount(a);
	allocB = _kafLong_digitCount(b);
	/* reduce until a fits into 2 digits */
	while ((sizeA = _kafLong_digitCount(a)) > 2) {
		nBits = bit_lengthDigit(a->longValue.digit[sizeA - 1]);
		/* extract top 2*KAFLONG_SHIFT bits of a into x, along with
		   corresponding bits of b into y */
		sizeB = _kafLong_digitCount(b);
		if (sizeB == 0) {
			if (sizeA < allocA) {
				r = (KafLongObject*)_kafLong_copy(a);
				KAF_DECREF(a);
			}
			else
				r = a;
			KAF_DECREF(b);
			KAF_XDECREF(c);
			KAF_XDECREF(d);
			return (KafObject*)r;
		}
		x = (((twodigits)a->longValue.digit[sizeA - 1] << (2 * KAFLONG_SHIFT - nBits)) |
			((twodigits)a->longValue.digit[sizeA - 2] << (KAFLONG_SHIFT - nBits)) |
			(a->longValue.digit[sizeA - 3] >> nBits));

		y = ((sizeB >= sizeA - 2 ? b->longValue.digit[sizeA - 3] >> nBits : 0) |
			(sizeB >= sizeA - 1 ? (twodigits)b->longValue.digit[sizeA - 2] << (KAFLONG_SHIFT - nBits) : 0) |
			(sizeB >= sizeA ? (twodigits)b->longValue.digit[sizeA - 1] << (2 * KAFLONG_SHIFT - nBits) : 0));

		/* inner loop of Lehmer's algorithm; A, B, C, D never grow
		   larger than KAFLONG_MASK during the algorithm. */
		A = 1; B = 0; C = 0; D = 1;
		for (k = 0;; k++) {
			if (y - C == 0)
				break;
			q = (x + (A - 1)) / (y - C);
			s = B + q * D;
			t = x - q * y;
			if (s > t)
				break;
			x = y; y = t;
			t = A + q * C; A = D; B = C; C = s; D = t;
		}

		if (k == 0) {
			/* no progress; do a Euclidean step */
			if (l_mod(a, b, &r) < 0)
				goto error;
			KAF_SETREF(a, b);
			b = r;
			allocA = allocB;
			allocB = _kafLong_digitCount(b);
			continue;
		}

		/*
		  a, b = A*b-B*a, D*a-C*b if k is odd
		  a, b = A*a-B*b, D*b-C*a if k is even
		*/
		if (k & 1) {
			T = -A; A = -B; B = T;
			T = -C; C = -D; D = T;
		}
		if (c != nullptr) {
			_kafLong_setSignAndDigitCount(c, 1, sizeA);
		}
		else if (KAF_REFCNT(a) == 1) {
			c = (KafLongObject*)KAF_NEWREF(a);
		}
		else {
			allocA = sizeA;
			c = _kafLong_new(sizeA);
			if (c == nullptr)
				goto error;
		}

		if (d != nullptr) {
			_kafLong_setSignAndDigitCount(d, 1, sizeA);
		}
		else if (KAF_REFCNT(b) == 1 and sizeA <= allocB) {
			d = (KafLongObject*)KAF_NEWREF(b);
			_kafLong_setSignAndDigitCount(d, 1, sizeA);
		}
		else {
			allocB = sizeA;
			d = _kafLong_new(sizeA);
			if (d == nullptr)
				goto error;
		}
		aEnd = a->longValue.digit + sizeA;
		bEnd = b->longValue.digit + sizeB;

		/* compute new a and new b in parallel */
		aDigit = a->longValue.digit;
		bDigit = b->longValue.digit;
		cDigit = c->longValue.digit;
		dDigit = d->longValue.digit;
		cCarry = 0;
		dCarry = 0;
		while (bDigit < bEnd) {
			cCarry += (A * *aDigit) - (B * *bDigit);
			dCarry += (D * *bDigit++) - (C * *aDigit++);
			*cDigit++ = (digit)(cCarry & KAFLONG_MASK);
			*dDigit++ = (digit)(dCarry & KAFLONG_MASK);
			cCarry >>= KAFLONG_SHIFT;
			dCarry >>= KAFLONG_SHIFT;
		}
		while (aDigit < aEnd) {
			cCarry += A * *aDigit;
			dCarry -= C * *aDigit++;
			*cDigit++ = (digit)(cCarry & KAFLONG_MASK);
			*dDigit++ = (digit)(dCarry & KAFLONG_MASK);
			cCarry >>= KAFLONG_SHIFT;
			dCarry >>= KAFLONG_SHIFT;
		}

		KAF_INCREF(c);
		KAF_INCREF(d);
		KAF_DECREF(a);
		KAF_DECREF(b);
		a = long_normalize(c);
		b = long_normalize(d);
	}
	KAF_XDECREF(c);
	KAF_XDECREF(d);

simple:
#if LONG_MAX >> KAFLONG_SHIFT >> KAFLONG_SHIFT
	/* a fits into a long, so b must too */
	x = kafLong_asLong((KafObject*)a);
	y = kafLong_asLong((KafObject*)b);
#elif LLONG_MAX >> KAFLONG_SHIFT >> KAFLONG_SHIFT
	x = kafLong_asLong((KafObject*)a);
	y = kafLong_asLong((KafObject*)b);
#else
# error "_kafLong_GCD"
#endif
	x = KAF_ABS(x);
	y = KAF_ABS(y);
	KAF_DECREF(a);
	KAF_DECREF(b);

	/* usual Euclidean algorithm for longs */
	while (y != 0) {
		t = y;
		y = x % y;
		x = t;
	}
#if LONG_MAX >> KAFLONG_SHIFT >> KAFLONG_SHIFT
	return kafLong_fromLong(x);
#elif LLONG_MAX >> KAFLONG_SHIFT >> KAFLONG_SHIFT
	return kafLong_fromLong(x);
#else
# error "_kafLong_GCD"
#endif

error:
	KAF_DECREF(a);
	KAF_DECREF(b);
	KAF_XDECREF(c);
	KAF_XDECREF(d);
	return nullptr;
}


static KafObject* long_float(KafObject* _v) { // 5848
	double result{};
	result = kafLong_asDouble(_v);
	if (result == -1.0 and kafErr_occurred()) return nullptr;
	return kafFloat_fromDouble(result);
}


static KafObject* long_subTypeNew(KafTypeObject*, KafObject*, KafObject*); // 5908

static KafObject* long_newImpl(KafTypeObject* _type,
	KafObject* _x, KafObject* _obase) { // 5919
	KafSizeT base{};

	if (_type != &_kafLongType_)
		return long_subTypeNew(_type, _x, _obase); /* Wimp out */
	if (_x == nullptr) {
		if (_obase != nullptr) {
			kafErr_setString(_kafExcTypeError_,
				"صحيح(): لم يتم تمرير معامل نصي");
			return nullptr;
		}
		return kafLong_fromLong(0L);
	}
	/* default base and limit, forward to standard implementation */
	if (_obase == nullptr)
		return kafNumber_long(_x);

	base = kafNumber_asSizeT(_obase, nullptr);
	if (base == -1 and kafErr_occurred())
		return nullptr;
	if ((base != 0 and base < 2) or base > 36) {
		kafErr_setString(_kafExcValueError_,
			"صحيح(): القاعدة يجب أن تكون >= 2 و <= 36, او 0");
		return nullptr;
	}

	if (KAFUSTR_CHECK(_x))
		return kafLong_fromUStrObject(_x, (int)base);
	else if (KAFBYTEARRAY_CHECK(_x) or KAFBYTES_CHECK(_x)) {
		const char* string{};
		if (KAFBYTEARRAY_CHECK(_x))
			string = KAFBYTEARRAY_AS_STRING(_x);
		else
			string = KAFBYTES_AS_STRING(_x);
		return _kafLong_fromBytes(string, KAF_SIZE(_x), (int)base);
	}
	else {
		kafErr_setString(_kafExcTypeError_,
			"صحيح() لا يمكن تحويل قيمة غير نصية مع تحديد الأساس صراحةً");
		return nullptr;
	}
}

static KafObject* long_subTypeNew(KafTypeObject* _type,
	KafObject* _x, KafObject* _obase) { // 5970
	KafLongObject* tmp{}, * newobj{};
	KafSizeT i{}, n{};

	tmp = (KafLongObject*)long_newImpl(&_kafLongType_, _x, _obase);
	if (tmp == nullptr)
		return nullptr;
	n = _kafLong_digitCount(tmp);
	/* Fast operations for single digit integers (including zero)
	* assume that there is always at least one digit present. */
	if (n == 0) {
		n = 1;
	}
	newobj = (KafLongObject*)_type->alloc(_type, n);
	if (newobj == nullptr) {
		KAF_DECREF(tmp);
		return nullptr;
	}
	newobj->longValue.tag = tmp->longValue.tag;
	for (i = 0; i < n; i++) {
		newobj->longValue.digit[i] = tmp->longValue.digit[i];
	}
	KAF_DECREF(tmp);
	return (KafObject*)newobj;
}


static KafObject* int___format__Impl(KafObject* _self, KafObject* _formatSpec) { // 6000
	KafUStrWriter writer{};
	KafIntT ret{};

	_kafUStrWriter_init(&writer);
	ret = _kafLong_formatAdvancedWriter(
		&writer,
		_self,
		_formatSpec, 0, KAFUSTR_GET_LENGTH(_formatSpec));
	if (ret == -1) {
		_kafUStrWriter_dealloc(&writer);
		return nullptr;
	}
	return _kafUStrWriter_finish(&writer);
}


static KafObject* int_bitLengthImpl(KafObject* self) { // 6241
	int64_t nbits = _kafLong_numBits(self);
	return kafLong_fromInt64(nbits);
}

static KafObject* long_vectorCall(KafObject* type, KafObject* const* args,
	KafUSizeT nargsf, KafObject* kwnames) { // 6479
	KafUSizeT nargs = KAFVECTORCALL_NARGS(nargsf);
	if (kwnames != nullptr) {
		KafThread* thread = kafThread_get();
		return kafObject_makeTpCall(thread, type, args, nargs, kwnames);
	}
	switch (nargs) {
	case 0:
		return _kafLong_getZero();
	case 1:
		return kafNumber_long(args[0]);
	case 2:
		return long_newImpl(KAFTYPE_CAST(type), args[0], args[1]);
	default:
		 return kafErr_format(_kafExcTypeError_,
		 	"صحيح() يمكن تمرير 2 معامل كحد أقصى, ولكن تم تمرير %zd",
		 	nargs);
	}
}


static KafMethodDef _longMethods_[] = { // 6449
	INT_BIT_LENGTH_METHODDEF
	INT___FORMAT___METHODDEF
	{nullptr, nullptr}           /* sentinel */
};


static KafNumberMethods _longAsNumber_ = { // 6560
	.add_ = long_addMethod,
	.subtract = long_subMethod,
	.multiply = long_mulMethod,
	.remainder = long_mod,
	.divmod = long_divmod,
	.power = long_pow,
	.negative = long_negMethod,
	.positive = long_long,
	.absolute = long_absMethod,
	.bool_ = long_bool,
	.invert = long_invert,
	.lshift = long_lShiftMethod,
	.rshift = long_rShift,
	.and_ = long_and,
	.xor_ = long_xor,
	.or_ = long_or,
	.int_ = long_long,
	.reserved = 0,
	.float_ = long_float,
	.inplaceAdd = 0,
	.inplaceSubtract = 0,
	.inplaceMultiply = 0,
	.inplaceRemainder = 0,
	.inplacePower = 0,
	.inplaceLshift = 0,
	.inplaceRshift = 0,
	.inplaceAnd = 0,
	.inplaceXor = 0,
	.inplaceOr = 0,
	.floorDivide = long_div,
	.trueDivide = long_trueDivide,
	.inplaceFloorDivide = 0,
	.inplaceTrueDivide = 0,
	.index = long_long,
};

KafTypeObject _kafLongType_ = { // 6597
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "صحيح",
	.basicSize = offsetof(KafLongObject, longValue.digit),
	.itemSize = sizeof(digit),
	.dealloc = long_dealloc,

	.repr = longTo_decimalString,
	.asNumber = &_longAsNumber_,

	.hash = long_hash,

	.getAttro = kafObject_genericGetAttr,

	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE |
		KAF_TPFLAGS_LONG_SUBCLASS |
		_KAF_TPFLAGS_MATCH_SELF,

	.richCompare = long_richCompare,

	.methods = _longMethods_,

	.free = kafMem_objFree,
	.versionTag = _KAF_TYPE_VERSION_INT,
	.vectorCall = long_vectorCall,
};



// 6661
#define LONG_TO_INT(obj, value, type_name) \
    do { \
        KafIntT flags = (KAF_ASNATIVEBYTES_NATIVE_ENDIAN \
                     | KAF_ASNATIVEBYTES_ALLOW_INDEX); \
        KafSizeT bytes = kafLong_asNativeBytes(obj, value, sizeof(*value), flags); \
        if (bytes < 0) { \
            return -1; \
        } \
        if ((KafUSizeT)bytes > sizeof(*value)) { \
            /*kafErr_setString(_alfiExcOverflowError_, \
                            "Kaf int too large to convert to " type_name);*/ \
            return -1; \
        } \
        return 0; \
    } while (0)

KafIntT kafLong_asInt64(KafObject* _obj, int64_t* _value) { // 6682
	LONG_TO_INT(_obj, _value, "CPP int64_t");
}

KafObject* kafLong_fromInt64(int64_t _value) { // 6719
	return kafLong_fromNativeBytes(&_value, sizeof(_value), -1);
}
