#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_FloatObject.h"
#include "KafCore_FreeList.h"
#include "KafCore_Long.h"
#include "KafCore_Math.h"
#include "KafCore_StructSeq.h"

#include <float.h>

#include "clinic/FloatObject.cpp.h"






static KafTypeObject _floatInfoType_; // 42





KafObject* kafFloat_fromDouble(double _fVal) { // 123
	KafFloatObject* op_ = KAF_FREELIST_POP(KafFloatObject, floats);
	if (op_ == nullptr) {
		op_ = (KafFloatObject*)kafMem_objAlloc(sizeof(KafFloatObject));
		if (!op_) {
			//return kafErr_noMemory();
			return nullptr; // temp
		}
		_kafObject_init((KafObject*)op_, &_kafFloatType_);
	}
	op_->val = _fVal;
	return (KafObject*)op_;
}

KafObject* _kafFloat_fromDoubleConsumeInputs(KafStackRef _left,
	KafStackRef _right, double _value) { // 139
	KAFSTACKREF_CLOSE(_left);
	KAFSTACKREF_CLOSE(_right);
	return kafFloat_fromDouble(_value);
}

static KafObject* float_fromStringInner(const char* s, KafSizeT len, void* obj) { // 172
	double x{};
	const char* end{};
	const char* last = s + len;
	/* strip leading whitespace */
	while (s < last and KAF_ISSPACE(*s)) {
		s++;
	}
	if (s == last) {
		//kafErr_format(_kafExcValueError_,
		//	"could not convert string to float: "
		//	"%R", obj);
		return nullptr;
	}

	/* strip trailing whitespace */
	while (s < last - 1 and KAF_ISSPACE(last[-1])) {
		last--;
	}

	x = kafOS_stringToDouble(s, (char**)&end, nullptr);
	if (end != last) {
		kafErr_format(_kafExcValueError_,
			"لا يمكن تحويل النص إلى عدد عشري: "
			"%R", obj);
		return nullptr;
	}
	else if (x == -1.0 and kafErr_occurred()) {
		return nullptr;
	}
	else {
		return kafFloat_fromDouble(x);
	}
}


KafObject* kafFloat_fromString(KafObject* v) { // 177
	const char* s{};
	KafObject* s_buffer = nullptr;
	KafSizeT len{};
	KafBuffer view = { nullptr, nullptr };
	KafObject* result = nullptr;

	if (KAFUSTR_CHECK(v)) {
		s_buffer = _kafUStr_transformDecimalAndSpaceToASCII(v);
		if (s_buffer == nullptr)
			return nullptr;
		s = kafUStr_asUTF8AndSize(s_buffer, &len);
	}
	else if (KAFBYTES_CHECK(v)) {
		s = KAFBYTES_AS_STRING(v);
		len = KAFBYTES_GET_SIZE(v);
	}
	else if (KAFBYTEARRAY_CHECK(v)) {
		s = KAFBYTEARRAY_AS_STRING(v);
		len = KAFBYTEARRAY_GET_SIZE(v);
	}
	else if (kafObject_getBuffer(v, &view, KAFBUF_SIMPLE) == 0) {
		s = (const char*)view.buf;
		len = view.len;
		/* Copy to NUL-terminated buffer. */
		s_buffer = kafBytes_fromStringAndSize(s, len);
		if (s_buffer == nullptr) {
			kafBuffer_release(&view);
			return nullptr;
		}
		s = KAFBYTES_AS_STRING(s_buffer);
	}
	else {
		//kafErr_format(_kafExcTypeError_,
		//	"float() argument must be a string or a real number, not '%.200s'",
		//	KAF_TYPE(v)->name);
		return nullptr;
	}
	result = _kafString_toNumberWithUnderscores(s, len, "float", v, v,
		float_fromStringInner);
	kafBuffer_release(&view);
	KAF_XDECREF(s_buffer);
	return result;
}


void _kafFloat_exactDealloc(KafObject* _obj) { // 262
	KAF_FREELIST_FREE(floats, FLOATS, _obj, kafMem_objFree);
}

static void float_dealloc(KafObject* _op) { // 269
	if (KAFFLOAT_CHECKEXACT(_op))
		_kafFloat_exactDealloc(_op);
	else
		KAF_TYPE(_op)->free(_op);
}

double kafFloat_asDouble(KafObject* _op) { // 250
	KafNumberMethods* nb_{};
	KafObject* res_{};
	double val_{};

	if (_op == nullptr) {
		//kafErr_badArgument();
		return -1;
	}

	if (KAFFLOAT_CHECK(_op)) {
		return KAFFLOAT_AS_DOUBLE(_op);
	}

	nb_ = KAF_TYPE(_op)->asNumber;
	if (nb_ == nullptr or nb_->float_ == nullptr) {
		if (nb_ and nb_->index) {
			KafObject* res = _kafNumber_index(_op);
			if (!res) {
				return -1;
			}
			double val_ = kafLong_asDouble(res);
			KAF_DECREF(res);
			return val_;
		}
		//kafErr_format(_kafExcTypeError_, "must be real number, not %.50s",
			//KAF_TYPE(_op)->name);
		return -1;
	}

	res_ = (*nb_->float_) (_op);
	if (res_ == nullptr) {
		return -1;
	}
	if (!KAFFLOAT_CHECKEXACT(res_)) {
		if (!KAFFLOAT_CHECK(res_)) {
			//kafErr_format(_kafExcTypeError_,
				//"%.50s.__float__ returned non-float (type %.50s)",
				//KAF_TYPE(_op)->tp_name, KAF_TYPE(res_)->tp_name);
			KAF_DECREF(res_);
			return -1;
		}
		//if (kafErr_warnFormat(_kafExcDeprecationWarning_, 1,
			//"%.50s.__float__ returned non-float (type %.50s).  "
			//"The ability to return an instance of a strict subclass of float "
			//"is deprecated, and may be removed in a future version of kaf.",
			//KAF_TYPE(_op)->tp_name, KAF_TYPE(res_)->tp_name)) {
			//KAF_DECREF(res_);
			//return -1;
		//}
	}

	val_ = KAFFLOAT_AS_DOUBLE(res_);
	KAF_DECREF(res_);
	return val_;
}


// 314
#define CONVERT_TO_DOUBLE(_obj, _dbl)                     \
    if (KAFFLOAT_CHECK(_obj))                             \
        _dbl = KAFFLOAT_AS_DOUBLE(_obj);                   \
    else if (convert_toDouble(&(_obj), &(_dbl)) < 0)     \
        return _obj;


static KafIntT convert_toDouble(KafObject** _v, double* _dbl) { // 322
	KafObject* obj = *_v;

	if (KAFLONG_CHECK(obj)) {
		*_dbl = kafLong_asDouble(obj);
		if (*_dbl == -1.0 and kafErr_occurred()) {
			*_v = nullptr;
			return -1;
		}
	}
	else {
		*_v = KAF_NEWREF(KAF_NOTIMPLEMENTED);
		return -1;
	}
	return 0;
}

static KafObject* float_repr(KafFloatObject* _v) { // 341
	KafObject* result{};
	char* buf{};

	buf = kafOS_doubleToString(KAFFLOAT_AS_DOUBLE(_v),
		'r', 0, KAF_DTSF_ADD_DOT_0, nullptr);
	if (!buf) {
		//return kafErr_noMemory();
		return nullptr; //* kaf
	}
	result = _kafUStr_fromASCII(buf, strlen(buf));
	kafMem_dataFree(buf);
	return result;
}

static KafObject* float_richCompare(KafObject* _v, KafObject* _w, KafIntT _op) { // 373
	double i{}, j{};
	KafIntT r = 0;

	i = KAFFLOAT_AS_DOUBLE(_v);

	if (KAFFLOAT_CHECK(_w))
		j = KAFFLOAT_AS_DOUBLE(_w);

	else if (!isfinite(i)) {
		if (KAFLONG_CHECK(_w))
			j = 0.0;
		else
			goto Unimplemented;
	}

	else if (KAFLONG_CHECK(_w)) {
		KafIntT vsign = i == 0.0 ? 0 : i < 0.0 ? -1 : 1;
		KafIntT wsign = _kafLong_sign(_w);
		KafIntT exponent{};

		if (vsign != wsign) {
			i = (double)vsign;
			j = (double)wsign;
			goto Compare;
		}

		int64_t nbits64 = _kafLong_numBits(_w);
		if (nbits64 > DBL_MAX_EXP) {
			i = (double)vsign;
			j = wsign * 2.0;
			goto Compare;
		}
		KafIntT nbits = (KafIntT)nbits64;
		if (nbits <= 48) {
			j = kafLong_asDouble(_w);
			goto Compare;
		}
		if (vsign < 0) {
			i = -i;
			_op = _kafSwappedOp_[_op];
		}
		(void)frexp(i, (int*)&exponent);
		if (exponent < nbits) {
			i = 1.0;
			j = 2.0;
			goto Compare;
		}
		if (exponent > nbits) {
			i = 2.0;
			j = 1.0;
			goto Compare;
		}

		{
			double fracpart;
			double intpart;
			KafObject* result = nullptr;
			KafObject* vv = nullptr;
			KafObject* ww = _w;

			if (wsign < 0) {
				ww = kafNumber_negative(_w);
				if (ww == nullptr)
					goto Error;
			}
			else
				KAF_INCREF(ww);

			fracpart = modf(i, &intpart);
			vv = kafLong_fromDouble(intpart);
			if (vv == nullptr)
				goto Error;

			if (fracpart != 0.0) {
				KafObject* temp{};

				temp = _kafLong_lShift(ww, 1);
				if (temp == nullptr)
					goto Error;
				KAF_SETREF(ww, temp);

				temp = _kafLong_lShift(vv, 1);
				if (temp == nullptr)
					goto Error;
				KAF_SETREF(vv, temp);

				temp = kafNumber_or(vv, _kafLong_getOne());
				if (temp == nullptr)
					goto Error;
				KAF_SETREF(vv, temp);
			}

			r = kafObject_richCompareBool(vv, ww, _op);
			if (r < 0)
				goto Error;
			result = kafBool_fromLong(r);
Error:
			KAF_XDECREF(vv);
			KAF_XDECREF(ww);
			return result;
		}
	}

	else        /* w isn't float or int */
		goto Unimplemented;

Compare:
	switch (_op) {
	case KAF_EQ:
		r = i == j;
		break;
	case KAF_NE:
		r = i != j;
		break;
	case KAF_LE:
		r = i <= j;
		break;
	case KAF_GE:
		r = i >= j;
		break;
	case KAF_LT:
		r = i < j;
		break;
	case KAF_GT:
		r = i > j;
		break;
	}
	return kafBool_fromLong(r);

Unimplemented:
	return KAF_NOTIMPLEMENTED;
}

static KafHashT float_hash(KafFloatObject* _v) { // 549
	return _kaf_hashDouble((KafObject*)_v, _v->val);
}


static KafObject* float_add(KafObject* _v, KafObject* _w) { // 555
	double a{}, b{};
	CONVERT_TO_DOUBLE(_v, a);
	CONVERT_TO_DOUBLE(_w, b);
	a = a + b;
	return kafFloat_fromDouble(a);
}

static KafObject* float_sub(KafObject* _v, KafObject* _w) { // 565
	double a{}, b{};
	CONVERT_TO_DOUBLE(_v, a);
	CONVERT_TO_DOUBLE(_w, b);
	a = a - b;
	return kafFloat_fromDouble(a);
}

static KafObject* float_mul(KafObject* _v, KafObject* _w) { // 575
	double a{}, b{};
	CONVERT_TO_DOUBLE(_v, a);
	CONVERT_TO_DOUBLE(_w, b);
	a = a * b;
	return kafFloat_fromDouble(a);
}

static KafObject* float_div(KafObject* _v, KafObject* _w) { // 585
	double a{}, b{};
	CONVERT_TO_DOUBLE(_v, a);
	CONVERT_TO_DOUBLE(_w, b);
	if (b == 0.0) {
		//kafErr_setString(_kafExcZeroDivisionError_,
		//	"division by zero");
		return nullptr;
	}
	a = a / b;
	return kafFloat_fromDouble(a);
}

static KafObject* float_rem(KafObject* _v, KafObject* _w) { // 601
	double vx_{}, wx_{};
	double mod_{};
	CONVERT_TO_DOUBLE(_v, vx_);
	CONVERT_TO_DOUBLE(_w, wx_);
	if (wx_ == 0.0) {
		//kafErr_setString(_kafExcZeroDivisionError_,
			//"division by zero");
		return nullptr;
	}
	mod_ = fmod(vx_, wx_);
	if (mod_) {
		if ((wx_ < 0) != (mod_ < 0)) {
			mod_ += wx_;
		}
	}
	else {
		mod_ = copysign(0.0, wx_);
	}
	return kafFloat_fromDouble(mod_);
}

static void _float_divMod(double _vx, double _wx, double* _floorDiv, double* _mod) { // 629
	double div_{};
	*_mod = fmod(_vx, _wx);
	div_ = (_vx - *_mod) / _wx;
	if (*_mod) {
		if ((_wx < 0) != (*_mod < 0)) {
			*_mod += _wx;
			div_ -= 1.0;
		}
	}
	else {
		*_mod = copysign(0.0, _wx);
	}
	if (div_) {
		*_floorDiv = floor(div_);
		if (div_ - *_floorDiv > 0.5) {
			*_floorDiv += 1.0;
		}
	}
	else {
		*_floorDiv = copysign(0.0, _vx / _wx);
	}
}

static KafObject* float_divmod(KafObject* _v, KafObject* _w) { // 667
	double vx_{}, wx_{};
	double mod_{}, floorDiv{};
	CONVERT_TO_DOUBLE(_v, vx_);
	CONVERT_TO_DOUBLE(_w, wx_);
	if (wx_ == 0.0) {
		//kafErr_setString(_kafExcZeroDivisionError_, "division by zero");
		return nullptr;
	}
	_float_divMod(vx_, wx_, &floorDiv, &mod_);
	return kaf_buildValue("(dd)", floorDiv, mod_);
}

static KafObject* float_floorDiv(KafObject* _v, KafObject* _w) { // 682
	double vx_{}, wx_{};
	double mod_{}, floorDiv{};
	CONVERT_TO_DOUBLE(_v, vx_);
	CONVERT_TO_DOUBLE(_w, wx_);
	if (wx_ == 0.0) {
		//kafErr_setString(_kafExcZeroDivisionError_, "division by zero");
		return nullptr;
	}
	_float_divMod(vx_, wx_, &floorDiv, &mod_);
	return kafFloat_fromDouble(floorDiv);
}

#define DOUBLE_IS_ODD_INTEGER(_x) (fmod(fabs(_x), 2.0) == 1.0) // 698


static KafObject* float_pow(KafObject* _v,
	KafObject* _w, KafObject* _z) { // 701
	double iv_{}, iw_{}, ix_{};
	KafIntT negateResult = 0;

	if ((KafObject*)_z != KAF_NONE) {
		//kafErr_setString(_kafExcTypeError_, "pow() 3rd argument not "
			//"allowed unless all arguments are integers");
		return nullptr;
	}

	CONVERT_TO_DOUBLE(_v, iv_);
	CONVERT_TO_DOUBLE(_w, iw_);
	if (iw_ == 0) {
		return kafFloat_fromDouble(1.0);
	}
	if (isnan(iv_)) {
		return kafFloat_fromDouble(iv_);
	}
	if (isnan(iw_)) {
		return kafFloat_fromDouble(iv_ == 1.0 ? 1.0 : iw_);
	}
	if (isinf(iw_)) {
		iv_ = fabs(iv_);
		if (iv_ == 1.0)
			return kafFloat_fromDouble(1.0);
		else if ((iw_ > 0.0) == (iv_ > 1.0))
			return kafFloat_fromDouble(fabs(iw_));
		else
			return kafFloat_fromDouble(0.0);
	}
	if (isinf(iv_)) {
		KafIntT iw_is_odd = DOUBLE_IS_ODD_INTEGER(iw_);
		if (iw_ > 0.0)
			return kafFloat_fromDouble(iw_is_odd ? iv_ : fabs(iv_));
		else
			return kafFloat_fromDouble(iw_is_odd ?
				copysign(0.0, iv_) : 0.0);
	}
	if (iv_ == 0.0) {
		KafIntT iw_is_odd = DOUBLE_IS_ODD_INTEGER(iw_);
		if (iw_ < 0.0) {
			//kafErr_setString(_kafExcZeroDivisionError_,
				//"zero to a negative power");
			return nullptr;
		}
		return kafFloat_fromDouble(iw_is_odd ? iv_ : 0.0);
	}

	if (iv_ < 0.0) {

		if (iw_ != floor(iw_)) {
			//return _kafComplexType_.asNumber->power(_v, _w, _z);
		}
		iv_ = -iv_;
		negateResult = DOUBLE_IS_ODD_INTEGER(iw_);
	}

	if (iv_ == 1.0) {
		return kafFloat_fromDouble(negateResult ? -1.0 : 1.0);
	}

	errno = 0;
	ix_ = pow(iv_, iw_);
	_kaf_adjustErange1(ix_);
	if (negateResult)
		ix_ = -ix_;

	if (errno != 0) {
		//kafErr_setFromErrno(errno == ERANGE ? _kafExcOverflowError_ :
			//_kafExcValueError_);
		return nullptr;
	}
	return kafFloat_fromDouble(ix_);
}


#undef DOUBLE_IS_ODD_INTEGER // 819

static KafObject* float_neg(KafFloatObject* _v) { // 821
	return kafFloat_fromDouble(-_v->val);
}

static KafObject* float_abs(KafFloatObject* _v) { // 827
	return kafFloat_fromDouble(fabs(_v->val));
}

static KafIntT float_bool(KafFloatObject* _v) { // 833
	return _v->val != 0.0;
}



static KafObject* float___trunc__Impl(KafObject* _self) { // 872
	return kafLong_fromDouble(KAFFLOAT_AS_DOUBLE(_self));
}


// 943
#if _KAF_SHORT_FLOAT_REPR == 1
/* version of double_round that uses the correctly-rounded string<->double
conversions from kaf/doubleToAscii.cpp */

static KafObject* double_round(double x, KafIntT ndigits) { // 947

	double rounded{};
	KafSizeT buflen{}, mybuflen = 100;
	char* buf{}, * buf_end{}, shortbuf[100]{}, * mybuf = shortbuf;
	int decpt{}, sign{};
	KafObject* result = nullptr;
	_KAF_SET_53BIT_PRECISION_HEADER;

	/* round to a decimal string */
	_KAF_SET_53BIT_PRECISION_START;
	buf = _kaf_dgDoubletoASCII(x, 3, ndigits, &decpt, &sign, &buf_end);
	_KAF_SET_53BIT_PRECISION_END;
	if (buf == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}

	/* Get new buffer if shortbuf is too small.  Space needed <= buf_end -
	buf + 8: (1 extra for '0', 1 for sign, 5 for exp, 1 for '\0').  */
	buflen = buf_end - buf;
	if (buflen + 8 > mybuflen) {
		mybuflen = buflen + 8;
		mybuf = (char*)kafMem_dataAlloc(mybuflen);
		if (mybuf == nullptr) {
			//kafErr_noMemory();
			goto exit;
		}
	}
	/* copy buf to mybuf, adding exponent, sign and leading 0 */
	kafOS_snprintf(mybuf, mybuflen, "%s0%se%d", (sign ? "-" : ""),
		buf, decpt - (int)buflen);

	/* and convert the resulting string back to a double */
	errno = 0;
	_KAF_SET_53BIT_PRECISION_START;
	rounded = _kaf_dgStrToDouble(mybuf, nullptr);
	_KAF_SET_53BIT_PRECISION_END;
	if (errno == ERANGE && fabs(rounded) >= 1.)
		kafErr_setString(_kafExcOverflowError_,
			"القيمة المقربة كبيرة جدا ولا يمكن عرضها");
	else
		result = kafFloat_fromDouble(rounded);

	/* done computing value;  now clean up */
	if (mybuf != shortbuf)
		kafMem_dataFree(mybuf);
exit:
	_kaf_dgFreeDoubleToASCII(buf);
	return result;
}

#else  // _KAF_SHORT_FLOAT_REPR == 0

#endif // 1050




static KafObject* float___round__Impl(KafObject* _self,
	KafObject* _oNDigits) { // 1065
	double x{}, rounded{};
	KafSizeT ndigits;

	x = kafFloat_asDouble(_self);
	if (_oNDigits == KAF_NONE) {
		rounded = round(x);
		if (fabs(x - rounded) == 0.5)
			rounded = 2.0 * round(x / 2.0);
		return kafLong_fromDouble(rounded);
	}

	ndigits = kafNumber_asSizeT(_oNDigits, nullptr);
	if (ndigits == -1 and kafErr_occurred())
		return nullptr;

	/* nans and infinities round to themselves */
	if (!isfinite(x))
		return kafFloat_fromDouble(x);

#define NDIGITS_MAX ((int)((DBL_MANT_DIG-DBL_MIN_EXP) * 0.30103))
#define NDIGITS_MIN (-(int)((DBL_MAX_EXP + 1) * 0.30103))
	if (ndigits > NDIGITS_MAX)
		/* return x */
		return kafFloat_fromDouble(x);
	else if (ndigits < NDIGITS_MIN)
		/* return 0.0, but with sign of x */
		return kafFloat_fromDouble(0.0 * x);
	else
		/* finite x, and ndigits is not unreasonably large */
		return double_round(x, (int)ndigits);
#undef NDIGITS_MAX
#undef NDIGITS_MIN
}

static KafObject* float_float(KafObject* _v) { // 1079
	if (KAFFLOAT_CHECKEXACT(_v)) {
		return KAF_NEWREF(_v);
	}
	else {
		return kafFloat_fromDouble(((KafFloatObject*)_v)->val);
	}
}



static KafObject* float_subTypeNew(KafTypeObject*, KafObject*); // 1563

static KafObject* float_newImpl(KafTypeObject* _type, KafObject* _x
) { // 1575
	if (_type != &_kafFloatType_) {
		if (_x == nullptr) {
			_x = _kafLong_getZero();
		}
		return float_subTypeNew(_type, _x); /* Wimp out */
	}

	if (_x == nullptr) {
		return kafFloat_fromDouble(0.0);
	}
	if (KAFUSTR_CHECKEXACT(_x))
		return kafFloat_fromString(_x);
	return kafNumber_float(_x);
}

static KafObject* float_subTypeNew(KafTypeObject* _type, KafObject* _x) { // 1610
	KafObject* tmp{}, * newobj{};

	tmp = float_newImpl(&_kafFloatType_, _x);
	if (tmp == nullptr)
		return nullptr;
	newobj = _type->alloc(_type, 0);
	if (newobj == nullptr) {
		KAF_DECREF(tmp);
		return nullptr;
	}
	((KafFloatObject*)newobj)->val = ((KafFloatObject*)tmp)->val;
	KAF_DECREF(tmp);
	return newobj;
}

static KafObject* float_vectorCall(KafObject* _type, KafObject* const* _args,
	KafUSizeT _nargsf, KafObject* _kwnames) { // 1621
	if (!_KAFARG_NOKWNAMES("عشري", _kwnames)) {
		return nullptr;
	}

	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (!_KAFARG_CHECKPOSITIONAL("عشري", nargs, 0, 1)) {
		return nullptr;
	}

	KafObject* x = nargs >= 1 ? _args[0] : nullptr;
	return float_newImpl(KAFTYPE_CAST(_type), x);
}



#define UNKNOWN_FORMAT KafFloatFormatType::Kaf_Float_Format_Unknown
#define IEEE_BIG_ENDIAN_FORMAT KafFloatFormatType::Kaf_Float_Format_IEEE_Big_Endian
#define IEEE_LITTLE_ENDIAN_FORMAT KafFloatFormatType::Kaf_Float_Format_IEEE_Little_Endian

#define FLOAT_FORMAT (_kafRuntime_.floatState.floatFormat)
#define DOUBLE_FORMAT (_kafRuntime_.floatState.doubleFormat)



static KafObject* float___format___impl(KafObject* _self, KafObject* _formatSpec) { // 1758
	KafUStrWriter writer{};
	KafIntT ret{};

	_kafUStrWriter_init(&writer);
	ret = _kafFloat_formatAdvancedWriter(&writer, _self,
		_formatSpec, 0, KAFUSTR_GET_LENGTH(_formatSpec));
	if (ret == -1) {
		_kafUStrWriter_dealloc(&writer);
		return nullptr;
	}
	return _kafUStrWriter_finish(&writer);
}

static KafMethodDef _floatMethods_[] = { // 1781
	//FLOAT_FROM_NUMBER_METHODDEF
	//FLOAT_CONJUGATE_METHODDEF
	//FLOAT___TRUNC___METHODDEF
	//FLOAT___FLOOR___METHODDEF
	//FLOAT___CEIL___METHODDEF
	FLOAT___ROUND___METHODDEF
	//FLOAT_AS_INTEGER_RATIO_METHODDEF
	//FLOAT_FROMHEX_METHODDEF
	//FLOAT_HEX_METHODDEF
	//FLOAT_IS_INTEGER_METHODDEF
	//FLOAT___GETNEWARGS___METHODDEF
	//FLOAT___GETFORMAT___METHODDEF
	FLOAT___FORMAT___METHODDEF
	{nullptr,              nullptr}           /* sentinel */
};


static KafNumberMethods _floatAsNumber_ = { // 1811
	.add_ = float_add,
	.subtract = float_sub,
	.multiply = float_mul,
	.remainder = float_rem,
	.divmod = float_divmod,
	.power = float_pow,
	.negative = (UnaryFunc)float_neg,
	.positive = float_float,
	.absolute = (UnaryFunc)float_abs,
	.bool_ = (Inquiry)float_bool,
	.invert = 0,
	.lshift = 0,
	.rshift = 0,
	.and_ = 0,
	.xor_ = 0,
	.or_ = 0,
	.int_ = float___trunc__Impl,
	.reserved = 0,
	.float_ = float_float,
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
	.floorDivide = float_floorDiv,
	.trueDivide = float_div,
	.inplaceFloorDivide = 0,
	.inplaceTrueDivide = 0,
};

KafTypeObject _kafFloatType_ = { // 1847
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "عشري",
	.basicSize = sizeof(KafFloatObject),
	.itemSize = 0,
	.dealloc = (Destructor)float_dealloc,
	.repr = (ReprFunc)float_repr,
	.asNumber = &_floatAsNumber_,
	.hash = (HashFunc)float_hash,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE |
		_KAF_TPFLAGS_MATCH_SELF,
	.richCompare = float_richCompare,
	.methods = _floatMethods_,
	.versionTag = _KAF_TYPE_VERSION_FLOAT,
	.vectorCall = (VectorCallFunc)float_vectorCall,
};










KafIntT kafFloat_initTypes(KafInterpreter* _interp) { // 1951
	/* Init float info */
	if (_kafStructSequence_initBuiltin(_interp, &_floatInfoType_,
		nullptr /*&_floatInfoDesc_*/) < 0) {
		//return KAFSTATUS_ERR("can't init float info type");
		return -1; //* kaf
	}

	return 1; //* kaf
}






KafIntT kafFloat_pack8(double _x, char* _data, KafIntT _le) { // 2236
	unsigned char* p = (unsigned char*)_data;
	if (DOUBLE_FORMAT == UNKNOWN_FORMAT) {
		unsigned char sign{};
		int e{};
		double f{};
		KafUIntT fhi{}, flo{};
		KafIntT incr = 1;

		if (_le) {
			p += 7;
			incr = -1;
		}

		if (_x < 0) {
			sign = 1;
			_x = -_x;
		}
		else
			sign = 0;

		f = frexp(_x, &e);

		/* Normalize f to be in the range [1.0, 2.0) */
		if (0.5 <= f and f < 1.0) {
			f *= 2.0;
			e--;
		}
		else if (f == 0.0)
			e = 0;
		else {
			kafErr_setString(_kafExcSystemError_,
				"frexp() النتيجة خارج النطاق");
			return -1;
		}

		if (e >= 1024)
			goto Overflow;
		else if (e < -1022) {
			/* Gradual underflow */
			f = ldexp(f, 1022 + e);
			e = 0;
		}
		else if (!(e == 0 and f == 0.0)) {
			e += 1023;
			f -= 1.0; /* Get rid of leading 1 */
		}

		/* fhi receives the high 28 bits; flo the low 24 bits (== 52 bits) */
		f *= 268435456.0; /* 2**28 */
		fhi = (unsigned int)f; /* Truncate */

		f -= (double)fhi;
		f *= 16777216.0; /* 2**24 */
		flo = (unsigned int)(f + 0.5); /* Round */
		if (flo >> 24) {
			/* The carry propagated out of a string of 24 1 bits. */
			flo = 0;
			++fhi;
			if (fhi >> 28) {
				/* And it also propagated out of the next 28 bits. */
				fhi = 0;
				++e;
				if (e >= 2047)
					goto Overflow;
			}
		}

		/* First byte */
		*p = (sign << 7) | (e >> 4);
		p += incr;

		/* Second byte */
		*p = (unsigned char)(((e & 0xF) << 4) | (fhi >> 24));
		p += incr;

		/* Third byte */
		*p = (fhi >> 16) & 0xFF;
		p += incr;

		/* Fourth byte */
		*p = (fhi >> 8) & 0xFF;
		p += incr;

		/* Fifth byte */
		*p = fhi & 0xFF;
		p += incr;

		/* Sixth byte */
		*p = (flo >> 16) & 0xFF;
		p += incr;

		/* Seventh byte */
		*p = (flo >> 8) & 0xFF;
		p += incr;

		/* Eighth byte */
		*p = flo & 0xFF;
		/* p += incr; */

		/* Done */
		return 0;

Overflow:
		kafErr_setString(_kafExcOverflowError_,
			"العدد العشري كبير جداً ولا يمكن تغليفه في تنسيق d (عشري مضاعف)");
		return -1;
	}
	else {
		const unsigned char* s = (unsigned char*)&_x;
		KafIntT i{}, incr = 1;

		if ((DOUBLE_FORMAT == IEEE_LITTLE_ENDIAN_FORMAT and !_le)
			or (DOUBLE_FORMAT == IEEE_BIG_ENDIAN_FORMAT and _le)) {
			p += 7;
			incr = -1;
		}

		for (i = 0; i < 8; i++) {
			*p = *s++;
			p += incr;
		}
		return 0;
	}
}


double kafFloat_unpack8(const char* data, KafIntT le) { // 2462
	unsigned char* p = (unsigned char*)data;
	if (DOUBLE_FORMAT == UNKNOWN_FORMAT) {
		unsigned char sign{};
		KafIntT e{};
		KafUIntT fhi{}, flo{};
		double x{};
		KafIntT incr = 1;

		if (le) {
			p += 7;
			incr = -1;
		}

		/* First byte */
		sign = (*p >> 7) & 1;
		e = (*p & 0x7F) << 4;

		p += incr;

		/* Second byte */
		e |= (*p >> 4) & 0xF;
		fhi = (*p & 0xF) << 24;
		p += incr;

		if (e == 2047) {
			//kafErr_setString(
			//	_kafExcValueError_,
			//	"can't unpack IEEE 754 special value "
			//	"on non-IEEE platform");
			return -1.0;
		}

		/* Third byte */
		fhi |= *p << 16;
		p += incr;

		/* Fourth byte */
		fhi |= *p << 8;
		p += incr;

		/* Fifth byte */
		fhi |= *p;
		p += incr;

		/* Sixth byte */
		flo = *p << 16;
		p += incr;

		/* Seventh byte */
		flo |= *p << 8;
		p += incr;

		/* Eighth byte */
		flo |= *p;

		x = (double)fhi + (double)flo / 16777216.0; /* 2**24 */
		x /= 268435456.0; /* 2**28 */

		if (e == 0)
			e = -1022;
		else {
			x += 1.0;
			e -= 1023;
		}
		x = ldexp(x, e);

		if (sign)
			x = -x;

		return x;
	}
	else {
		double x{};

		if ((DOUBLE_FORMAT == IEEE_LITTLE_ENDIAN_FORMAT && !le)
			or (DOUBLE_FORMAT == IEEE_BIG_ENDIAN_FORMAT && le)) {
			char buf[8];
			char* d = &buf[7];
			KafIntT i{};

			for (i = 0; i < 8; i++) {
				*d-- = *p++;
			}
			memcpy(&x, buf, 8);
		}
		else {
			memcpy(&x, p, 8);
		}

		return x;
	}
}
