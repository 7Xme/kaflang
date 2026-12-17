#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_BytesMethods.h"
#include "KafCore_BytesObject.h"
#include "KafCore_Call.h"
#include "KafCore_GlobalObjects.h"
#include "KafCore_Long.h"
#include "KafCore_Object.h"


#include "clinic/BytesObject.cpp.h"





#define KAFBYTESOBJECT_SIZE (offsetof(KafBytesObject, val) + 1) // 32

// 39
#define CHARACTERS KAF_SINGLETON(bytesCharacters)
#define CHARACTER(ch) \
     ((KafBytesObject *)&(CHARACTERS[ch]));
#define EMPTY (&KAF_SINGLETON(bytesEmpty)) // 42


static inline KafObject* bytes_getEmpty(void) { // 46
	KafObject* empty = &EMPTY->objBase.objBase;
	return empty;
}



static KafObject* _kafBytes_fromSize(KafSizeT _size, KafIntT _useCalloc) { // 76
	KafBytesObject* op{};

	if (_size == 0) {
		return bytes_getEmpty();
	}

	if ((KafUSizeT)_size > (KafUSizeT)KAF_SIZET_MAX - KAFBYTESOBJECT_SIZE) {
		kafErr_setString(_kafExcOverflowError_,
			"نص نوع ثمانيات كبير جداً");
		return nullptr;
	}

	if (_useCalloc) {
		op = (KafBytesObject*)kafMem_objAlloc(KAFBYTESOBJECT_SIZE + _size); // this calloc and need review
	}
	else {
		op = (KafBytesObject*)kafMem_objAlloc(KAFBYTESOBJECT_SIZE + _size);
	}
	if (op == nullptr) {
		//return kafErr_noMemory();
		return nullptr; // temp
	}
	kafObject_initVar((KafVarObject*)op, &_kafBytesType_, _size);
	op->hash = -1;
	if (!_useCalloc) {
		op->val[_size] = '\0';
	}
	return (KafObject*)op;
}


KafObject* kafBytes_fromStringAndSize(const char* _str, KafSizeT _size) { // 111
	KafBytesObject* op{};
	if (_size < 0) {
		kafErr_setString(_kafExcSystemError_,
			"تم تمرير حجم بالقيمة السالبة لـ kafBytes_fromStringAndSize");
		return nullptr;
	}
	if (_size == 1 and _str != nullptr) {
		op = CHARACTER(*_str & 255);
		return (KafObject*)op;
	}
	if (_size == 0) {
		return bytes_getEmpty();
	}

	op = (KafBytesObject*)_kafBytes_fromSize(_size, 0);
	if (op == nullptr)
		return nullptr;
	if (_str == nullptr)
		return (KafObject*)op;

	memcpy(op->val, _str, _size);
	return (KafObject*)op;
}


KafObject* kafBytes_fromString(const char* _str) { // 139
	KafUSizeT size{};
	KafBytesObject* op{};

	size = strlen(_str);
	if (size > KAF_SIZET_MAX - KAFBYTESOBJECT_SIZE) {
		kafErr_setString(_kafExcOverflowError_,
			"نص نوع ثمانيات طويل جداً");
		return nullptr;
	}

	if (size == 0) {
		return bytes_getEmpty();
	}
	else if (size == 1) {
		op = CHARACTER(*_str & 255);
		return (KafObject*)op;
	}

	/* Inline KafObject_NewVar */
	op = (KafBytesObject*)kafMem_objAlloc(KAFBYTESOBJECT_SIZE + size);
	if (op == nullptr) {
		//return kafErr_noMemory();
		return nullptr; // temp
	}
	_kafObject_initVar((KafVarObject*)op, &_kafBytesType_, size);
	op->hash = -1;
	memcpy(op->val, _str, size + 1);
	return (KafObject*)op;
}










KafObject* _kafBytes_decodeEscape(const char* _str, KafSizeT _len, const char* _errors,
	const char** _firstInvalidEscape) { // 1058
	KafIntT c_{};
	char* p_{};
	const char* end{};
	KafBytesWriter writer{};

	_kafBytesWriter_init(&writer);

	p_ = (char*)_kafBytesWriter_alloc(&writer, _len);
	if (p_ == nullptr)
		return nullptr;
	writer.overAllocate = 1;

	*_firstInvalidEscape = nullptr;

	end = _str + _len;
	while (_str < end) {
		if (*_str != '\\') {
			*p_++ = *_str++;
			continue;
		}

		_str++;
		if (_str == end) {
			//kafErr_setString(_kafExcValueError_,
			//	"Trailing \\ in string");
			goto failed;
		}

		switch (*_str++) {
			/* XXX This assumes ASCII! */
		case '\n': break;
		case '\\': *p_++ = '\\'; break;
		case '\'': *p_++ = '\''; break;
		case '\"': *p_++ = '\"'; break;
		case 'b': *p_++ = '\b'; break;
		case 'f': *p_++ = '\014'; break; /* FF */
		case 't': *p_++ = '\t'; break;
		case 'n': *p_++ = '\n'; break;
		case 'r': *p_++ = '\r'; break;
		case 'v': *p_++ = '\013'; break; /* VT */
		case 'a': *p_++ = '\007'; break; /* BEL, not classic C */
		case '0': case '1': case '2': case '3':
		case '4': case '5': case '6': case '7':
			c_ = _str[-1] - '0';
			if (_str < end and '0' <= *_str and *_str <= '7') {
				c_ = (c_ << 3) + *_str++ - '0';
				if (_str < end and '0' <= *_str and *_str <= '7')
					c_ = (c_ << 3) + *_str++ - '0';
			}
			if (c_ > 0377) {
				if (*_firstInvalidEscape == nullptr) {
					*_firstInvalidEscape = _str - 3; /* Back up 3 chars, since we've
													already incremented s. */
				}
			}
			*p_++ = c_;
			break;
		case 'x':
			if (_str + 1 < end) {
				int digit1, digit2;
				digit1 = _kafLongDigitValue_[KAF_CHARMASK(_str[0])];
				digit2 = _kafLongDigitValue_[KAF_CHARMASK(_str[1])];
				if (digit1 < 16 and digit2 < 16) {
					*p_++ = (unsigned char)((digit1 << 4) + digit2);
					_str += 2;
					break;
				}
			}
			/* invalid hexadecimal digits */

			if (!_errors or strcmp(_errors, "strict") == 0) {
				//kafErr_format(_kafExcValueError_,
				//	"invalid \\x escape at position %zd",
				//	_str - 2 - (end - _len));
				goto failed;
			}
			if (strcmp(_errors, "replace") == 0) {
				*p_++ = '?';
			}
			else if (strcmp(_errors, "ignore") == 0)
				/* do nothing */;
			else {
				//kafErr_format(_kafExcValueError_,
				//	"decoding error; unknown "
				//	"error handling code: %.400s",
				//	_errors);
				goto failed;
			}
			/* skip \x */
			if (_str < end and KAF_ISXDIGIT(_str[0]))
				_str++; /* and a hexdigit */
			break;

		default:
			if (*_firstInvalidEscape == nullptr) {
				*_firstInvalidEscape = _str - 1; /* Back up one char, since we've
												already incremented s. */
			}
			*p_++ = '\\';
			_str--;
		}
	}

	return _kafBytesWriter_finish(&writer, p_);

failed:
	_kafBytesWriter_dealloc(&writer);
	return nullptr;
}


KafSizeT kafBytes_size(KafObject* op) { // 1211
	if (!KAFBYTES_CHECK(op)) {
		kafErr_format(_kafExcTypeError_,
			"متوقع تمرير نوع ثمانيات, وليس %.200s", KAF_TYPE(op)->name);
		return -1;
	}
	return KAF_SIZE(op);
}


char* kafBytes_asString(KafObject* _op) { // 1221
	if (!KAFBYTES_CHECK(_op)) {
		kafErr_format(_kafExcTypeError_,
			"متوقع تمرير نوع ثمانيات, وليس %.200s", KAF_TYPE(_op)->name);
		return nullptr;
	}
	return ((KafBytesObject*)_op)->val;
}


KafIntT kafBytes_asStringAndSize(KafObject* _obj,
	char** _str, KafSizeT* _len) { // 1232
	if (_str == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	if (!KAFBYTES_CHECK(_obj)) {
		kafErr_format(_kafExcTypeError_,
			"متوقع تمرير نوع ثمانيات, وليس %.200s", KAF_TYPE(_obj)->name);
		return -1;
	}

	*_str = KAFBYTES_AS_STRING(_obj);
	if (_len != nullptr)
		*_len = KAFBYTES_GET_SIZE(_obj);
	else if (strlen(*_str) != (KafUSizeT)KAFBYTES_GET_SIZE(_obj)) {
		kafErr_setString(_kafExcValueError_,
			"يوجد ثمانية فارغة");
		return -1;
	}
	return 0;
}


/* -------------------------------------------------------------------- */
/* Methods */

// 1259
#include "StringLib/StringDefs.h"
#define STRINGLIB_MUTABLE 0

#include "StringLib/FastSearch.h"
#include "StringLib/Count.h"
#include "StringLib/Find.h"

#include "StringLib/CppType.h"

#include "StringLib/Transmogrify.h"

#undef STRINGLIB_GET_EMPTY

KafObject* kafBytes_repr(KafObject* _obj,
	KafIntT _smartquotes) { // 1314
	KafBytesObject* op = (KafBytesObject*)_obj;
	KafSizeT i{}, length = KAF_SIZE(op);
	KafSizeT newsize{}, squotes{}, dquotes{};
	KafObject* v{};
	unsigned char quote{};
	const unsigned char* s{};
	KafUCS1* p{};

	/* Compute size of output string */
	squotes = dquotes = 0;
	newsize = 3; /* b'' */
	s = (const unsigned char*)op->val;
	for (i = 0; i < length; i++) {
		KafSizeT incr = 1;
		switch (s[i]) {
		case '\'': squotes++; break;
		case '"':  dquotes++; break;
		case '\\': case '\t': case '\n': case '\r':
			incr = 2; break; /* \C */
		default:
			if (s[i] < ' ' || s[i] >= 0x7f)
				incr = 4; /* \xHH */
		}
		if (newsize > KAF_SIZET_MAX - incr)
			goto overflow;
		newsize += incr;
	}
	quote = '\'';
	if (_smartquotes and squotes and !dquotes)
		quote = '"';
	if (squotes and quote == '\'') {
		if (newsize > KAF_SIZET_MAX - squotes)
			goto overflow;
		newsize += squotes;
	}

	v = kafUStr_new(newsize, 127);
	if (v == nullptr) {
		return nullptr;
	}
	p = KAFUSTR_1BYTE_DATA(v);

	*p++ = 'b', *p++ = quote;
	for (i = 0; i < length; i++) {
		unsigned char c = op->val[i];
		if (c == quote || c == '\\')
			*p++ = '\\', *p++ = c;
		else if (c == '\t')
			*p++ = '\\', *p++ = 't';
		else if (c == '\n')
			*p++ = '\\', *p++ = 'n';
		else if (c == '\r')
			*p++ = '\\', *p++ = 'r';
		else if (c < ' ' || c >= 0x7f) {
			*p++ = '\\';
			*p++ = 'x';
			*p++ = _kafHexDigits_[(c & 0xf0) >> 4];
			*p++ = _kafHexDigits_[c & 0xf];
		}
		else
			*p++ = c;
	}
	*p++ = quote;
	return v;

overflow:
	kafErr_setString(_kafExcOverflowError_,
		"طول الثمانيات كبير جدا ليتم عرضه");
	return NULL;
}

static KafObject* bytes_repr(KafObject* op) { // 1389
	return kafBytes_repr(op, 1);
}

static KafSizeT bytes_length(KafObject* _self) { // 1407
	KafBytesObject* a = KAFBYTES_CAST(_self);
	return KAF_SIZE(a);
}

static KafObject* bytes_concat(KafObject* _a, KafObject* _b) { // 1414
	KafBuffer va{}, vb{};
	KafObject* result = nullptr;

	va.len = -1;
	vb.len = -1;
	if (kafObject_getBuffer(_a, &va, KAFBUF_SIMPLE) != 0 or
		kafObject_getBuffer(_b, &vb, KAFBUF_SIMPLE) != 0) {
		kafErr_format(_kafExcTypeError_, "لم يستطع دمج %.100s مع %.100s",
			KAF_TYPE(_b)->name, KAF_TYPE(_a)->name);
		goto done;
	}

	/* Optimize end cases */
	if (va.len == 0 and KAFBYTES_CHECKEXACT(_b)) {
		result = KAF_NEWREF(_b);
		goto done;
	}
	if (vb.len == 0 and KAFBYTES_CHECKEXACT(_a)) {
		result = KAF_NEWREF(_a);
		goto done;
	}

	if (va.len > KAF_SIZET_MAX - vb.len) {
		//kafErr_noMemory();
		goto done;
	}

	result = kafBytes_fromStringAndSize(nullptr, va.len + vb.len);
	if (result != nullptr) {
		memcpy(KAFBYTES_AS_STRING(result), va.buf, va.len);
		memcpy(KAFBYTES_AS_STRING(result) + va.len, vb.buf, vb.len);
	}

done:
	if (va.len != -1)
		kafBuffer_release(&va);
	if (vb.len != -1)
		kafBuffer_release(&vb);
	return result;
}


static KafIntT bytes_compareEq(KafBytesObject* _a,
	KafBytesObject* _b) { // 1516
	KafIntT cmp{};
	KafSizeT len{};

	len = KAF_SIZE(_a);
	if (KAF_SIZE(_b) != len)
		return 0;

	if (_a->val[0] != _b->val[0])
		return 0;

	cmp = memcmp(_a->val, _b->val, len);
	return (cmp == 0);
}


static KafObject* bytes_richCompare(KafObject* _aa,
	KafObject* _bb, KafIntT _op) { // 1533
	/* Make sure both arguments are strings. */
	if (!(KAFBYTES_CHECK(_aa) and KAFBYTES_CHECK(_bb))) {
		if (_kaf_getConfig()->bytesWarning and (_op == KAF_EQ or _op == KAF_NE)) {
			if (KAFUSTR_CHECK(_aa) or KAFUSTR_CHECK(_bb)) {
				//if (kafErr_warnEx(_kafExcBytesWarning_,
				//	"Comparison between bytes and string", 1))
				//	return nullptr;
			}
			if (KAFLONG_CHECK(_aa) or KAFLONG_CHECK(_bb)) {
				//if (kafErr_warnEx(_kafExcBytesWarning_,
				//	"Comparison between bytes and int", 1))
				//	return nullptr;
			}
		}
		KAF_RETURN_NOTIMPLEMENTED;
	}

	KafBytesObject* a = KAFBYTES_CAST(_aa);
	KafBytesObject* b = KAFBYTES_CAST(_bb);
	if (a == b) {
		switch (_op) {
		case KAF_EQ:
		case KAF_LE:
		case KAF_GE:
			/* a byte string is equal to itself */
			KAF_RETURN_TRUE;
		case KAF_NE:
		case KAF_LT:
		case KAF_GT:
			KAF_RETURN_FALSE;
		default:
			//kafErr_badArgument();
			return nullptr;
		}
	}
	else if (_op == KAF_EQ or _op == KAF_NE) {
		KafIntT eq = bytes_compareEq(a, b);
		eq ^= (_op == KAF_NE);
		return kafBool_fromLong(eq);
	}
	else {
		KafSizeT lenA = KAF_SIZE(a);
		KafSizeT lenB = KAF_SIZE(b);
		KafSizeT min_len = KAF_MIN(lenA, lenB);
		int c;
		if (min_len > 0) {
			c = KAF_CHARMASK(*a->val) - KAF_CHARMASK(*b->val);
			if (c == 0)
				c = memcmp(a->val, b->val, min_len);
		}
		else {
			c = 0;
		}
		if (c != 0) {
			KAF_RETURN_RICHCOMPARE(c, 0, _op);
		}
		KAF_RETURN_RICHCOMPARE(lenA, lenB, _op);
	}
}


static KafHashT bytes_hash(KafObject* self) { // 1596
	KafBytesObject* a = KAFBYTES_CAST(self);
	KAF_COMP_DIAG_PUSH
	KAF_COMP_DIAG_IGNORE_DEPR_DECLS
		if (a->hash == -1) {
			/* Can't fail */
			a->hash = kaf_hashBuffer(a->val, KAF_SIZE(a));
		}
	return a->hash;
	KAF_COMP_DIAG_POP
}

static KafObject* bytes_subscript(KafObject* op,
	KafObject* item) { // 1610
	KafBytesObject* self = KAFBYTES_CAST(op);
	if (_kafIndex_check(item)) {
		KafSizeT i = kafNumber_asSizeT(item, _kafExcIndexError_);
		if (i == -1 and kafErr_occurred())
			return nullptr;
		if (i < 0)
			i += KAFBYTES_GET_SIZE(self);
		if (i < 0 || i >= KAFBYTES_GET_SIZE(self)) {
			kafErr_setString(_kafExcIndexError_,
				"المؤشر خارج النطاق");
			return nullptr;
		}
		return _kafLong_fromUnsignedChar((unsigned char)self->val[i]);
	}
	else if (KAFSLICE_CHECK(item)) {
		KafSizeT start{}, stop{}, step{}, slicelength{}, i{};
		KafUSizeT cur{};
		const char* source_buf{};
		char* result_buf{};
		KafObject* result{};

		if (kafSlice_unpack(item, &start, &stop, &step) < 0) {
			return nullptr;
		}
		slicelength = kafSlice_adjustIndices(KAFBYTES_GET_SIZE(self), &start,
			&stop, step);

		if (slicelength <= 0) {
			return kaf_getConstant(KAF_CONSTANT_EMPTY_BYTES);
		}
		else if (start == 0 and step == 1 and
			slicelength == KAFBYTES_GET_SIZE(self) and
			KAFBYTES_CHECKEXACT(self)) {
			return KAF_NEWREF(self);
		}
		else if (step == 1) {
			return kafBytes_fromStringAndSize(
				KAFBYTES_AS_STRING(self) + start,
				slicelength);
		}
		else {
			source_buf = KAFBYTES_AS_STRING(self);
			result = kafBytes_fromStringAndSize(nullptr, slicelength);
			if (result == nullptr)
				return nullptr;

			result_buf = KAFBYTES_AS_STRING(result);
			for (cur = start, i = 0; i < slicelength;
				cur += step, i++) {
				result_buf[i] = source_buf[cur];
			}

			return result;
		}
	}
	else {
		kafErr_format(_kafExcTypeError_,
			"مؤشر الثمانية يجب أن يكون عدد صحيح او قاطع, وليس %.200s",
			KAF_TYPE(item)->name);
		return nullptr;
	}
}

static KafIntT bytesBuffer_getBuffer(KafObject* op,
	KafBuffer* view, KafIntT flags) { // 1676
	KafBytesObject* self = KAFBYTES_CAST(op);
	return kafBuffer_fillInfo(view, (KafObject*)self, (void*)self->val, KAF_SIZE(self),
		1, flags);
}

static KafMappingMethods _bytesAsMapping_ = { // 1695
	.length = bytes_length,
	.subscript = bytes_subscript,
};

static KafBufferProcs _bytesAsBuffer_ = { // 1701
	bytesBuffer_getBuffer,
	nullptr,
};






static KafObject* bytes_replaceImpl(KafBytesObject* _self, KafBuffer* _old, KafBuffer* _new,
	KafSizeT _count) { // 2285
	return stringLib_replace((KafObject*)_self,
		(const char*)_old->buf, _old->len,
		(const char*)_new->buf, _new->len, _count);
}



static KafMethodDef _bytesMethods_[] = { // 2603
	{"حرف_صغير", stringLib_lower, METHOD_NOARGS},

	BYTES_REPLACE_METHODDEF

	{nullptr,     nullptr}
};



static KafObject* bytes_subTypeNew(KafTypeObject*, KafObject*); // 2680

static KafObject* bytes_newImpl(KafTypeObject* type,
	KafObject* x, const char* encoding,
	const char* errors) { // 2692
	KafObject* bytes{};
	KafObject* func{};
	KafSizeT size{};

	if (x == nullptr) {
		if (encoding != nullptr || errors != nullptr) {
			kafErr_setString(_kafExcTypeError_,
				encoding != nullptr ?
				"ترميز بدون وسيط نصي" :
				"اخطاء بدون وسيط نصي");
			return nullptr;
		}
		bytes = kafBytes_fromStringAndSize(nullptr, 0);
	}
	else if (encoding != nullptr) {
		/* Encode via the codec registry */
		if (!KAFUSTR_CHECK(x)) {
			kafErr_setString(_kafExcTypeError_,
				"ترميز بدون وسيط نصي");
			return nullptr;
		}
		bytes = kafUStr_asEncodedString(x, encoding, errors);
	}
	else if (errors != nullptr) {
		kafErr_setString(_kafExcTypeError_,
			KAFUSTR_CHECK(x) ?
			"وسيط نصي بدون ترميز" :
			"اخطاء بدون وسيط نصي");
		return nullptr;
	}
	else if ((func = _kafObject_lookupSpecial(x, &KAF_STR(__bytes__))) != nullptr) {
		bytes = _kafObject_callNoArgs(func);
		KAF_DECREF(func);
		if (bytes == nullptr)
			return nullptr;
		if (!KAFBYTES_CHECK(bytes)) {
			kafErr_format(_kafExcTypeError_,
				"__ثمانيات__ ارجعت ليس-ثمانيات (نوع %.200s)",
				KAF_TYPE(bytes)->name);
			KAF_DECREF(bytes);
			return nullptr;
		}
	}
	else if (kafErr_occurred())
		return nullptr;
	else if (KAFUSTR_CHECK(x)) {
		kafErr_setString(_kafExcTypeError_,
			"وسيط نصي بدون ترميز");
		return nullptr;
	}
	/* Is it an integer? */
	else if (_kafIndex_check(x)) {
		size = kafNumber_asSizeT(x, _kafExcOverflowError_);
		if (size == -1 and kafErr_occurred()) {
			if (!kafErr_exceptionMatches(_kafExcTypeError_))
				return nullptr;
			kafErr_clear();  /* fall through */
			bytes = kafBytes_fromObject(x);
		}
		else {
			if (size < 0) {
				kafErr_setString(_kafExcValueError_, "عد بالسالب");
				return nullptr;
			}
			bytes = _kafBytes_fromSize(size, 1);
		}
	}
	else {
		bytes = kafBytes_fromObject(x);
	}

	if (bytes != nullptr and type != &_kafBytesType_) {
		KAF_SETREF(bytes, bytes_subTypeNew(type, bytes));
	}

	return bytes;
}

static KafObject* _kafBytes_fromBuffer(KafObject* x) { // 2778
	KafObject* new_{};
	KafBuffer view{};

	if (kafObject_getBuffer(x, &view, KAFBUF_FULL_RO) < 0)
		return nullptr;

	new_ = kafBytes_fromStringAndSize(nullptr, view.len);
	if (!new_)
		goto fail;
	if (kafBuffer_toContiguous(((KafBytesObject*)new_)->val,
		&view, view.len, 'C') < 0)
		goto fail;
	kafBuffer_release(&view);
	return new_;

fail:
	KAF_XDECREF(new_);
	kafBuffer_release(&view);
	return nullptr;
}

static KafObject* _kafBytes_fromList(KafObject* x) { // 2802
	KafSizeT i{}, size = KAFLIST_GET_SIZE(x);
	KafSizeT value{};
	char* str{};
	KafObject* item{};
	KafBytesWriter writer{};

	_kafBytesWriter_init(&writer);
	str = (char*)_kafBytesWriter_alloc(&writer, size);
	if (str == nullptr)
		return nullptr;
	writer.overAllocate = 1;
	size = writer.allocated;

	for (i = 0; i < KAFLIST_GET_SIZE(x); i++) {
		item = KAFLIST_GET_ITEM(x, i);
		KAF_INCREF(item);
		value = kafNumber_asSizeT(item, nullptr);
		KAF_DECREF(item);
		if (value == -1 and kafErr_occurred())
			goto error;

		if (value < 0 or value >= 256) {
			kafErr_setString(_kafExcValueError_,
				"الثمانية يجب أن تكون في المدى(0, 256)");
			goto error;
		}

		if (i >= size) {
			str = (char*)_kafBytesWriter_resize(&writer, str, size + 1);
			if (str == nullptr)
				return nullptr;
			size = writer.allocated;
		}
		*str++ = (char)value;
	}
	return _kafBytesWriter_finish(&writer, str);

error:
	_kafBytesWriter_dealloc(&writer);
	return nullptr;
}

static KafObject* _kafBytes_fromTuple(KafObject* x) { // 2847
	KafObject* bytes{};
	KafSizeT i{}, size = KAFTUPLE_GET_SIZE(x);
	KafSizeT value{};
	char* str{};
	KafObject* item{};

	bytes = kafBytes_fromStringAndSize(nullptr, size);
	if (bytes == nullptr)
		return nullptr;
	str = ((KafBytesObject*)bytes)->val;

	for (i = 0; i < size; i++) {
		item = KAFTUPLE_GET_ITEM(x, i);
		value = kafNumber_asSizeT(item, nullptr);
		if (value == -1 and kafErr_occurred())
			goto error;

		if (value < 0 or value >= 256) {
			kafErr_setString(_kafExcValueError_,
				"الثمانية يجب أن تكون في المدى(0, 256)");
			goto error;
		}
		*str++ = (char)value;
	}
	return bytes;

error:
	KAF_DECREF(bytes);
	return nullptr;
}

static KafObject* _kafBytes_fromIterator(KafObject* it,
	KafObject* x) { // 2881
	char* str{};
	KafSizeT i{}, size{};
	KafBytesWriter writer{};

	/* For iterator version, create a bytes object and resize as needed */
	size = kafObject_lengthHint(x, 64);
	if (size == -1 and kafErr_occurred())
		return nullptr;

	_kafBytesWriter_init(&writer);
	str = (char*)_kafBytesWriter_alloc(&writer, size);
	if (str == nullptr)
		return nullptr;
	writer.overAllocate = 1;
	size = writer.allocated;

	/* Run the iterator to exhaustion */
	for (i = 0; ; i++) {
		KafObject* item{};
		KafSizeT value{};

		/* Get the next item */
		item = kafIter_next(it);
		if (item == nullptr) {
			if (kafErr_occurred())
				goto error;
			break;
		}

		/* Interpret it as an int (__index__) */
		value = kafNumber_asSizeT(item, nullptr);
		KAF_DECREF(item);
		if (value == -1 and kafErr_occurred())
			goto error;

		/* Range check */
		if (value < 0 or value >= 256) {
			kafErr_setString(_kafExcValueError_,
				"الثمانية يجب أن تكون في المدى(0, 256)");
			goto error;
		}

		/* Append the byte */
		if (i >= size) {
			str = (char*)_kafBytesWriter_resize(&writer, str, size + 1);
			if (str == nullptr)
				return nullptr;
			size = writer.allocated;
		}
		*str++ = (char)value;
	}

	return _kafBytesWriter_finish(&writer, str);

error:
	_kafBytesWriter_dealloc(&writer);
	return nullptr;
}

KafObject* kafBytes_fromObject(KafObject* _x) { // 2943
	KafObject* it{}, * result{};

	if (_x == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}

	if (KAFBYTES_CHECKEXACT(_x)) {
		return KAF_NEWREF(_x);
	}

	/* Use the modern buffer interface */
	if (kafObject_checkBuffer(_x))
		return _kafBytes_fromBuffer(_x);

	if (KAFLIST_CHECKEXACT(_x))
		return _kafBytes_fromList(_x);

	if (KAFTUPLE_CHECKEXACT(_x))
		return _kafBytes_fromTuple(_x);

	if (!KAFUSTR_CHECK(_x)) {
		it = kafObject_getIter(_x);
		if (it != nullptr) {
			result = _kafBytes_fromIterator(it, _x);
			KAF_DECREF(it);
			return result;
		}
		if (!kafErr_exceptionMatches(_kafExcTypeError_)) {
			return nullptr;
		}
	}

	kafErr_format(_kafExcTypeError_,
		"لا يمكن تحويل الكائن '%.200s' إلى نوع ثمانيات",
		KAF_TYPE(_x)->name);
	return nullptr;
}


static KafObject* bytes_alloc(KafTypeObject* _self,
	KafSizeT _nitems) { // 2990
	KafBytesObject* obj = (KafBytesObject*)kafType_genericAlloc(_self, _nitems);
	if (obj == nullptr) {
		return nullptr;
	}
	KAF_COMP_DIAG_PUSH
	KAF_COMP_DIAG_IGNORE_DEPR_DECLS
		obj->hash = -1;
	KAF_COMP_DIAG_POP
	return (KafObject*)obj;
}

static KafObject* bytes_subTypeNew(KafTypeObject* _type,
	KafObject* _tmp) { // 3004
	KafObject* pnew{};
	KafSizeT n{};

	n = KAFBYTES_GET_SIZE(_tmp);
	pnew = _type->alloc(_type, n);
	if (pnew != nullptr) {
		memcpy(KAFBYTES_AS_STRING(pnew),
			KAFBYTES_AS_STRING(_tmp), n + 1);
		KAF_COMP_DIAG_PUSH
		KAF_COMP_DIAG_IGNORE_DEPR_DECLS
		((KafBytesObject*)pnew)->hash =
			((KafBytesObject*)_tmp)->hash;
		KAF_COMP_DIAG_POP
	}
	return pnew;
}

KafTypeObject _kafBytesType_ = { // 3028
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "ثمانيات",
	.basicSize = KAFBYTESOBJECT_SIZE,
	.itemSize = sizeof(char),
	.repr = bytes_repr,
	.asMapping = &_bytesAsMapping_,
	.hash = bytes_hash,
	.getAttro = kafObject_genericGetAttr,
	.asBuffer = &_bytesAsBuffer_,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE |
		KAF_TPFLAGS_BYTES_SUBCLASS | _KAF_TPFLAGS_MATCH_SELF,
	.richCompare = (RichCmpFunc)bytes_richCompare,
	.methods = _bytesMethods_,
	.alloc = bytes_alloc,
	.new_ = bytes_new,
	.free = kafMem_objFree,
	.versionTag = _KAF_TYPE_VERSION_BYTES,
};

void kafBytes_concat(KafObject** _pv, KafObject* _w) { // 3072
	if (*_pv == nullptr) return;
	if (_w == nullptr) {
		KAF_CLEAR(*_pv);
		return;
	}

	if (KAF_REFCNT(*_pv) == 1 and KAFBYTES_CHECKEXACT(*_pv)) {
		/* Only one reference, so we can resize in place */
		KafSizeT oldsize{};
		KafBuffer wb{};

		if (kafObject_getBuffer(_w, &wb, KAFBUF_SIMPLE) != 0) {
			kafErr_format(_kafExcTypeError_, "لم يستطع دمج %.100s مع %.100s",
				KAF_TYPE(_w)->name, KAF_TYPE(*_pv)->name);
			KAF_CLEAR(*_pv);
			return;
		}

		oldsize = KAFBYTES_GET_SIZE(*_pv);
		if (oldsize > KAF_SIZET_MAX - wb.len) {
			//kafErr_noMemory();
			goto error;
		}
		if (_kafBytes_resize(_pv, oldsize + wb.len) < 0)
			goto error;

		memcpy(KAFBYTES_AS_STRING(*_pv) + oldsize, wb.buf, wb.len);
		kafBuffer_release(&wb);
		return;

error:
		kafBuffer_release(&wb);
		KAF_CLEAR(*_pv);
		return;
	}

	else {
		/* Multiple references, need to create new object */
		KafObject* v{};
		v = bytes_concat(*_pv, _w);
		KAF_SETREF(*_pv, v);
	}
}


KafIntT _kafBytes_resize(KafObject** _pv, KafSizeT _newSize) { // 3141
	KafObject* v{};
	KafBytesObject* sv{};
	v = *_pv;
	if (!KAFBYTES_CHECK(v) or _newSize < 0) {
		*_pv = 0;
		KAF_DECREF(v);
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	KafSizeT oldsize = KAFBYTES_GET_SIZE(v);
	if (oldsize == _newSize) {
		/* return early if newsize equals to v->size */
		return 0;
	}
	if (oldsize == 0) {
		*_pv = _kafBytes_fromSize(_newSize, 0);
		KAF_DECREF(v);
		return (*_pv == nullptr) ? -1 : 0;
	}
	if (_newSize == 0) {
		*_pv = bytes_getEmpty();
		KAF_DECREF(v);
		return 0;
	}
	if (KAF_REFCNT(v) != 1) {
		if (oldsize < _newSize) {
			*_pv = _kafBytes_fromSize(_newSize, 0);
			if (*_pv) {
				memcpy(KAFBYTES_AS_STRING(*_pv), KAFBYTES_AS_STRING(v), oldsize);
			}
		}
		else {
			*_pv = kafBytes_fromStringAndSize(KAFBYTES_AS_STRING(v), _newSize);
		}
		KAF_DECREF(v);
		return (*_pv == nullptr) ? -1 : 0;
	}

	_KAFREFTRACERTRACK(v, KafRefTracerEvent_::Kaf_RefTracer_Destroy);
	*_pv = (KafObject*)
		kafMem_objRealloc(v, KAFBYTESOBJECT_SIZE + _newSize);
	if (*_pv == nullptr) {
		kafMem_objFree(v);
		//kafErr_noMemory();
		return -1;
	}
	_kaf_newReferenceNoTotal(*_pv);
	sv = (KafBytesObject*)*_pv;
	KAF_SET_SIZE(sv, _newSize);
	sv->val[_newSize] = '\0';
	KAF_COMP_DIAG_PUSH;
	KAF_COMP_DIAG_IGNORE_DEPR_DECLS;
	sv->hash = -1;          /* invalidate cached hash value */
	KAF_COMP_DIAG_POP;
	return 0;
}





/* KafBytesWriter API */

#ifdef _WINDOWS // 3363
   /* On Windows, overallocate by 50% is the best factor */
#  define OVERALLOCATE_FACTOR 2
#else
   /* On Linux, overallocate by 25% is the best factor */
#  define OVERALLOCATE_FACTOR 4
#endif


void _kafBytesWriter_init(KafBytesWriter* _writer) { // 3371
	memset(_writer, 0, offsetof(KafBytesWriter, smallBuffer));
}



void _kafBytesWriter_dealloc(KafBytesWriter* _writer) { // 3382
	KAF_CLEAR(_writer->buffer);
}

KAF_LOCAL_INLINE(char*)
kafBytesWriter_asString(KafBytesWriter* _writer) { // 3388
	if (_writer->useSmallBuffer) {
		return _writer->smallBuffer;
	}
	else if (_writer->useByteArray) {
		return KAFBYTEARRAY_AS_STRING(_writer->buffer);
	}
	else {
		return KAFBYTES_AS_STRING(_writer->buffer);
	}
}

KAF_LOCAL_INLINE(KafSizeT)
kafBytesWriter_getSize(KafBytesWriter* _writer, char* _str) { // 3405
	const char* start = kafBytesWriter_asString(_writer);
	return _str - start;
}

void* _kafBytesWriter_resize(KafBytesWriter* _writer, void* _str, KafSizeT _size) { // 3452
	KafSizeT allocated{}, pos{};

	allocated = _size;
	if (_writer->overAllocate
		and allocated <= (KAF_SIZET_MAX - allocated / OVERALLOCATE_FACTOR)) {
		/* overallocate to limit the number of realloc() */
		allocated += allocated / OVERALLOCATE_FACTOR;
	}

	pos = kafBytesWriter_getSize(_writer, (char*)_str);
	if (!_writer->useSmallBuffer) {
		if (_writer->useByteArray) {
			if (kafByteArray_resize(_writer->buffer, allocated))
				goto error;
		}
		else {
			if (_kafBytes_resize(&_writer->buffer, allocated))
				goto error;
		}
	}
	else {
		/* convert from stack buffer to bytes object buffer */

		if (_writer->useByteArray)
			_writer->buffer = kafByteArray_fromStringAndSize(nullptr, allocated);
		else
			_writer->buffer = kafBytes_fromStringAndSize(nullptr, allocated);
		if (_writer->buffer == nullptr)
			goto error;

		if (pos != 0) {
			char* dest;
			if (_writer->useByteArray)
				dest = KAFBYTEARRAY_AS_STRING(_writer->buffer);
			else
				dest = KAFBYTES_AS_STRING(_writer->buffer);
			memcpy(dest,
				_writer->smallBuffer,
				pos);
		}

		_writer->useSmallBuffer = 0;
	}
	_writer->allocated = allocated;

	_str = kafBytesWriter_asString(_writer) + pos;
	return _str;

error:
	_kafBytesWriter_dealloc(_writer);
	return nullptr;
}




void* _kafBytesWriter_prepare(KafBytesWriter* _writer, void* _str, KafSizeT _size) { // 3522
	KafSizeT newMinSize{};

	if (_size == 0) {
		/* nothing to do */
		return _str;
	}

	if (_writer->minSize > KAF_SIZET_MAX - _size) {
		//kafErr_noMemory();
		_kafBytesWriter_dealloc(_writer);
		return nullptr;
	}
	newMinSize = _writer->minSize + _size;

	if (newMinSize > _writer->allocated)
		_str = _kafBytesWriter_resize(_writer, _str, newMinSize);

	_writer->minSize = newMinSize;
	return _str;
}


void* _kafBytesWriter_alloc(KafBytesWriter* writer, KafSizeT size) { // 3552
	writer->useSmallBuffer = 1;
	writer->allocated = sizeof(writer->smallBuffer);
	return _kafBytesWriter_prepare(writer, writer->smallBuffer, size);
}



KafObject* _kafBytesWriter_finish(KafBytesWriter* _writer, void* _str) { // 3582
	KafSizeT size{};
	KafObject* result{};

	size = kafBytesWriter_getSize(_writer, (char*)_str);
	if (size == 0 and !_writer->useByteArray) {
		KAF_CLEAR(_writer->buffer);
		/* Get the empty byte string singleton */
		result = kafBytes_fromStringAndSize(nullptr, 0);
	}
	else if (_writer->useSmallBuffer) {
		if (_writer->useByteArray) {
			result = kafByteArray_fromStringAndSize(_writer->smallBuffer, size);
		}
		else {
			result = kafBytes_fromStringAndSize(_writer->smallBuffer, size);
		}
	}
	else {
		result = _writer->buffer;
		_writer->buffer = nullptr;

		if (size != _writer->allocated) {
			if (_writer->useByteArray) {
				if (kafByteArray_resize(result, size)) {
					KAF_DECREF(result);
					return nullptr;
				}
			}
			else {
				if (_kafBytes_resize(&result, size)) {
					return nullptr;
				}
			}
		}
	}
	return result;
}





void* _kafBytesWriter_writeBytes(KafBytesWriter* _writer, void* _ptr,
	const void* _bytes, KafSizeT _size) { // 3626
	char* str = (char*)_ptr;

	str = (char*)_kafBytesWriter_prepare(_writer, str, _size);
	if (str == nullptr)
		return nullptr;

	memcpy(str, _bytes, _size);
	str += _size;

	return str;
}




void _kafBytes_repeat(char* _dest, KafSizeT _lenDest,
	const char* _src, KafSizeT _lenSrc) { // 3657
	if (_lenDest == 0) {
		return;
	}
	if (_lenSrc == 1) {
		memset(_dest, _src[0], _lenDest);
	}
	else {
		if (_src != _dest) {
			memcpy(_dest, _src, _lenSrc);
		}
		KafSizeT copied = _lenSrc;
		while (copied < _lenDest) {
			KafSizeT bytesToCopy = KAF_MIN(copied, _lenDest - copied);
			memcpy(_dest + copied, _dest, bytesToCopy);
			copied += bytesToCopy;
		}
	}
}
