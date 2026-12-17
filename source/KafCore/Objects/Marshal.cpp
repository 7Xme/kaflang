#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_Code.h"
#include "KafCore_HashTable.h"
#include "KafCore_SetObject.h"
#include "KafCore_Long.h"





// 41
#if defined(_WINDOWS)
#  define MAX_MARSHAL_STACK_DEPTH 1000
#elif defined(__wasi__)
#  define MAX_MARSHAL_STACK_DEPTH 1500
// TARGET_OS_IPHONE covers any non-macOS Apple platform.
// It won't be defined on older macOS SDKs
#elif defined(__APPLE__) and defined(TARGET_OS_IPHONE) and TARGET_OS_IPHONE
#  define MAX_MARSHAL_STACK_DEPTH 1500
#else
#  define MAX_MARSHAL_STACK_DEPTH 2000
#endif



 // 53
 /* Supported types */
#define TYPE_NULL               '0'
#define TYPE_NONE               'N'
#define TYPE_FALSE              'F'
#define TYPE_TRUE               'T'
#define TYPE_STOPITER           'S'
#define TYPE_ELLIPSIS           '.'
#define TYPE_BINARY_FLOAT       'g'  // Version 0 uses TYPE_FLOAT instead.
#define TYPE_BINARY_COMPLEX     'y'  // Version 0 uses TYPE_COMPLEX instead.
#define TYPE_LONG               'l'  // See also TYPE_INT.
#define TYPE_STRING             's'  // Bytes.
#define TYPE_TUPLE              '('  // See also TYPE_SMALL_TUPLE.
#define TYPE_LIST               '['
#define TYPE_DICT               '{'
#define TYPE_CODE               'c'
#define TYPE_UNICODE            'u'
#define TYPE_UNKNOWN            '?'
 // added in version 2:
#define TYPE_SET                '<'
#define TYPE_FROZENSET          '>'
 // added in version 5:
#define TYPE_SLICE              ':'

 /* Special cases for unicode strings (added in version 4) */
#define TYPE_INTERNED           't' // Version 1+
#define TYPE_ASCII              'a'
#define TYPE_ASCII_INTERNED     'A'
#define TYPE_SHORT_ASCII        'z'
#define TYPE_SHORT_ASCII_INTERNED 'Z'

 /* Special cases for small objects */
#define TYPE_INT                'i'  // All versions. 32-bit encoding.
#define TYPE_SMALL_TUPLE        ')'  // Version 4+

 /* Supported for backwards compatibility */
#define TYPE_COMPLEX            'x'  // Generated for version 0 only.
#define TYPE_FLOAT              'f'  // Generated for version 0 only.
#define TYPE_INT64              'I'  // Not generated any more.

 /* References (added in version 3) */
#define TYPE_REF                'r'
#define FLAG_REF                '\x80' /* with a type, add obj to index */


 // Error codes:
#define WFERR_OK 0
#define WFERR_UNMARSHALLABLE 1
#define WFERR_NESTEDTOODEEP 2
#define WFERR_NOMEMORY 3
#define WFERR_CODE_NOT_ALLOWED 4


class WFile { // 94
public:
	FILE* fp{};
	KafIntT error{};
	KafIntT depth{};
	KafObject* str{};
	char* ptr{};
	const char* end{};
	char* buf{};
	KafHashTableT* hashtable{};
	KafIntT version{};
	KafIntT allowCode{};
};

// 107
#define W_BYTE(_c, _p) do {                               \
        if ((_p)->ptr != (_p)->end or w_reserve((_p), 1))  \
            *(_p)->ptr++ = (_c);                          \
    } while(0)


static void w_flush(WFile* p) { // 112
	fwrite(p->buf, 1, p->ptr - p->buf, p->fp);
	p->ptr = p->buf;
}

static KafIntT w_reserve(WFile* _p, KafSizeT _needed) { // 120
	KafSizeT pos{}, size{}, delta{};
	if (_p->ptr == nullptr)
		return 0; /* An error already occurred */
	if (_p->fp != nullptr) {
		w_flush(_p);
		return _needed <= _p->end - _p->ptr;
	}
	pos = _p->ptr - _p->buf;
	size = KAFBYTES_GET_SIZE(_p->str);
	if (size > 16 * 1024 * 1024)
		delta = (size >> 3);            /* 12.5% overallocation */
	else
		delta = size + 1024;
	delta = KAF_MAX(delta, _needed);
	if (delta > KAF_SIZET_MAX - size) {
		_p->error = WFERR_NOMEMORY;
		return 0;
	}
	size += delta;
	if (_kafBytes_resize(&_p->str, size) != 0) {
		_p->end = _p->ptr = _p->buf = nullptr;
		return 0;
	}
	else {
		_p->buf = KAFBYTES_AS_STRING(_p->str);
		_p->ptr = _p->buf + pos;
		_p->end = _p->buf + size;
		return 1;
	}
}


static void w_string(const void* _s, KafSizeT _n, WFile* _p) { // 155
	KafSizeT m{};
	if (!_n or _p->ptr == nullptr)
		return;
	m = _p->end - _p->ptr;
	if (_p->fp != nullptr) {
		if (_n <= m) {
			memcpy(_p->ptr, _s, _n);
			_p->ptr += _n;
		}
		else {
			w_flush(_p);
			fwrite(_s, 1, _n, _p->fp);
		}
	}
	else {
		if (_n <= m or w_reserve(_p, _n - m)) {
			memcpy(_p->ptr, _s, _n);
			_p->ptr += _n;
		}
	}
}



static void w_short(KafIntT _x, WFile* _p) { // 180
	W_BYTE((char)(_x & 0xff), _p);
	W_BYTE((char)((_x >> 8) & 0xff), _p);
}

static void w_long(long _x, WFile* _p) { // 187
	W_BYTE((char)(_x & 0xff), _p);
	W_BYTE((char)((_x >> 8) & 0xff), _p);
	W_BYTE((char)((_x >> 16) & 0xff), _p);
	W_BYTE((char)((_x >> 24) & 0xff), _p);
}




#define SIZE32_MAX  0x7FFFFFFF // 195

// 198
#if SIZEOF_SIZE_T > 4
# define W_SIZE(_n, _p)  do {                     \
        if ((_n) > SIZE32_MAX) {                 \
            (_p)->depth--;                       \
            (_p)->error = WFERR_UNMARSHALLABLE;  \
            return;                             \
        }                                       \
        w_long((long)(_n), _p);                   \
    } while(0)
#else
# define W_SIZE  w_long
#endif

static void w_pstring(const void* _s, KafSizeT _n, WFile* _p) { // 211
	W_SIZE(_n, _p);
	w_string(_s, _n, _p);
}

static void w_shortPstring(const void* _s, KafSizeT _n, WFile* _p) { // 218
	W_BYTE(KAF_SAFE_DOWNCAST(_n, KafSizeT, unsigned char), _p);
	w_string(_s, _n, _p);
}

// 228
#define KAFLONG_MARSHAL_SHIFT 15
#define KAFLONG_MARSHAL_BASE ((short)1 << KAFLONG_MARSHAL_SHIFT)
#define KAFLONG_MARSHAL_MASK (KAFLONG_MARSHAL_BASE - 1)
#if KAFLONG_SHIFT % KAFLONG_MARSHAL_SHIFT != 0
#error "KAFLONG_SHIFT must be a multiple of KAFLONG_MARSHAL_SHIFT"
#endif
#define KAFLONG_MARSHAL_RATIO (KAFLONG_SHIFT / KAFLONG_MARSHAL_SHIFT)

// 237
#define W_TYPE(_t, _p) do { \
    W_BYTE((_t) | flag, (_p)); \
} while(0)


static KafObject* _kafMarshal_writeObjectToString(KafObject*, KafIntT, KafIntT); // 241

static void w_kafLong(const KafLongObject* ob, char flag, WFile* p) { // 244
	KafSizeT i{}, j{}, n{}, l{};
	digit d{};

	W_TYPE(TYPE_LONG, p);
	if (_kafLong_isZero(ob)) {
		w_long((long)0, p);
		return;
	}

	/* set l to number of base KAFLONG_MARSHAL_BASE digits */
	n = _kafLong_digitCount(ob);
	l = (n - 1) * KAFLONG_MARSHAL_RATIO;
	d = ob->longValue.digit[n - 1];
	do {
		d >>= KAFLONG_MARSHAL_SHIFT;
		l++;
	}
	while (d != 0);
	if (l > SIZE32_MAX) {
		p->depth--;
		p->error = WFERR_UNMARSHALLABLE;
		return;
	}
	w_long((long)(_kafLong_isNegative(ob) ? -l : l), p);

	for (i = 0; i < n - 1; i++) {
		d = ob->longValue.digit[i];
		for (j = 0; j < KAFLONG_MARSHAL_RATIO; j++) {
			w_short(d & KAFLONG_MARSHAL_MASK, p);
			d >>= KAFLONG_MARSHAL_SHIFT;
		}
	}
	d = ob->longValue.digit[n - 1];
	do {
		w_short(d & KAFLONG_MARSHAL_MASK, p);
		d >>= KAFLONG_MARSHAL_SHIFT;
	}
	while (d != 0);
}

static void w_floatBin(double _v, WFile* _) { // 287
	char buf[8];
	if (kafFloat_pack8(_v, buf, 1) < 0) {
		_->error = WFERR_UNMARSHALLABLE;
		return;
	}
	w_string(buf, 8, _);
}

static void w_floatStr(double v, WFile* p) { // 298
	char* buf = kafOS_doubleToString(v, 'g', 17, 0, nullptr);
	if (!buf) {
		p->error = WFERR_NOMEMORY;
		return;
	}
	w_shortPstring(buf, strlen(buf), p);
	kafMem_dataFree(buf);
}

static KafIntT w_ref(KafObject* _v, char* _flag, WFile* _p) { // 310
	KafHashTableEntryT* entry{};
	KafIntT w{};

	if (_p->version < 3 or _p->hashtable == nullptr)
		return 0; /* not writing object references */

	if (KAF_REFCNT(_v) == 1 and
		!(KAFUSTR_CHECKEXACT(_v) and KAFUSTR_CHECK_INTERNED(_v))) {
		return 0;
	}

	entry = _kafHashTable_getEntry(_p->hashtable, _v);
	if (entry != nullptr) {
		/* write the reference index to the stream */
		w = (int)(uintptr_t)entry->value;
		/* we don't store "long" indices in the dict */
		W_BYTE(TYPE_REF, _p);
		w_long(w, _p);
		return 1;
	}
	else {
		size_t s = _p->hashtable->nentries;
		/* we don't support long indices */
		if (s >= 0x7fffffff) {
			kafErr_setString(_kafExcValueError_, "too many objects");
			goto err;
		}
		w = (KafIntT)s;
		if (_kafHashTable_set(_p->hashtable, KAF_NEWREF(_v),
			(void*)(uintptr_t)w) < 0) {
			KAF_DECREF(_v);
			goto err;
		}
		*_flag |= FLAG_REF;
		return 0;
	}
err:
	_p->error = WFERR_UNMARSHALLABLE;
	return 1;
}

static void w_complexObject(KafObject*, char, WFile*); // 358

static void w_object(KafObject* _v, WFile* _p) { // 361
	char flag = '\0';

	_p->depth++;

	if (_p->depth > MAX_MARSHAL_STACK_DEPTH) {
		_p->error = WFERR_NESTEDTOODEEP;
	}
	else if (_v == nullptr) {
		W_BYTE(TYPE_NULL, _p);
	}
	else if (_v == KAF_NONE) {
		W_BYTE(TYPE_NONE, _p);
	}
	else if (_v == _kafExcStopIteration_) {
		W_BYTE(TYPE_STOPITER, _p);
	}
	else if (_v == KAF_ELLIPSIS) {
		W_BYTE(TYPE_ELLIPSIS, _p);
	}
	else if (_v == KAF_FALSE) {
		W_BYTE(TYPE_FALSE, _p);
	}
	else if (_v == KAF_TRUE) {
		W_BYTE(TYPE_TRUE, _p);
	}
	else if (!w_ref(_v, &flag, _p))
		w_complexObject(_v, flag, _p);

	_p->depth--;
}

static void w_complexObject(KafObject* v, char flag, WFile* p) { // 395
	KafSizeT i{}, n{};

	if (KAFLONG_CHECKEXACT(v)) {
		KafIntT overflow{};
		long x = kafLong_asLongAndOverflow(v, &overflow);
		if (overflow) {
			w_kafLong((KafLongObject*)v, flag, p);
		}
		else {
		#if SIZEOF_LONG > 4
			long y = KAF_ARITHMETIC_RIGHT_SHIFT(long, x, 31);
			if (y and y != -1) {
				/* Too large for TYPE_INT */
				w_kafLong((KafLongObject*)v, flag, p);
			}
			else
			#endif
			{
				W_TYPE(TYPE_INT, p);
				w_long(x, p);
			}
		}
	}
	else if (KAFFLOAT_CHECKEXACT(v)) {
		if (p->version > 1) {
			W_TYPE(TYPE_BINARY_FLOAT, p);
			w_floatBin(KAFFLOAT_AS_DOUBLE(v), p);
		}
		else {
			W_TYPE(TYPE_FLOAT, p);
			w_floatStr(KAFFLOAT_AS_DOUBLE(v), p);
		}
	}
	else if (KAFCOMPLEX_CHECKEXACT(v)) {
		if (p->version > 1) {
			W_TYPE(TYPE_BINARY_COMPLEX, p);
			//w_floatBin(kafComplex_realAsDouble(v), p);
			//w_floatBin(kafComplex_imagAsDouble(v), p);
		}
		else {
			W_TYPE(TYPE_COMPLEX, p);
			//w_floatStr(kafComplex_realAsDouble(v), p);
			//w_floatStr(kafComplex_imagAsDouble(v), p);
		}
	}
	else if (KAFBYTES_CHECKEXACT(v)) {
		W_TYPE(TYPE_STRING, p);
		w_pstring(KAFBYTES_AS_STRING(v), KAFBYTES_GET_SIZE(v), p);
	}
	else if (KAFUSTR_CHECKEXACT(v)) {
		if (p->version >= 4 and KAFUSTR_IS_ASCII(v)) {
			KafIntT is_short = KAFUSTR_GET_LENGTH(v) < 256;
			if (is_short) {
				if (KAFUSTR_CHECK_INTERNED(v))
					W_TYPE(TYPE_SHORT_ASCII_INTERNED, p);
				else
					W_TYPE(TYPE_SHORT_ASCII, p);
				w_shortPstring(KAFUSTR_1BYTE_DATA(v),
					KAFUSTR_GET_LENGTH(v), p);
			}
			else {
				if (KAFUSTR_CHECK_INTERNED(v))
					W_TYPE(TYPE_ASCII_INTERNED, p);
				else
					W_TYPE(TYPE_ASCII, p);
				w_pstring(KAFUSTR_1BYTE_DATA(v),
					KAFUSTR_GET_LENGTH(v), p);
			}
		}
		else {
			KafObject* utf8{};
			utf8 = kafUStr_asEncodedString(v, "utf8", "surrogatepass");
			if (utf8 == nullptr) {
				p->depth--;
				p->error = WFERR_UNMARSHALLABLE;
				return;
			}
			if (p->version >= 3 and KAFUSTR_CHECK_INTERNED(v))
				W_TYPE(TYPE_INTERNED, p);
			else
				W_TYPE(TYPE_UNICODE, p);
			w_pstring(KAFBYTES_AS_STRING(utf8), KAFBYTES_GET_SIZE(utf8), p);
			KAF_DECREF(utf8);
		}
	}
	else if (KAFTUPLE_CHECKEXACT(v)) {
		n = KAFTUPLE_GET_SIZE(v);
		if (p->version >= 4 and n < 256) {
			W_TYPE(TYPE_SMALL_TUPLE, p);
			W_BYTE((unsigned char)n, p);
		}
		else {
			W_TYPE(TYPE_TUPLE, p);
			W_SIZE(n, p);
		}
		for (i = 0; i < n; i++) {
			w_object(KAFTUPLE_GET_ITEM(v, i), p);
		}
	}
	else if (KAFLIST_CHECKEXACT(v)) {
		W_TYPE(TYPE_LIST, p);
		n = KAFLIST_GET_SIZE(v);
		W_SIZE(n, p);
		for (i = 0; i < n; i++) {
			w_object(KAFLIST_GET_ITEM(v, i), p);
		}
	}
	else if (KAFDICT_CHECKEXACT(v)) {
		KafSizeT pos{};
		KafObject* key{}, * value{};
		W_TYPE(TYPE_DICT, p);
		/* This one is NULL object terminated! */
		pos = 0;
		while (kafDict_next(v, &pos, &key, &value)) {
			w_object(key, p);
			w_object(value, p);
		}
		w_object((KafObject*)nullptr, p);
	}
	else if (KAFANYSET_CHECKEXACT(v)) {
		KafObject* value{};
		KafSizeT pos = 0;
		KafHashT hash{};

		if (KAFFROZENSET_CHECKEXACT(v))
			W_TYPE(TYPE_FROZENSET, p);
		else
			W_TYPE(TYPE_SET, p);
		n = KAFSET_GET_SIZE(v);
		W_SIZE(n, p);
		KafObject* pairs = kafList_new(n);
		if (pairs == nullptr) {
			p->error = WFERR_NOMEMORY;
			return;
		}
		KafSizeT i = 0;
		KAF_BEGIN_CRITICAL_SECTION(v);
		while (_kafSet_nextEntryRef(v, &pos, &value, &hash)) {
			KafObject* dump = _kafMarshal_writeObjectToString(value,
				p->version, p->allowCode);
			if (dump == nullptr) {
				p->error = WFERR_UNMARSHALLABLE;
				KAF_DECREF(value);
				break;
			}
			KafObject* pair = kafTuple_pack(2, dump, value);
			KAF_DECREF(dump);
			KAF_DECREF(value);
			if (pair == nullptr) {
				p->error = WFERR_NOMEMORY;
				break;
			}
			KAFLIST_SET_ITEM(pairs, i++, pair);
		}
		KAF_END_CRITICAL_SECTION();
		if (p->error == WFERR_UNMARSHALLABLE or p->error == WFERR_NOMEMORY) {
			KAF_DECREF(pairs);
			return;
		}
		if (kafList_sort(pairs)) {
			p->error = WFERR_NOMEMORY;
			KAF_DECREF(pairs);
			return;
		}
		for (KafSizeT i = 0; i < n; i++) {
			KafObject* pair = KAFLIST_GET_ITEM(pairs, i);
			value = KAFTUPLE_GET_ITEM(pair, 1);
			w_object(value, p);
		}
		KAF_DECREF(pairs);
	}
	else if (KAFCODE_CHECK(v)) {
		if (!p->allowCode) {
			p->error = WFERR_CODE_NOT_ALLOWED;
			return;
		}
		KafCodeObject* co = (KafCodeObject*)v;
		KafObject* co_code = _kafCode_getCode(co);
		if (co_code == nullptr) {
			p->error = WFERR_NOMEMORY;
			return;
		}
		W_TYPE(TYPE_CODE, p);
		w_long(co->argCount, p);
		w_long(co->posOnlyArgCount, p);
		w_long(co->kwOnlyArgCount, p);
		w_long(co->stackSize, p);
		w_long(co->flags, p);
		w_object(co_code, p);
		w_object(co->consts, p);
		w_object(co->names, p);
		w_object(co->localsPlusNames, p);
		w_object(co->localsPlusKinds, p);
		w_object(co->filename, p);
		w_object(co->name, p);
		w_object(co->qualname, p);
		w_long(co->firstLineno, p);
		w_object(co->lineTable, p);
		w_object(co->exceptiontable, p);
		KAF_DECREF(co_code);
	}
	else if (kafObject_checkBuffer(v)) {
		/* Write unknown bytes-like objects as a bytes object */
		KafBuffer view{};
		if (kafObject_getBuffer(v, &view, KAFBUF_SIMPLE) != 0) {
			W_BYTE(TYPE_UNKNOWN, p);
			p->depth--;
			p->error = WFERR_UNMARSHALLABLE;
			return;
		}
		W_TYPE(TYPE_STRING, p);
		w_pstring(view.buf, view.len, p);
		kafBuffer_release(&view);
	}
	else if (KAFSLICE_CHECK(v)) {
		if (p->version < 5) {
			W_BYTE(TYPE_UNKNOWN, p);
			p->error = WFERR_UNMARSHALLABLE;
			return;
		}
		KafSliceObject* slice = (KafSliceObject*)v;
		W_TYPE(TYPE_SLICE, p);
		w_object(slice->start, p);
		w_object(slice->stop, p);
		w_object(slice->step, p);
	}
	else {
		W_TYPE(TYPE_UNKNOWN, p);
		p->error = WFERR_UNMARSHALLABLE;
	}
}


static void w_decrefEntry(void* _key) { // 630
	KafObject* entryKey = (KafObject*)_key;
	KAF_XDECREF(entryKey);
}

static KafIntT w_initRefs(WFile* wf, KafIntT version) { // 637
	if (version >= 3) {
		wf->hashtable = _kafHashTable_newFull(_kafHashTable_hashPtr,
			_kafHashTable_compareDirect,
			w_decrefEntry, nullptr, nullptr);
		if (wf->hashtable == nullptr) {
			//kafErr_noMemory();
			return -1;
		}
	}
	return 0;
}

static void w_clearRefs(WFile* _wf) { // 652
	if (_wf->hashtable != nullptr) {
		_kafHashTable_destroy(_wf->hashtable);
	}
}


class RFILE { // 695
public:
	FILE* fp{};
	KafIntT depth{};
	KafObject* readable{};
	const char* ptr{};
	const char* end{};
	char* buf{};
	KafSizeT buf_size{};
	KafObject* refs{};  /* a list */
	KafIntT allowCode{};
};




static const char* r_string(KafSizeT n, RFILE* p) { // 707
	KafSizeT read = -1;

	if (p->ptr != nullptr) {
		/* Fast path for loads() */
		const char* res = p->ptr;
		KafSizeT left = p->end - p->ptr;
		if (left < n) {
			//kafErr_setString(_kafExcEOFError_,
			//	"marshal data too short");
			return nullptr;
		}
		p->ptr += n;
		return res;
	}
	if (p->buf == nullptr) {
		p->buf = (char*)kafMem_dataAlloc(n);
		if (p->buf == nullptr) {
			//kafErr_noMemory();
			return nullptr;
		}
		p->buf_size = n;
	}
	else if (p->buf_size < n) {
		char* tmp = (char*)kafMem_dataRealloc(p->buf, n);
		if (tmp == nullptr) {
			//kafErr_noMemory();
			return nullptr;
		}
		p->buf = tmp;
		p->buf_size = n;
	}

	if (!p->readable) {
		read = fread(p->buf, 1, n, p->fp);
	}
	else {
		KafObject* res{}, * mview{};
		KafBuffer buf{};

		if (kafBuffer_fillInfo(&buf, nullptr, p->buf, n, 0, KAFBUF_CONTIG) == -1)
			return nullptr;
		//mview = kafMemoryView_fromBuffer(&buf);
		//if (mview == nullptr)
		//	return nullptr;

		res = _kafObject_callMethod(p->readable, &KAF_ID(ReadInto), "N", mview);
		if (res != nullptr) {
			read = kafNumber_asSizeT(res, _kafExcValueError_);
			KAF_DECREF(res);
		}
	}
	if (read != n) {
		if (!kafErr_occurred()) {
			//if (read > n)
			//	kafErr_format(_kafExcValueError_,
			//		"read() returned too much data: "
			//		"%zd bytes requested, %zd returned",
			//		n, read);
			//else
			//	kafErr_setString(_kafExcEOFError_,
			//		"EOF read where not expected");
		}
		return nullptr;
	}
	return p->buf;
}

static KafIntT r_byte(RFILE* _p) { // 778
	if (_p->ptr != nullptr) {
		if (_p->ptr < _p->end) {
			return (unsigned char)*_p->ptr++;
		}
	}
	else if (!_p->readable) {
		int c = getc(_p->fp);
		if (c != EOF) {
			return c;
		}
	}
	else {
		const char* ptr = r_string(1, _p);
		if (ptr != nullptr) {
			return *(const unsigned char*)ptr;
		}
		return EOF;
	}
	//kafErr_setString(_kafExcEOFError_,
	//	"EOF read where not expected");
	return EOF;
}

static KafIntT r_short(RFILE* p) { // 805
	short x = -1;
	const unsigned char* buffer{};

	buffer = (const unsigned char*)r_string(2, p);
	if (buffer != nullptr) {
		x = buffer[0];
		x |= buffer[1] << 8;
		/* Sign-extension, in case short greater than 16 bits */
		x |= -(x & 0x8000);
	}
	return x;
}

static long r_long(RFILE* p) { // 821
	long x = -1;
	const unsigned char* buffer{};

	buffer = (const unsigned char*)r_string(4, p);
	if (buffer != nullptr) {
		x = buffer[0];
		x |= (long)buffer[1] << 8;
		x |= (long)buffer[2] << 16;
		x |= (long)buffer[3] << 24;
	#if SIZEOF_LONG > 4
		/* Sign extension for 64-bit machines */
		x |= -(x & 0x80000000L);
	#endif
	}
	return x;
}

static KafObject* r_long64(RFILE* p) { // 842
	const unsigned char* buffer = (const unsigned char*)r_string(8, p);
	if (buffer == nullptr) {
		return nullptr;
	}
	return _kafLong_fromByteArray(buffer, 8,
		1 /* little endian */,
		1 /* signed */);
}

static KafObject* r_kafLong(RFILE* p) { // 854
	KafLongObject* ob{};
	long n{}, size{}, i{};
	KafIntT j{}, md{}, shorts_in_top_digit{};
	digit d{};

	n = r_long(p);
	if (n == 0)
		return (KafObject*)_kafLong_new(0);
	if (n == -1 and kafErr_occurred()) {
		return nullptr;
	}
	if (n < -SIZE32_MAX or n > SIZE32_MAX) {
		//kafErr_setString(_kafExcValueError_,
		//	"bad marshal data (long size out of range)");
		return nullptr;
	}

	size = 1 + (KAF_ABS(n) - 1) / KAFLONG_MARSHAL_RATIO;
	shorts_in_top_digit = 1 + (KAF_ABS(n) - 1) % KAFLONG_MARSHAL_RATIO;
	ob = _kafLong_new(size);
	if (ob == nullptr)
		return nullptr;

	_kafLong_setSignAndDigitCount(ob, n < 0 ? -1 : 1, size);

	for (i = 0; i < size - 1; i++) {
		d = 0;
		for (j = 0; j < KAFLONG_MARSHAL_RATIO; j++) {
			md = r_short(p);
			if (md < 0 or md > KAFLONG_MARSHAL_BASE)
				goto bad_digit;
			d += (digit)md << j * KAFLONG_MARSHAL_SHIFT;
		}
		ob->longValue.digit[i] = d;
	}

	d = 0;
	for (j = 0; j < shorts_in_top_digit; j++) {
		md = r_short(p);
		if (md < 0 or md > KAFLONG_MARSHAL_BASE)
			goto bad_digit;
		/* topmost marshal digit should be nonzero */
		if (md == 0 and j == shorts_in_top_digit - 1) {
			KAF_DECREF(ob);
			//kafErr_setString(_kafExcValueError_,
			//	"bad marshal data (unnormalized long data)");
			return nullptr;
		}
		d += (digit)md << j * KAFLONG_MARSHAL_SHIFT;
	}
	ob->longValue.digit[size - 1] = d;
	return (KafObject*)ob;
bad_digit:
	KAF_DECREF(ob);
	if (!kafErr_occurred()) {
		//kafErr_setString(_kafExcValueError_,
		//	"bad marshal data (digit out of range in long)");
	}
	return nullptr;
}


static double r_floatBin(RFILE* p) { // 921
	const char* buf = r_string(8, p);
	if (buf == nullptr)
		return -1;
	return kafFloat_unpack8(buf, 1);
}


KAF_NO_INLINE static double r_floatStr(RFILE* p) { // 932
	KafIntT n{};
	char buf[256]{};
	const char* ptr{};
	n = r_byte(p);
	if (n == EOF) {
		return -1;
	}
	ptr = r_string(n, p);
	if (ptr == nullptr) {
		return -1;
	}
	memcpy(buf, ptr, n);
	buf[n] = '\0';
	return kafOS_stringToDouble(buf, nullptr, nullptr);
}

static KafSizeT r_refReserve(KafIntT flag, RFILE* p) { // 952
	if (flag) { /* currently only FLAG_REF is defined */
		KafSizeT idx = KAFLIST_GET_SIZE(p->refs);
		if (idx >= 0x7ffffffe) {
			//kafErr_setString(_kafExcValueError_, "bad marshal data (index list too large)");
			return -1;
		}
		if (kafList_append(p->refs, KAF_NONE) < 0)
			return -1;
		return idx;
	}
	else
		return 0;
}

static KafObject* r_refInsert(KafObject* o,
	KafSizeT idx, KafIntT flag, RFILE* p) { // 976
	if (o != nullptr and flag) { /* currently only FLAG_REF is defined */
		KafObject* tmp = KAFLIST_GET_ITEM(p->refs, idx);
		KAFLIST_SET_ITEM(p->refs, idx, KAF_NEWREF(o));
		KAF_DECREF(tmp);
	}
	return o;
}

static KafObject* r_ref(KafObject* _o,
	KafIntT _flag, RFILE* _p) { // 991
	if (_o == nullptr)
		return nullptr;
	if (kafList_append(_p->refs, _o) < 0) {
		KAF_DECREF(_o); /* release the new object */
		return nullptr;
	}
	return _o;
}



static KafObject* r_object(RFILE* p) { // 1004
	/* nullptr is a valid return value, it does not necessarily means that
	   an exception is set. */
	KafObject* v{}, * v2{};
	KafSizeT idx = 0;
	long i{}, n{};
	KafIntT type{}, code = r_byte(p);
	KafIntT flag{}, is_interned = 0;
	KafObject* retval = nullptr;

	if (code == EOF) {
		//if (kafErr_exceptionMatches(_kafExcEOFError_)) {
		//	kafErr_setString(_kafExcEOFError_,
		//		"EOF read where object expected");
		//}
		return nullptr;
	}

	p->depth++;

	if (p->depth > MAX_MARSHAL_STACK_DEPTH) {
		p->depth--;
		kafErr_setString(_kafExcValueError_, "recursion limit exceeded");
		return nullptr;
	}

	flag = code & FLAG_REF;
	type = code & ~FLAG_REF;

#define R_REF(_o) do{\
    if (flag) \
        _o = r_ref(_o, flag, p);\
} while (0)

	switch (type) {

	case TYPE_NULL:
		break;

	case TYPE_NONE:
		retval = KAF_NONE;
		break;

	case TYPE_STOPITER:
		retval = KAF_NEWREF(_kafExcStopIteration_);
		break;

	case TYPE_ELLIPSIS:
		retval = KAF_ELLIPSIS;
		break;

	case TYPE_FALSE:
		retval = KAF_FALSE;
		break;

	case TYPE_TRUE:
		retval = KAF_TRUE;
		break;

	case TYPE_INT:
		n = r_long(p);
		if (n == -1 and kafErr_occurred()) {
			break;
		}
		retval = kafLong_fromLong(n);
		R_REF(retval);
		break;

	case TYPE_INT64:
		retval = r_long64(p);
		R_REF(retval);
		break;

	case TYPE_LONG:
		retval = r_kafLong(p);
		R_REF(retval);
		break;

	case TYPE_FLOAT:
	{
		double x = r_floatStr(p);
		if (x == -1.0 and kafErr_occurred())
			break;
		retval = kafFloat_fromDouble(x);
		R_REF(retval);
		break;
	}

	case TYPE_BINARY_FLOAT:
	{
		double x = r_floatBin(p);
		if (x == -1.0 and kafErr_occurred())
			break;
		retval = kafFloat_fromDouble(x);
		R_REF(retval);
		break;
	}

	case TYPE_COMPLEX:
	{
		KafComplex c{};
		c.real = r_floatStr(p);
		if (c.real == -1.0 and kafErr_occurred())
			break;
		c.imag = r_floatStr(p);
		if (c.imag == -1.0 and kafErr_occurred())
			break;
		//retval = kafComplex_fromCComplex(c);
		R_REF(retval);
		break;
	}

	case TYPE_BINARY_COMPLEX:
	{
		KafComplex c{};
		c.real = r_floatBin(p);
		if (c.real == -1.0 and kafErr_occurred())
			break;
		c.imag = r_floatBin(p);
		if (c.imag == -1.0 and kafErr_occurred())
			break;
		//retval = kafComplex_fromCComplex(c);
		R_REF(retval);
		break;
	}

	case TYPE_STRING:
	{
		const char* ptr;
		n = r_long(p);
		if (n < 0 or n > SIZE32_MAX) {
			if (!kafErr_occurred()) {
				//kafErr_setString(_kafExcValueError_,
				//	"bad marshal data (bytes object size out of range)");
			}
			break;
		}
		v = kafBytes_fromStringAndSize((char*)nullptr, n);
		if (v == nullptr)
			break;
		ptr = r_string(n, p);
		if (ptr == nullptr) {
			KAF_DECREF(v);
			break;
		}
		memcpy(KAFBYTES_AS_STRING(v), ptr, n);
		retval = v;
		R_REF(retval);
		break;
	}

	case TYPE_ASCII_INTERNED:
		is_interned = 1;
		KAF_FALLTHROUGH;
	case TYPE_ASCII:
		n = r_long(p);
		if (n < 0 or n > SIZE32_MAX) {
			if (!kafErr_occurred()) {
				//kafErr_setString(_kafExcValueError_,
				//	"bad marshal data (string size out of range)");
			}
			break;
		}
		goto _read_ascii;

	case TYPE_SHORT_ASCII_INTERNED:
		is_interned = 1;
		KAF_FALLTHROUGH;
	case TYPE_SHORT_ASCII:
		n = r_byte(p);
		if (n == EOF) {
			break;
		}
_read_ascii:
		{
			const char* ptr;
			ptr = r_string(n, p);
			if (ptr == nullptr)
				break;
			v = kafUStr_fromKindAndData(KafUStrKind_::KafUStr_1Byte_Kind, ptr, n);
			if (v == nullptr)
				break;
			if (is_interned) {
				// marshal is meant to serialize .lkafc files with code
				// objects, and code-related strings are currently immortal.
				KafInterpreter* interp = _kafInterpreter_get();
				_kafUStr_internImmortal(interp, &v);
			}
			retval = v;
			R_REF(retval);
			break;
		}

	case TYPE_INTERNED:
		is_interned = 1;
		KAF_FALLTHROUGH;
	case TYPE_UNICODE:
	{
		const char* buffer;

		n = r_long(p);
		if (n < 0 or n > SIZE32_MAX) {
			if (!kafErr_occurred()) {
				//kafErr_setString(_kafExcValueError_,
				//	"bad marshal data (string size out of range)");
			}
			break;
		}
		if (n != 0) {
			buffer = r_string(n, p);
			if (buffer == nullptr)
				break;
			v = kafUStr_decodeUTF8(buffer, n, "surrogatepass");
		}
		else {
			v = kaf_getConstant(KAF_CONSTANT_EMPTY_STR);
		}
		if (v == nullptr)
			break;
		if (is_interned) {
			// marshal is meant to serialize .lkafc files with code
			// objects, and code-related strings are currently immortal.
			KafInterpreter* interp = _kafInterpreter_get();
			_kafUStr_internImmortal(interp, &v);
		}
		retval = v;
		R_REF(retval);
		break;
	}

	case TYPE_SMALL_TUPLE:
		n = r_byte(p);
		if (n == EOF) {
			break;
		}
		goto _read_tuple;
	case TYPE_TUPLE:
		n = r_long(p);
		if (n < 0 or n > SIZE32_MAX) {
			if (!kafErr_occurred()) {
				//kafErr_setString(_kafExcValueError_,
				//	"bad marshal data (tuple size out of range)");
			}
			break;
		}
_read_tuple:
		v = kafTuple_new(n);
		R_REF(v);
		if (v == nullptr)
			break;

		for (i = 0; i < n; i++) {
			v2 = r_object(p);
			if (v2 == nullptr) {
				if (!kafErr_occurred())
					//kafErr_setString(_kafExcTypeError_,
					//	"nullptr object in marshal data for tuple");
					KAF_SETREF(v, nullptr);
				break;
			}
			KAFTUPLE_SET_ITEM(v, i, v2);
		}
		retval = v;
		break;

	case TYPE_LIST:
		n = r_long(p);
		if (n < 0 or n > SIZE32_MAX) {
			if (!kafErr_occurred()) {
				//kafErr_setString(_kafExcValueError_,
				//	"bad marshal data (list size out of range)");
			}
			break;
		}
		v = kafList_new(n);
		R_REF(v);
		if (v == nullptr)
			break;
		for (i = 0; i < n; i++) {
			v2 = r_object(p);
			if (v2 == nullptr) {
				if (!kafErr_occurred())
					//kafErr_setString(_kafExcTypeError_,
					//	"nullptr object in marshal data for list");
					KAF_SETREF(v, nullptr);
				break;
			}
			KAFLIST_SET_ITEM(v, i, v2);
		}
		retval = v;
		break;

	case TYPE_DICT:
		v = kafDict_new();
		R_REF(v);
		if (v == nullptr)
			break;
		for (;;) {
			KafObject* key, * val;
			key = r_object(p);
			if (key == nullptr)
				break;
			val = r_object(p);
			if (val == nullptr) {
				KAF_DECREF(key);
				break;
			}
			if (kafDict_setItem(v, key, val) < 0) {
				KAF_DECREF(key);
				KAF_DECREF(val);
				break;
			}
			KAF_DECREF(key);
			KAF_DECREF(val);
		}
		if (kafErr_occurred()) {
			KAF_SETREF(v, nullptr);
		}
		retval = v;
		break;

	case TYPE_SET:
	case TYPE_FROZENSET:
		n = r_long(p);
		if (n < 0 or n > SIZE32_MAX) {
			if (!kafErr_occurred()) {
				//kafErr_setString(_kafExcValueError_,
				//	"bad marshal data (set size out of range)");
			}
			break;
		}

		if (n == 0 && type == TYPE_FROZENSET) {
			/* call frozenset() to get the empty frozenset singleton */
			v = _kafObject_callNoArgs((KafObject*)&_kafFrozenSetType_);
			if (v == nullptr)
				break;
			R_REF(v);
			retval = v;
		}
		else {
			v = (type == TYPE_SET) ? kafSet_new(nullptr) : kafFrozenSet_new(nullptr);
			if (type == TYPE_SET) {
				R_REF(v);
			}
			else {
				/* must use delayed registration of frozensets because they must
				 * be init with a refcount of 1
				 */
				idx = r_refReserve(flag, p);
				if (idx < 0)
					KAF_CLEAR(v); /* signal error */
			}
			if (v == nullptr)
				break;

			for (i = 0; i < n; i++) {
				v2 = r_object(p);
				if (v2 == nullptr) {
					if (!kafErr_occurred())
						//kafErr_setString(_kafExcTypeError_,
						//	"nullptr object in marshal data for set");
						KAF_SETREF(v, nullptr);
					break;
				}
				if (kafSet_add(v, v2) == -1) {
					KAF_DECREF(v);
					KAF_DECREF(v2);
					v = nullptr;
					break;
				}
				KAF_DECREF(v2);
			}
			if (type != TYPE_SET)
				v = r_refInsert(v, idx, flag, p);
			retval = v;
		}
		break;

	case TYPE_CODE:
	{
		KafIntT argcount{};
		KafIntT posonlyargcount{};
		KafIntT kwonlyargcount{};
		KafIntT stacksize{};
		KafIntT flags{};
		KafObject* code = nullptr;
		KafObject* consts = nullptr;
		KafObject* names = nullptr;
		KafObject* localsplusnames = nullptr;
		KafObject* localspluskinds = nullptr;
		KafObject* filename = nullptr;
		KafObject* name = nullptr;
		KafObject* qualname = nullptr;
		KafIntT firstlineno{};
		KafObject* linetable = nullptr;
		KafObject* exceptiontable = nullptr;

		if (!p->allowCode) {
			//kafErr_setString(_kafExcValueError_,
			//	"unmarshalling code objects is disallowed");
			break;
		}
		idx = r_refReserve(flag, p);
		if (idx < 0)
			break;

		v = nullptr;
		KafCodeConstructor con{}; //* kaf

		/* XXX ignore long->KafIntT overflows for now */
		argcount = (KafIntT)r_long(p);
		if (argcount == -1 && kafErr_occurred())
			goto code_error;
		posonlyargcount = (KafIntT)r_long(p);
		if (posonlyargcount == -1 && kafErr_occurred()) {
			goto code_error;
		}
		kwonlyargcount = (KafIntT)r_long(p);
		if (kwonlyargcount == -1 && kafErr_occurred())
			goto code_error;
		stacksize = (KafIntT)r_long(p);
		if (stacksize == -1 && kafErr_occurred())
			goto code_error;
		flags = (KafIntT)r_long(p);
		if (flags == -1 && kafErr_occurred())
			goto code_error;
		code = r_object(p);
		if (code == nullptr)
			goto code_error;
		consts = r_object(p);
		if (consts == nullptr)
			goto code_error;
		names = r_object(p);
		if (names == nullptr)
			goto code_error;
		localsplusnames = r_object(p);
		if (localsplusnames == nullptr)
			goto code_error;
		localspluskinds = r_object(p);
		if (localspluskinds == nullptr)
			goto code_error;
		filename = r_object(p);
		if (filename == nullptr)
			goto code_error;
		name = r_object(p);
		if (name == nullptr)
			goto code_error;
		qualname = r_object(p);
		if (qualname == nullptr)
			goto code_error;
		firstlineno = (KafIntT)r_long(p);
		if (firstlineno == -1 && kafErr_occurred())
			break;
		linetable = r_object(p);
		if (linetable == nullptr)
			goto code_error;
		exceptiontable = r_object(p);
		if (exceptiontable == nullptr)
			goto code_error;

		con = {
			.filename = filename,
			.name = name,
			.qualname = qualname,
			.flags = flags,

			.code = code,
			.firstLineno = firstlineno,
			.lineTable = linetable,

			.consts = consts,
			.names = names,

			.localsPlusNames = localsplusnames,
			.localsPlusKinds = localspluskinds,

			.argCount = argcount,
			.posOnlyArgCount = posonlyargcount,
			.kwOnlyArgCount = kwonlyargcount,

			.stackSize = stacksize,

			.exceptionTable = exceptiontable,
		};

		if (_kafCode_validate(&con) < 0) {
			goto code_error;
		}

		v = (KafObject*)kafCode_new(&con);
		if (v == nullptr) {
			goto code_error;
		}

		v = r_refInsert(v, idx, flag, p);

code_error:
		if (v == nullptr and !kafErr_occurred()) {
			//kafErr_setString(_kafExcTypeError_,
			//	"nullptr object in marshal data for code object");
		}
		KAF_XDECREF(code);
		KAF_XDECREF(consts);
		KAF_XDECREF(names);
		KAF_XDECREF(localsplusnames);
		KAF_XDECREF(localspluskinds);
		KAF_XDECREF(filename);
		KAF_XDECREF(name);
		KAF_XDECREF(qualname);
		KAF_XDECREF(linetable);
		KAF_XDECREF(exceptiontable);
	}
	retval = v;
	break;

	case TYPE_REF:
		n = r_long(p);
		if (n < 0 or n >= KAFLIST_GET_SIZE(p->refs)) {
			if (!kafErr_occurred()) {
				//kafErr_setString(_kafExcValueError_,
				//	"bad marshal data (invalid reference)");
			}
			break;
		}
		v = KAFLIST_GET_ITEM(p->refs, n);
		if (v == KAF_NONE) {
			//kafErr_setString(_kafExcValueError_, "bad marshal data (invalid reference)");
			break;
		}
		retval = KAF_NEWREF(v);
		break;

	default:
		/* Bogus data got written, which isn't ideal.
		   This will let you keep working and recover. */
		   //kafErr_setString(_kafExcValueError_, "bad marshal data (unknown type code)");
		break;

	}
	p->depth--;
	return retval;
}


static KafObject* read_object(RFILE* p) { // 1548
	KafObject* v{};
	if (kafErr_occurred()) {
		fprintf(stderr, "XXX readobject called with exception set\n");
		return nullptr;
	}
	if (p->ptr and p->end) {
		//if (kafSys_audit("marshal.loads", "y#", p->ptr, (KafSizeT)(p->end - p->ptr)) < 0) {
		//	return nullptr;
		//}
	}
	else if (p->fp or p->readable) {
		//if (kafSys_audit("marshal.load", nullptr) < 0) {
		//	return nullptr;
		//}
	}
	v = r_object(p);
	if (v == nullptr and !kafErr_occurred()) {
		//kafErr_setString(_kafExcTypeError_, "nullptr object in marshal data for object
	}

	return v;
}


KafObject* kafMarshal_readObjectFromString(const char* _str, KafSizeT _len) { // 1703
	RFILE rf{};
	KafObject* result{};
	rf.allowCode = 1;
	rf.fp = nullptr;
	rf.readable = nullptr;
	rf.ptr = _str;
	rf.end = _str + _len;
	rf.buf = nullptr;
	rf.depth = 0;
	rf.refs = kafList_new(0);
	if (rf.refs == nullptr)
		return nullptr;
	result = read_object(&rf);
	KAF_DECREF(rf.refs);
	if (rf.buf != nullptr)
		kafMem_dataFree(rf.buf);
	return result;
}




static KafObject* _kafMarshal_writeObjectToString(KafObject* _x, KafIntT _version,
	KafIntT _allowCode) { // 1725
	WFile wf{};

	//if (kafSys_audit("marshal.dumps", "Oi", x, version) < 0) {
	//	return nullptr;
	//}
	memset(&wf, 0, sizeof(wf));
	wf.str = kafBytes_fromStringAndSize((char*)nullptr, 50);
	if (wf.str == nullptr)
		return nullptr;
	wf.ptr = wf.buf = KAFBYTES_AS_STRING(wf.str);
	wf.end = wf.ptr + KAFBYTES_GET_SIZE(wf.str);
	wf.error = WFERR_OK;
	wf.version = _version;
	wf.allowCode = _allowCode;
	if (w_initRefs(&wf, _version)) {
		KAF_DECREF(wf.str);
		return nullptr;
	}
	w_object(_x, &wf);
	w_clearRefs(&wf);
	if (wf.str != nullptr) {
		const char* base = KAFBYTES_AS_STRING(wf.str);
		if (_kafBytes_resize(&wf.str, (KafSizeT)(wf.ptr - base)) < 0)
			return nullptr;
	}
	if (wf.error != WFERR_OK) {
		KAF_XDECREF(wf.str);
		switch (wf.error) {
		case WFERR_NOMEMORY:
			//kafErr_noMemory();
			break;
		case WFERR_NESTEDTOODEEP:
			kafErr_setString(_kafExcValueError_,
				"object too deeply nested to marshal");
			break;
		case WFERR_CODE_NOT_ALLOWED:
			kafErr_setString(_kafExcValueError_,
				"marshalling code objects is disallowed");
			break;
		default:
		case WFERR_UNMARSHALLABLE:
			kafErr_setString(_kafExcValueError_,
				"unmarshallable object");
			break;
		}
		return nullptr;
	}
	return wf.str;
}

KafObject* kafMarshal_writeObjectToString(KafObject* _x, KafIntT _version) { // 1778
	return _kafMarshal_writeObjectToString(_x, _version, 1);
}
