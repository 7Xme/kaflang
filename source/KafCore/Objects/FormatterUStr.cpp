#include "kaf.h"

#include "KafCore_FileUtils.h"
#include "KafCore_Long.h"
#include <locale.h>


static void unknown_presentationType(KafUCS4 _presentationType,
	const char* _typeName) { // 13
	/* %c might be out-of-range, hence the two cases. */
	if (_presentationType > 32 and _presentationType < 128)
		kafErr_format(_kafExcValueError_,
			"رمز تنسيق غير معروف '%c' "
			"لكائن من النوع '%.200s'",
			(char)_presentationType,
			_typeName);
	else
		kafErr_format(_kafExcValueError_,
			"رمز تنسيق غير معروف '\\x%x' "
			"لكائن من النوع '%.200s'",
			(unsigned int)_presentationType,
			_typeName);
}



static KafIntT get_integer(KafObject* str, KafSizeT* ppos, KafSizeT end,
	KafSizeT* result) { // 59
	KafSizeT accumulator, digitval, pos = *ppos;
	KafIntT numdigits{};
	KafIntT kind = KAFUSTR_KIND(str);
	const void* data = KAFUSTR_DATA(str);

	accumulator = numdigits = 0;
	for (; pos < end; pos++, numdigits++) {
		digitval = KAF_USTR_TODECIMAL(KAFUSTR_READ(kind, data, pos));
		if (digitval < 0)
			break;
		if (accumulator > (KAF_SIZET_MAX - digitval) / 10) {
			kafErr_format(_kafExcValueError_,
				"تم تمرير الكثير من الأرقام في النص المنسق");
			*ppos = pos;
			return -1;
		}
		accumulator = accumulator * 10 + digitval;
	}
	*ppos = pos;
	*result = accumulator;
	return numdigits;
}

KAF_LOCAL_INLINE(KafIntT) is_alignmentToken(KafUCS4 _c) { // 97
	switch (_c) {
	case '<': case '>': case '=': case '^':
		return 1;
	default:
		return 0;
	}
}

/* returns true if this character is a sign element */
KAF_LOCAL_INLINE(KafIntT) is_signElement(KafUCS4 _c) { // 109
	switch (_c) {
	case ' ': case '+': case '-':
		return 1;
	default:
		return 0;
	}
}

enum LocaleType { // 121
	LT_NO_LOCALE = 0,
	LT_DEFAULT_LOCALE = ',',
	LT_UNDERSCORE_LOCALE = '_',
	LT_UNDER_FOUR_LOCALE,
	LT_CURRENT_LOCALE
};

class InternalFormatSpec { // 129
public:
	KafUCS4 fillChar{};
	KafUCS4 align{};
	KafIntT alternate{};
	KafIntT noNeg0{};
	KafUCS4 sign{};
	KafSizeT width{};
	LocaleType thousandsSeparators{};
	KafSizeT precision{};
	KafUCS4 type{};
};


static KafIntT parseInternal_renderFormatSpec(KafObject* _obj,
	KafObject* _formatSpec, KafSizeT _start, KafSizeT _end,
	InternalFormatSpec* _format,
	wchar_t _defaultType /* //* kaf */,
	char _defaultAlign) { // 148
	KafSizeT pos = _start;
	KafIntT kind = KAFUSTR_KIND(_formatSpec);
	const void* data = KAFUSTR_DATA(_formatSpec);
#define READ_spec(index) KAFUSTR_READ(kind, data, index)

	KafSizeT consumed{};
	KafIntT align_specified = 0;
	KafIntT fill_char_specified = 0;

	_format->fillChar = ' ';
	_format->align = _defaultAlign;
	_format->alternate = 0;
	_format->noNeg0 = 0;
	_format->sign = '\0';
	_format->width = -1;
	_format->thousandsSeparators = LocaleType::LT_NO_LOCALE;
	_format->precision = -1;
	_format->type = _defaultType;

	if (_end - pos >= 2 and is_alignmentToken(READ_spec(pos + 1))) {
		_format->align = READ_spec(pos + 1);
		_format->fillChar = READ_spec(pos);
		fill_char_specified = 1;
		align_specified = 1;
		pos += 2;
	}
	else if (_end - pos >= 1 and is_alignmentToken(READ_spec(pos))) {
		_format->align = READ_spec(pos);
		align_specified = 1;
		++pos;
	}

	if (_end - pos >= 1 and is_signElement(READ_spec(pos))) {
		_format->sign = READ_spec(pos);
		++pos;
	}

	if (_end - pos >= 1 and READ_spec(pos) == 'z') {
		_format->noNeg0 = 1;
		++pos;
	}

	if (_end - pos >= 1 and READ_spec(pos) == '#') {
		_format->alternate = 1;
		++pos;
	}

	if (!fill_char_specified and _end - pos >= 1 and READ_spec(pos) == '0') {
		_format->fillChar = '0';
		if (!align_specified and _defaultAlign == '>') {
			_format->align = '=';
		}
		++pos;
	}

	consumed = get_integer(_formatSpec, &pos, _end, &_format->width);
	if (consumed == -1)
		/* Overflow error. Exception already set. */
		return 0;

	if (consumed == 0)
		_format->width = -1;

	if (_end - pos and READ_spec(pos) == ',') {
		_format->thousandsSeparators = LT_DEFAULT_LOCALE;
		++pos;
	}
	if (_end - pos and READ_spec(pos) == '_') {
		if (_format->thousandsSeparators != LT_NO_LOCALE) {
			//invalid_commaAndUnderscore();
			return 0;
		}
		_format->thousandsSeparators = LT_UNDERSCORE_LOCALE;
		++pos;
	}
	if (_end - pos and READ_spec(pos) == ',') {
		if (_format->thousandsSeparators == LT_UNDERSCORE_LOCALE) {
			//invalid_commaAndUnderscore();
			return 0;
		}
	}

	/* Parse field precision */
	if (_end - pos and READ_spec(pos) == '.') {
		++pos;

		consumed = get_integer(_formatSpec, &pos, _end, &_format->precision);
		if (consumed == -1)
			/* Overflow error. Exception already set. */
			return 0;

		if (consumed == 0) {
			kafErr_format(_kafExcValueError_,
				"قيمة معرف التنسيق مفقودة");
			return 0;
		}

	}

	/* Finally, parse the type field. */

	if (_end - pos > 1) {
		KafObject* actual_format_spec = kafUStr_fromKindAndData(kind,
			(char*)data + kind * _start,
			_end - _start);
		if (actual_format_spec != nullptr) {
			//kafErr_format(_kafExcValueError_,
			//	"Invalid format specifier '%U' for object of type '%.200s'",
			//	actual_format_spec, KAF_TYPE(_obj)->name);
			KAF_DECREF(actual_format_spec);
		}
		return 0;
	}

	if (_end - pos == 1) {
		_format->type = READ_spec(pos);
		++pos;
	}


	if (_format->thousandsSeparators) {
		switch (_format->type) { //* kaf
		case L'ف':
		case L'ه':
		case L'ط':
		case L'ع':
		//case 'd':
		//case 'e':
		//case 'f':
		//case 'g':
		//case 'E':
		//case 'G':
		case '%':
		//case 'F':
		case '\0':
			/* These are allowed.*/
			break;
		case L'ث':
		case L'م':
		case L'س':
		//case 'b':
		//case 'o':
		//case 'x':
		//case 'X':
			if (_format->thousandsSeparators == LocaleType::LT_UNDERSCORE_LOCALE) {
				_format->thousandsSeparators = LocaleType::LT_UNDER_FOUR_LOCALE;
				break;
			}
			KAF_FALLTHROUGH;
		default:
			//invalid_thousandsSeparatorType(_format->thousandsSeparators, _format->type);
			return 0;
		}
	}

	return 1;
}




/* Calculate the padding needed. */
static void calc_padding(KafSizeT _nchars, KafSizeT _width, KafUCS4 _align,
	KafSizeT *_nLPadding, KafSizeT* _nRPadding, KafSizeT* _nTotal) { // 336
	if (_width >= 0) {
		if (_nchars > _width)
			*_nTotal = _nchars;
		else
			*_nTotal = _width;
	}
	else {
		/* not specified, use all of the chars and no more */
		*_nTotal = _nchars;
	}

	/* Figure out how much leading space we need, based on the
	aligning */
	if (_align == '>')
		*_nLPadding = *_nTotal - _nchars;
	else if (_align == '^')
		*_nLPadding = (*_nTotal - _nchars) / 2;
	else if (_align == '<' || _align == '=')
		*_nLPadding = 0;
	else {
		/* We should never have an unspecified alignment. */
		KAF_UNREACHABLE();
	}

	*_nRPadding = *_nTotal - _nchars - *_nLPadding;
}

/* Do the padding, and return a pointer to where the caller-supplied
content goes. */
static KafIntT fill_padding(KafUStrWriter* _writer,
	KafSizeT _nchars, KafUCS4 _fillChar,
	KafSizeT _nLPadding, KafSizeT _nRPadding) { // 368
	KafSizeT pos{};

	/* Pad on left. */
	if (_nLPadding) {
		pos = _writer->pos;
		_kafUStr_fastFill(_writer->buffer, pos, _nLPadding, _fillChar);
	}

	/* Pad on right. */
	if (_nRPadding) {
		pos = _writer->pos + _nchars + _nLPadding;
		_kafUStr_fastFill(_writer->buffer, pos, _nRPadding, _fillChar);
	}

	/* Pointer to the user content. */
	_writer->pos += _nLPadding;
	return 0;
}




/************************************************************************/
/*********** common routines for numeric formatting *********************/
/************************************************************************/

/* Locale info needed for formatting integers and the part of floats
before and including the decimal. Note that locales only support
8-bit chars, not unicode. */
class LocaleInfo { // 402
public:
	KafObject* decimalPoint{};
	KafObject* thousandsSep{};
	const char* grouping{};
	char* groupingBuffer{};
};

#define LOCALEINFO_STATIC_INIT {0, 0, 0, 0}

class NumberFieldWidths { // 413
public:
	KafSizeT nLPadding{};
	KafSizeT nPrefix{};
	KafSizeT nSPadding{};
	KafSizeT nRPadding{};
	char sign{};
	KafSizeT nSign{};      /* number of digits needed for sign (0/1) */
	KafSizeT nGroupedDigits{}; /* Space taken up by the digits, including
	any grouping chars. */
	KafSizeT nDecimal{};   /* 0 if only an integer */
	KafSizeT nRemainder{}; /* Digits in decimal and/or exponent part,
	excluding the decimal itself, if
	present. */

	/* These 2 are not the widths of fields, but are needed by
	STRINGLIB_GROUPING. */
	KafSizeT nDigits{};    /* The number of digits before a decimal
	or exponent. */
	KafSizeT nMinWidth{}; /* The min_width we used when we computed
	the n_grouped_digits width. */
};

static void parse_number(KafObject* _s, KafSizeT _pos, KafSizeT _end,
	KafSizeT *_nRemainder, KafIntT* _hasDecimal) { // 446
	KafSizeT remainder{};
	KafIntT kind = KAFUSTR_KIND(_s);
	const void *data = KAFUSTR_DATA(_s);

	while (_pos<_end and KAF_ISDIGIT(KAFUSTR_READ(kind, data, _pos)))
		++_pos;
	remainder = _pos;

	/* Does remainder start with a decimal point? */
	*_hasDecimal = _pos<_end and KAFUSTR_READ(kind, data, remainder) == '.';

	/* Skip the decimal point. */
	if (*_hasDecimal)
		remainder++;

	*_nRemainder = _end - remainder;
}

static KafSizeT calc_numberWidths(NumberFieldWidths* _spec, KafSizeT _nPrefix,
	KafUCS4 _signChar, KafSizeT _nStart,
	KafSizeT _nEnd, KafSizeT _nRemainder,
	KafIntT _hasDecimal, const LocaleInfo* _locale,
	const InternalFormatSpec* _format, KafUCS4* _maxChar) { // 473
	KafSizeT nNonDigitNonPadding{};
	KafSizeT nPadding{};

	_spec->nDigits = _nEnd - _nStart - _nRemainder - (_hasDecimal?1:0);
	_spec->nLPadding = 0;
	_spec->nPrefix = _nPrefix;
	_spec->nDecimal = _hasDecimal ? KAFUSTR_GET_LENGTH(_locale->decimalPoint) : 0;
	_spec->nRemainder = _nRemainder;
	_spec->nSPadding = 0;
	_spec->nRPadding = 0;
	_spec->sign = '\0';
	_spec->nSign = 0;

	/* compute the various parts we're going to write */
	switch (_format->sign) {
	case '+':
		/* always put a + or - */
		_spec->nSign = 1;
		_spec->sign = (_signChar == '-' ? '-' : '+');
		break;
	case ' ':
		_spec->nSign = 1;
		_spec->sign = (_signChar == '-' ? '-' : ' ');
		break;
	default:
		/* Not specified, or the default (-) */
		if (_signChar == '-') {
			_spec->nSign = 1;
			_spec->sign = '-';
		}
	}

	/* The number of chars used for non-digits and non-padding. */
	nNonDigitNonPadding = _spec->nSign + _spec->nPrefix + _spec->nDecimal +
		_spec->nRemainder;

	/* min_width can go negative, that's okay. format->width == -1 means
	we don't care. */
	if (_format->fillChar == '0' and _format->align == '=')
		_spec->nMinWidth = _format->width - nNonDigitNonPadding;
	else
		_spec->nMinWidth = 0;

	if (_spec->nDigits == 0)
		_spec->nGroupedDigits = 0;
	else {
		KafUCS4 groupingMaxchar{};
		_spec->nGroupedDigits = _kafUStr_insertThousandsGrouping(
			nullptr, 0,
			nullptr, 0, _spec->nDigits,
			_spec->nMinWidth,
			_locale->grouping, _locale->thousandsSep, &groupingMaxchar);
		if (_spec->nGroupedDigits == -1) {
			return -1;
		}
		*_maxChar = KAF_MAX(*_maxChar, groupingMaxchar);
	}

	nPadding = _format->width -
		(nNonDigitNonPadding + _spec->nGroupedDigits);
	if (nPadding > 0) {
		/* Some padding is needed. Determine if it's left, space, or right. */
		switch (_format->align) {
		case '<':
			_spec->nRPadding = nPadding;
			break;
		case '^':
			_spec->nLPadding = nPadding / 2;
			_spec->nRPadding = nPadding - _spec->nLPadding;
			break;
		case '=':
			_spec->nSPadding = nPadding;
			break;
		case '>':
			_spec->nLPadding = nPadding;
			break;
		default:
			/* Shouldn't get here */
			KAF_UNREACHABLE();
		}
	}

	if (_spec->nLPadding or _spec->nSPadding or _spec->nRPadding)
		*_maxChar = KAF_MAX(*_maxChar, _format->fillChar);

	if (_spec->nDecimal)
		*_maxChar = KAF_MAX(*_maxChar, KAFUSTR_MAX_CHAR_VALUE(_locale->decimalPoint));

	return _spec->nLPadding + _spec->nSign + _spec->nPrefix +
		_spec->nSPadding + _spec->nGroupedDigits + _spec->nDecimal +
		_spec->nRemainder + _spec->nRPadding;
}


static KafIntT fill_number(KafUStrWriter* _writer, const NumberFieldWidths* _spec,
	KafObject* _digits, KafSizeT _dStart,
	KafObject* prefix, KafSizeT _pStart,
	KafUCS4 _fillChar, LocaleInfo* _locale, KafIntT _toupper) { // 602
	/* Used to keep track of digits, decimal, and remainder. */
	KafSizeT dPos = _dStart;
	const int kind = _writer->kind;
	const void *data = _writer->data;
	KafSizeT r{};

	if (_spec->nLPadding) {
		_kafUStr_fastFill(_writer->buffer,
			_writer->pos, _spec->nLPadding, _fillChar);
		_writer->pos += _spec->nLPadding;
	}
	if (_spec->nSign == 1) {
		KAFUSTR_WRITE(kind, data, _writer->pos, _spec->sign);
		_writer->pos++;
	}
	if (_spec->nPrefix) {
		_kafUStr_fastCopyCharacters(_writer->buffer, _writer->pos,
			prefix, _pStart,
			_spec->nPrefix);
		if (_toupper) {
			KafSizeT t;
			for (t = 0; t < _spec->nPrefix; t++) {
				KafUCS4 c = KAFUSTR_READ(kind, data, _writer->pos + t);
				c = KAF_TOUPPER(c);
				KAFUSTR_WRITE(kind, data, _writer->pos + t, c);
			}
		}
		_writer->pos += _spec->nPrefix;
	}
	if (_spec->nSPadding) {
		_kafUStr_fastFill(_writer->buffer,
			_writer->pos, _spec->nSPadding, _fillChar);
		_writer->pos += _spec->nSPadding;
	}

	if (_spec->nDigits != 0) {
		/* Fill the digits with InsertThousandsGrouping. */
		r = _kafUStr_insertThousandsGrouping(
			_writer, _spec->nGroupedDigits,
			_digits, dPos, _spec->nDigits,
			_spec->nMinWidth,
			_locale->grouping, _locale->thousandsSep, nullptr);
		if (r == -1)
			return -1;
		dPos += _spec->nDigits;
	}
	if (_toupper) {
		KafSizeT t{};
		for (t = 0; t < _spec->nGroupedDigits; t++) {
			KafUCS4 c = KAFUSTR_READ(kind, data, _writer->pos + t);
			c = KAF_TOUPPER(c);
			if (c > 127) {
				kafErr_setString(_kafExcSystemError_, "non-ascii grouped digit");
				return -1;
			}
			KAFUSTR_WRITE(kind, data, _writer->pos + t, c);
		}
	}
	_writer->pos += _spec->nGroupedDigits;

	if (_spec->nDecimal) {
		_kafUStr_fastCopyCharacters(
			_writer->buffer, _writer->pos,
			_locale->decimalPoint, 0, _spec->nDecimal);
		_writer->pos += _spec->nDecimal;
		dPos += 1;
	}

	if (_spec->nRemainder) {
		_kafUStr_fastCopyCharacters(
			_writer->buffer, _writer->pos,
			_digits, dPos, _spec->nRemainder);
		_writer->pos += _spec->nRemainder;
		/* d_pos += spec->n_remainder; */
	}

	if (_spec->nRPadding) {
		_kafUStr_fastFill(_writer->buffer,
			_writer->pos, _spec->nRPadding,
			_fillChar);
		_writer->pos += _spec->nRPadding;
	}
	return 0;
}

static const char _noGrouping_[1] = {CHAR_MAX};

static KafIntT get_localeInfo(LocaleType _type, LocaleInfo* _localeInfo) { // 703
	switch (_type) {
	case LT_CURRENT_LOCALE: {
		struct lconv *lc = localeconv();
		if (_kaf_getLocaleConvNumeric(lc,
			&_localeInfo->decimalPoint,
			&_localeInfo->thousandsSep) < 0) {
			return -1;
		}

		_localeInfo->groupingBuffer = kafMem_strDup(lc->grouping);
		if (_localeInfo->groupingBuffer == nullptr) {
			//kafErr_noMemory();
			return -1;
		}
		_localeInfo->grouping = _localeInfo->groupingBuffer;
		break;
	}
	case LT_DEFAULT_LOCALE:
	case LT_UNDERSCORE_LOCALE:
	case LT_UNDER_FOUR_LOCALE:
		_localeInfo->decimalPoint = kafUStr_fromOrdinal('.');
		_localeInfo->thousandsSep = kafUStr_fromOrdinal(
			_type == LT_DEFAULT_LOCALE ? ',' : '_');
		if (!_localeInfo->decimalPoint or !_localeInfo->thousandsSep)
			return -1;
		if (_type != LT_UNDER_FOUR_LOCALE)
			_localeInfo->grouping = "\3"; /* Group every 3 characters.  The
		(implicit) trailing 0 means repeat
		infinitely. */
		else
			_localeInfo->grouping = "\4"; /* Bin/oct/hex group every four. */
		break;
	case LT_NO_LOCALE:
		_localeInfo->decimalPoint = kafUStr_fromOrdinal('.');
		_localeInfo->thousandsSep = kaf_getConstant(KAF_CONSTANT_EMPTY_STR);
		if (!_localeInfo->decimalPoint or !_localeInfo->thousandsSep)
			return -1;
		_localeInfo->grouping = _noGrouping_;
		break;
	}
	return 0;
}

static void free_localeInfo(LocaleInfo* _localeInfo) { // 752
	KAF_XDECREF(_localeInfo->decimalPoint);
	KAF_XDECREF(_localeInfo->thousandsSep);
	kafMem_dataFree(_localeInfo->groupingBuffer);
}




/************************************************************************/
/*********** string formatting ******************************************/
/************************************************************************/

static KafIntT format_stringInternal(KafObject* _value,
	const InternalFormatSpec* _format,
	KafUStrWriter* _writer) { // 764
	KafSizeT lpad{};
	KafSizeT rpad{};
	KafSizeT total{};
	KafSizeT len{};
	KafIntT result = -1;
	KafUCS4 maxchar{};

	len = KAFUSTR_GET_LENGTH(_value);

	/* sign is not allowed on strings */
	if (_format->sign != '\0') {
		if (_format->sign == ' ') {
			kafErr_setString(_kafExcValueError_,
				"المسافة غير مسموح بها في محدد التنسيق النصي");
		}
		else {
			kafErr_setString(_kafExcValueError_,
				"الإشارة غير مسموح بها في محدد التنسيق النصي");
		}
		goto done;
	}

	/* negative 0 coercion is not allowed on strings */
	if (_format->noNeg0) {
		kafErr_setString(_kafExcValueError_,
			"الصفر السالب القسري (ز) غير مسموح به في محدد التنسيق النصي");
		goto done;
	}

	/* alternate is not allowed on strings */
	if (_format->alternate) {
		kafErr_setString(_kafExcValueError_,
			"الشكل البديل (#) غير مسموح به في محدد التنسيق النصي");
		goto done;
	}

	/* '=' alignment not allowed on strings */
	if (_format->align == '=') {
		kafErr_setString(_kafExcValueError_,
			"'=' المحاذاة باستخدام "
			"غير مسموح بها في محدد التنسيق النصي");
		goto done;
	}

	if ((_format->width == -1 or _format->width <= len)
		&& (_format->precision == -1 or _format->precision >= len)) {
		/* Fast path */
		return _kafUStrWriter_writeStr(_writer, _value);
	}

	/* if precision is specified, output no more that format.precision
	characters */
	if (_format->precision >= 0 && len >= _format->precision) {
		len = _format->precision;
	}

	calc_padding(len, _format->width, _format->align, &lpad, &rpad, &total);

	maxchar = _writer->maxChar;
	if (lpad != 0 or rpad != 0)
		maxchar = KAF_MAX(maxchar, _format->fillChar);
	if (KAFUSTR_MAX_CHAR_VALUE(_value) > maxchar) {
		KafUCS4 valmaxchar = _kafUStr_findMaxChar(_value, 0, len);
		maxchar = KAF_MAX(maxchar, valmaxchar);
	}

	/* allocate the resulting string */
	if (KAFUSTRWRITER_PREPARE(_writer, total, maxchar) == -1)
		goto done;

	/* Write into that space. First the padding. */
	result = fill_padding(_writer, len, _format->fillChar, lpad, rpad);
	if (result == -1)
		goto done;

	/* Then the source string. */
	if (len) {
		_kafUStr_fastCopyCharacters(_writer->buffer, _writer->pos,
			_value, 0, len);
	}
	_writer->pos += (len + rpad);
	result = 0;

done:
	return result;
}


/************************************************************************/
/*********** long formatting ********************************************/
/************************************************************************/

static KafIntT format_longInternal(KafObject* _value, const InternalFormatSpec* _format,
	KafUStrWriter* _writer) { // 863
	int result = -1;
	KafUCS4 maxchar = 127;
	KafObject *tmp = nullptr;
	KafSizeT inumericChars{};
	KafUCS4 signChar = '\0';
	KafSizeT nDigits{};       /* count of digits need from the computed
	string */
	KafSizeT nRemainder = 0; /* Used only for 'c' formatting, which
	produces non-digits */
	KafSizeT nPrefix = 0;   /* Count of prefix chars, (e.g., '0x') */
	KafSizeT nTotal{};
	KafSizeT prefix = 0;
	NumberFieldWidths spec{};
	long x{};

	/* Locale settings, either from the actual locale or
	from a hard-code pseudo-locale */
	LocaleInfo locale = LOCALEINFO_STATIC_INIT;

	/* no precision allowed on integers */
	if (_format->precision != -1) {
		kafErr_setString(_kafExcValueError_,
			"الفاصلة غير مسموح بها في تركيب تنسيق العدد الصحيح");
		goto done;
	}
	/* no negative zero coercion on integers */
	if (_format->noNeg0) {
		kafErr_setString(_kafExcValueError_,
			"لا يُسمح بالتحويل القسري للصفر السالب (ص) في تركيب تنسيق الأعداد الصحيحة");
		goto done;
	}

	/* special case for character formatting */
	if (_format->type == 'c') {
		/* error to specify a sign */
		if (_format->sign != '\0') {
			kafErr_setString(_kafExcValueError_,
				"لا يسمح للإشارة مع العدد الصحيح"
				" للمركب التنسيقي 'ر'");
			goto done;
		}
		/* error to request alternate format */
		if (_format->alternate) {
				kafErr_setString(_kafExcValueError_,
				"البديل من (#) غير مسموح مع العدد الصحيح"
				" للمركب التنسيقي 'ر'");
			goto done;
		}

		/* taken from uStrobject.cpp formatchar() */
		/* Integer input truncated to a character */
		x = kafLong_asLong(_value);
		if (x == -1 and kafErr_occurred())
			goto done;
		if (x < 0 or x > 0x10ffff) {
			kafErr_setString(_kafExcOverflowError_,
				"المعامل %c ليس في مدى(0x110000)");
			goto done;
		}
		tmp = kafUStr_fromOrdinal(x);
		inumericChars = 0;
		nDigits = 1;
		maxchar = KAF_MAX(maxchar, (KafUCS4)x);

		nRemainder = 1;
	}
	else {
		KafIntT base{};
		KafIntT leading_chars_to_skip = 0; 

		/* Compute the base and how many characters will be added by
		kafNumber_toBase */
		switch (_format->type) { // DONT TOUCH!
		case 'b':
			base = 2;
			leading_chars_to_skip = 2; /* 0b */
			break;
		case 'o':
			base = 8;
			leading_chars_to_skip = 2; /* 0o */
			break;
		case 'x':
		case 'X':
			base = 16;
			leading_chars_to_skip = 2; /* 0x */
			break;
		default:  /* shouldn't be needed, but stops a compiler warning */
		case 'd':
		case 'n':
			base = 10;
			break;
		}

		if (_format->sign != '+' and _format->sign != ' '
			and _format->width == -1
			and _format->type != 'X' and _format->type != 'n'
			and !_format->thousandsSeparators
			and KAFLONG_CHECKEXACT(_value))
		{
			/* Fast path */
			return _kafLong_formatWriter(_writer, _value, base, _format->alternate);
		}

		/* The number of prefix chars is the same as the leading
		chars to skip */
		if (_format->alternate)
			nPrefix = leading_chars_to_skip;

		/* Do the hard part, converting to a string in a given base */
		tmp = _kafLong_format(_value, base,
			0/* هذا المعامل يحدد طباعة النظام العددي بالأحرف العربية أم اللاتينية */); //* kaf //* todo
		if (tmp == nullptr)
			goto done;

		inumericChars = 0;
		nDigits = KAFUSTR_GET_LENGTH(tmp);

		prefix = inumericChars;

		/* Is a sign character present in the output?  If so, remember it
		and skip it */
		if (KAFUSTR_READ_CHAR(tmp, inumericChars) == '-') {
			signChar = '-';
			++prefix;
			++leading_chars_to_skip;
		}

		/* Skip over the leading chars (0x, 0b, etc.) */
		nDigits -= leading_chars_to_skip;
		inumericChars += leading_chars_to_skip;
	}

	/* Determine the grouping, separator, and decimal point, if any. */
	if (get_localeInfo(_format->type == 'n' ? LT_CURRENT_LOCALE :
		_format->thousandsSeparators,
		&locale) == -1)
		goto done;

	/* Calculate how much memory we'll need. */
	nTotal = calc_numberWidths(&spec, nPrefix, signChar, inumericChars,
		inumericChars + nDigits, nRemainder, 0,
		&locale, _format, &maxchar);
	if (nTotal == -1) {
		goto done;
	}

	/* Allocate the memory. */
	if (KAFUSTRWRITER_PREPARE(_writer, nTotal, maxchar) == -1)
		goto done;

	/* Populate the memory. */
	result = fill_number(_writer, &spec,
		tmp, inumericChars,
		tmp, prefix, _format->fillChar,
		&locale, _format->type == 'X');

done:
	KAF_XDECREF(tmp);
	free_localeInfo(&locale);
	return result;
}


/************************************************************************/
/*********** float formatting *******************************************/
/************************************************************************/

/* much of this is taken from uStrobject.cpp */
static KafIntT format_floatInternal(KafObject* _value,
	const InternalFormatSpec* _format,
	KafUStrWriter* writer) { // 1041
	char *buf = nullptr;       /* buffer returned from kafOS_doubleToString */
	KafSizeT nDigits{};
	KafSizeT nRemainder{};
	KafSizeT nTotal{};
	KafIntT hasDecimal{};
	double val{};
	KafIntT precision{}, defaultPrecision = 6;
	KafUCS4 type = _format->type;
	KafIntT addPCT = 0;
	KafSizeT index{};
	NumberFieldWidths spec{};
	KafIntT flags = 0;
	KafIntT result = -1;
	KafUCS4 maxchar = 127;
	KafUCS4 signChar = '\0';
	KafIntT float_type; /* Used to see if we have a nan, inf, or regular float. */
	KafObject* uStrTmp = nullptr;

	/* Locale settings, either from the actual locale or
	from a hard-code pseudo-locale */
	LocaleInfo locale = LOCALEINFO_STATIC_INIT;

	if (_format->precision > INT_MAX) {
		kafErr_setString(_kafExcValueError_, "العدد كبير جداً");
		goto done;
	}
	precision = (KafIntT)_format->precision;

	if (_format->alternate)
		flags |= KAF_DTSF_ALT;
	if (_format->noNeg0)
		flags |= KAF_DTSF_NO_NEG_0;

	if (type == '\0') {
		flags |= KAF_DTSF_ADD_DOT_0;
		type = 'r';
		defaultPrecision = 0;
	}

	if (type == 'n')
		type = 'g';

	val = kafFloat_asDouble(_value);
	if (val == -1.0 and kafErr_occurred())
		goto done;

	if (type == '%') {
		type = 'f';
		val *= 100;
		addPCT = 1;
	}

	if (precision < 0)
		precision = defaultPrecision;
	else if (type == 'r')
		type = 'g';

	/* Cast "type", because if we're in unicode we need to pass an
	8-bit char. This is safe, because we've restricted what "type"
	can be. */
	buf = kafOS_doubleToString(val, (char)type, precision, flags,
		&float_type);
	if (buf == nullptr)
		goto done;
	nDigits = strlen(buf);

	if (addPCT) {
		buf[nDigits] = '%';
		nDigits += 1;
	}

	if (_format->sign != '+' and _format->sign != ' '
		and _format->width == -1
		and _format->type != 'n'
		and !_format->thousandsSeparators)
	{
		/* Fast path */
		result = kafUStrWriter_writeASCIIString(writer, buf, nDigits);
		kafMem_dataFree(buf);
		return result;
	}

	uStrTmp = _kafUStr_fromASCII(buf, nDigits);
	kafMem_dataFree(buf);
	if (uStrTmp == nullptr)
		goto done;

	/* Is a sign character present in the output?  If so, remember it
	and skip it */
	index = 0;
	if (KAFUSTR_READ_CHAR(uStrTmp, index) == '-') {
		signChar = '-';
		++index;
		--nDigits;
	}

	parse_number(uStrTmp, index, index + nDigits, &nRemainder, &hasDecimal);

	/* Determine the grouping, separator, and decimal point, if any. */
	if (get_localeInfo(_format->type == 'n' ? LT_CURRENT_LOCALE :
		_format->thousandsSeparators,
		&locale) == -1)
		goto done;

	/* Calculate how much memory we'll need. */
	nTotal = calc_numberWidths(&spec, 0, signChar, index,
		index + nDigits, nRemainder, hasDecimal,
		&locale, _format, &maxchar);
	if (nTotal == -1) {
		goto done;
	}

	/* Allocate the memory. */
	if (KAFUSTRWRITER_PREPARE(writer, nTotal, maxchar) == -1)
		goto done;

	/* Populate the memory. */
	result = fill_number(writer, &spec,
		uStrTmp, index,
		nullptr, 0, _format->fillChar,
		&locale, 0);

done:
	KAF_XDECREF(uStrTmp);
	free_localeInfo(&locale);
	return result;
}



static KafIntT format_obj(KafObject* _obj, KafUStrWriter* _writer) { // 1436
	KafObject* str{};
	KafIntT err{};

	str = kafObject_str(_obj);
	if (str == nullptr)
		return -1;
	err = _kafUStrWriter_writeStr(_writer, str);
	KAF_DECREF(str);
	return err;
}

KafIntT _kafUStr_formatAdvancedWriter(KafUStrWriter* _writer,
	KafObject* _obj, KafObject* _formatSpec,
	KafSizeT _start, KafSizeT _end) {
	InternalFormatSpec format{};

	/* check for the special case of zero length format spec, make
	it equivalent to str(obj) */
	if (_start == _end) {
		if (KAFUSTR_CHECKEXACT(_obj))
			return _kafUStrWriter_writeStr(_writer, _obj);
		else
			return format_obj(_obj, _writer);
	}

	/* parse the format_spec */
	if (!parseInternal_renderFormatSpec(_obj, _formatSpec, _start, _end,
		&format, 's', '<'))
		return -1;

	/* type conversion? */
	switch (format.type) {
	case 's':
		/* no type conversion needed, already a string.  do the formatting */
		return format_stringInternal(_obj, &format, _writer);
	default:
		/* unknown */
		unknown_presentationType(format.type, KAF_TYPE(_obj)->name);
		return -1;
	}
}

KafIntT _kafLong_formatAdvancedWriter(KafUStrWriter* _writer,
	KafObject* _obj, KafObject* _formatSpec,
	KafSizeT _start, KafSizeT _end) { // 1486
	KafObject* tmp = nullptr;
	InternalFormatSpec format;
	KafIntT result = -1;

	/* check for the special case of zero length format spec, make
	it equivalent to str(obj) */
	if (_start == _end) {
		if (KAFLONG_CHECKEXACT(_obj))
			return _kafLong_formatWriter(_writer, _obj, 10, 0);
		else
			return format_obj(_obj, _writer);
	}

	/* parse the format_spec */
	if (!parseInternal_renderFormatSpec(_obj, _formatSpec, _start, _end,
		&format, L'ع', '>'))
		goto done;

	//* kaf
	switch (format.type) {
	case L'ث':
		format.type = 'b';
		break;
	case L'ز':
		format.type = 'c';
		break;
	case L'ع':
		format.type = 'd';
		break;
	case L'م':
		format.type = 'o';
		break;
	case L'س':
		format.type = 'x';
		break;
	case L'ر':
		format.type = 'n';
		break;

	// for floats
	case L'ه':
		format.type = 'e';
		break;
	case L'ف':
		format.type = 'f';
		break;
	case L'ط':
		format.type = 'g';
		break;

	default:
		/* unknown */
		unknown_presentationType(format.type, KAF_TYPE(_obj)->name);
		return -1;
	}
	//* kaf

	/* type conversion? */
	switch (format.type) {
	case 'b':
	case 'c':
	case 'd':
	case 'o':
	case 'x':
	//case 'X':
	case 'n':
		/* no type conversion needed, already an int.  do the formatting */
		result = format_longInternal(_obj, &format, _writer);
		break;

	case 'e':
	//case 'E':
	case 'f':
	//case 'F':
	case 'g':
	//case 'G':
	case '%':
		/* convert to float */
		tmp = kafNumber_float(_obj);
		if (tmp == nullptr)
			goto done;
		result = format_floatInternal(tmp, &format, _writer);
		break;

	default:
		/* unknown */
		unknown_presentationType(format.type, KAF_TYPE(_obj)->name);
		goto done;
	}

done:
	KAF_XDECREF(tmp);
	return result;
}


KafIntT _kafFloat_formatAdvancedWriter(KafUStrWriter* _writer,
	KafObject* _obj, KafObject* _formatSpec,
	KafSizeT _start, KafSizeT _end) { // 1548

	InternalFormatSpec format{};

	if (_start == _end)
		return format_obj(_obj, _writer);

	/* parse the format_spec */
	if (!parseInternal_renderFormatSpec(_obj, _formatSpec, _start, _end,
		&format, '\0', '>'))
		return -1;

	/* type conversion? */
	switch (format.type) {
	case '\0': /* No format code: like 'g', but with at least one decimal. */
	case L'ف': //* kaf //* todo
		// بما أنه يقبل حروف ذات ترميز عريض فبعد التحقق هنا
		// تم إستبدال القيمة بالقيمة المفترضة وهي 'f'
		// وذلك أفضل من تعديل كامل النظام بعد هذه النقطة
		// حيث أنه لا يدعم الترميز العريض للنص
		format.type = 'f';
		break;
	case L'ه':
		format.type = 'e';
		break;
	case L'ط':
		format.type = 'g';
	//case 'e':
	//case 'E':
	//case 'f':
	//case 'F':
	//case 'g':
	//case 'G':
	//case 'n':
	case '%':
		/* no conversion, already a float.  do the formatting */
		//return format_floatInternal(_obj, &format, _writer);
		break;

	default:
		/* unknown */
		unknown_presentationType(format.type, KAF_TYPE(_obj)->name);
		return -1;
	}

	/* no conversion, already a float.  do the formatting */
	return format_floatInternal(_obj, &format, _writer);
}
