#include "kaf.h"

#include "KafCore_BitUtils.h"
#include "KafCore_Call.h"
#include "KafCore_Long.h"
#include "KafCore_Object.h"


#include "float.h"

#include "../clinic/MathModule.cpp.h"



class MathModuleState { // 81
public:
	KafObject* str___ceil__{};
	KafObject* str___floor__{};
	KafObject* str___trunc__{};
};

static inline MathModuleState* getMath_moduleState(KafObject* _module) { // 88
	void* state = _kafModule_getState(_module);
	return (MathModuleState*)state;
}

class DoubleLength { public: double hi{}; double lo{}; }; // 105

static DoubleLength dl_fastSum(double _a, double _b) { // 108
    double x = _a + _b;
    double y = (_a - x) + _b;
    return {x, y};
}

static DoubleLength dl_mul(double _x, double _y) { // 130
	double z = _x * _y;
	double zz = fma(_x, _y, -z);
	return { z, zz };
}

// 217
#define ASSIGN_DOUBLE(_targetVar, _obj, _errorLabel)        \
    if (KAFFLOAT_CHECKEXACT(_obj)) {                         \
        _targetVar = KAFFLOAT_AS_DOUBLE(_obj);               \
    }                                                      \
    else if (KAFLONG_CHECKEXACT(_obj)) {                     \
        _targetVar = kafLong_asDouble(_obj);                 \
        if (_targetVar == -1.0 and kafErr_occurred()) {      \
            goto _errorLabel;                              \
        }                                                  \
    }                                                      \
    else {                                                 \
        _targetVar = kafFloat_asDouble(_obj);                \
        if (_targetVar == -1.0 and kafErr_occurred()) {      \
            goto _errorLabel;                              \
        }                                                  \
    }

static double m_log(double _x) { // 641
	if (isfinite(_x)) {
		if (_x > 0.0)
			return log(_x);
		errno = EDOM;
		if (_x == 0.0)
			return -KAF_INFINITY; /* log(0) = -inf */
		else
			return KAF_NAN; /* log(-ve) = nan */
	}
	else if (isnan(_x))
		return _x; /* log(nan) = nan */
	else if (_x > 0.0)
		return _x; /* log(inf) = inf */
	else {
		errno = EDOM;
		return KAF_NAN; /* log(-inf) = nan */
	}
}

static KafObject* math_gcdImpl(KafObject* _module, KafObject* const* _args,
	KafSizeT _argsLength) { // 730
	if (_argsLength == 2
		and KAFLONG_CHECKEXACT(_args[0])
		and KAFLONG_CHECKEXACT(_args[1]))
	{
		return kafLong_gcd(_args[0], _args[1]);
	}

	if (_argsLength == 0) {
		return kafLong_fromLong(0);
	}

	KafObject* res = kafNumber_index(_args[0]);
	if (res ==  nullptr) {
		return nullptr;
	}
	if (_argsLength == 1) {
		KAF_SETREF(res, kafNumber_absolute(res));
		return res;
	}

	KafObject* one = _kafLong_getOne();  // borrowed ref
	for (KafSizeT i = 1; i < _argsLength; i++) {
		KafObject* x = kafNumber_index(_args[i]);
		if (x == nullptr) {
			KAF_DECREF(res);
			return nullptr;
		}
		if (res == one) {
			KAF_DECREF(x);
			continue;
		}
		KAF_SETREF(res, kafLong_gcd(res, x));
		KAF_DECREF(x);
		if (res == nullptr) {
			return nullptr;
		}
	}
	return res;
}


static KafObject* long_lcm(KafObject* _a, KafObject* _b) { // 774
	KafObject* g{}, * m{}, * f{}, * ab{};

	if (_kafLong_isZero((KafLongObject*)_a) or _kafLong_isZero((KafLongObject*)_b)) {
		return kafLong_fromLong(0);
	}
	g = kafLong_gcd(_a, _b);
	if (g == nullptr) {
		return nullptr;
	}
	f = kafNumber_floorDivide(_a, g);
	KAF_DECREF(g);
	if (f == nullptr) {
		return nullptr;
	}
	m = kafNumber_multiply(f, _b);
	KAF_DECREF(f);
	if (m == nullptr) {
		return nullptr;
	}
	ab = kafNumber_absolute(m);
	KAF_DECREF(m);
	return ab;
}

static KafObject* math_lcmImpl(KafObject* _module, KafObject* const* _args,
	KafSizeT _argsLength) { // 802
	KafObject* res{}, * x{};
	KafSizeT i{};

	if (_argsLength == 0) {
		return kafLong_fromLong(1);
	}
	res = kafNumber_index(_args[0]);
	if (res == nullptr) {
		return nullptr;
	}
	if (_argsLength == 1) {
		KAF_SETREF(res, kafNumber_absolute(res));
		return res;
	}

	KafObject* zero = _kafLong_getZero();  // borrowed ref
	for (i = 1; i < _argsLength; i++) {
		x = kafNumber_index(_args[i]);
		if (x == nullptr) {
			KAF_DECREF(res);
			return nullptr;
		}
		if (res == zero) {
			/* Fast path: just check arguments.
			   It is okay to use identity comparison here. */
			KAF_DECREF(x);
			continue;
		}
		KAF_SETREF(res, long_lcm(res, x));
		KAF_DECREF(x);
		if (res == nullptr) {
			return nullptr;
		}
	}
	return res;
}


static KafIntT is_error(double x) { // 853
	KafIntT result = 1;     /* presumption of guilt */
	if (errno == EDOM)
		kafErr_setString(_kafExcValueError_, "خطأ في النطاق الرياضي");

	else if (errno == ERANGE) {
		if (fabs(x) < 1.5)
			result = 0;
		else
			kafErr_setString(_kafExcOverflowError_,
				"خطأ في المدى الرياضي");
	}
	//else
	//	/* Unexpected math error */
	//	kafErr_setFromErrno(_kafExcValueError_);
	return result;
}

static KafObject* math_1(KafObject* _arg,
	double (*_func) (double), KafIntT _canOverFlow) { // 924

	double x{}, r{};
	x = kafFloat_asDouble(_arg);
	if (x == -1.0 and kafErr_occurred())
		return nullptr;
	errno = 0;
	r = (*_func)(x);
	if (isnan(r) and !isnan(x)) {
		kafErr_setString(_kafExcValueError_,
			"خطأ في النطاق الرياضي"); /* invalid arg */
		return nullptr;
	}
	if (isinf(r) and isfinite(x)) {
		if (_canOverFlow)
			kafErr_setString(_kafExcOverflowError_,
				"خطأ في المدى الرياضي"); /* overflow */
		else
			kafErr_setString(_kafExcValueError_,
				"خطأ في النطاق الرياضي"); /* singularity */
		return nullptr;
	}
	if (isfinite(r) and errno and is_error(r))
		/* this branch unnecessary on most platforms */
		return nullptr;

	return kafFloat_fromDouble(r);
}

// 1033
#define FUNC1(_funcName, _func, _canOverflow, _docString)                  \
    static KafObject * math_##_funcName(KafObject *_self, KafObject *_args) { \
        return math_1(_args, _func, _canOverflow);                            \
    }\
    KAFDOC_STRVAR(math_##_funcName##_doc, _docString);



static KafObject* math_ceil(KafObject* _module, KafObject* _number) { // 1091
	double x{};
	if (KAFFLOAT_CHECKEXACT(_number)) {
		x = KAFFLOAT_AS_DOUBLE(_number);
	}
	else {
		MathModuleState* state = getMath_moduleState(_module);
		KafObject* method = _kafObject_lookupSpecial(_number, state->str___ceil__);
		if (method != nullptr) {
			KafObject* result = _kafObject_callNoArgs(method);
			KAF_DECREF(method);
			return result;
		}
		if (kafErr_occurred())
			return nullptr;
		x = kafFloat_asDouble(_number);
		if (x == -1.0 and kafErr_occurred())
			return nullptr;
	}
	return kafLong_fromDouble(ceil(x));
}

static KafObject* math_floor(KafObject* _module, KafObject* _number) { // 1161
	double x{};
	if (KAFFLOAT_CHECKEXACT(_number)) {
		x = KAFFLOAT_AS_DOUBLE(_number);
	}
	else {
		MathModuleState* state = getMath_moduleState(_module);
		KafObject* method = _kafObject_lookupSpecial(_number, state->str___floor__);
		if (method != nullptr) {
			KafObject* result = _kafObject_callNoArgs(method);
			KAF_DECREF(method);
			return result;
		}
		if (kafErr_occurred())
			return nullptr;
		x = kafFloat_asDouble(_number);
		if (x == -1.0 and kafErr_occurred())
			return nullptr;
	}
	return kafLong_fromDouble(floor(x));
}


FUNC1(cos, cos, 0 ,
	"cos($module, x, /)\n--\n\n"
	"Return the cosine of x (measured in radians).") // 1122

FUNC1(exp, exp, 1,
	"exp($module, x, /)\n--\n\n"
	"Return e raised to the power of x.")

FUNC1(fabs, fabs, 0,
		"fabs($module, x, /)\n--\n\n"
		"Return the absolute value of the float x.")

FUNC1(sin, sin, 0,
		"sin($module, x, /)\n--\n\n"
		"Return the sine of x (measured in radians).") // 1202

FUNC1(tan, tan, 0,
		"tan($module, x, /)\n--\n\n"
		"Return the tangent of x (measured in radians).") // 1211

FUNC1(sqrt, sqrt, 0,
		"sqrt($module, x, /)\n--\n\n"
		"Return the square root of x.")


static unsigned long countSet_bits(unsigned long _n) { // 1447
	unsigned long count = 0;
	while (_n != 0) {
		++count;
		_n &= _n - 1; /* clear least significant bit */
	}
	return count;
}

static KafObject* factorial_partialProduct(unsigned long _start, unsigned long _stop,
	unsigned long _maxBits) { // 1852
	unsigned long midpoint{}, numOperands{};
	KafObject* left = nullptr, * right = nullptr, * result = nullptr;

	numOperands = (_stop - _start) / 2;
	if (numOperands <= 8 * SIZEOF_LONG and
		numOperands * _maxBits <= 8 * SIZEOF_LONG) {
		unsigned long j{}, total{};
		for (total = _start, j = _start + 2; j < _stop; j += 2)
			total *= j;
		return kafLong_fromUnsignedLong(total);
	}

	midpoint = (_start + numOperands) | 1;
	left = factorial_partialProduct(_start, midpoint,
		kafBit_length(midpoint - 2));
	if (left == nullptr)
		goto error;
	right = factorial_partialProduct(midpoint, _stop, _maxBits);
	if (right == nullptr)
		goto error;
	result = kafNumber_multiply(left, right);

error:
	KAF_XDECREF(left);
	KAF_XDECREF(right);
	return result;
}

static KafObject* factorial_oddPart(unsigned long _n) { // 1905
	long i{};
	unsigned long v{}, lower{}, upper{};
	KafObject* partial{}, * tmp{}, * inner{}, * outer{};

	inner = kafLong_fromLong(1);
	if (inner == nullptr)
		return nullptr;
	outer = KAF_NEWREF(inner);

	upper = 3;
	for (i = kafBit_length(_n) - 2; i >= 0; i--) {
		v = _n >> i;
		if (v <= 2)
			continue;
		lower = upper;
		upper = (v + 1) | 1;
		partial = factorial_partialProduct(lower, upper, kafBit_length(upper - 2));
		/* inner *= partial */
		if (partial == nullptr)
			goto error;
		tmp = kafNumber_multiply(inner, partial);
		KAF_DECREF(partial);
		if (tmp == nullptr)
			goto error;
		KAF_SETREF(inner, tmp);

		tmp = kafNumber_multiply(outer, inner);
		if (tmp == nullptr)
			goto error;
		KAF_SETREF(outer, tmp);
	}
	KAF_DECREF(inner);
	return outer;

error:
	KAF_DECREF(outer);
	KAF_DECREF(inner);
	return nullptr;
}


static const unsigned long _kafSmallFactorials_[] = { // 1957
	1, 1, 2, 6, 24, 120, 720, 5040, 40320,
	362880, 3628800, 39916800, 479001600,
#if SIZEOF_LONG >= 8
	6227020800, 87178291200, 1307674368000,
	20922789888000, 355687428096000, 6402373705728000,
	121645100408832000, 2432902008176640000
#endif
};

static KafObject* math_factorial(KafObject* _module, KafObject* _arg) { // 1979
	long x{}, twoValuation{};
	KafIntT overflow{};
	KafObject* result{}, * oddPart{};

	x = kafLong_asLongAndOverflow(_arg, &overflow);
	if (x == -1 and kafErr_occurred()) {
		return nullptr;
	}
	else if (overflow == 1) {
		kafErr_format(_kafExcOverflowError_,
			"معاملات الدالة factorial() يجب أن لا تتجاوز %ld",
			LONG_MAX);
		return nullptr;
	}
	else if (overflow == -1 or x < 0) {
		kafErr_setString(_kafExcValueError_,
			"الدالة factorial() ليست معرفة للقيم السالبة");
		return nullptr;
	}

	if (x < (long)KAF_ARRAY_LENGTH(_kafSmallFactorials_))
		return kafLong_fromUnsignedLong(_kafSmallFactorials_[x]);

	oddPart = factorial_oddPart(x);
	if (oddPart == nullptr)
		return nullptr;
	twoValuation = x - countSet_bits(x);
	result = _kafLong_lShift(oddPart, twoValuation);
	KAF_DECREF(oddPart);
	return result;
}



static KafObject* logHelper(KafObject* _arg, double (*_func)(double)) { // 2182
	/* If it is int, do it ourselves. */
	if (KAFLONG_CHECK(_arg)) {
		double x{}, result{};
		int64_t e{};

		/* Negative or zero inputs give a ValueError. */
		if (!_kafLong_isPositive((KafLongObject*)_arg)) {
			//kafErr_setString(_kafExcValueError_,
				//"خطأ في النطاق الرياضي");
			return nullptr;
		}

		x = kafLong_asDouble(_arg);
		if (x == -1.0 and kafErr_occurred()) {
			if (!kafErr_exceptionMatches(_kafExcOverflowError_))
				return nullptr;
			/* Here the conversion to double overflowed, but it's possible
			   to compute the log anyway.  Clear the exception and continue. */
			kafErr_clear();
			x = _kafLong_frexp((KafLongObject*)_arg, &e);
			/* Value is ~= x * 2^e, so the log ~= log(x) + log(2) * e. */
			result = _func(x) + _func(2.0) * e;
		}
		else
			/* Successfully converted x to a double. */
			result = _func(x);
		return kafFloat_fromDouble(result);
	}

	/* Else let libm handle it by itself. */
	return math_1(_arg, _func, 0);
}
static KafObject* math_log(KafObject* _module, KafObject* const* _args, KafSizeT _nArgs) { // 2223
	KafObject* num{}, * den{};
	KafObject* ans{};

	if (!_KAFARG_CHECKPOSITIONAL("لوغ", _nArgs, 1, 2))
		return nullptr;

	num = logHelper(_args[0], m_log);
	if (num == nullptr or _nArgs == 1)
		return num;

	den = logHelper(_args[1], m_log);
	if (den == nullptr) {
		KAF_DECREF(num);
		return nullptr;
	}

	ans = kafNumber_trueDivide(num, den);
	KAF_DECREF(num);
	KAF_DECREF(den);
	return ans;
}


static inline double vector_norm(KafSizeT _n, double* _vec, double _max, int _foundNan) { // 2474
	double x{}, h{}, scale{}, csum = 1.0, frac1 = 0.0, frac2 = 0.0;
	DoubleLength pr{}, sm{};
	KafIntT maxE{};
	KafSizeT i{};

	if (isinf(_max)) {
		return _max;
	}
	if (_foundNan) {
		return KAF_NAN;
	}
	if (_max == 0.0 or _n <= 1) {
		return _max;
	}
	frexp(_max, (int*)&maxE);
	if (maxE < -1023) {
		/* When max_e < -1023, ldexp(1.0, -max_e) would overflow. */
		for (i = 0; i < _n; i++) {
			_vec[i] /= DBL_MIN;          // convert subnormals to normals
		}
		return DBL_MIN * vector_norm(_n, _vec, _max / DBL_MIN, _foundNan);
	}
	scale = ldexp(1.0, -maxE);
	for (i = 0; i < _n; i++) {
		x = _vec[i];
		x *= scale;                     // lossless scaling
		pr = dl_mul(x, x);              // lossless squaring
		sm = dl_fastSum(csum, pr.hi);  // lossless addition
		csum = sm.hi;
		frac1 += pr.lo;                 // lossy addition
		frac2 += sm.lo;                 // lossy addition
	}
	h = sqrt(csum - 1.0 + (frac1 + frac2));
	pr = dl_mul(-h, h);
	sm = dl_fastSum(csum, pr.hi);
	csum = sm.hi;
	frac1 += pr.lo;
	frac2 += sm.lo;
	x = csum - 1.0 + (frac1 + frac2);
	h += x / (2.0 * h);                 // differential correction
	return h / scale;
}

#define NUM_STACK_ELEMS 16 // 2525


static KafObject* math_distImpl(KafObject* _module, KafObject* _p, KafObject* _q) { // 2544
	KafObject* item{};
	double max = 0.0;
	double x{}, px{}, qx{}, result{};
	KafSizeT i{}, m{}, n{};
	KafIntT foundNan = 0, pAllocated = 0, qAllocated = 0;
	double diffsOnStack[NUM_STACK_ELEMS];
	double* diffs = diffsOnStack;

	if (!KAFTUPLE_CHECK(_p)) {
		_p = kafSequence_tuple(_p);
		if (_p == nullptr) {
			return nullptr;
		}
		pAllocated = 1;
	}
	if (!KAFTUPLE_CHECK(_q)) {
		_q = kafSequence_tuple(_q);
		if (_q == nullptr) {
			if (pAllocated) {
				KAF_DECREF(_p);
			}
			return nullptr;
		}
		qAllocated = 1;
	}

	m = KAFTUPLE_GET_SIZE(_p);
	n = KAFTUPLE_GET_SIZE(_q);
	if (m != n) {
		kafErr_setString(_kafExcValueError_,
			"كلا النقطتين يجب أن تمتلك نفس عدد الأبعاد");
		goto errorExit;
	}
	if (n > NUM_STACK_ELEMS) {
		diffs = (double*)kafMem_dataAlloc(n * sizeof(double));
		if (diffs == nullptr) {
			//kafErr_noMemory();
			goto errorExit;
		}
	}
	for (i = 0; i < n; i++) {
		item = KAFTUPLE_GET_ITEM(_p, i);
		ASSIGN_DOUBLE(px, item, errorExit);
		item = KAFTUPLE_GET_ITEM(_q, i);
		ASSIGN_DOUBLE(qx, item, errorExit);
		x = fabs(px - qx);
		diffs[i] = x;
		foundNan |= isnan(x);
		if (x > max) {
			max = x;
		}
	}
	result = vector_norm(n, diffs, max, foundNan);
	if (diffs != diffsOnStack) {
		kafMem_dataFree(diffs);
	}
	if (pAllocated) {
		KAF_DECREF(_p);
	}
	if (qAllocated) {
		KAF_DECREF(_q);
	}
	return kafFloat_fromDouble(result);

errorExit:
	if (diffs != diffsOnStack) {
		kafMem_dataFree(diffs);
	}
	if (pAllocated) {
		KAF_DECREF(_p);
	}
	if (qAllocated) {
		KAF_DECREF(_q);
	}
	return nullptr;
}

static const double _kafDegToRad_ = KAF_MATH_PI / 180.0; // 3009
static const double _kafRadToDeg_ = 180.0 / KAF_MATH_PI; // 3010

static KafObject* math_degreesImpl(KafObject* _module, double _x) { // 3022
	return kafFloat_fromDouble(_x * _kafRadToDeg_);
}

static KafObject* math_radiansImpl(KafObject* _module, double _x) { // 3039
	return kafFloat_fromDouble(_x * _kafDegToRad_);
}




static KafIntT math_exec(KafObject* _module) { // 4046 //* todo

	MathModuleState* state = getMath_moduleState(_module);
	state->str___ceil__ = kafUStr_internFromString("__حد_اعلى__");
	if (state->str___ceil__ == nullptr) {
		return -1;
	}
	state->str___floor__ = kafUStr_internFromString("__حد_ادنى__");
	if (state->str___floor__ == nullptr) {
		return -1;
	}
	//state->str___trunc__ = kafUStr_internFromString("__trunc__");
	//if (state->str___trunc__ == nullptr) {
	//	return -1;
	//}
	if (kafModule_add(_module, "ط", kafFloat_fromDouble(KAF_MATH_PI)) < 0) { // pi
		return -1;
	}
	if (kafModule_add(_module, "ه", kafFloat_fromDouble(KAF_MATH_E)) < 0) { // e
		return -1;
	}
	// 2pi
	if (kafModule_add(_module, "ت", kafFloat_fromDouble(KAF_MATH_TAU)) < 0) { // tau
		return -1;
	}
	if (kafModule_add(_module, "لانهائي", kafFloat_fromDouble(KAF_INFINITY)) < 0) { // inf
		return -1;
	}
	if (kafModule_add(_module, "لاعدد", kafFloat_fromDouble(fabs(KAF_NAN))) < 0) { // nan
		return -1;
	}
	return 0;
}


static KafMethodDef _kafMathMethods_[] = { // 4087
	MATH_CEIL_METHODDEF
	MATH_FLOOR_METHODDEF
	{"جيب", math_sin, METHOD_O},
	{"تجيب", math_cos, METHOD_O},
	{"ظل", math_tan, METHOD_O},
    MATH_DEGREES_METHODDEF
	MATH_DIST_METHODDEF
	{"قيمة_مطلقة", math_fabs, METHOD_O},
	MATH_FACTORIAL_METHODDEF
	MATH_GCD_METHODDEF
	MATH_LCM_METHODDEF
	{"اس_طبيعي", math_exp, METHOD_O,},
	{"لوغ", KAF_CPPFUNCTION_CAST(math_log), METHOD_FASTCALL},
	MATH_RADIANS_METHODDEF
	{"جذر", math_sqrt, METHOD_O},
	{nullptr,              nullptr}           /* sentinel */
};


static KafModuleDefSlot _mathSlots_[] = { // 4159
	{KAF_MOD_EXEC, (void*)math_exec},
	{KAF_MOD_MULTIPLE_INTERPRETERS, KAF_MOD_PER_INTERPRETER_GIL_SUPPORTED},
	{KAF_MOD_GIL, KAF_MOD_GIL_NOT_USED},
	{0, nullptr}
};


static class KafModuleDef _kafMathModule_ = { // 4170
	.base = KAFMODULEDEF_HEAD_INIT,
	.name = "الرياضيات",
	.size = sizeof(MathModuleState),
	.methods = _kafMathMethods_,
	.slots = _mathSlots_,
};

KAFMODINIT_FUNC kafInit_math(void) { // 4171
	return kafModuleDef_init(&_kafMathModule_);
}
