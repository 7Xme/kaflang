#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Object.h"


static KafObject* va_buildValue(const char*, va_list); // 10

KafIntT _kafConvertOptional_toSizeT(KafObject* _obj, void* _result) { // 13
	KafSizeT limit{};
	if (_obj == KAF_NONE) {
		return 1;
	}
	else if (_kafIndex_check(_obj)) {
		limit = kafNumber_asSizeT(_obj, _kafExcOverflowError_);
		if (limit == -1 and kafErr_occurred()) {
			return 0;
		}
	}
	else {
		kafErr_format(_kafExcTypeError_,
			"الوسيط يجب أن يكون عدد صحيح او عدم وليس '%.200s'",
			KAF_TYPE(_obj)->name);
		return 0;
	}
	*((KafSizeT*)_result) = limit;
	return 1;
}

static KafSizeT count_format(const char* _format, char _endchar) { // 39
	KafSizeT count = 0;
	KafIntT level = 0;
	while (level > 0 or *_format != _endchar) {
		switch (*_format) {
		case '\0':
			/* Premature end */
			kafErr_setString(_kafExcSystemError_,
				"قوس غير مطابق في التنسيق");
			return -1;
		case '(':
		case '[':
		case '{':
			if (level == 0) {
				count++;
			}
			level++;
			break;
		case ')':
		case ']':
		case '}':
			level--;
			break;
		case '#':
		case '&':
		case ',':
		case ':':
		case ' ':
		case '\t':
			break;
		default:
			if (level == 0) {
				count++;
			}
		}
		_format++;
	}
	return count;
}




static KafObject* do_mkTuple(const char**, va_list*, char, KafSizeT); // 85
static KafIntT do_mkStack(KafObject**, const char**, va_list*, char, KafSizeT);
static KafObject* do_mkList(const char**, va_list*, char, KafSizeT);
static KafObject* do_mkDict(const char**, va_list*, char, KafSizeT);
static KafObject* do_mkValue(const char**, va_list*);

static KafIntT check_end(const char** _pFormat, char _endChar) { // 91
	const char* f = *_pFormat;
	while (*f != _endChar) {
		if (*f != ' ' and *f != '\t' and *f != ',' and *f != ':') {
			kafErr_setString(_kafExcSystemError_,
				"نهايات غير متطابقة في التنسيق");
			return 0;
		}
		f++;
	}
	if (_endChar) {
		f++;
	}
	*_pFormat = f;
	return 1;
}



static void do_ignore(const char** _pFormat,
	va_list* _pVa, char _endChar, KafSizeT _n) { // 110
	KafObject* v = kafTuple_new(_n);
	for (KafSizeT i = 0; i < _n; i++) {
		KafObject* exc = kafErr_getRaisedException();
		KafObject* w = do_mkValue(_pFormat, _pVa);
		kafErr_setRaisedException(exc);
		if (w != nullptr) {
			if (v != nullptr) {
				KAFTUPLE_SET_ITEM(v, i, w);
			}
			else {
				KAF_DECREF(w);
			}
		}
	}
	KAF_XDECREF(v);
	if (!check_end(_pFormat, _endChar)) {
		return;
	}
}



static KafObject* do_mkDict(const char** _pFormat,
	va_list* _pVa, char _endChar, KafSizeT _n) { // 134
	KafObject* d{};
	KafSizeT i{};
	if (_n < 0) return nullptr;
	if (_n % 2) {
		kafErr_setString(_kafExcSystemError_,
			"تنسيق فهرس غير مناسب");
		do_ignore(_pFormat, _pVa, _endChar, _n);
		return nullptr;
	}

	if ((d = kafDict_new()) == nullptr) {
		do_ignore(_pFormat, _pVa, _endChar, _n);
		return nullptr;
	}
	for (i = 0; i < _n; i += 2) {
		KafObject* k{}, * v{};

		k = do_mkValue(_pFormat, _pVa);
		if (k == nullptr) {
			do_ignore(_pFormat, _pVa, _endChar, _n - i - 1);
			KAF_DECREF(d);
			return nullptr;
		}
		v = do_mkValue(_pFormat, _pVa);
		if (v == nullptr or kafDict_setItem(d, k, v) < 0) {
			do_ignore(_pFormat, _pVa, _endChar, _n - i - 2);
			KAF_DECREF(k);
			KAF_XDECREF(v);
			KAF_DECREF(d);
			return nullptr;
		}
		KAF_DECREF(k);
		KAF_DECREF(v);
	}
	if (!check_end(_pFormat, _endChar)) {
		KAF_DECREF(d);
		return nullptr;
	}
	return d;
}


static KafObject* do_mkList(const char** _pFormat,
	va_list* _pVa, char endChar, KafSizeT n) { // 180
	KafObject* v{};
	KafSizeT i{};
	if (n < 0) return nullptr;
	v = kafList_new(n);
	if (v == nullptr) {
		do_ignore(_pFormat, _pVa, endChar, n);
		return nullptr;
	}
	for (i = 0; i < n; i++) {
		KafObject* w = do_mkValue(_pFormat, _pVa);
		if (w == nullptr) {
			do_ignore(_pFormat, _pVa, endChar, n - i - 1);
			KAF_DECREF(v);
			return nullptr;
		}
		KAFLIST_SET_ITEM(v, i, w);
	}
	if (!check_end(_pFormat, endChar)) {
		KAF_DECREF(v);
		return nullptr;
	}
	return v;
}


static KafIntT do_mkStack(KafObject** _stack, const char** _pFormat, va_list* _pVa,
	char _endChar, KafSizeT _n) { // 211
	KafSizeT i_{};

	if (_n < 0) {
		return -1;
	}

	for (i_ = 0; i_ < _n; i_++) {
		KafObject* w = do_mkValue(_pFormat, _pVa);
		if (w == nullptr) {
			do_ignore(_pFormat, _pVa, _endChar, _n - i_ - 1);
			goto error;
		}
		_stack[i_] = w;
	}
	if (!check_end(_pFormat, _endChar)) {
		goto error;
	}
	return 0;

error:
	_n = i_;
	for (i_ = 0; i_ < _n; i_++) {
		KAF_DECREF(_stack[i_]);
	}
	return -1;
}

static KafObject* do_mkTuple(const char** _pFormat,
	va_list* _pVa, char _endChar, KafSizeT n) { // 242
	KafObject* v{};
	KafSizeT i{};
	if (n < 0)
		return nullptr;
	if ((v = kafTuple_new(n)) == nullptr) {
		do_ignore(_pFormat, _pVa, _endChar, n);
		return nullptr;
	}
	for (i = 0; i < n; i++) {
		KafObject* w = do_mkValue(_pFormat, _pVa);
		if (w == nullptr) {
			do_ignore(_pFormat, _pVa, _endChar, n - i - 1);
			KAF_DECREF(v);
			return nullptr;
		}
		KAFTUPLE_SET_ITEM(v, i, w);
	}
	if (!check_end(_pFormat, _endChar)) {
		KAF_DECREF(v);
		return nullptr;
	}
	return v;
}




static KafObject* do_mkValue(const char** _pFormat, va_list* _pVa) { // 272
	for (;;) {
		switch (*(*_pFormat)++) {
		case '(':
			return do_mkTuple(_pFormat, _pVa, ')',
				count_format(*_pFormat, ')'));

		case '[':
			return do_mkList(_pFormat, _pVa, ']',
				count_format(*_pFormat, ']'));

		case '{':
			return do_mkDict(_pFormat, _pVa, '}',
				count_format(*_pFormat, '}'));

		case 'b':
		case 'B':
		case 'h':
		case 'i':
			return kafLong_fromLong((long)va_arg(*_pVa, int));

		case 'H':
			return kafLong_fromLong((long)va_arg(*_pVa, unsigned int));

		case 'I':
		{
			KafUIntT n{};
			n = va_arg(*_pVa, unsigned int);
			return kafLong_fromUnsignedLong(n);
		}

		case 'n':
#if SIZEOF_SIZE_T!=SIZEOF_LONG
			return kafLong_fromSizeT(va_arg(*_pVa, KafSizeT));
#endif
			/* Fall through from 'n' to 'l' if KafSizeT is long */
			KAF_FALLTHROUGH;
		case 'l':
			return kafLong_fromLong(va_arg(*_pVa, long));

		case 'k':
		{
			unsigned long n;
			n = va_arg(*_pVa, unsigned long);
			return kafLong_fromUnsignedLong(n);
		}

		case 'L':
			return kafLong_fromLongLong((long long)va_arg(*_pVa, long long));

		case 'K':
			return kafLong_fromUnsignedLongLong((long long)va_arg(*_pVa, unsigned long long));

		case 'u':
		{
			KafObject* v{};
			const wchar_t* u = va_arg(*_pVa, wchar_t*);
			KafSizeT n{};
			if (**_pFormat == '#') {
				++*_pFormat;
				n = va_arg(*_pVa, KafSizeT);
			}
			else
				n = -1;
			if (u == nullptr) {
				v = KAF_NEWREF(KAF_NONE);
			}
			else {
				if (n < 0)
					n = wcslen(u);
				v = kafUStr_fromWideChar(u, n);
			}
			return v;
		}
		case 'f':
		case 'd':
			return kafFloat_fromDouble(
				(double)va_arg(*_pVa, double));

		//case 'D':
		//	return kafComplex_fromCComplex(
		//		*((KafComplex*)va_arg(*_pVa, KafComplex*)));

		case 'c':
		{
			char p[1];
			p[0] = (char)va_arg(*_pVa, KafIntT);
			return kafBytes_fromStringAndSize(p, 1);
		}
		//case 'C':
		//{
		//	KafIntT i = va_arg(*_pVa, KafIntT);
		//	return kafUStr_fromOrdinal(i);
		//}

		case 's':
		case 'z':
		case 'U':   /* XXX deprecated alias */
		{
			KafObject* v{};
			const char* str = va_arg(*_pVa, const char*);
			KafSizeT n{};
			if (**_pFormat == '#') {
				++*_pFormat;
				n = va_arg(*_pVa, KafSizeT);
			}
			else
				n = -1;
			if (str == nullptr) {
				v = KAF_NEWREF(KAF_NONE);
			}
			else {
				if (n < 0) {
					KafUSizeT m = strlen(str);
					if (m > KAF_SIZET_MAX) {
						kafErr_setString(_kafExcOverflowError_,
							"النص طويل جداً ولا يتسع في نوع نصوص كاف");
						return nullptr;
					}
					n = (KafSizeT)m;
				}
				v = kafUStr_fromStringAndSize(str, n);
			}
			return v;
		}

		case 'y':
		{
			KafObject* v{};
			const char* str = va_arg(*_pVa, const char*);
			KafSizeT n;
			if (**_pFormat == '#') {
				++*_pFormat;
				n = va_arg(*_pVa, KafSizeT);
			}
			else
				n = -1;
			if (str == nullptr) {
				v = KAF_NEWREF(KAF_NONE);
			}
			else {
				if (n < 0) {
					KafUSizeT m = strlen(str);
					if (m > KAF_SIZET_MAX) {
						kafErr_setString(_kafExcOverflowError_,
							"النص طويل جداً ولا يتسع في نوع ثمانيات كاف");
						return nullptr;
					}
					n = (KafSizeT)m;
				}
				v = kafBytes_fromStringAndSize(str, n);
			}
			return v;
		}

		case 'N':
		case 'S':
		case 'O':
			if (**_pFormat == '&') {
				typedef KafObject* (*converter)(void*);
				converter func = va_arg(*_pVa, converter);
				void* arg = va_arg(*_pVa, void*);
				++*_pFormat;
				return (*func)(arg);
			}
			else {
				KafObject* v{};
				v = va_arg(*_pVa, KafObject*);
				if (v != nullptr) {
					if (*(*_pFormat - 1) != 'N')
						KAF_INCREF(v);
				}
				else if (!kafErr_occurred())
					kafErr_setString(_kafExcSystemError_,
						"تم تمرير كائن فارغ لـ kaf_buildValue");
				return v;
			}

		case ':':
		case ',':
		case ' ':
		case '\t':
			break;

		default:
			kafErr_setString(_kafExcSystemError_,
				"تم تمرير حرف للتنسيق غير مناسب kaf_buildValue");
			return nullptr;

		}
	}
}





KafObject* kaf_buildValue(const char* _format, ...) { // 475
	va_list va{};
	KafObject* retVal{};
	va_start(va, _format);
	retVal = va_buildValue(_format, va);
	va_end(va);
	return retVal;
}




static KafObject* va_buildValue(const char* _format, va_list _va) { // 509
	const char* f = _format;
	KafSizeT n = count_format(f, '\0');
	va_list lva{};
	KafObject* retVal{};

	if (n < 0) return nullptr;
	if (n == 0) {
		return KAF_NONE;
	}
	va_copy(lva, _va);
	if (n == 1) {
		retVal = do_mkValue(&f, &lva);
	}
	else {
		retVal = do_mkTuple(&f, &lva, '\0', n);
	}
	va_end(lva);
	return retVal;
}

KafObject** _kaf_vaBuildStack(KafObject** _smallStack, KafSizeT _smallStackLen,
	const char* _format, va_list _va, KafSizeT* _pNArgs) { // 533
	const char* f_{};
	KafSizeT n_{};
	va_list lVa_{};
	KafObject** stack{};
	KafIntT res_{};

	n_ = count_format(_format, '\0');
	if (n_ < 0) {
		*_pNArgs = 0;
		return nullptr;
	}

	if (n_ == 0) {
		*_pNArgs = 0;
		return _smallStack;
	}

	if (n_ <= _smallStackLen) {
		stack = _smallStack;
	}
	else {
		stack = (KafObject**)kafMem_dataAlloc(n_ * sizeof(stack[0]));
		if (stack == nullptr) {
			//kafErr_noMemory();
			return nullptr;
		}
	}

	va_copy(lVa_, _va);
	f_ = _format;
	res_ = do_mkStack(stack, &f_, &lVa_, '\0', n_);
	va_end(lVa_);

	if (res_ < 0) {
		if (stack != _smallStack) {
			kafMem_dataFree(stack);
		}
		return nullptr;
	}

	*_pNArgs = n_;
	return stack;
}



KafIntT kafModule_addObjectRef(KafObject* _mod,
	const char* _name, KafObject* _value) { // 581
	if (!KAFMODULE_CHECK(_mod)) {
		kafErr_setString(_kafExcTypeError_,
			"kafModule_addObjectRef() الوسيط الأول "
			"يجب أن يكون وحدة");
		return -1;
	}
	if (!_value) {
		if (!kafErr_occurred()) {
			kafErr_setString(_kafExcSystemError_,
				"kafModule_addObjectRef() يجب أن تستدعى "
				"مع إصدار خطأ اذا كانت قيمة المتغير value عدم");
		}
		return -1;
	}

	KafObject* dict = kafModule_getDict(_mod);
	if (dict == nullptr) {
		/* Internal error -- modules must have a dict! */
		kafErr_format(_kafExcSystemError_, "الوحدة '%s' لا تملك __فهرس__",
			kafModule_getName(_mod));
		return -1;
	}
	return kafDict_setItemString(dict, _name, _value);
}


KafIntT kafModule_add(KafObject* _mod, const char* _name, KafObject* _value) { // 609
	KafIntT res = kafModule_addObjectRef(_mod, _name, _value);
	KAF_XDECREF(_value);
	return res;
}


KafIntT kafModule_addIntConstant(KafObject* _m, const char* _name, long _value) { // 627
	return kafModule_add(_m, _name, kafLong_fromLong(_value));
}


KafIntT kafModule_addType(KafObject* _module, KafTypeObject* _type) { // 639
	if (!kafType_isReady(_type) and kafType_ready(_type) < 0) {
		return -1;
	}

	const char* name = _kafType_name(_type);

	return kafModule_addObjectRef(_module, name, (KafObject*)_type);
}
