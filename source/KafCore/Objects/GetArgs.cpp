#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Dict.h"
#include "KafCore_ModSupport.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_State.h"
#include "KafCore_Tuple.h"
#include "KafCore_Errors.h"


#define FLAG_COMPAT 1 // 23

typedef KafIntT(*DestrT)(KafObject*, void*); // 25

class FreeListEntryT { // 32
public:
	void* item{};
	DestrT destructor{};
};

class FreeListT { // 37
public:
	FreeListEntryT* entries{};
	KafIntT first_available{};
	KafIntT entries_malloced{};
};


#define STATIC_FREELIST_ENTRIES 8 // 43


static KafIntT vGetArgs1(KafObject*, const char*, va_list*, KafIntT); // 48


static const char* convert_simple(KafObject*, const char**, va_list*,
	KafIntT, char*, KafUSizeT, FreeListT*); // 54

static const char* convert_item(KafObject*, const char**, va_list*, KafIntT,
	KafIntT*, char*, KafUSizeT, FreeListT*); // 50

static KafSizeT convert_buffer(KafObject*, const void**, const char**); // 56
static KafIntT get_buffer(KafObject*, KafBuffer*, const char**); // 57

static KafIntT vGet_argsKeywords(KafObject*, KafObject*, const char*,
	const char * const*, va_list*, KafIntT); // 59

static KafIntT vGetArgsKeywordsFast_impl(KafObject* const*, KafSizeT,
	KafObject*, KafObject*, KafArgParser*, va_list*, KafIntT); // 63

static const char* skip_item(const char**, va_list*, KafIntT); // 67


KafIntT kafArg_parseTuple(KafObject* _args, const char* _format, ...) { // 94
	KafIntT retval{};
	va_list va{};

	va_start(va, _format);
	retval = vGetArgs1(_args, _format, &va, 0);
	va_end(va);
	return retval;
}

static KafIntT cleanup_ptr(KafObject* _self, void* _ptr) { // 160
	void** pptr = (void**)_ptr;
	kafMem_dataFree(*pptr);
	*pptr = nullptr;
	return 0;
}

static KafIntT cleanup_buffer(KafObject* _self, void* _ptr) { // 169
	KafBuffer* buf = (KafBuffer*)_ptr;
	if (buf) {
		kafBuffer_release(buf);
	}
	return 0;
}

static KafIntT add_cleanup(void* _ptr, FreeListT* _freelist, DestrT _destructor) { // 179
	KafIntT index{};

	index = _freelist->first_available;
	_freelist->first_available += 1;

	_freelist->entries[index].item = _ptr;
	_freelist->entries[index].destructor = _destructor;

	return 0;
}

static KafIntT clean_return(KafIntT _retval, FreeListT* _freelist) { // 193
	KafIntT index{};

	if (_retval == 0) {
		for (index = 0; index < _freelist->first_available; ++index) {
			_freelist->entries[index].destructor(nullptr,
				_freelist->entries[index].item);
		}
	}
	if (_freelist->entries_malloced)
		kafMem_dataFree(_freelist->entries);
	return _retval;
}


static KafIntT vGetArgs1_impl(KafObject* _compatArgs,
	KafObject* const* _stack, KafSizeT _nargs, const char* _format,
	va_list* _pVa, KafIntT _flags) { // 213
	char msgbuf[256]{};
	KafIntT levels[32]{};
	const char* fname = nullptr;
	const char* message = nullptr;
	KafIntT min = -1;
	KafIntT max = 0;
	KafIntT level = 0;
	KafIntT endfmt = 0;
	const char* formatsave = _format;
	KafSizeT i{};
	const char* msg;
	KafIntT compat = _flags & FLAG_COMPAT;
	FreeListEntryT static_entries[STATIC_FREELIST_ENTRIES];
	FreeListT freelist;


	freelist.entries = static_entries;
	freelist.first_available = 0;
	freelist.entries_malloced = 0;

	_flags = _flags & ~FLAG_COMPAT;

	while (endfmt == 0) {
		KafIntT c = *_format++;
		switch (c) {
		case '(':
			if (level == 0)
				max++;
			level++;
			if (level >= 30) { /*kaf_fatalError("too many tuple nesting levels "
					"in argument format string");*/
			}
			break;
		case ')':
			if (level == 0) { /*kaf_fatalError("excess ')' in getargs format");*/ }
			else
				level--;
			break;
		case '\0':
			endfmt = 1;
			break;
		case ':':
			fname = _format;
			endfmt = 1;
			break;
		case ';':
			message = _format;
			endfmt = 1;
			break;
		case '|':
			if (level == 0)
				min = max;
			break;
		default:
			if (level == 0) {
				if (KAF_ISALPHA(c))
					if (c != 'e') /* skip encoded */
						max++;
			}
			break;
		}
	}

	//if (level != 0)
	//{ kaf_fatalError(/* '(' */ "missing ')' in getargs format"); }

	if (min < 0)
		min = max;

	_format = formatsave;

	if (max > STATIC_FREELIST_ENTRIES) {
		freelist.entries = ((KafUSizeT)max > KAF_SIZET_MAX / sizeof(FreeListEntryT)) ? nullptr : \
			(FreeListEntryT*)kafMem_dataAlloc(max * sizeof(FreeListEntryT)); //* kaf //* todo
		if (freelist.entries == nullptr) {
			//kafErr_noMemory();
			return 0;
		}
		freelist.entries_malloced = 1;
	}

	if (compat) {
		if (max == 0) {
			if (_compatArgs == nullptr)
				return 1;
			kafErr_format(_kafExcTypeError_,
				"%.200s%s لا يحتاج تمرير أي معاملات",
				fname == nullptr ? "الدالة " : fname,
				fname == nullptr ? "" : "()");
			return clean_return(0, &freelist);
		}
		else if (min == 1 and max == 1) {
			if (_compatArgs == nullptr) {
				kafErr_format(_kafExcTypeError_,
					"%.200s%s يحتاج على الأقل تمرير معامل واحد",
					fname == nullptr ? "دالة" : fname,
					fname == nullptr ? "" : "()");
				return clean_return(0, &freelist);
			}
			msg = convert_item(_compatArgs, &_format, _pVa, _flags, levels,
				msgbuf, sizeof(msgbuf), &freelist);
			if (msg == nullptr)
				return clean_return(1, &freelist);
			//seterror(levels[0], msg, levels + 1, fname, message);
			return clean_return(0, &freelist);
		}
		else {
			kafErr_setString(_kafExcSystemError_,
				"تنسيق قديم لجلب المعاملات يستخدم مميزات حديثة");
			return clean_return(0, &freelist);
		}
	}

	if (_nargs < min or max < _nargs) {
		if (message == nullptr)
			kafErr_format(_kafExcTypeError_,
				"%.150s%s تحتاج %s %d معامل%s (%zd المعطى)",
				fname == nullptr ? "دالة" : fname,
				fname == nullptr ? "" : "()",
				min == max ? "بالتحديد"
				: _nargs < min ? "على الأقل" : "على الأكثر",
				_nargs < min ? min : max,
				(_nargs < min ? min : max) == 1 ? "" : "ات",
				_nargs);
		else
			kafErr_setString(_kafExcTypeError_, message);
		return clean_return(0, &freelist);
	}

	for (i = 0; i < _nargs; i++) {
		if (*_format == '|')
			_format++;
		msg = convert_item(_stack[i], &_format, _pVa,
			_flags, levels, msgbuf,
			sizeof(msgbuf), &freelist);
		if (msg) {
			//seterror(i + 1, msg, levels, fname, message);
			return clean_return(0, &freelist);
		}
	}

	if (*_format != '\0' and !KAF_ISALPHA(*_format) and
		*_format != '(' and
		*_format != '|' and *_format != ':' and *_format != ';') {
		kafErr_format(_kafExcSystemError_,
			"تنسيق نصي غير مناسب: %.200s", formatsave);
		return clean_return(0, &freelist);
	}

	return clean_return(1, &freelist);
}


static KafIntT vGetArgs1(KafObject* _args, const char* _format,
	va_list* _pVa, KafIntT _flags) { // 370
	KafObject** stack{};
	KafSizeT nargs{};

	if (!(_flags & FLAG_COMPAT)) {

		if (!KAFTUPLE_CHECK(_args)) {
			kafErr_setString(_kafExcSystemError_,
				"تنسيق جديد لجلب المعاملات ولكن المعامل ليس مترابطة");
			return 0;
		}

		stack = KAFTUPLE_ITEMS(_args);
		nargs = KAFTUPLE_GET_SIZE(_args);
	}
	else {
		stack = nullptr;
		nargs = 0;
	}

	return vGetArgs1_impl(_args, stack, nargs, _format, _pVa, _flags);
}



static const char* convert_tuple(KafObject* _arg, const char** _pFormat,
	va_list* _pVa, KafIntT _flags, KafIntT* _levels, char* _msgbuf,
	KafUSizeT _bufsize, FreeListT* _freelist) { // 458
	KafIntT level = 0;
	KafIntT n = 0;
	const char* format = *_pFormat;
	KafIntT i{};
	KafSizeT len{};

	for (;;) {
		KafIntT c = *format++;
		if (c == '(') {
			if (level == 0)
				n++;
			level++;
		}
		else if (c == ')') {
			if (level == 0)
				break;
			level--;
		}
		else if (c == ':' or c == ';' or c == '\0')
			break;
		else if (level == 0 and KAF_ISALPHA(c) and c != 'e')
			n++;
	}

	if (!kafSequence_check(_arg) or KAFBYTES_CHECK(_arg)) {
		_levels[0] = 0;
		kafOS_snprintf(_msgbuf, _bufsize,
			"يجب أن يكون %d-عنصر تسلسل, وليس %.50s",
			n,
			_arg == KAF_NONE ? "عدم" : KAF_TYPE(_arg)->name);
		return _msgbuf;
	}

	len = kafSequence_size(_arg);
	if (len != n) {
		_levels[0] = 0;
		kafOS_snprintf(_msgbuf, _bufsize,
			"يجب أن يكون تسلسل بطول %d, وليس %zd",
			n, len);
		return _msgbuf;
	}

	format = *_pFormat;
	for (i = 0; i < n; i++) {
		const char* msg{};
		KafObject* item{};
		item = kafSequence_getItem(_arg, i);
		if (item == nullptr) {
			kafErr_clear();
			_levels[0] = i + 1;
			_levels[1] = 0;
			strncpy(_msgbuf, "is not retrievable", _bufsize);
			return _msgbuf;
		}
		msg = convert_item(item, &format, _pVa, _flags, _levels + 1,
			_msgbuf, _bufsize, _freelist);
		KAF_XDECREF(item);
		if (msg != nullptr) {
			_levels[0] = i + 1;
			return msg;
		}
	}

	*_pFormat = format;
	return nullptr;
}



static const char* convert_item(KafObject* _arg, const char** _pFormat, va_list* _pVa, KafIntT _flags,
	KafIntT* _levels, char* _msgbuf, KafUSizeT _bufsize, FreeListT* _freelist) { // 534
	const char* msg{};
	const char* format = *_pFormat;

	if (*format == '(' /* ')' */) {
		format++;
		msg = convert_tuple(_arg, &format, _pVa, _flags, _levels, _msgbuf,
			_bufsize, _freelist);
		if (msg == nullptr)
			format++;
	}
	else {
		msg = convert_simple(_arg, &format, _pVa, _flags,
			_msgbuf, _bufsize, _freelist);
		if (msg != nullptr)
			_levels[0] = 0;
	}
	if (msg == nullptr)
		*_pFormat = format;
	return msg;
}

static const char* convert_simple(KafObject* _arg, const char** _pFormat, va_list* _pVa,
	KafIntT _flags, char* _mSGBuf, KafUSizeT _bufSize, FreeListT* _freeList) { // 614

#define RETURN_ERR_OCCURRED return _mSGBuf

	const char* format = *_pFormat;
	char c = *format++;
	const char* sarg{};

	switch (c) {

	case 'b': { /* unsigned byte -- very short KafIntT */
		unsigned char* p_ = va_arg(*_pVa, unsigned char*);
		long iVal = kafLong_asLong(_arg);
		if (iVal == -1 and kafErr_occurred())
			RETURN_ERR_OCCURRED;
		if (iVal < 0) {
			kafErr_setString(_kafExcOverflowError_,
				"ثمانية العدد الصحيح الذي لا يملك إشارة أقل من الحد الأدنى");
			RETURN_ERR_OCCURRED;
		}
		else if (iVal > UCHAR_MAX) {
			kafErr_setString(_kafExcOverflowError_,
				"ثمانية العدد الصحيح الذي لا يملك إشارة أكبر من الحد الأقصى");
			RETURN_ERR_OCCURRED;
		}
		else
			*p_ = (unsigned char)iVal;
		break;
	}

	case 'B': {
		unsigned char* p_ = va_arg(*_pVa, unsigned char*);
		unsigned long iVal = kafLong_asUnsignedLongMask(_arg);
		if (iVal == (unsigned long)-1 and kafErr_occurred())
			RETURN_ERR_OCCURRED;
		else
			*p_ = (unsigned char)iVal;
		break;
	}

	case 'h': {
		short* p_ = va_arg(*_pVa, short*);
		long iVal = kafLong_asLong(_arg);
		if (iVal == -1 and kafErr_occurred())
			RETURN_ERR_OCCURRED;
		if (iVal < SHRT_MIN) {
			kafErr_setString(_kafExcOverflowError_,
				"العدد الصحيح القصير الذي يملك إشارة أقل من الحد الأدنى");
			RETURN_ERR_OCCURRED;
		}
		else if (iVal > SHRT_MAX) {
			kafErr_setString(_kafExcOverflowError_,
				"العدد الصحيح القصير الذي يملك إشارة أكبر من الحد الأقصى");
			RETURN_ERR_OCCURRED;
		}
		else
			*p_ = (short)iVal;
		break;
	}

	case 'H': {
		unsigned short* p_ = va_arg(*_pVa, unsigned short*);
		unsigned long iVal = kafLong_asUnsignedLongMask(_arg);
		if (iVal == (unsigned long)-1 and kafErr_occurred())
			RETURN_ERR_OCCURRED;
		else
			*p_ = (unsigned short)iVal;
		break;
	}

	case 'i': {/* signed KafIntT */
		KafIntT* p_ = va_arg(*_pVa, KafIntT*);
		long iVal = kafLong_asLong(_arg);
		if (iVal == -1 and kafErr_occurred())
			RETURN_ERR_OCCURRED;
		if (iVal > INT_MAX) {
			kafErr_setString(_kafExcOverflowError_,
				"العدد الصحيح الذي يملك إشارة أكبر من الحد الأقصى");
			RETURN_ERR_OCCURRED;
		}
		else if (iVal < INT_MIN) {
			kafErr_setString(_kafExcOverflowError_,
				"العدد الصحيح الذي يملك إشارة أقل من الحد الأدنى");
			RETURN_ERR_OCCURRED;
		}
		else
			*p_ = iVal;
		break;
	}

	case 'I': {
		unsigned int* p_ = va_arg(*_pVa, unsigned int*);
		unsigned long iVal = kafLong_asUnsignedLongMask(_arg);
		if (iVal == (unsigned long)-1 and kafErr_occurred())
			RETURN_ERR_OCCURRED;
		else
			*p_ = (unsigned int)iVal;
		break;
	}

	case 'n': /* KafSizeT */
	{
		KafObject* iObj{};
		KafSizeT* p_ = va_arg(*_pVa, KafSizeT*);
		KafSizeT iVal = -1;
		iObj = _kafNumber_index(_arg);
		if (iObj != nullptr) {
			iVal = kafLong_asSizeT(iObj);
			KAF_DECREF(iObj);
		}
		if (iVal == -1 and kafErr_occurred())
			RETURN_ERR_OCCURRED;
		*p_ = iVal;
		break;
	}
	case 'l': {/* long KafIntT */
		long* p_ = va_arg(*_pVa, long*);
		long iVal = kafLong_asLong(_arg);
		if (iVal == -1 and kafErr_occurred())
			RETURN_ERR_OCCURRED;
		else
			*p_ = iVal;
		break;
	}

	case 'k': { /* long sized bitfield */
		unsigned long* p = va_arg(*_pVa, unsigned long*);
		unsigned long ival;
		if (KAFLONG_CHECK(_arg)) { ival = kafLong_asUnsignedLongMask(_arg); }
		else { /*return convert_err("KafIntT", _arg, _mSGBuf, _bufSize);*/ }
		*p = ival;
		break;
	}

	case 'L': {/* long long */
		long long* p = va_arg(*_pVa, long long*);
		long long ival = kafLong_asLongLong(_arg);
		if (ival == (long long)-1 and kafErr_occurred())
			RETURN_ERR_OCCURRED;
		else
			*p = ival;
		break;
	}

	case 'K': { /* long long sized bitfield */
		unsigned long long* p = va_arg(*_pVa, unsigned long long*);
		unsigned long long ival;
		if (KAFLONG_CHECK(_arg)) { ival = kafLong_asUnsignedLongLongMask(_arg); }
		else {/*return convert_err("KafIntT", _arg, _mSGBuf, _bufSize);*/ }
		*p = ival;
		break;
	}

	case 'f': {/* float */
		float* p = va_arg(*_pVa, float*);
		double dval = kafFloat_asDouble(_arg);
		if (dval == -1.0 and kafErr_occurred())
			RETURN_ERR_OCCURRED;
		else
			*p = (float)dval;
		break;
	}

	case 'd': {/* double */
		double* p = va_arg(*_pVa, double*);
		double dval = kafFloat_asDouble(_arg);
		if (dval == -1.0 and kafErr_occurred())
			RETURN_ERR_OCCURRED;
		else
			*p = dval;
		break;
	}

	case 'D': {/* complex double */
		KafComplex* p = va_arg(*_pVa, KafComplex*);
		KafComplex cval{};
		cval = kafComplex_asCComplex(_arg);
		//if (kafErr_occurred())
		//	RETURN_ERR_OCCURRED;
		//else
		*p = cval;
		break;
	}

	case 'c': {/* char */
		char* p = va_arg(*_pVa, char*);
		if (KAFBYTES_CHECK(_arg)) {
			if (KAFBYTES_GET_SIZE(_arg) != 1) {
				//return convert_charErr("a byte string of length 1",
				//	"a bytes object", KAFBYTES_GET_SIZE(_arg),
				//	_mSGBuf, _bufSize);
			}
			*p = KAFBYTES_AS_STRING(_arg)[0];
		}
		else if (KAFBYTEARRAY_CHECK(_arg)) {
			if (KAFBYTEARRAY_GET_SIZE(_arg) != 1) {
				//return convert_charErr("a byte string of length 1",
				//	"a bytearray object", KAFBYTEARRAY_GET_SIZE(_arg),
				//	_mSGBuf, _bufSize);
			}
			*p = KAFBYTEARRAY_AS_STRING(_arg)[0];
		}
		else
			//return convert_err("a byte string of length 1", _arg, _mSGBuf, _bufSize);
			break;
	}

	case 'C': {/* unicode char */
		KafIntT* p = va_arg(*_pVa, KafIntT*);
		KafIntT kind;
		const void* data;

		if (!KAFUSTR_CHECK(_arg))
			//return convert_err("a unicode character", _arg, _mSGBuf, _bufSize);

			if (KAFUSTR_GET_LENGTH(_arg) != 1) {
				//return convert_charErr("a unicode character",
				//	"a string", KAFUSTR_GET_LENGTH(_arg),
				//	_mSGBuf, _bufSize);
			}

		kind = KAFUSTR_KIND(_arg);
		data = KAFUSTR_DATA(_arg);
		*p = KAFUSTR_READ(kind, data, 0);
		break;
	}

	case 'p': {/* boolean *p*redicate */
		KafIntT* p = va_arg(*_pVa, KafIntT*);
		KafIntT val = kafObject_isTrue(_arg);
		if (val > 0)
			*p = 1;
		else if (val == 0)
			*p = 0;
		else
			RETURN_ERR_OCCURRED;
		break;
	}
	case 'y': {/* any bytes-like object */
		void** p = (void**)va_arg(*_pVa, char**);
		const char* buf{};
		KafSizeT count{};
		if (*format == '*') {
			if (get_buffer(_arg, (KafBuffer*)p, &buf) < 0) { /*return convert_err(buf, _arg, _mSGBuf, _bufSize);*/ }
			format++;
			if (add_cleanup(p, _freeList, cleanup_buffer)) {
				//return convert_err(
				//	"(cleanup problem)",
				//	_arg, _mSGBuf, _bufSize);
			}
			break;
		}
		count = convert_buffer(_arg, (const void**)p, &buf);
		if (count < 0) {
			//return convert_err(buf, _arg, _mSGBuf, _bufSize);
		}
		if (*format == '#') {
			KafSizeT* psize = va_arg(*_pVa, KafSizeT*);
			*psize = count;
			format++;
		}
		else {
			if (strlen((const char*)*p) != (KafUSizeT)count) { //* kaf
				//kafErr_setString(_kafExcValueError_, "embedded null byte");
				RETURN_ERR_OCCURRED;
			}
		}
		break;
	}

	case 's': /* text string or bytes-like object */
	case 'z': /* text string, bytes-like object or None */
	{
		if (*format == '*') {
			/* "s*" or "z*" */
			KafBuffer* p = (KafBuffer*)va_arg(*_pVa, KafBuffer*);

			if (c == 'z' and _arg == KAF_NONE)
				kafBuffer_fillInfo(p, nullptr, nullptr, 0, 1, 0);
			else if (KAFUSTR_CHECK(_arg)) {
				KafSizeT len{};
				sarg = kafUStr_asUTF8AndSize(_arg, &len);
				//if (sarg == nullptr)
				//	return convert_err(CONV_UNICODE,
				//		_arg, _mSGBuf, _bufSize);
				//kafBuffer_fillInfo(p, _arg, (void*)sarg, len, 1, 0);
			}
			else { /* any bytes-like object */
				const char* buf{};
				if (get_buffer(_arg, p, &buf) < 0) {
					//return convert_err(buf, _arg, _mSGBuf, _bufSize);
				}
			}
			if (add_cleanup(p, _freeList, cleanup_buffer)) {
				//return convert_err(
				//	"(cleanup problem)",
				//	_arg, _mSGBuf, _bufSize);
			}
			format++;
		}
		else if (*format == '#') { /* a string or read-only bytes-like object */
			/* "s#" or "z#" */
			const void** p = (const void**)va_arg(*_pVa, const char**);
			KafSizeT* psize = va_arg(*_pVa, KafSizeT*);

			if (c == 'z' and _arg == KAF_NONE) {
				*p = nullptr;
				*psize = 0;
			}
			else if (KAFUSTR_CHECK(_arg)) {
				KafSizeT len{};
				sarg = kafUStr_asUTF8AndSize(_arg, &len);
				//if (sarg == nullptr)
				//	return convert_err(CONV_UNICODE,
				//		_arg, _mSGBuf, _bufSize);
				*p = sarg;
				*psize = len;
			}
			else { /* read-only bytes-like object */
				/* XXX Really? */
				const char* buf{};
				KafSizeT count = convert_buffer(_arg, p, &buf);
				if (count < 0) {
					//return convert_err(buf, _arg, _mSGBuf, _bufSize);
				}
				*psize = count;
			}
			format++;
		}
		else {
			/* "s" or "z" */
			const char** p = va_arg(*_pVa, const char**);
			KafSizeT len{};
			sarg = nullptr;

			if (c == 'z' and _arg == KAF_NONE)
				*p = nullptr;
			else if (KAFUSTR_CHECK(_arg)) {
				sarg = kafUStr_asUTF8AndSize(_arg, &len);
				//if (sarg == nullptr)
				//	return convert_err(CONV_UNICODE,
				//		_arg, _mSGBuf, _bufSize);
				if (strlen(sarg) != (KafUSizeT)len) {
					//kafErr_setString(_kafExcValueError_, "embedded null character");
					RETURN_ERR_OCCURRED;
				}
				*p = sarg;
			}
			//else
			//	return convert_err(c == 'z' ? "str or None" : "str",
			//		_arg, _mSGBuf, _bufSize);
		}
		break;
	}

	case 'e': {/* encoded string */
		char** buffer{};
		const char* encoding{};
		KafObject* s{};
		KafIntT recode_strings{};
		KafSizeT size{};
		const char* ptr{};

		/* Get 'e' parameter: the encoding name */
		encoding = (const char*)va_arg(*_pVa, const char*);
		if (encoding == nullptr)
			encoding = kafUStr_getDefaultEncoding();

		/* Get output buffer parameter:
		   's' (recode all objects via Unicode) or
		   't' (only recode non-string objects)
		*/
		if (*format == 's')
			recode_strings = 1;
		else if (*format == 't')
			recode_strings = 0;
		//else
		//	return convert_err(
		//		"(unknown parser marker combination)",
		//		_arg, _mSGBuf, _bufSize);
		buffer = (char**)va_arg(*_pVa, char**);
		format++;
		//if (buffer == nullptr)
		//	return convert_err("(buffer is nullptr)",
		//		_arg, _mSGBuf, _bufSize);

		/* Encode object */
		if (!recode_strings and
			(KAFBYTES_CHECK(_arg) or KAFBYTEARRAY_CHECK(_arg))) {
			s = KAF_NEWREF(_arg);
			if (KAFBYTES_CHECK(_arg)) {
				size = KAFBYTES_GET_SIZE(s);
				ptr = KAFBYTES_AS_STRING(s);
			}
			else {
				size = KAFBYTEARRAY_GET_SIZE(s);
				ptr = KAFBYTEARRAY_AS_STRING(s);
			}
		}
		else if (KAFUSTR_CHECK(_arg)) {
			/* Encode object; use default error handling */
			s = kafUStr_asEncodedString(_arg,
				encoding, nullptr);
			//if (s == nullptr)
			//	return convert_err("(encoding failed)",
			//		_arg, _mSGBuf, _bufSize);
			size = KAFBYTES_GET_SIZE(s);
			ptr = KAFBYTES_AS_STRING(s);
			if (ptr == nullptr)
				ptr = "";
		}
		else {
			//return convert_err(
			//	recode_strings ? "str" : "str, bytes or bytearray",
			//	_arg, _mSGBuf, _bufSize);
		}

		if (*format == '#') {

			KafSizeT* psize = va_arg(*_pVa, KafSizeT*);

			format++;
			if (psize == nullptr) {
				KAF_DECREF(s);
				//return convert_err(
				//	"(buffer_len is nullptr)",
				//	_arg, _mSGBuf, _bufSize);
			}
			if (*buffer == nullptr) {
				*buffer = (((KafUSizeT)(size + 1) > KAF_SIZET_MAX / sizeof(char)) ? nullptr : \
					((char*)kafMem_dataAlloc((size + 1) * sizeof(char)))); //* kaf
				if (*buffer == nullptr) {
					KAF_DECREF(s);
					//kafErr_noMemory();
					RETURN_ERR_OCCURRED;
				}
				if (add_cleanup(buffer, _freeList, cleanup_ptr)) {
					KAF_DECREF(s);
					//return convert_err(
					//	"(cleanup problem)",
					//	_arg, _mSGBuf, _bufSize);
				}
			}
			else {
				if (size + 1 > *psize) {
					KAF_DECREF(s);
					//kafErr_format(_kafExcValueError_,
					//	"encoded string too long "
					//	"(%zd, maximum length %zd)",
					//	(KafSizeT)size, (KafSizeT)(*psize - 1));
					RETURN_ERR_OCCURRED;
				}
			}
			memcpy(*buffer, ptr, size + 1);

			*psize = size;
		}
		else {
			if ((KafSizeT)strlen(ptr) != size) {
				KAF_DECREF(s);
				//return convert_err(
				//	"encoded string without null bytes",
				//	_arg, _mSGBuf, _bufSize);
			}
			*buffer = (((KafUSizeT)(size + 1) > KAF_SIZET_MAX / sizeof(char)) ? nullptr : \
				((char*)kafMem_dataAlloc((size + 1) * sizeof(char)))); //* kaf
			if (*buffer == nullptr) {
				KAF_DECREF(s);
				//kafErr_noMemory();
				RETURN_ERR_OCCURRED;
			}
			if (add_cleanup(buffer, _freeList, cleanup_ptr)) {
				KAF_DECREF(s);
				//return convert_err("(cleanup problem)",
				//	_arg, _mSGBuf, _bufSize);
			}
			memcpy(*buffer, ptr, size + 1);
		}
		KAF_DECREF(s);
		break;
	}

	case 'S': { /* PyBytes object */
		KafObject** p = va_arg(*_pVa, KafObject**);
		if (KAFBYTES_CHECK(_arg))
			*p = _arg;
		//else
		//	return convert_err("bytes", _arg, _mSGBuf, _bufSize);
		break;
	}

	case 'Y': { /* KafByteArray object */
		KafObject** p = va_arg(*_pVa, KafObject**);
		if (KAFBYTEARRAY_CHECK(_arg))
			*p = _arg;
		//else
		//	return convert_err("bytearray", _arg, _mSGBuf, _bufSize);
		break;
	}

	case 'U': { /* KafUStr object */
		KafObject** p = va_arg(*_pVa, KafObject**);
		if (KAFUSTR_CHECK(_arg)) {
			*p = _arg;
		}
		//else
		//	return convert_err("str", _arg, _mSGBuf, _bufSize);
		break;
	}

	case 'O': { /* object */
		KafTypeObject* type{};
		KafObject** p{};
		if (*format == '!') {
			type = va_arg(*_pVa, KafTypeObject*);
			p = va_arg(*_pVa, KafObject**);
			format++;
			if (kafType_isSubType(KAF_TYPE(_arg), type))
				*p = _arg;
			//else
			//	return convert_err(type->name, _arg, _mSGBuf, _bufSize);

		}
		else if (*format == '&') {
			typedef KafIntT(*converter)(KafObject*, void*);
			converter convert = va_arg(*_pVa, converter);
			void* addr = va_arg(*_pVa, void*);
			KafIntT res{};
			format++;
			if (!(res = (*convert)(_arg, addr))) {
				/*return convert_err("(unspecified)",
					_arg, _mSGBuf, _bufSize);*/
				return nullptr; //* kaf
			}
			if (res == KAF_CLEANUP_SUPPORTED and
				add_cleanup(addr, _freeList, convert) == -1) {
				//return convert_err("(cleanup problem)",
				//	_arg, _mSGBuf, _bufSize);
			}
		}
		else {
			p = va_arg(*_pVa, KafObject**);
			*p = _arg;
		}
		break;
	}


	case 'w': { /* "w*": memory buffer, read-write access */
		void** p = va_arg(*_pVa, void**);

		if (*format != '*') {
			//return convert_err(
			//	"(invalid use of 'w' format character)",
			//	_arg, _mSGBuf, _bufSize);
		}
		format++;

		if (kafObject_getBuffer(_arg, (KafBuffer*)p, KAFBUF_WRITABLE) < 0) {
			kafErr_clear();
			//return convert_err("read-write bytes-like object",
			//	_arg, _mSGBuf, _bufSize);
		}
		if (add_cleanup(p, _freeList, cleanup_buffer)) {
			//return convert_err(
			//	"(cleanup problem)",
			//	_arg, _mSGBuf, _bufSize);
		}
		break;
	}

	default:
		//return convert_err("(impossible<bad format char>)", _arg, _mSGBuf, _bufSize);
		return nullptr; //* kaf

	}

	*_pFormat = format;
	return nullptr;

#undef RETURN_ERR_OCCURRED
}

static KafSizeT convert_buffer(KafObject* arg,
	const void** p, const char** errmsg) { // 1237
	KafBufferProcs* pb = KAF_TYPE(arg)->asBuffer;
	KafSizeT count{};
	KafBuffer view{};

	*errmsg = nullptr;
	*p = nullptr;
	if (pb != nullptr and pb->releaseBuffer != nullptr) {
		*errmsg = "كائن ثمانيات للقراءة-فقط";
		return -1;
	}

	if (get_buffer(arg, &view, errmsg) < 0)
		return -1;
	count = view.len;
	*p = view.buf;
	kafBuffer_release(&view);
	return count;
}

static KafIntT get_buffer(KafObject* arg, KafBuffer* view, const char** errmsg) { // 1259
	if (kafObject_getBuffer(arg, view, KAFBUF_SIMPLE) != 0) {
		*errmsg = "كائن ثمانيات";
		return -1;
	}
	return 0;
}


KafIntT kafArg_parseTupleAndKeywords(KafObject* args,
	KafObject* _keywords,
	const char* format,
	const char* const *kwlist, ...) { // 1275
	KafIntT retval{};
	va_list va{};

	if ((args == nullptr or !KAFTUPLE_CHECK(args)) or
		(_keywords != nullptr and !KAFDICT_CHECK(_keywords)) or
		format == nullptr or
		kwlist == nullptr)
	{
		//KAFERR_BADINTERNALCALL();
		return 0;
	}

	va_start(va, kwlist);
	retval = vGet_argsKeywords(args, _keywords, format, kwlist, &va, 0);
	va_end(va);
	return retval;
}


KafIntT _kafArg_parseStackAndKeywords(KafObject* const* _args,
	KafSizeT _nargs, KafObject* _kwnames, KafArgParser* _parser, ...) { // 1402
	KafIntT retval{};
	va_list va{};

	va_start(va, _parser);
	retval = vGetArgsKeywordsFast_impl(_args, _nargs, nullptr, _kwnames, _parser, &va, 0);
	va_end(va);
	return retval;
}

static KafObject* new_kwTuple(const char * const *, KafIntT, KafIntT); // 1507

#define IS_END_OF_FORMAT(_c) (_c == '\0' or _c == ';' or _c == ':') // 1510

static KafIntT vGet_argsKeywords(KafObject* args, KafObject* kwargs,
	const char* format, const char * const* kwlist,
	va_list* p_va, KafIntT flags) { // 1512
	char msgbuf[512]{};
	int levels[32]{};
	const char *fname{}, *msg{}, *custom_msg{};
	KafIntT min = INT_MAX;
	KafIntT max = INT_MAX;
	KafIntT i{}, pos{}, len{};
	KafIntT skip = 0;
	KafSizeT nargs{}, nkwargs{};
	FreeListEntryT static_entries[STATIC_FREELIST_ENTRIES]{};
	FreeListT freelist{};

	freelist.entries = static_entries;
	freelist.first_available = 0;
	freelist.entries_malloced = 0;

	/* grab the function name or custom error msg first (mutually exclusive) */
	fname = strchr(format, ':');
	if (fname) {
		fname++;
		custom_msg = nullptr;
	}
	else {
		custom_msg = strchr(format,';');
		if (custom_msg)
			custom_msg++;
	}

	/* scan kwlist and count the number of positional-only parameters */
	for (pos = 0; kwlist[pos] && !*kwlist[pos]; pos++) {
	}
	/* scan kwlist and get greatest possible nbr of args */
	for (len = pos; kwlist[len]; len++) {
		if (!*kwlist[len]) {
			kafErr_setString(_kafExcSystemError_,
				"اسم الكلمة المفتاحية للمعامل فارغ");
			return clean_return(0, &freelist);
		}
	}

	if (len > STATIC_FREELIST_ENTRIES) {
		freelist.entries = ((KafUSizeT)len > KAF_SIZET_MAX / sizeof(FreeListEntryT)) ? nullptr : \
			(FreeListEntryT*)kafMem_dataAlloc(len * sizeof(FreeListEntryT)); //* kaf
		if (freelist.entries == nullptr) {
			//kafErr_noMemory();
			return 0;
		}
		freelist.entries_malloced = 1;
	}

	nargs = KAFTUPLE_GET_SIZE(args);
	nkwargs = (kwargs == nullptr) ? 0 : KAFDICT_GET_SIZE(kwargs);
	if (nargs + nkwargs > len) {
		kafErr_format(_kafExcTypeError_,
			"%.200s%s تحتاج على الأقل %d %sمعامل%s (المعطى %zd)",
			(fname == nullptr) ? "دالة" : fname,
			(fname == nullptr) ? "" : "()",
			len,
			(nargs == 0) ? "كلمة مفتاحية " : "",
			(len == 1) ? "" : "ات",
			nargs + nkwargs);
		return clean_return(0, &freelist);
	}

	/* convert tuple args and keyword args in same loop, using kwlist to drive process */
	for (i = 0; i < len; i++) {
		if (*format == '|') {
			if (min != INT_MAX) {
				kafErr_setString(_kafExcSystemError_,
					"تنسيق نصي غير صالح (| محدد مرتين)");
				return clean_return(0, &freelist);
			}

			min = i;
			format++;

			if (max != INT_MAX) {
				kafErr_setString(_kafExcSystemError_,
					"تنسيق نصي غير صالح ($ قبل |)");
				return clean_return(0, &freelist);
			}
		}
		if (*format == '$') {
			if (max != INT_MAX) {
				kafErr_setString(_kafExcSystemError_,
					"تنسيق نصي غير صالح ($ محدد مرتين)");
				return clean_return(0, &freelist);
			}

			max = i;
			format++;

			if (max < pos) {
				kafErr_setString(_kafExcSystemError_,
					"اسم معامل فارغ بعد $");
				return clean_return(0, &freelist);
			}
			if (skip) {
				/* Now we know the minimal and the maximal numbers of
				* positional arguments and can raise an exception with
				* informative message (see below). */
				break;
			}
			if (max < nargs) {
				if (max == 0) {
					kafErr_format(_kafExcTypeError_,
						"%.200s%s لا تحتاج إلى أي معاملات مكانية",
						(fname == nullptr) ? "دالة" : fname,
						(fname == nullptr) ? "" : "()");
				}
				else {
					kafErr_format(_kafExcTypeError_,
						"%.200s%s تحتاج %s %d معامل%s مكانية"
						" (المعطى %zd)",
						(fname == nullptr) ? "دالة" : fname,
						(fname == nullptr) ? "" : "()",
						(min != INT_MAX) ? "على الأقل" : "تماماً",
						max,
						max == 1 ? "" : "ات",
						nargs);
				}
				return clean_return(0, &freelist);
			}
		}
		if (IS_END_OF_FORMAT(*format)) {
			kafErr_format(_kafExcSystemError_,
				"إدخال مصفوفة كلمات مفتاحية (%d) اكبر من "
				"محددات التنسيق (%d)", len, i);
			return clean_return(0, &freelist);
		}
		if (!skip) {
			KafObject* current_arg{};
			if (i < nargs) {
				current_arg = KAF_NEWREF(KAFTUPLE_GET_ITEM(args, i));
			}
			else if (nkwargs and i >= pos) {
				if (kafDict_getItemStringRef(kwargs, kwlist[i], &current_arg) < 0) {
					return clean_return(0, &freelist);
				}
				if (current_arg) {
					--nkwargs;
				}
			}
			else {
				current_arg = nullptr;
			}

			if (current_arg) {
				msg = convert_item(current_arg, &format, p_va, flags,
					levels, msgbuf, sizeof(msgbuf), &freelist);
				KAF_DECREF(current_arg);
				if (msg) {
					//set_error(i+1, msg, levels, fname, custom_msg);
					return clean_return(0, &freelist);
				}
				continue;
			}

			if (i < min) {
				if (i < pos) {
					skip = 1;
				}
				else {
					kafErr_format(_kafExcTypeError_,  "%.200s%s معامل مطلوب "
						"مفقود '%s' (الموقع %d)",
						(fname == nullptr) ? "دالة" : fname,
						(fname == nullptr) ? "" : "()",
						kwlist[i], i+1);
					return clean_return(0, &freelist);
				}
			}
			if (!nkwargs and !skip) {
				return clean_return(1, &freelist);
			}
		}

		/* We are into optional args, skip through to any remaining
		* keyword args */
		msg = skip_item(&format, p_va, flags);
		if (msg) {
			kafErr_format(_kafExcSystemError_, "%s: '%s'", msg,
				format);
			return clean_return(0, &freelist);
		}
	}

	if (skip) {
		kafErr_format(_kafExcTypeError_,
			"%.200s%s تحتاج %s %d معامل%s مكاني"
			" (%zd المعطى)",
			(fname == nullptr) ? "دالة" : fname,
			(fname == nullptr) ? "" : "()",
			(KAF_MIN(pos, min) < i) ? "على الأقل" : "تماماً",
			KAF_MIN(pos, min),
			KAF_MIN(pos, min) == 1 ? "" : "ات",
			nargs);
		return clean_return(0, &freelist);
	}

	if (!IS_END_OF_FORMAT(*format) && (*format != '|') && (*format != '$')) {
		kafErr_format(_kafExcSystemError_,
			"محددات المعاملات أكثر من إدخالات مصفوفة الكلمات المفتاحية "
			"(التنسيق المتبقي:'%s')", format);
		return clean_return(0, &freelist);
	}

	if (nkwargs > 0) {
		KafObject* key{};
		KafSizeT j{};
		/* make sure there are no arguments given by name and position */
		for (i = pos; i < nargs; i++) {
			KafObject *current_arg;
			if (kafDict_getItemStringRef(kwargs, kwlist[i], &current_arg) < 0) {
				return clean_return(0, &freelist);
			}
			if (current_arg) {
				KAF_DECREF(current_arg);
				/* arg present in tuple and in dict */
				kafErr_format(_kafExcTypeError_,
					"معامل لـ %.200s%s معطى بالأسم ('%s') "
					"والموقع (%d)",
					(fname == nullptr) ? "دالة" : fname,
					(fname == nullptr) ? "" : "()",
					kwlist[i], i+1);
				return clean_return(0, &freelist);
			}
		}
		/* make sure there are no extraneous keyword arguments */
		j = 0;
		while (kafDict_next(kwargs, &j, &key, nullptr)) {
			int match = 0;
			if (!KAFUSTR_CHECK(key)) {
				kafErr_setString(_kafExcTypeError_,
					"الكلمات المفتاحية يجب أن تكون من نوع نص");
				return clean_return(0, &freelist);
			}
			for (i = pos; i < len; i++) {
				if (kafUStr_equalToUTF8(key, kwlist[i])) {
					match = 1;
					break;
				}
			}
			if (!match) {
				KafObject *kafKWTuple = new_kwTuple(kwlist, len, pos);
				if (!kafKWTuple) {
					return clean_return(0, &freelist);
				}
				KafObject *kafKWList = kafSequence_list(kafKWTuple);
				KAF_DECREF(kafKWTuple);
				if (!kafKWList) {
					return clean_return(0, &freelist);
				}
				KafObject* suggestionKeyword = _kaf_calculateSuggestions(kafKWList, key);
				KAF_DECREF(kafKWList);

				if (suggestionKeyword) {
					kafErr_format(_kafExcTypeError_,
						"%.200s%s حصلت على معامل كلمة مفتاحية غير متوقعة '%S'."
						" هل تقصد '%S'؟",
						(fname == nullptr) ? "هذه الدالة" : fname,
						(fname == nullptr) ? "" : "()",
						key,
						suggestionKeyword);
					KAF_DECREF(suggestionKeyword);
				}
				else {
					kafErr_format(_kafExcTypeError_,
						"%.200s%s حصلت على معامل كلمة مفتاحية غير متوقعة '%S'",
						(fname == nullptr) ? "هذه الدالة" : fname,
						(fname == nullptr) ? "" : "()",
						key);
				}
				return clean_return(0, &freelist);
			}
		}
		/* Something wrong happened. There are extraneous keyword arguments,
		* but we don't know what. And we don't bother. */
		kafErr_format(_kafExcTypeError_,
			"معامل كلمة مفتاحية غير صالحة لـ %.200s%s",
			(fname == nullptr) ? "هذه الدالة" : fname,
			(fname == nullptr) ? "" : "()");
		return clean_return(0, &freelist);
	}

	return clean_return(1, &freelist);
}



static KafIntT scan_keywords(const char* const* _keywords,
	KafIntT* _ptotal, KafIntT* _pposonly) { // 1820
	KafIntT i{};
	for (i = 0; _keywords[i] and !*_keywords[i]; i++) {
	}
	*_pposonly = i;

	for (; _keywords[i]; i++) {
		if (!*_keywords[i]) {
			kafErr_setString(_kafExcSystemError_,
				"اسم كلمة مفتاحية فارغ");
			return -1;
		}
	}
	*_ptotal = i;
	return 0;
}

static KafIntT parse_format(const char* _format, KafIntT _total,
	KafIntT _npos, const char** _pfname, const char** _pCustomMsg,
	KafIntT* _pmin, KafIntT* _pmax) { // 1841
	const char* custommsg{};
	const char* fname = strchr(_format, ':');
	if (fname) {
		fname++;
		custommsg = nullptr;
	}
	else {
		custommsg = strchr(_format, ';');
		if (custommsg) {
			custommsg++;
		}
	}

	KafIntT min = INT_MAX;
	KafIntT max = INT_MAX;
	for (KafIntT i = 0; i < _total; i++) {
		if (*_format == '|') {
			if (min != INT_MAX) {
				kafErr_setString(_kafExcSystemError_,
					"تنسيق نصي غير مناسب (| محددة مرتين)");
				return -1;
			}
			if (max != INT_MAX) {
				kafErr_setString(_kafExcSystemError_,
					"تنسيق نصي غير مناسب ($ قبل |)");
				return -1;
			}
			min = i;
			_format++;
		}
		if (*_format == '$') {
			if (max != INT_MAX) {
				kafErr_setString(_kafExcSystemError_,
					"تنسيق نصي غير مناسب ($ محددة مرتين)");
				return -1;
			}
			if (i < _npos) {
				kafErr_setString(_kafExcSystemError_,
					"اسم معامل فارغ بعد $");
				return -1;
			}
			max = i;
			_format++;
		}
		if (IS_END_OF_FORMAT(*_format)) {
			kafErr_format(_kafExcSystemError_,
				"مصفوفة كلمات مفتاحية مدخلة (%d) اكثر من "
				"محددات التنسيق (%d)", _total, i);
			return -1;
		}

		const char* msg = skip_item(&_format, nullptr, 0);
		if (msg) {
			kafErr_format(_kafExcSystemError_, "%s: '%s'", msg,
				_format);
			return -1;
		}
	}
	min = KAF_MIN(min, _total);
	max = KAF_MIN(max, _total);

	if (!IS_END_OF_FORMAT(*_format) and (*_format != '|') and (*_format != '$')) {
		kafErr_format(_kafExcSystemError_,
			"محددات معاملات اكثر من مصفوفة الكلمات المفتاحية المدخلة "
			"(النسق المتبقي:'%s')", _format);
		return -1;
	}

	*_pfname = fname;
	*_pCustomMsg = custommsg;
	*_pmin = min;
	*_pmax = max;
	return 0;
}


static KafObject* new_kwTuple(const char * const* _keywords,
	KafIntT total, KafIntT pos) { // 1922
	KafIntT nkw = total - pos;
	KafObject* kwtuple = kafTuple_new(nkw);
	if (kwtuple == nullptr) {
		return nullptr;
	}
	_keywords += pos;
	for (KafIntT i = 0; i < nkw; i++) {
		KafObject* str = kafUStr_fromString(_keywords[i]);
		if (str == nullptr) {
			KAF_DECREF(kwtuple);
			return nullptr;
		}
		KafInterpreter* interp = _kafInterpreter_get();
		_kafUStr_internImmortal(interp, &str);
		KAFTUPLE_SET_ITEM(kwtuple, i, str);
	}
	return kwtuple;
}


static KafIntT _parser_init(void* _arg) { // 1944
	KafArgParser* parser = (KafArgParser*)_arg;
	const char* const* keywords = parser->keywords;

	KafIntT len{}, pos{};
	if (scan_keywords(keywords, &len, &pos) < 0) {
		return -1;
	}

	const char* fname, * custommsg = nullptr;
	KafIntT min = 0, max = 0;
	if (parser->format) {
		if (parse_format(parser->format, len, pos,
			&fname, &custommsg, &min, &max) < 0) {
			return -1;
		}
	}
	else {
		fname = parser->fname;
	}

	KafIntT owned{};
	KafObject* kwtuple = parser->kwTuple;
	if (kwtuple == nullptr) {
		KafThread* saveThread = nullptr;
		KafThread* tempThread = nullptr;
		if (!kaf_isMainInterpreter(kafInterpreter_get())) {
			tempThread = _kafThreadState_new(_kafInterpreterState_main());
			if (tempThread == nullptr) {
				return -1;
			}
		//	saveThread = kafThreadState_swap(tempThread);
		}
		kwtuple = new_kwTuple(keywords, len, pos);
		if (tempThread != nullptr) {
		//	kafThreadState_clear(tempThread);
		//	(void)kafThreadState_swap(saveThread);
		//	kafThreadState_delete(tempThread);
		}
		if (kwtuple == nullptr) {
			return -1;
		}
		owned = 1;
	}
	else {
		owned = 0;
	}

	parser->pos = pos;
	parser->fname = fname;
	parser->customMsg = custommsg;
	parser->min = min;
	parser->max = max;
	parser->kwTuple = kwtuple;
	parser->isKwTupleOwned = owned;

	parser->next = (KafArgParser*)kafAtomic_loadPtr(&_kafRuntime_.getArgs.staticParsers); //* kaf
	do {
		// compare-exchange updates parser->next on failure
	}
	while (!kafAtomic_compareExchangePtr(&_kafRuntime_.getArgs.staticParsers,
		&parser->next, parser));
	return 0;
}


static KafIntT parser_init(KafArgParser* _parser) { // 2021
	return _kafOnceFlag_callOnce(&_parser->once, &_parser_init, _parser);
}


static KafObject* find_keyword(KafObject* kwnames,
	KafObject* const* kwstack, KafObject* key) { // 2048
	KafSizeT i{}, nkwargs{};

	nkwargs = KAFTUPLE_GET_SIZE(kwnames);
	for (i = 0; i < nkwargs; i++) {
		KafObject* kwname = KAFTUPLE_GET_ITEM(kwnames, i);
		if (kwname == key) {
			return KAF_NEWREF(kwstack[i]);
		}
	}

	for (i = 0; i < nkwargs; i++) {
		KafObject* kwname = KAFTUPLE_GET_ITEM(kwnames, i);
		if (_kafUStr_equal(kwname, key)) {
			return KAF_NEWREF(kwstack[i]);
		}
	}
	return nullptr;
}



static KafIntT vGetArgsKeywordsFast_impl(KafObject* const* args, KafSizeT nargs,
	KafObject* kwargs, KafObject* kwnames, KafArgParser* parser,
	va_list* p_va, KafIntT flags) { // 2074
	KafObject* kwtuple{};
	char msgbuf[512]{};
	KafIntT levels[32]{};
	const char* format{};
	const char* msg{};
	KafObject* keyword{};
	KafSizeT i{};
	KafIntT pos{}, len{};
	KafSizeT nkwargs{};
	FreeListEntryT static_entries[STATIC_FREELIST_ENTRIES]{};
	FreeListT freelist{};
	KafObject* const* kwstack = nullptr;

	freelist.entries = static_entries;
	freelist.first_available = 0;
	freelist.entries_malloced = 0;

	if (parser == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return 0;
	}

	if (kwnames != nullptr and !KAFTUPLE_CHECK(kwnames)) {
		//KAFERR_BADINTERNALCALL();
		return 0;
	}

	if (parser_init(parser) < 0) {
		return 0;
	}

	kwtuple = parser->kwTuple;
	pos = parser->pos;
	len = pos + (KafIntT)KAFTUPLE_GET_SIZE(kwtuple);

	if (len > STATIC_FREELIST_ENTRIES) {
		freelist.entries = (KafUSizeT)(len) > KAF_SIZET_MAX / sizeof(FreeListEntryT)
			? nullptr : (FreeListEntryT*)kafMem_dataAlloc(len * sizeof(FreeListEntryT)); //* kaf
		if (freelist.entries == nullptr) {
			//kafErr_noMemory();
			return 0;
		}
		freelist.entries_malloced = 1;
	}

	if (kwargs != nullptr) {
		nkwargs = KAFDICT_GET_SIZE(kwargs);
	}
	else if (kwnames != nullptr) {
		nkwargs = KAFTUPLE_GET_SIZE(kwnames);
		kwstack = args + nargs;
	}
	else {
		nkwargs = 0;
	}
	if (nargs + nkwargs > len) {
		//kafErr_format(_kafExcTypeError_,
		//	"%.200s%s takes at most %d %sargument%s (%zd given)",
		//	(parser->fname == nullptr) ? "function" : parser->fname,
		//	(parser->fname == nullptr) ? "" : "()",
		//	len,
		//	(nargs == 0) ? "keyword " : "",
		//	(len == 1) ? "" : "s",
		//	nargs + nkwargs);
		return clean_return(0, &freelist);
	}
	if (parser->max < nargs) {
		if (parser->max == 0) {
			//kafErr_format(_kafExcTypeError_,
			//	"%.200s%s takes no positional arguments",
			//	(parser->fname == nullptr) ? "function" : parser->fname,
			//	(parser->fname == nullptr) ? "" : "()");
		}
		else {
			//kafErr_format(_kafExcTypeError_,
			//	"%.200s%s takes %s %d positional argument%s (%zd given)",
			//	(parser->fname == nullptr) ? "function" : parser->fname,
			//	(parser->fname == nullptr) ? "" : "()",
			//	(parser->min < parser->max) ? "at most" : "exactly",
			//	parser->max,
			//	parser->max == 1 ? "" : "s",
			//	nargs);
		}
		return clean_return(0, &freelist);
	}

	format = parser->format;
	for (i = 0; i < len; i++) {
		if (*format == '|') {
			format++;
		}
		if (*format == '$') {
			format++;
		}

		KafObject* current_arg{};
		if (i < nargs) {
			current_arg = KAF_NEWREF(args[i]);
		}
		else if (nkwargs and i >= pos) {
			keyword = KAFTUPLE_GET_ITEM(kwtuple, i - pos);
			if (kwargs != nullptr) {
				if (kafDict_getItemRef(kwargs, keyword, &current_arg) < 0) {
					return clean_return(0, &freelist);
				}
			}
			else {
				current_arg = find_keyword(kwnames, kwstack, keyword);
			}
			if (current_arg) {
				--nkwargs;
			}
		}
		else {
			current_arg = nullptr;
		}

		if (current_arg) {
			msg = convert_item(current_arg, &format, p_va, flags,
				levels, msgbuf, sizeof(msgbuf), &freelist);
			KAF_DECREF(current_arg);
			if (msg) {
				//set_error(i + 1, msg, levels, parser->fname, parser->customMsg);
				return clean_return(0, &freelist);
			}
			continue;
		}

		if (i < parser->min) {
			if (i < pos) {
				KafSizeT min = KAF_MIN(pos, parser->min);
				//kafErr_format(_kafExcTypeError_,
				//	"%.200s%s takes %s %d positional argument%s"
				//	" (%zd given)",
				//	(parser->fname == nullptr) ? "function" : parser->fname,
				//	(parser->fname == nullptr) ? "" : "()",
				//	min < parser->max ? "at least" : "exactly",
				//	min,
				//	min == 1 ? "" : "s",
				//	nargs);
			}
			else {
				keyword = KAFTUPLE_GET_ITEM(kwtuple, i - pos);
				//kafErr_format(_kafExcTypeError_, "%.200s%s missing required "
				//	"argument '%U' (pos %d)",
				//	(parser->fname == nullptr) ? "function" : parser->fname,
				//	(parser->fname == nullptr) ? "" : "()",
				//	keyword, i + 1);
			}
			return clean_return(0, &freelist);
		}
		if (!nkwargs) {
			return clean_return(1, &freelist);
		}

		msg = skip_item(&format, p_va, flags);
	}

	if (nkwargs > 0) {
		for (i = pos; i < nargs; i++) {
			KafObject* current_arg{};
			keyword = KAFTUPLE_GET_ITEM(kwtuple, i - pos);
			if (kwargs != nullptr) {
				if (kafDict_getItemRef(kwargs, keyword, &current_arg) < 0) {
					return clean_return(0, &freelist);
				}
			}
			else {
				current_arg = find_keyword(kwnames, kwstack, keyword);
			}
			if (current_arg) {
				KAF_DECREF(current_arg);
				/* arg present in tuple and in dict */
				//kafErr_format(_kafExcTypeError_,
				//	"argument for %.200s%s given by name ('%U') "
				//	"and position (%d)",
				//	(parser->fname == nullptr) ? "function" : parser->fname,
				//	(parser->fname == nullptr) ? "" : "()",
				//	keyword, i + 1);
				return clean_return(0, &freelist);
			}
		}

		//error_unexpectedKeywordArg(kwargs, kwnames, kwtuple, parser->fname);
		return clean_return(0, &freelist);
	}

	return clean_return(1, &freelist);
}



KafObject* const* _kafArg_unpackKeywords(KafObject* const* args, KafSizeT nargs,
	KafObject* kwargs, KafObject* kwnames, KafArgParser* parser, KafIntT minpos, KafIntT maxpos,
	KafIntT minkw, KafIntT varpos, KafObject** buf) { // 2313
	KafObject* kwtuple{};
	KafObject* keyword{};
	KafIntT i{}, posonly{}, minposonly{}, maxargs{};
	KafIntT reqlimit = minkw ? maxpos + minkw : minpos;
	KafSizeT nkwargs{};
	KafObject* const* kwstack = nullptr;

	if (parser == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}

	if (kwnames != nullptr and !KAFTUPLE_CHECK(kwnames)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}

	if (args == nullptr and nargs == 0) {
		args = buf;
	}

	if (parser_init(parser) < 0) {
		return nullptr;
	}

	kwtuple = parser->kwTuple;
	posonly = parser->pos;
	minposonly = KAF_MIN(posonly, minpos);
	maxargs = posonly + (KafIntT)KAFTUPLE_GET_SIZE(kwtuple);

	if (kwargs != nullptr) {
		nkwargs = KAFDICT_GET_SIZE(kwargs);
	}
	else if (kwnames != nullptr) {
		nkwargs = KAFTUPLE_GET_SIZE(kwnames);
		kwstack = args + nargs;
	}
	else {
		nkwargs = 0;
	}
	if (nkwargs == 0 and minkw == 0 and minpos <= nargs and (varpos || nargs <= maxpos)) {
		/* Fast path. */
		return args;
	}
	if (!varpos and nargs + nkwargs > maxargs) {
		//kafErr_format(_kafExcTypeError_,
		//	"%.200s%s takes at most %d %sargument%s (%zd given)",
		//	(parser->fname == nullptr) ? "function" : parser->fname,
		//	(parser->fname == nullptr) ? "" : "()",
		//	maxargs,
		//	(nargs == 0) ? "keyword " : "",
		//	(maxargs == 1) ? "" : "s",
		//	nargs + nkwargs);
		return nullptr;
	}
	if (!varpos and nargs > maxpos) {
		if (maxpos == 0) {
			//kafErr_format(_kafExcTypeError_,
			//	"%.200s%s takes no positional arguments",
			//	(parser->fname == nullptr) ? "function" : parser->fname,
			//	(parser->fname == nullptr) ? "" : "()");
		}
		else {
			//kafErr_format(_kafExcTypeError_,
			//	"%.200s%s takes %s %d positional argument%s (%zd given)",
			//	(parser->fname == nullptr) ? "function" : parser->fname,
			//	(parser->fname == nullptr) ? "" : "()",
			//	(minpos < maxpos) ? "at most" : "exactly",
			//	maxpos,
			//	(maxpos == 1) ? "" : "s",
			//	nargs);
		}
		return nullptr;
	}
	if (nargs < minposonly) {
		//kafErr_format(_kafExcTypeError_,
		//	"%.200s%s takes %s %d positional argument%s"
		//	" (%zd given)",
		//	(parser->fname == nullptr) ? "function" : parser->fname,
		//	(parser->fname == nullptr) ? "" : "()",
		//	(varpos or minposonly < maxpos) ? "at least" : "exactly",
		//	minposonly,
		//	minposonly == 1 ? "" : "s",
		//	nargs);
		return nullptr;
	}

	if (varpos) {
		nargs = KAF_MIN(maxpos, nargs);
	}

	/* copy tuple args */
	for (i = 0; i < nargs; i++) {
		buf[i] = args[i];
	}

	/* copy keyword args using kwtuple to drive process */
	for (i = KAF_MAX((int)nargs, posonly); i < maxargs; i++) {
		KafObject* current_arg{};
		if (nkwargs) {
			keyword = KAFTUPLE_GET_ITEM(kwtuple, i - posonly);
			if (kwargs != nullptr) {
				if (kafDict_getItemRef(kwargs, keyword, &current_arg) < 0) {
					return nullptr;
				}
			}
			else {
				current_arg = find_keyword(kwnames, kwstack, keyword);
			}
		}
		else if (i >= reqlimit) {
			break;
		}
		else {
			current_arg = nullptr;
		}

		buf[i] = current_arg;

		if (current_arg) {
			KAF_DECREF(current_arg);
			--nkwargs;
		}
		else if (i < minpos or (maxpos <= i and i < reqlimit)) {
			/* Less arguments than required */
			keyword = KAFTUPLE_GET_ITEM(kwtuple, i - posonly);
			//kafErr_format(_kafExcTypeError_, "%.200s%s missing required "
			//	"argument '%U' (pos %d)",
			//	(parser->fname == nullptr) ? "function" : parser->fname,
			//	(parser->fname == nullptr) ? "" : "()",
			//	keyword, i + 1);
			return nullptr;
		}
	}

	if (nkwargs > 0) {
		/* make sure there are no arguments given by name and position */
		for (i = posonly; i < nargs; i++) {
			KafObject* current_arg{};
			keyword = KAFTUPLE_GET_ITEM(kwtuple, i - posonly);
			if (kwargs != nullptr) {
				if (kafDict_getItemRef(kwargs, keyword, &current_arg) < 0) {
					return nullptr;
				}
			}
			else {
				current_arg = find_keyword(kwnames, kwstack, keyword);
			}
			if (current_arg) {
				KAF_DECREF(current_arg);
				/* arg present in tuple and in dict */
				//kafErr_format(_kafExcTypeError_,
				//	"argument for %.200s%s given by name ('%U') "
				//	"and position (%d)",
				//	(parser->fname == nullptr) ? "function" : parser->fname,
				//	(parser->fname == nullptr) ? "" : "()",
				//	keyword, i + 1);
				return nullptr;
			}
		}

		//errorUnexpected_keywordArg(kwargs, kwnames, kwtuple, parser->fname);
		return nullptr;
	}

	return buf;
}




static const char* skip_item(const char** p_format,
	va_list* p_va, KafIntT flags) { // 2640
	const char* format = *p_format;
	char c = *format++;

	switch (c) {

		/*
		 * codes that take a single data pointer as an argument
		 * (the type of the pointer is irrelevant)
		 */

	case 'b': /* byte -- very short int */
	case 'B': /* byte as bitfield */
	case 'h': /* short int */
	case 'H': /* short int as bitfield */
	case 'i': /* int */
	case 'I': /* int sized bitfield */
	case 'l': /* long int */
	case 'k': /* long int sized bitfield */
	case 'L': /* long long */
	case 'K': /* long long sized bitfield */
	case 'n': /* KafSizeT */
	case 'f': /* float */
	case 'd': /* double */
	case 'D': /* complex double */
	case 'c': /* char */
	case 'C': /* unicode char */
	case 'p': /* boolean predicate */
	case 'S': /* string object */
	case 'Y': /* string object */
	case 'U': /* unicode string object */
	{
		if (p_va != nullptr) {
			(void)va_arg(*p_va, void*);
		}
		break;
	}

	/* string codes */

	case 'e': /* string with encoding */
	{
		if (p_va != nullptr) {
			(void)va_arg(*p_va, const char*);
		}
		if (!(*format == 's' || *format == 't'))
			/* after 'e', only 's' and 't' is allowed */
			goto err;
		format++;
	}
	KAF_FALLTHROUGH;

	case 's': /* string */
	case 'z': /* string or None */
	case 'y': /* bytes */
	case 'w': /* buffer, read-write */
	{
		if (p_va != nullptr) {
			(void)va_arg(*p_va, char**);
		}
		if (c == 'w' and *format != '*') {
			/* after 'w', only '*' is allowed */
			goto err;
		}
		if (*format == '#') {
			if (p_va != nullptr) {
				(void)va_arg(*p_va, KafSizeT*);
			}
			format++;
		}
		else if ((c == 's' or c == 'z' or c == 'y' or c == 'w')
			and *format == '*') {
			format++;
		}
		break;
	}

	case 'O': /* object */
	{
		if (*format == '!') {
			format++;
			if (p_va != nullptr) {
				(void)va_arg(*p_va, KafTypeObject*);
				(void)va_arg(*p_va, KafObject**);
			}
		}
		else if (*format == '&') {
			typedef int (*converter)(KafObject*, void*);
			if (p_va != nullptr) {
				(void)va_arg(*p_va, converter);
				(void)va_arg(*p_va, void*);
			}
			format++;
		}
		else {
			if (p_va != nullptr) {
				(void)va_arg(*p_va, KafObject**);
			}
		}
		break;
	}

	case '(':           /* bypass tuple, not handled at all previously */
	{
		const char* msg;
		for (;;) {
			if (*format == ')')
				break;
			if (IS_END_OF_FORMAT(*format))
				return "Unmatched left paren in format "
				"string";
			msg = skip_item(&format, p_va, flags);
			if (msg)
				return msg;
		}
		format++;
		break;
	}

	case ')':
		return "Unmatched right paren in format string";

	default:
err:
		return "impossible<bad format char>";

	}

	*p_format = format;
	return nullptr;
}


KafIntT _kafArg_checkPositional(const char* name, KafSizeT nargs,
	KafSizeT min, KafSizeT max) { // 2778
	if (nargs < min) {
		//if (name != nullptr)
		//	kafErr_format(
		//		_kafExcTypeError_,
		//		"%.200s expected %s%zd argument%s, got %zd",
		//		name, (min == max ? "" : "at least "), min, min == 1 ? "" : "s", nargs);
		//else
		//	kafErr_format(
		//		_kafExcTypeError_,
		//		"unpacked tuple should have %s%zd element%s,"
		//		" but has %zd",
		//		(min == max ? "" : "at least "), min, min == 1 ? "" : "s", nargs);
		return 0;
	}

	if (nargs == 0) {
		return 1;
	}

	if (nargs > max) {
		//if (name != nullptr)
		//	kafErr_format(
		//		_kafExcTypeError_,
		//		"%.200s expected %s%zd argument%s, got %zd",
		//		name, (min == max ? "" : "at most "), max, max == 1 ? "" : "s", nargs);
		//else
		//	kafErr_format(
		//		_kafExcTypeError_,
		//		"unpacked tuple should have %s%zd element%s,"
		//		" but has %zd",
		//		(min == max ? "" : "at most "), max, max == 1 ? "" : "s", nargs);
		return 0;
	}

	return 1;
}


static KafIntT unpack_stack(KafObject* const* args,
	KafSizeT nargs, const char* name,
	KafSizeT min, KafSizeT max, va_list vargs) { // 2822
	KafSizeT i{};
	KafObject** o{};

	if (!_kafArg_checkPositional(name, nargs, min, max)) {
		return 0;
	}

	for (i = 0; i < nargs; i++) {
		o = va_arg(vargs, KafObject**);
		*o = args[i];
	}
	return 1;
}

KafIntT kafArg_unpackTuple(KafObject* args,
	const char* name, KafSizeT min, KafSizeT max, ...) { // 2840
	KafObject** stack{};
	KafSizeT nargs{};
	KafIntT retval{};
	va_list vargs{};

	if (!KAFTUPLE_CHECK(args)) {
		kafErr_setString(_kafExcSystemError_,
			"kafArg_unpackTuple() مصفوفة معاملات ليست من نوع مترابطة");
		return 0;
	}
	stack = KAFTUPLE_ITEMS(args);
	nargs = KAFTUPLE_GET_SIZE(args);

	va_start(vargs, max);
	retval = unpack_stack(stack, nargs, name, min, max, vargs);
	va_end(vargs);
	return retval;
}

KafIntT _kafArg_unpackStack(KafObject* const* _args,
	KafSizeT _nargs, const char* _name,
	KafSizeT _min, KafSizeT _max, ...) { // 2714
	KafIntT retval{};
	va_list vargs{};

	va_start(vargs, _max);
	retval = unpack_stack(_args, _nargs, _name, _min, _max, vargs);
	va_end(vargs);
	return retval;
}

// 2728
//#undef _KAFARG_NOKEYWORDS
//#undef _KAFARG_NOKWNAMES
//#undef _KAFARG_NOPOSITIONAL

KafIntT _kafArg_noKeywords(const char* funcname, KafObject* kwargs) { // 2885
	if (kwargs == nullptr) {
		return 1;
	}
	if (!KAFDICT_CHECKEXACT(kwargs)) {
		//KAFERR_BADINTERNALCALL();
		return 0;
	}
	if (KAFDICT_GET_SIZE(kwargs) == 0) {
		return 1;
	}

	//kafErr_format(_kafExcTypeError_, "%.200s() takes no keyword arguments",
	//	funcname);
	return 0;
}


KafIntT _kafArg_noKwnames(const char* funcname, KafObject* kwnames) { // 2921
	if (kwnames == nullptr) {
		return 1;
	}

	if (KAFTUPLE_GET_SIZE(kwnames) == 0) {
		return 1;
	}

	//kafErr_format(_kafExcTypeError_, "%s() takes no keyword arguments", funcname);
	return 0;
}
