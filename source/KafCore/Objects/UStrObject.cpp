#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_BytesMethods.h"
#include "KafCore_Eval.h"
#include "KafCore_Codecs.h"
#include "KafCore_FreeList.h"
#include "KafCore_Long.h"
#include "KafCore_Object.h"
#include "KafCore_State.h"
#include "KafCore_UStrObject.h"
#include "KafCore_BytesObject.h"
#include "KafCore_CriticalSection.h"
#include "KafCore_Format.h"
#include "KafCore_UStrObjectStaticStrInit.h"
#include "KafCore_InitConfig.h"
#include "KafCore_LifeCycle.h"


#include <Equal.h> // 61


// Forward Declaration
static inline KafIntT kafUStrWriter_writeCharInline(KafUStrWriter*, KafUCS4);
static inline void _kafUStrWriter_initWithBuffer(KafUStrWriter*, KafObject*);

#define MAX_UNICODE 0x10ffff // 106

//* kaf
#define IS_ARABIC_CHAR(_c) ((_c >= 161 and _c <= 191)	\
								or (_c >= 128 and _c <= 138) /* الاحرف العربية - الثمانية الثانية منها */	\
								or (_c == 216) or (_c == 217)) \


// 114
#define _KAFUSTR_UTF8(_op)                             \
    (KAFCOMPACTUSTROBJECT_CAST(_op)->utf8)
#define KAFUSTR_UTF8(_op) (                 \
     KAFUSTR_IS_COMPACT_ASCII(_op) ?                   \
         ((char*)(KAFASCIIOBJECT_CAST(_op) + 1)) :       \
         _KAFUSTR_UTF8(_op))

#define _KAFUSTR_UTF8_LENGTH(_op)                      \
    (KAFCOMPACTUSTROBJECT_CAST(_op)->utf8Length)
#define KAFUSTR_UTF8_LENGTH(_op) KAFUSTR_IS_COMPACT_ASCII(_op) ?                   \
         KAFASCIIOBJECT_CAST(_op)->length :              \
         _KAFUSTR_UTF8_LENGTH(_op)

// 129
#define KAFUSTR_LENGTH(_op)                           \
    (KAFASCIIOBJECT_CAST(_op)->length)
#define KAFUSTR_STATE(_op)                            \
    (KAFASCIIOBJECT_CAST(_op)->state)
#define KAFUSTR_HASH(_op)                             \
    (KAFASCIIOBJECT_CAST(_op)->hash)					
#define KAFUSTR_DATA_ANY(_op)                         \
    (KAFUSTROBJECT_CAST(_op)->data.any)

// 144
#define KAFUSTR_SHARE_UTF8(_op)                       \
     (KAFUSTR_UTF8(_op) == KAFUSTR_DATA(_op))        


// 151
#define KAFUSTR_HAS_UTF8_MEMORY(_op)                  \
    !KAFUSTR_IS_COMPACT_ASCII(_op) and KAFUSTR_UTF8(_op)		\
	and KAFUSTR_UTF8(_op) != KAFUSTR_DATA(_op)


// 161
#define KAFUSTR_CONVERT_BYTES(from_type, to_type, begin, end, to) \
    do {									\
        to_type* to_ = (to_type*)(to);                 \
        const from_type* _iter = (const from_type*)(begin);\
        const from_type* _end = (const from_type*)(end);\
        KafSizeT n = (_end) - (_iter);                \
        const from_type* _unrolled_end =                \
            _iter + KAF_SIZE_ROUND_DOWN(n, 4);          \
        while (_iter < (_unrolled_end)) {               \
            to_[0] = (to_type) _iter[0];                \
            to_[1] = (to_type) _iter[1];                \
            to_[2] = (to_type) _iter[2];                \
            to_[3] = (to_type) _iter[3];                \
            _iter += 4; to_ += 4;                       \
        }                                               \
        while (_iter < (_end)) *to_++ = (to_type) *_iter++;       \
    } while (0)
//	^
//	|
//	|
//* kaf
#define _KAFUSTR_CONVERT_BYTES(_fromType, _toType, _begin, _end, _to, _written) \
    do { \
        const _fromType *_src = (const _fromType*)(_begin); \
        const _fromType *_srcEnd = (const _fromType*)(_end); \
        _toType *_dst = (_toType*)(_to); \
        _toType *_startDst = _dst; \
        while (_src < _srcEnd) { \
            unsigned char c = *_src; \
            if (c < 0x80) { \
                *_dst++ = c; \
                _src++; \
            } else if ((c & 0xE0) == 0xC0 and _src +1 < _srcEnd) { \
                *_dst++ = ((c & 0x1F) << 6) | (_src[1] & 0x3F); \
                _src += 2; \
            } else if ((c & 0xF0) == 0xE0 and _src +2 < _srcEnd) { \
                *_dst++ = ((c & 0x0F) << 12) | ((_src[1] & 0x3F) << 6) | (_src[2] & 0x3F); \
                _src += 3; \
            } else if ((c & 0xF8) == 0xF0 and _src +3 < _srcEnd) { \
                uint32_t cp = ((c & 0x07) << 18) | ((_src[1] & 0x3F) << 12) \
                            | ((_src[2] & 0x3F) << 6) | (_src[3] & 0x3F); \
                cp -= 0x10000; \
                *_dst++ = 0xD800 | (cp >> 10); \
                *_dst++ = 0xDC00 | (cp & 0x3FF); \
                _src += 4; \
            } else { \
                /* Invalid sequence */ \
                *_dst++ = 0xFFFD; \
                _src++; \
            } \
        } \
        /* Handle remaining bytes */ \
        while (_src < _srcEnd) { *_dst++ = 0xFFFD; _src++; } \
        _written = (_dst - _startDst); \
    } while(0)


#define LATIN1 KAF_LATIN1_CHR // 180

// 182
#ifdef _WINDOWS
   /* On Windows, overAllocate by 50% is the best factor */
#  define OVERALLOCATE_FACTOR 2
#else
   /* On Linux, overAllocate by 25% is the best factor */
#  define OVERALLOCATE_FACTOR 4
#endif


static KafObject* unicode_decodeUTF8(const char*, KafSizeT, KafErrorHandler_,
	const char*, KafSizeT*); // 199
static KafIntT uStr_decodeUTF8Writer(KafUStrWriter*, const char*, KafSizeT,
	KafErrorHandler_, const char*, KafSizeT*); // 203

static inline KafObject* uStr_getEmpty() { // 214
	KAF_DECLARE_STR(Empty, "");
	return &KAF_STR(Empty);
}


static inline KafObject* get_internedDict(KafInterpreter* _interp) { // 223
	return KAF_INTERP_CACHED_OBJECT(_interp, internedStrings);
}


#define INTERNED_STRINGS _kafRuntime_.cachedObjects.internedStrings // 231

static KafHashT uStr_hash(KafObject*); // 263

static KafUHashT hashTable_uStrHash(const void* _key) { // 266
	return uStr_hash((KafObject*)_key);
}


static KafIntT hashTable_uStrCompare(const void* _key1, const void* _key2) { // 272
	KafObject* obj1 = (KafObject*)_key1;
	KafObject* obj2 = (KafObject*)_key2;
	if (obj1 != nullptr and obj2 != nullptr) {
		return uStr_eq(obj1, obj2);
	}
	else {
		return obj1 == obj2;
	}
}



static bool hasShared_internDict(KafInterpreter* _interp) { // 295
	KafInterpreter* mainInterp = _kafInterpreterState_main();
	return _interp != mainInterp and _interp->featureFlags & KAF_RTFLAGS_USE_KAFMEM;
}

static KafIntT init_internedDict(KafInterpreter* interp) { // 302
	KafObject* interned{};
	if (hasShared_internDict(interp)) {
		interned = get_internedDict(_kafInterpreterState_main());
		KAF_INCREF(interned);
	}
	else {
		interned = kafDict_new();
		if (interned == nullptr) {
			return -1;
		}
	}
	KAF_INTERP_CACHED_OBJECT(interp, internedStrings) = interned;
	return 0;
}


static KafStatus initGlobal_internedStrings(KafInterpreter* _interp) { // 308
	KafHashTableAllocatorT hashTableAlloc = { kafMem_dataAlloc, kafMem_dataFree };

	INTERNED_STRINGS = _kafHashTable_newFull(
		hashTable_uStrHash,
		hashTable_uStrCompare,
		nullptr,
		nullptr,
		&hashTableAlloc);
	if (INTERNED_STRINGS == nullptr) {
		kafErr_clear();
		return KAFSTATUS_ERR("failed to create global interned dict");
	}

	_kafUStr_initStaticStrings(_interp);

	for (KafIntT i = 0; i < 256; i++) {
		KafObject* s = LATIN1(i);
		_kafUStr_internStatic(_interp, &s);
	}
	return KAFSTATUS_OK();
}


// 360
#define KAF_RETURN_UNICODE_EMPTY return uStr_getEmpty();



static inline void uStr_fill(KafIntT kind, void* data, KafUCS4 value,
	KafSizeT start, KafSizeT length) { // 365
	switch (kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind: {
		KafUCS1 ch = (unsigned char)value;
		KafUCS1* to = (KafUCS1*)data + start;
		memset(to, ch, length);
		break;
	}
	case KafUStrKind_::KafUStr_2Byte_Kind: {
		KafUCS2 ch = (KafUCS2)value;
		KafUCS2* to = (KafUCS2*)data + start;
		const KafUCS2* end = to + length;
		for (; to < end; ++to) *to = ch;
		break;
	}
	case KafUStrKind_::KafUStr_4Byte_Kind: {
		KafUCS4 ch = value;
		KafUCS4* to = (KafUCS4*)data + start;
		const KafUCS4* end = to + length;
		for (; to < end; ++to) *to = ch;
		break;
	}
	default: KAF_UNREACHABLE();
	}
}




const unsigned char _kafASCIIWhitespace_[] = { // 427
	0, 0, 0, 0, 0, 0, 0, 0,
	/*     case 0x0009: * CHARACTER TABULATION */
	/*     case 0x000A: * LINE FEED */
	/*     case 0x000B: * LINE TABULATION */
	/*     case 0x000C: * FORM FEED */
	/*     case 0x000D: * CARRIAGE RETURN */
	0, 1, 1, 1, 1, 1, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	/*     case 0x001C: * FILE SEPARATOR */
	/*     case 0x001D: * GROUP SEPARATOR */
	/*     case 0x001E: * RECORD SEPARATOR */
	/*     case 0x001F: * UNIT SEPARATOR */
	0, 0, 0, 0, 1, 1, 1, 1,
	/*     case 0x0020: * SPACE */
	1, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,

	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0
};




static KafIntT uStr_modifiable(KafObject*); // 432

static KafObject* _kafUStr_fromUCS1(const KafUCS1*, KafSizeT);
static KafObject* _kafUStr_fromUCS2(const KafUCS2*, KafSizeT);
static KafObject* _kafUStr_fromUCS4(const KafUCS4*, KafSizeT); // 463

static KafObject* uStr_encodeCallErrorhandler(const char*,
	KafObject**, const char*, const char*, KafObject*,
	KafObject**, KafSizeT, KafSizeT, KafSizeT*); // 469

#include "clinic/UStrObject.cpp.h"

KafErrorHandler_ kaf_getErrorHandler(const char* _errors) { // 516
	if (_errors == nullptr or strcmp(_errors, "strict") == 0) {
		return KafErrorHandler_::Kaf_Error_Strict;
	}
	if (strcmp(_errors, "surrogateescape") == 0) {
		return KafErrorHandler_::Kaf_Error_SurrogateEscape;
	}
	if (strcmp(_errors, "replace") == 0) {
		return KafErrorHandler_::Kaf_Error_Replace;
	}
	if (strcmp(_errors, "ignore") == 0) {
		return KafErrorHandler_::Kaf_Error_Ignore;
	}
	if (strcmp(_errors, "backslashreplace") == 0) {
		return KafErrorHandler_::Kaf_Error_BackSlashReplace;
	}
	if (strcmp(_errors, "surrogatepass") == 0) {
		return KafErrorHandler_::Kaf_Error_SurrogatePass;
	}
	if (strcmp(_errors, "xmlcharrefreplace") == 0) {
		return KafErrorHandler_::Kaf_Error_XMLCharRefReplace;
	}
	return KafErrorHandler_::Kaf_Error_Other;
}


static KafErrorHandler_ get_errorHandlerWide(const wchar_t* _errors) { // 516
	if (_errors == nullptr or wcscmp(_errors, L"strict") == 0) {
		return KafErrorHandler_::Kaf_Error_Strict;
	}
	if (wcscmp(_errors, L"surrogateescape") == 0) {
		return KafErrorHandler_::Kaf_Error_SurrogateEscape;
	}
	if (wcscmp(_errors, L"replace") == 0) {
		return KafErrorHandler_::Kaf_Error_Replace;
	}
	if (wcscmp(_errors, L"ignore") == 0) {
		return KafErrorHandler_::Kaf_Error_Ignore;
	}
	if (wcscmp(_errors, L"backslashreplace") == 0) {
		return KafErrorHandler_::Kaf_Error_BackSlashReplace;
	}
	if (wcscmp(_errors, L"surrogatepass") == 0) {
		return KafErrorHandler_::Kaf_Error_SurrogatePass;
	}
	if (wcscmp(_errors, L"xmlcharrefreplace") == 0) {
		return KafErrorHandler_::Kaf_Error_XMLCharRefReplace;
	}
	return KafErrorHandler_::Kaf_Error_Other;
}


static KafObject* uStr_result(KafObject* _uStr) { // 727
	KafSizeT length = KAFUSTR_GET_LENGTH(_uStr);
	if (length == 0) {
		KafObject* empty = uStr_getEmpty();
		if (_uStr != empty) {
			KAF_DECREF(_uStr);
		}
		return empty;
	}

	if (length == 1) {
		KafIntT kind = KAFUSTR_KIND(_uStr);
		if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
			const KafUCS1* data = KAFUSTR_1BYTE_DATA(_uStr);
			KafUCS1 ch_ = data[0];
			KafObject* latin1_char = LATIN1(ch_);
			if (_uStr != latin1_char) {
				KAF_DECREF(_uStr);
			}
			return latin1_char;
		}
	}

	return _uStr;
}

static KafObject* uStr_resultUnchanged(KafObject* _uStr) { // 758
	if (KAFUSTR_CHECKEXACT(_uStr)) {
		return KAF_NEWREF(_uStr);
	}
	else {
		/* Subtype -- return genuine unicode string with the same value. */
		return _kafUStr_copy(_uStr);
	}
}

static char* backSlash_replace(KafBytesWriter* _writer, char* _str,
	KafObject* _uStr, KafSizeT _collStart, KafSizeT _collEnd) { // 771
	KafSizeT size{}, i_{};
	KafUCS4 ch_{};
	KafIntT kind{};
	const void* data{};

	kind = KAFUSTR_KIND(_uStr);
	data = KAFUSTR_DATA(_uStr);

	size = 0;
	/* determine replacement size */
	for (i_ = _collStart; i_ < _collEnd; ++i_) {
		KafSizeT incr;

		ch_ = KAFUSTR_READ(kind, data, i_);
		if (ch_ < 0x100)
			incr = 2 + 2;
		else if (ch_ < 0x10000)
			incr = 2 + 4;
		else {
			incr = 2 + 8;
		}
		if (size > KAF_SIZET_MAX - incr) {
			kafErr_setString(_kafExcOverflowError_,
				"النتائج المرمزة طويلة جداً ولا يمكن تخزينها في نوع نصوص كاف");
			return nullptr;
		}
		size += incr;
	}

	_str = (char*)_kafBytesWriter_prepare(_writer, _str, size);
	if (_str == nullptr)
		return nullptr;

	/* generate replacement */
	for (i_ = _collStart; i_ < _collEnd; ++i_) {
		ch_ = KAFUSTR_READ(kind, data, i_);
		*_str++ = '\\';
		if (ch_ >= 0x00010000) {
			*_str++ = 'U';
			*_str++ = _kafHexDigits_[(ch_ >> 28) & 0xf];
			*_str++ = _kafHexDigits_[(ch_ >> 24) & 0xf];
			*_str++ = _kafHexDigits_[(ch_ >> 20) & 0xf];
			*_str++ = _kafHexDigits_[(ch_ >> 16) & 0xf];
			*_str++ = _kafHexDigits_[(ch_ >> 12) & 0xf];
			*_str++ = _kafHexDigits_[(ch_ >> 8) & 0xf];
		}
		else if (ch_ >= 0x100) {
			*_str++ = 'u';
			*_str++ = _kafHexDigits_[(ch_ >> 12) & 0xf];
			*_str++ = _kafHexDigits_[(ch_ >> 8) & 0xf];
		}
		else
			*_str++ = 'x';
		*_str++ = _kafHexDigits_[(ch_ >> 4) & 0xf];
		*_str++ = _kafHexDigits_[ch_ & 0xf];
	}
	return _str;
}




static char* xmlCharRef_replace(KafBytesWriter* _writer, char* _str,
	KafObject* _uStr, KafSizeT _collStart, KafSizeT _collEnd) { // 837
	KafSizeT size{}, i_{};
	KafUCS4 ch_{};
	KafIntT kind{};
	const void* data{};

	kind = KAFUSTR_KIND(_uStr);
	data = KAFUSTR_DATA(_uStr);

	size = 0;
	/* determine replacement size */
	for (i_ = _collStart; i_ < _collEnd; ++i_) {
		KafSizeT incr{};

		ch_ = KAFUSTR_READ(kind, data, i_);
		if (ch_ < 10)
			incr = 2 + 1 + 1;
		else if (ch_ < 100)
			incr = 2 + 2 + 1;
		else if (ch_ < 1000)
			incr = 2 + 3 + 1;
		else if (ch_ < 10000)
			incr = 2 + 4 + 1;
		else if (ch_ < 100000)
			incr = 2 + 5 + 1;
		else if (ch_ < 1000000)
			incr = 2 + 6 + 1;
		else {
			incr = 2 + 7 + 1;
		}
		if (size > KAF_SIZET_MAX - incr) {
			kafErr_setString(_kafExcOverflowError_,
				"النتائج المرمزة طويلة جداً ولا يمكن تخزينها في نوع نصوص كاف");
			return nullptr;
		}
		size += incr;
	}

	_str = (char*)_kafBytesWriter_prepare(_writer, _str, size);
	if (_str == nullptr)
		return nullptr;

	/* generate replacement */
	for (i_ = _collStart; i_ < _collEnd; ++i_) {
		size = sprintf(_str, "&#%d;", KAFUSTR_READ(kind, data, i_));
		if (size < 0) {
			return nullptr;
		}
		_str += size;
	}
	return _str;
}



/* --- Bloom Filters ----------------------------------------------------- */

#if LONG_BIT >= 128
#define BLOOM_WIDTH 128
#elif LONG_BIT >= 64
#define BLOOM_WIDTH 64
#elif LONG_BIT >= 32
#define BLOOM_WIDTH 32
#else
#error "LONG_BIT is smaller than 32"
#endif

#define BLOOM_MASK unsigned long

static BLOOM_MASK bloom_linebreak = ~(BLOOM_MASK)0;

#define BLOOM(mask, ch)     ((mask &  (1UL << ((ch) & (BLOOM_WIDTH - 1)))))

#define BLOOM_LINEBREAK(ch)                                             \
    ((ch) < 128U ? ascii_linebreak[(ch)] :                              \
     (BLOOM(bloom_linebreak, (ch)) && Py_UNICODE_ISLINEBREAK(ch)))

static inline BLOOM_MASK make_bloomMask(KafIntT kind, const void* ptr, KafSizeT len) {
#define BLOOM_UPDATE(TYPE, MASK, PTR, LEN)             \
    do {                                               \
        TYPE *data = (TYPE *)PTR;                      \
        TYPE *end = data + LEN;                        \
        KafUCS4 ch;                                    \
        for (; data != end; data++) {                  \
            ch = *data;                                \
            MASK |= (1UL << (ch & (BLOOM_WIDTH - 1))); \
        }                                              \
        break;                                         \
    } while (0)

	/* calculate simple bloom-style bitmask for a given unicode string */

	BLOOM_MASK mask;

	mask = 0;
	switch (kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		BLOOM_UPDATE(KafUCS1, mask, ptr, len);
		break;
	case KafUStrKind_::KafUStr_2Byte_Kind:
		BLOOM_UPDATE(KafUCS2, mask, ptr, len);
		break;
	case KafUStrKind_::KafUStr_4Byte_Kind:
		BLOOM_UPDATE(KafUCS4, mask, ptr, len);
		break;
	default:
		KAF_UNREACHABLE();
	}
	return mask;

#undef BLOOM_UPDATE
}






static KafIntT ensure_uStr(KafObject* _obj) { // 960
	if (!KAFUSTR_CHECK(_obj)) {
		kafErr_format(_kafExcTypeError_,
			"يجب أن يكون نص, وليس %.100s",
			KAF_TYPE(_obj)->name);
		return -1;
	}
	return 0;
}


#define STRINGLIB_GET_EMPTY() uStr_getEmpty() // 1001

// 1003
#include "StringLib/ASCIILib.h"
#include "StringLib/FastSearch.h"
#include "StringLib/Partition.h"
#include "StringLib/Split.h"
#include "StringLib/Count.h"
#include "StringLib/Find.h"
#include "StringLib/FindMaxChar.h"
#include "StringLib/Undef.h"

#include "StringLib/UCS1Lib.h"
#include "StringLib/FastSearch.h"
#include "StringLib/Partition.h"
#include "StringLib/Split.h"
#include "StringLib/Count.h"
#include "StringLib/Find.h"
#include "StringLib/Replace.h"
#include "StringLib/Repr.h"
#include "StringLib/FindMaxChar.h"
#include "StringLib/Undef.h"

#include "StringLib/UCS2Lib.h"
#include "StringLib/FastSearch.h"
#include "StringLib/Partition.h"
#include "StringLib/Split.h"
#include "StringLib/Count.h"
#include "StringLib/Find.h"
#include "StringLib/Replace.h"
#include "StringLib/Repr.h"
#include "StringLib/FindMaxChar.h"
#include "StringLib/Undef.h"

#include "StringLib/UCS4Lib.h"
#include "StringLib/FastSearch.h"
#include "StringLib/Partition.h"
#include "StringLib/Split.h"
#include "StringLib/Count.h"
#include "StringLib/Find.h"
#include "StringLib/Replace.h"
#include "StringLib/Repr.h"
#include "StringLib/FindMaxChar.h"
#include "StringLib/Undef.h"


static inline KafSizeT find_char(const void* _s, KafIntT _kind,
	KafSizeT _size, KafUCS4 _ch, KafIntT _direction) { // 1023
	switch (_kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		if ((KafUCS1)_ch != _ch)
			return -1;
		if (_direction > 0)
			return ucs1Lib_findChar((const KafUCS1*)_s, _size, (KafUCS1)_ch);
		else
			return ucs1Lib_rFindChar((const KafUCS1*)_s, _size, (KafUCS1)_ch);
	case KafUStrKind_::KafUStr_2Byte_Kind:
		if ((KafUCS2)_ch != _ch)
			return -1;
		if (_direction > 0)
			return ucs2Lib_findChar((const KafUCS2*)_s, _size, (KafUCS2)_ch);
		else
			return ucs2Lib_rFindChar((const KafUCS2*)_s, _size, (KafUCS2)_ch);
	case KafUStrKind_::KafUStr_4Byte_Kind:
		if (_direction > 0)
			return ucs4Lib_findChar((const KafUCS4*)_s, _size, _ch);
		else
			return ucs4Lib_rFindChar((const KafUCS4*)_s, _size, _ch);
	default:
		KAF_UNREACHABLE();
	}
}

static KafObject* resize_compact(KafObject* _uStr, KafSizeT _length) { // 1098
	KafSizeT charSize{};
	KafSizeT structSize{};
	KafSizeT newSize{};
	KafObject* newUStr{};

	charSize = KAFUSTR_KIND(_uStr);
	if (KAFUSTR_IS_ASCII(_uStr))
		structSize = sizeof(KafASCIIObject);
	else
		structSize = sizeof(KafCompactUStrObject);

	if (_length > ((KAF_SIZET_MAX - structSize) / charSize - 1)) {
		//kafErr_noMemory();
		return nullptr;
	}
	newSize = (structSize + (_length + 1) * charSize);

	if (KAFUSTR_HAS_UTF8_MEMORY(_uStr)) {
		kafMem_dataFree(KAFUSTR_UTF8(_uStr));
		_KAFUSTR_UTF8(_uStr) = nullptr;
		KAFUSTR_UTF8_LENGTH(_uStr) = 0;
	}
	_KAFREFTRACERTRACK(_uStr, KafRefTracerEvent_::Kaf_RefTracer_Destroy);

	newUStr = (KafObject*)kafMem_objRealloc(_uStr, newSize);
	if (newUStr == nullptr) {
		_kaf_newReferenceNoTotal(_uStr);
		//kafErr_noMemory();
		return nullptr;
	}
	_uStr = newUStr;
	_kaf_newReferenceNoTotal(_uStr);

	KAFUSTR_LENGTH(_uStr) = _length;
	KAFUSTR_WRITE(KAFUSTR_KIND(_uStr), KAFUSTR_DATA(_uStr), _length, 0);
	return _uStr;
}

static KafIntT resize_inplace(KafObject* _uStr, KafSizeT _length) { // 1126
	KafSizeT newSize{};
	KafSizeT charSize{};
	KafIntT shareUTF8{};
	void* data{};

	data = KAFUSTR_DATA_ANY(_uStr);
	charSize = KAFUSTR_KIND(_uStr);
	shareUTF8 = KAFUSTR_SHARE_UTF8(_uStr);

	if (_length > (KAF_SIZET_MAX / charSize - 1)) {
		//kafErr_noMemory();
		return -1;
	}
	newSize = (_length + 1) * charSize;

	if (!shareUTF8 and KAFUSTR_HAS_UTF8_MEMORY(_uStr)) {
		kafMem_objFree(_KAFUSTR_UTF8(_uStr));
		_KAFUSTR_UTF8(_uStr) = nullptr;
		KAFUSTR_UTF8_LENGTH(_uStr) = 0;
	}

	data = (KafObject*)kafMem_objRealloc(data, newSize);
	if (data == nullptr) {
		//kafErr_noMemory();
		return -1;
	}
	KAFUSTR_DATA_ANY(_uStr) = data;
	if (shareUTF8) {
		_KAFUSTR_UTF8(_uStr) = (char*)data;
		KAFUSTR_UTF8_LENGTH(_uStr) = _length;
	}
	KAFUSTR_LENGTH(_uStr) = _length;
	KAFUSTR_WRITE(KAFUSTR_KIND(_uStr), data, _length, 0);

	if (_length > KAF_SIZET_MAX / (KafSizeT)sizeof(wchar_t) - 1) {
		//kafErr_noMemory();
		return -1;
	}
	return 0;
}

static KafObject* resize_copy(KafObject* _uStr, KafSizeT _length) { // 1182
	KafSizeT copyLength{};
	KafObject* copy{};

	copy = kafUStr_new(_length, KAFUSTR_MAX_CHAR_VALUE(_uStr));
	if (copy == nullptr) return nullptr;

	copyLength = KAF_MIN(_length, KAFUSTR_GET_LENGTH(_uStr));
	_kafUStr_fastCopyCharacters(copy, 0, _uStr, 0, copyLength);
	return copy;
}

KafObject* kafUStr_new(KafSizeT _size, KafUCS4 _maxChar) { // 1282
	/* Optimization for empty strings */
	if (_size == 0) {
		return uStr_getEmpty();
	}

	KafObject* obj{};
	KafCompactUStrObject* unicode{};
	void* data{};
	KafIntT kind{};
	KafIntT isAscii{};
	KafSizeT charSize{};
	KafSizeT structSize{};

	isAscii = 0;
	structSize = sizeof(KafCompactUStrObject);
	if (_maxChar < 128) {
		kind = KafUStrKind_::KafUStr_1Byte_Kind;
		charSize = 1;
		isAscii = 1;
		structSize = sizeof(KafASCIIObject);
	}
	else if (_maxChar < 256) {
		kind = KafUStrKind_::KafUStr_1Byte_Kind;
		charSize = 1;
	}
	else if (_maxChar < 65536) {
		kind = KafUStrKind_::KafUStr_2Byte_Kind;
		charSize = 2;
	}
	else {
		if (_maxChar > MAX_UNICODE) {
			// error
			return nullptr;
		}
		kind = KafUStrKind_::KafUStr_4Byte_Kind;
		charSize = 4;
	}

	/* Ensure we won't overflow the size. */
	if (_size < 0) {
		// error
		return nullptr;
	}
	if (_size > ((KAF_SIZET_MAX - structSize) / charSize - 1)) {
		//return kafErr_noMemory();
		return nullptr;
	}
	obj = (KafObject*)kafMem_objAlloc(structSize + (_size + 1) * charSize);
	if (obj == nullptr) {
		//return kafErr_noMemory();
		return nullptr;
	}

	kafObject_init(obj, &_kafUStrType_);

	unicode = (KafCompactUStrObject*)obj;
	if (isAscii)
		data = ((KafASCIIObject*)obj) + 1;
	else
		data = unicode + 1;

	KAFUSTR_LENGTH(unicode) = _size;
	KAFUSTR_HASH(unicode) = -1;
	KAFUSTR_STATE(unicode).interned = 0;
	KAFUSTR_STATE(unicode).kind = kind;
	KAFUSTR_STATE(unicode).compact = 1;
	KAFUSTR_STATE(unicode).ascii = isAscii;
	KAFUSTR_STATE(unicode).staticallyAllocated = 0;
	if (isAscii) {
		((char*)data)[_size] = 0;
	}
	else if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		((char*)data)[_size] = 0;
		unicode->utf8 = nullptr;
		unicode->utf8Length = 0;
	}
	else {
		unicode->utf8 = nullptr;
		unicode->utf8Length = 0;
		if (kind == KafUStrKind_::KafUStr_2Byte_Kind)
			((KafUCS2*)data)[_size] = 0;
		else
			((KafUCS4*)data)[_size] = 0;
	}

	return obj;
}

static KafIntT uStr_checkModifiable(KafObject* _unicode) { // 1378
	if (!uStr_modifiable(_unicode)) {
		kafErr_setString(_kafExcSystemError_,
			"لا يمكن التعديل على النص المستخدم في الوقت الحالي");
		return -1;
	}
	return 0;
}

static KafIntT copy_characters(KafObject* _to, KafSizeT _toStart, KafObject* _from,
	KafSizeT _fromStart, KafSizeT _howMany, KafIntT _checkMaxChar) { // 1389
	KafIntT fromKind{}, toKind{};
	const void* fromData{};
	void* toData{};

	if (_howMany == 0) return 0;

	fromKind = KAFUSTR_KIND(_from);
	fromData = KAFUSTR_DATA(_from);
	toKind = KAFUSTR_KIND(_to);
	toData = KAFUSTR_DATA(_to);

	if (fromKind == toKind) {
		if (_checkMaxChar
			and !KAFUSTR_IS_ASCII(_from) and KAFUSTR_IS_ASCII(_to)) {
			KafUCS4 max_char;
			max_char = ucs1Lib_findMaxChar((KafUCS1*)fromData, (const KafUCS1*)fromData + _howMany);
			if (max_char >= 128) return -1;
		}
		memcpy((char*)toData + toKind * _toStart,
			(const char*)fromData + fromKind * _fromStart,
			toKind * _howMany);
	}
	else if (fromKind == KafUStrKind_::KafUStr_1Byte_Kind
		and toKind == KafUStrKind_::KafUStr_2Byte_Kind) {
		KAFUSTR_CONVERT_BYTES(
			KafUCS1, KafUCS2,
			KAFUSTR_1BYTE_DATA(_from) + _fromStart,
			KAFUSTR_1BYTE_DATA(_from) + _fromStart + _howMany,
			KAFUSTR_2BYTE_DATA(_to) + _toStart
		);
	}
	else if (fromKind == KafUStrKind_::KafUStr_1Byte_Kind
		and toKind == KafUStrKind_::KafUStr_4Byte_Kind) {
		KAFUSTR_CONVERT_BYTES(
			KafUCS1, KafUCS4,
			KAFUSTR_1BYTE_DATA(_from) + _fromStart,
			KAFUSTR_1BYTE_DATA(_from) + _fromStart + _howMany,
			KAFUSTR_4BYTE_DATA(_to) + _toStart
		);
	}
	else if (fromKind == KafUStrKind_::KafUStr_2Byte_Kind
		and toKind == KafUStrKind_::KafUStr_4Byte_Kind) {
		KAFUSTR_CONVERT_BYTES(
			KafUCS2, KafUCS4,
			KAFUSTR_2BYTE_DATA(_from) + _fromStart,
			KAFUSTR_2BYTE_DATA(_from) + _fromStart + _howMany,
			KAFUSTR_4BYTE_DATA(_to) + _toStart
		);
	}
	else {
		if (!_checkMaxChar) {
			if (fromKind == KafUStrKind_::KafUStr_2Byte_Kind
				and toKind == KafUStrKind_::KafUStr_1Byte_Kind) {
				KAFUSTR_CONVERT_BYTES(
					KafUCS2, KafUCS1,
					KAFUSTR_2BYTE_DATA(_from) + _fromStart,
					KAFUSTR_2BYTE_DATA(_from) + _fromStart + _howMany,
					KAFUSTR_1BYTE_DATA(_to) + _toStart
				);
			}
			else if (fromKind == KafUStrKind_::KafUStr_4Byte_Kind
				and toKind == KafUStrKind_::KafUStr_1Byte_Kind) {
				KAFUSTR_CONVERT_BYTES(
					KafUCS4, KafUCS1,
					KAFUSTR_4BYTE_DATA(_from) + _fromStart,
					KAFUSTR_4BYTE_DATA(_from) + _fromStart + _howMany,
					KAFUSTR_1BYTE_DATA(_to) + _toStart
				);
			}
			else if (fromKind == KafUStrKind_::KafUStr_4Byte_Kind
				and toKind == KafUStrKind_::KafUStr_2Byte_Kind) {
				KAFUSTR_CONVERT_BYTES(
					KafUCS4, KafUCS2,
					KAFUSTR_4BYTE_DATA(_from) + _fromStart,
					KAFUSTR_4BYTE_DATA(_from) + _fromStart + _howMany,
					KAFUSTR_2BYTE_DATA(_to) + _toStart
				);
			}
			else {
				KAF_UNREACHABLE();
			}
		}
		else {
			const KafUCS4 to_maxchar = KAFUSTR_MAX_CHAR_VALUE(_to);
			KafUCS4 ch_{};
			KafSizeT i{};

			for (i = 0; i < _howMany; i++) {
				ch_ = KAFUSTR_READ(fromKind, fromData, _fromStart + i);
				if (ch_ > to_maxchar) return -1;
				KAFUSTR_WRITE(toKind, toData, _toStart + i, ch_);
			}
		}
	}
	return 0;
}

void _kafUStr_fastCopyCharacters(KafObject* _to, KafSizeT _toStart,
	KafObject* _from, KafSizeT _fromStart, KafSizeT _howMany) { // 1529
	(void)copy_characters(_to, _toStart, _from, _fromStart, _howMany, 0);
}

KafSizeT kafUStr_copyCharacters(KafObject* _to, KafSizeT _toStart,
	KafObject* _from, KafSizeT _fromStart, KafSizeT _howMany) { // 1537
	KafIntT err{};

	if (!KAFUSTR_CHECK(_from) or !KAFUSTR_CHECK(_to)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	if ((KafUSizeT)_fromStart > (KafUSizeT)KAFUSTR_GET_LENGTH(_from)) {
		kafErr_setString(_kafExcIndexError_, "مؤشر النص خارج النطاق");
		return -1;
	}
	if ((KafUSizeT)_toStart > (KafUSizeT)KAFUSTR_GET_LENGTH(_to)) {
		kafErr_setString(_kafExcIndexError_, "مؤشر النص خارج النطاق");
		return -1;
	}
	if (_howMany < 0) {
		kafErr_setString(_kafExcSystemError_, "_howMany لا يمكن أن تكون سالبة");
		return -1;
	}
	_howMany = KAF_MIN(KAFUSTR_GET_LENGTH(_from) - _fromStart, _howMany);
	if (_toStart + _howMany > KAFUSTR_GET_LENGTH(_to)) {
		kafErr_format(_kafExcSystemError_,
			"لم يستطع كتابة %zi حرف/احرف في %zi "
			"في نص من %zi حرف/احرف",
			_howMany, _toStart, KAFUSTR_GET_LENGTH(_to));
		return -1;
	}

	if (_howMany == 0)
		return 0;

	if (uStr_checkModifiable(_to))
		return -1;

	err = copy_characters(_to, _toStart, _from, _fromStart, _howMany, 1);
	if (err) {
		//kafErr_format(_kafExcSystemError_,
		//	"لا يمكن نسخ %s حرف/احرف "
		//	"في نص من %s حرف/احرف",
		//	unicode_kindName(_from),
		//	unicode_kindName(_to));
		return -1;
	}
	return _howMany;
}


static KafIntT find_maxCharSurrogates(const wchar_t* _begin, const wchar_t* _end,
	KafUCS4* _maxChar, KafSizeT* _numSurrogates) { // 1593

	const wchar_t* iter{};
	KafUCS4 ch_{};

	*_numSurrogates = 0;
	*_maxChar = 0;

	for (iter = _begin; iter < _end; ) {
	#if SIZEOF_WCHAR_T == 2
		if (kafUnicode_isHighSurrogate(iter[0])
			and (iter + 1) < _end
			and kafUnicode_isLowSurrogate(iter[1])) {
			ch_ = kafUnicode_joinSurrogates(iter[0], iter[1]);
			++(*_numSurrogates);
			iter += 2;
		}
		else
		#endif
		{
			ch_ = *iter;
			iter++;
		}
		if (ch_ > *_maxChar) {
			*_maxChar = ch_;
			if (*_maxChar > MAX_UNICODE) {
				//kafErr_format(_kafExcValueError_,
				//	"character U+%x is not in range [U+0000; U+%x]",
				//	ch, MAX_UNICODE);
				return -1;
			}
		}
	}
	return 0;
}

static void uStr_dealloc(KafObject* _uStr) { // 1633
	if (KAFUSTR_STATE(_uStr).staticallyAllocated) {
		_kaf_setImmortal(_uStr);
		return;
	}
	switch (KAFUSTR_STATE(_uStr).interned) {
	case SSTATE_NOT_INTERNED:
		break;
		//case SSTATE_INTERNED_MORTAL:
		//	KAF_SET_REFCNT(_uStr, 2);
		//	KafInterpreter* interp = _kafInterpreter_get();
		//	KafObject* interned = get_internedDict(interp);
		//	KafObject* popped{};
		//	KafIntT r = kafDict_pop(interned, _uStr, &popped);
		//	if (r == -1) {
		//		//kafErr_writeUnraisable(unicode);
		//		_kaf_setImmortal(_uStr);
		//		KAFUSTR_STATE(_uStr).interned = SSTATE_INTERNED_IMMORTAL;
		//		return;
		//	}
		//	if (r == 0) {
		//		_kaf_setImmortal(_uStr);
		//		return;
		//	}
		//	KAF_SET_REFCNT(_uStr, 0);
		//	break;
	default:
		_kaf_setImmortal(_uStr);
		return;
	}
	if (KAFUSTR_HAS_UTF8_MEMORY(_uStr)) {
		kafMem_objFree(KAFUSTR_UTF8(_uStr));
	}
	if (!KAFUSTR_IS_COMPACT(_uStr) and KAFUSTR_DATA_ANY(_uStr)) {
		kafMem_objFree(KAFUSTR_DATA_ANY(_uStr));
	}

	KAF_TYPE(_uStr)->free(_uStr);
}

static KafIntT uStr_modifiable(KafObject* _unicode) { // 1738
	if (KAF_REFCNT(_unicode) != 1)
		return 0;
	if (kafAtomic_loadSizeRelaxed(&KAFUSTR_HASH(_unicode)) != -1)
		return 0;
	if (KAFUSTR_CHECK_INTERNED(_unicode))
		return 0;
	if (!KAFUSTR_CHECKEXACT(_unicode))
		return 0;
	return 1;
}

static KafIntT uStr_resize(KafObject** _pUStr, KafSizeT _length) { // 1758
	KafObject* uStr{};
	KafSizeT oldLength{};

	uStr = *_pUStr;

	oldLength = KAFUSTR_GET_LENGTH(uStr);
	if (oldLength == _length)
		return 0;

	if (_length == 0) {
		KafObject* empty = uStr_getEmpty();
		KAF_SETREF(*_pUStr, empty);
		return 0;
	}

	if (!uStr_modifiable(uStr)) {
		KafObject* copy = resize_copy(uStr, _length);
		if (copy == nullptr)
			return -1;
		KAF_SETREF(*_pUStr, copy);
		return 0;
	}

	if (KAFUSTR_IS_COMPACT(uStr)) {
		KafObject* newUStr = resize_compact(uStr, _length);
		if (newUStr == nullptr)
			return -1;
		*_pUStr = newUStr;
		return 0;
	}
	return resize_inplace(uStr, _length);
}


static KafObject* get_latin1Char(KafUCS1 _ch) { // 1867
	KafObject* obj = LATIN1(_ch);
	return obj;
}

static KafObject* uStr_char(KafUCS4 _ch) { // 1874
	KafObject* unicode{};

	if (_ch < 256) {
		return get_latin1Char(_ch);
	}

	unicode = kafUStr_new(1, _ch);
	if (unicode == nullptr) return nullptr;

	if (KAFUSTR_KIND(unicode) == KafUStrKind_::KafUStr_2Byte_Kind) {
		KAFUSTR_2BYTE_DATA(unicode)[0] = (KafUCS2)_ch;
	}
	else {
		KAFUSTR_4BYTE_DATA(unicode)[0] = _ch;
	}
	return unicode;
}

static inline void uStrWrite_wideChar(KafIntT _kind, void* _data,
	const wchar_t* _u, KafSizeT _size, KafSizeT _numSurrogates) { // 1901
	switch (_kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		KAFUSTR_CONVERT_BYTES(wchar_t, unsigned char, _u, _u + _size, _data);
		break;

	case KafUStrKind_::KafUStr_2Byte_Kind:
	#if SIZEOF_WCHAR_T == 2
		memcpy(_data, _u, _size * 2);
	#else
		KAFUSTR_CONVERT_BYTES(wchar_t, KafUCS2, _u, _u + _size, _data);
	#endif
		break;

	case KafUStrKind_::KafUStr_4Byte_Kind:
	{
	#if SIZEOF_WCHAR_T == 2
		// Convert a 16-bits wchar_t representation to UCS4, this will decode
		// surrogate pairs.
		const wchar_t* end = _u + _size;
		KafUCS4* ucs4_out = (KafUCS4*)_data;
		for (const wchar_t* iter = _u; iter < end; ) {
			if (kafUnicode_isHighSurrogate(iter[0])
				and (iter + 1) < end
				and kafUnicode_isLowSurrogate(iter[1])) {
				*ucs4_out++ = kafUnicode_joinSurrogates(iter[0], iter[1]);
				iter += 2;
			}
			else {
				*ucs4_out++ = *iter;
				iter++;
			}
		}
	#else
		memcpy(_data, _u, _size * 4);
	#endif
		break;
	}
	default:
		KAF_UNREACHABLE();
	}
}

KafObject* kafUStr_fromWideChar(const wchar_t* _u, KafSizeT _size) { // 1956
	KafObject* unicode{};
	KafUCS4 maxchar = 0;
	KafSizeT num_surrogates{};

	if (_u == nullptr and _size != 0) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}

	if (_size == -1) {
		_size = wcslen(_u);
	}

	/* If the Unicode data is known at construction time, we can apply
	   some optimizations which share commonly used objects. */

	   /* Optimization for empty strings */
	if (_size == 0)
		KAF_RETURN_UNICODE_EMPTY

		if (_size == 1 and (KafUCS4)*_u < 256)
			return get_latin1Char((unsigned char)*_u);

	/* If not empty and not single character, copy the Unicode data
	   into the new object */
	if (find_maxCharSurrogates(_u, _u + _size,
		&maxchar, &num_surrogates) == -1)
		return nullptr;

	unicode = kafUStr_new(_size - num_surrogates, maxchar);
	if (!unicode)
		return nullptr;

	uStrWrite_wideChar(KAFUSTR_KIND(unicode), KAFUSTR_DATA(unicode),
		_u, _size, num_surrogates);

	return uStr_result(unicode);
}


KafIntT kafUStrWriter_writeWideChar(KafUStrWriter* pub_writer,
	const wchar_t* str, KafSizeT size) { // 2015
	KafUStrWriter* writer = (KafUStrWriter*)pub_writer;

	if (size < 0) {
		size = wcslen(str);
	}

	if (size == 0) {
		return 0;
	}

#ifdef HAVE_NON_UNICODE_WCHAR_T_REPRESENTATION
	/* Oracle Solaris uses non-Unicode internal wchar_t form for
	   non-Unicode locales and hence needs conversion to UCS-4 first. */
	if (_kaf_localeUsesNonUnicodeWchar()) {
		wchar_t* converted = _kaf_decodeNonUnicodeWchar(str, size);
		if (!converted) {
			return -1;
		}

		KafIntT res = kafUStrWriter_writeUCS4(pub_writer, converted, size);
		kafMem_dataFree(converted);
		return res;
	}
#endif

	KafUCS4 maxchar = 0;
	KafSizeT num_surrogates{};
	if (find_maxCharSurrogates(str, str + size,
		&maxchar, &num_surrogates) == -1) {
		return -1;
	}

	if (KAFUSTRWRITER_PREPARE(writer, size - num_surrogates, maxchar) < 0) {
		return -1;
	}

	KafIntT kind = writer->kind;
	void* data = (KafUCS1*)writer->data + writer->pos * kind;
	uStrWrite_wideChar(kind, data, str, size, num_surrogates);

	writer->pos += size - num_surrogates;
	return 0;
}


KafObject* kafUStr_fromStringAndSize(const char* _u, KafSizeT _size) { // 2065
	if (_size < 0) {
		kafErr_setString(_kafExcSystemError_,
			"تم تمرير قيمة سالبة لـ kafUStr_fromStringAndSize");
		return nullptr;
	}
	if (_u != nullptr) {
		return kafUStr_decodeUTF8Stateful(_u, _size, nullptr, nullptr);
	}
	if (_size > 0) {
		kafErr_setString(_kafExcSystemError_,
			"تم تمرير نص فارغ مع قيمة موجبة مع عدم لـ kafUStr_fromStringAndSize");
		return nullptr;
	}
	return uStr_getEmpty();
}


KafObject* kafUStr_fromString(const char* u) { // 2084
	KafUSizeT size = strlen(u);
	if (size > KAF_SIZET_MAX) {
		// error
		return nullptr;
	}
	return kafUStr_decodeUTF8Stateful(u, (KafSizeT)size, nullptr, nullptr);
}



KafObject* _kafUStr_fromASCII(const char* _buffer, KafSizeT _size) { // 2179
	const unsigned char* s_ = (const unsigned char*)_buffer;
	KafObject* uStr{};
	if (_size == 1) {
		return get_latin1Char(s_[0]);
	}
	uStr = kafUStr_new(_size, 127);
	if (!uStr)
		return nullptr;
	memcpy(KAFUSTR_1BYTE_DATA(uStr), s_, _size);
	return uStr;
}

static KafObject* _kafUStr_fromUCS1(const KafUCS1* _u, KafSizeT _size) { // 2213
	KafObject* res{};
	unsigned char maxChar{};

	if (_size == 0) {
		KAF_RETURN_UNICODE_EMPTY;
	}
	if (_size == 1) {
		return get_latin1Char(_u[0]);
	}

	maxChar = ucs1Lib_findMaxChar(_u, _u + _size);
	res = kafUStr_new(_size, maxChar);
	if (!res) return nullptr;
	memcpy(KAFUSTR_1BYTE_DATA(res), _u, _size);
	return res;
}


static KafUCS4 kind_maxCharLimit(KafIntT kind) { // 2225
	switch (kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		return 0x80;
	case KafUStrKind_::KafUStr_2Byte_Kind:
		return 0x100;
	case KafUStrKind_::KafUStr_4Byte_Kind:
		return 0x10000;
	default:
		KAF_UNREACHABLE();
	}
}


static KafObject* _kafUStr_fromUCS2(const KafUCS2* _u, KafSizeT _size) { // 2236
	KafObject* res{};
	KafUCS2 maxChar{};

	if (_size == 0) KAF_RETURN_UNICODE_EMPTY;
	if (_size == 1) return uStr_char(_u[0]);

	maxChar = ucs2Lib_findMaxChar(_u, _u + _size);
	res = kafUStr_new(_size, maxChar);
	if (!res)
		return nullptr;
	if (maxChar >= 256) {
		memcpy(KAFUSTR_2BYTE_DATA(res), _u, sizeof(KafUCS2) * _size);
	}
	else {
		KAFUSTR_CONVERT_BYTES(KafUCS2, KafUCS1,
			_u, _u + _size, KAFUSTR_1BYTE_DATA(res));
	}
	return res;
}

static KafObject* _kafUStr_fromUCS4(const KafUCS4* _u, KafSizeT _size) { // 2262
	KafObject* res{};
	KafUCS4 maxChar{};

	if (_size == 0)
		KAF_RETURN_UNICODE_EMPTY;
	if (_size == 1)
		return uStr_char(_u[0]);

	maxChar = ucs4Lib_findMaxChar(_u, _u + _size);
	res = kafUStr_new(_size, maxChar);
	if (!res) return nullptr;
	if (maxChar < 256)
		KAFUSTR_CONVERT_BYTES(KafUCS4, KafUCS1, _u, _u + _size,
			KAFUSTR_1BYTE_DATA(res));
	else if (maxChar < 0x10000)
		KAFUSTR_CONVERT_BYTES(KafUCS4, KafUCS2, _u, _u + _size,
			KAFUSTR_2BYTE_DATA(res));
	else
		memcpy(KAFUSTR_4BYTE_DATA(res), _u, sizeof(KafUCS4) * _size);
	return res;
}

KafObject* kafUStr_fromKindAndData(KafIntT _kind,
	const void* _buffer, KafSizeT _size) { // 2335
	if (_size < 0) {
		kafErr_setString(_kafExcValueError_, "الحجم يجب أن يكون أكبر من او يساوي صفر (موجب)");
		return nullptr;
	}
	switch (_kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		return _kafUStr_fromUCS1((const KafUCS1*)_buffer, _size);
	case KafUStrKind_::KafUStr_2Byte_Kind:
		return _kafUStr_fromUCS2((const KafUCS2*)_buffer, _size);
	case KafUStrKind_::KafUStr_4Byte_Kind:
		return _kafUStr_fromUCS4((const KafUCS4*)_buffer, _size);
	default:
		kafErr_setString(_kafExcSystemError_, "نوع غير صحيح");
		return nullptr;
	}
}

KafUCS4 _kafUStr_findMaxChar(KafObject* _unicode,
	KafSizeT _start, KafSizeT _end) { // 2382
	KafIntT kind{};
	const void* startptr{}, * endptr{};

	if (_start == 0 and _end == KAFUSTR_GET_LENGTH(_unicode))
		return KAFUSTR_MAX_CHAR_VALUE(_unicode);

	if (_start == _end)
		return 127;

	if (KAFUSTR_IS_ASCII(_unicode))
		return 127;

	kind = KAFUSTR_KIND(_unicode);
	startptr = KAFUSTR_DATA(_unicode);
	endptr = (char*)startptr + _end * kind;
	startptr = (char*)startptr + _start * kind;
	switch (kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		return ucs1Lib_findMaxChar((const KafUCS1*)startptr, (const KafUCS1*)endptr);
	case KafUStrKind_::KafUStr_2Byte_Kind:
		return ucs2Lib_findMaxChar((const KafUCS2*)startptr, (const KafUCS2*)endptr);
	case KafUStrKind_::KafUStr_4Byte_Kind:
		return ucs4Lib_findMaxChar((const KafUCS4*)startptr, (const KafUCS4*)endptr);
	default:
		KAF_UNREACHABLE();
	}
}

static void uStr_adjustMaxChar(KafObject** _pUStr) { // 2393
	KafObject* unicode{}, * copy{};
	KafUCS4 maxChar{};
	KafSizeT len{};
	KafIntT kind{};

	unicode = *_pUStr;
	if (KAFUSTR_IS_ASCII(unicode))
		return;

	len = KAFUSTR_GET_LENGTH(unicode);
	kind = KAFUSTR_KIND(unicode);
	if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		const KafUCS1* u = KAFUSTR_1BYTE_DATA(unicode);
		maxChar = ucs1Lib_findMaxChar(u, u + len);
		if (maxChar >= 128)
			return;
	}
	else if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
		const KafUCS2* u = KAFUSTR_2BYTE_DATA(unicode);
		maxChar = ucs2Lib_findMaxChar(u, u + len);
		if (maxChar >= 256)
			return;
	}
	else if (kind == KafUStrKind_::KafUStr_4Byte_Kind) {
		const KafUCS4* u = KAFUSTR_4BYTE_DATA(unicode);
		maxChar = ucs4Lib_findMaxChar(u, u + len);
		if (maxChar >= 0x10000)
			return;
	}
	else KAF_UNREACHABLE();

	copy = kafUStr_new(len, maxChar);
	if (copy != nullptr)
		_kafUStr_fastCopyCharacters(copy, 0, unicode, 0, len);
	KAF_DECREF(unicode);
	*_pUStr = copy;
}

KafObject* _kafUStr_copy(KafObject* _uStr) { // 2436
	KafSizeT length{};
	KafObject* copy{};

	if (!KAFUSTR_CHECK(_uStr)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}

	length = KAFUSTR_GET_LENGTH(_uStr);
	copy = kafUStr_new(length, KAFUSTR_MAX_CHAR_VALUE(_uStr));
	if (!copy)
		return nullptr;

	memcpy(KAFUSTR_DATA(copy), KAFUSTR_DATA(_uStr),
		length * KAFUSTR_KIND(_uStr));
	return copy;
}


static void* uStr_asKind(KafIntT _sKind, void const* _data,
	KafSizeT _len, KafIntT _kind) { // 2463
	void* result{};

	switch (_kind) {
	case KafUStrKind_::KafUStr_2Byte_Kind:
		result = kafMem_dataAlloc(_len * sizeof(KafUCS2)); //* kaf
		if (!result) {
			//return kafErr_noMemory();
			return nullptr; //* kaf
		}
		KAFUSTR_CONVERT_BYTES(
			KafUCS1, KafUCS2,
			(const KafUCS1*)_data,
			((const KafUCS1*)_data) + _len,
			result);
		return result;
	case KafUStrKind_::KafUStr_4Byte_Kind:
		result = kafMem_dataAlloc(_len * sizeof(KafUCS4)); //* kaf
		if (!result) {
			//return kafErr_noMemory();
			return nullptr; //* kaf
		}
		if (_sKind == KafUStrKind_::KafUStr_2Byte_Kind) {
			KAFUSTR_CONVERT_BYTES(
				KafUCS2, KafUCS4,
				(const KafUCS2*)_data,
				((const KafUCS2*)_data) + _len,
				result);
		}
		else {
			KAFUSTR_CONVERT_BYTES(
				KafUCS1, KafUCS4,
				(const KafUCS1*)_data,
				((const KafUCS1*)_data) + _len,
				result);
		}
		return result;
	default:
		KAF_UNREACHABLE();
		return nullptr;
	}
}


#define MAX_INTMAX_CHARS (5 + (sizeof(intmax_t)*8-1) / 3) // 2576

static KafIntT uStr_fromFormatWriteStr(KafUStrWriter* writer, KafObject* str,
	KafSizeT width, KafSizeT precision, KafIntT flags) { // 2605
	KafSizeT length{}, fill{}, arglen{};
	KafUCS4 maxchar{};

	length = KAFUSTR_GET_LENGTH(str);
	if ((precision == -1 or precision >= length)
		and width <= length)
		return _kafUStrWriter_writeStr(writer, str);

	if (precision != -1)
		length = KAF_MIN(precision, length);

	arglen = KAF_MAX(length, width);
	if (KAFUSTR_MAX_CHAR_VALUE(str) > writer->maxChar)
		maxchar = _kafUStr_findMaxChar(str, 0, length);
	else
		maxchar = writer->maxChar;

	if (KAFUSTRWRITER_PREPARE(writer, arglen, maxchar) == -1)
		return -1;

	fill = KAF_MAX(width - length, 0);
	if (fill and !(flags & F_LJUST)) {
		if (kafUStr_fill(writer->buffer, writer->pos, fill, ' ') == -1)
			return -1;
		writer->pos += fill;
	}

	_kafUStr_fastCopyCharacters(writer->buffer, writer->pos,
		str, 0, length);
	writer->pos += length;

	if (fill and (flags & F_LJUST)) {
		if (kafUStr_fill(writer->buffer, writer->pos, fill, ' ') == -1)
			return -1;
		writer->pos += fill;
	}

	return 0;
}




static KafIntT uStr_fromFormatWriteUTF8(KafUStrWriter* writer, const char* str,
	KafSizeT width, KafSizeT precision, KafIntT flags) { // 2622
	/* UTF-8 */
	KafSizeT* pconsumed = nullptr;
	KafSizeT length;
	if (precision == -1) {
		length = strlen(str);
	}
	else {
		length = 0;
		while (length < precision && str[length]) {
			length++;
		}
		if (length == precision) {
			pconsumed = &length;
		}
	}

	if (width < 0) {
		return uStr_decodeUTF8Writer(writer, str, length,
			KafErrorHandler_::Kaf_Error_Replace, "replace", pconsumed);
	}

	KafObject* unicode = kafUStr_decodeUTF8Stateful(str, length,
		"replace", pconsumed);
	if (unicode == nullptr)
		return -1;

	KafIntT res = uStr_fromFormatWriteStr(writer, unicode,
		width, -1, flags);
	KAF_DECREF(unicode);
	return res;
}



static KafIntT uStr_fromFormatWriteWCStr(KafUStrWriter* _writer, const wchar_t* _str,
	KafIntT _width, KafSizeT _precision, KafIntT _flags) { // 2663
	KafSizeT length{};
	if (_precision == -1) {
		length = wcslen(_str);
	}
	else {
		length = 0;
		while (length < _precision and _str[length]) {
			length++;
		}
	}

	if (_width < 0) {
		return kafUStrWriter_writeWideChar((KafUStrWriter*)_writer,
			_str, length);
	}

	KafObject* unicode = kafUStr_fromWideChar(_str, length);
	if (unicode == nullptr)
		return -1;

	KafIntT res = uStr_fromFormatWriteStr(_writer, unicode, _width, -1, _flags);
	KAF_DECREF(unicode);
	return res;
}










// 2692
#define F_LONG 1
#define F_LONGLONG 2
#define F_SIZE 3
#define F_PTRDIFF 4
#define F_INTMAX 5


static const char* uStr_fromFormatArg(KafUStrWriter* _writer,
	const char* _f, va_list* _vargs) { // 2703
	const char* p{};
	KafSizeT len{};
	KafIntT flags = 0;
	KafSizeT width{};
	KafSizeT precision{};

	p = _f;
	_f++;
	if (*_f == '%') {
		if (kafUStrWriter_writeCharInline(_writer, '%') < 0)
			return nullptr;
		_f++;
		return _f;
	}

	while (1) {
		switch (*_f++) {
		case '-': flags |= F_LJUST; continue;
		case '0': flags |= F_ZERO; continue;
		case '#': flags |= F_ALT; continue;
		}
		_f--;
		break;
	}

	width = -1;
	if (*_f == '*') {
		width = va_arg(*_vargs, KafIntT);
		if (width < 0) {
			flags |= F_LJUST;
			width = -width;
		}
		_f++;
	}
	else if (KAF_ISDIGIT((unsigned)*_f)) {
		width = *_f - '0';
		_f++;
		while (KAF_ISDIGIT((unsigned)*_f)) {
			if (width > (KAF_SIZET_MAX - ((KafIntT)*_f - '0')) / 10) {
				kafErr_setString(_kafExcValueError_,
					"العرض كبير جداً");
				return nullptr;
			}
			width = (width * 10) + (*_f - '0');
			_f++;
		}
	}
	precision = -1;
	if (*_f == '.') {
		_f++;
		if (*_f == '*') {
			precision = va_arg(*_vargs, KafIntT);
			if (precision < 0) {
				precision = -2;
			}
			_f++;
		}
		else if (KAF_ISDIGIT((unsigned)*_f)) {
			precision = (*_f - '0');
			_f++;
			while (KAF_ISDIGIT((unsigned)*_f)) {
				if (precision > (KAF_SIZET_MAX - ((int)*_f - '0')) / 10) {
					//kafErr_setString(_kafExcValueError_,
					//	"precision too big");
					return nullptr;
				}
				precision = (precision * 10) + (*_f - '0');
				_f++;
			}
		}
	}

	KafIntT sizemod = 0;
	if (*_f == 'l') {
		if (_f[1] == 'l') {
			sizemod = F_LONGLONG;
			_f += 2;
		}
		else {
			sizemod = F_LONG;
			++_f;
		}
	}
	else if (*_f == 'z') {
		sizemod = F_SIZE;
		++_f;
	}
	else if (*_f == 't') {
		sizemod = F_PTRDIFF;
		++_f;
	}
	else if (*_f == 'j') {
		sizemod = F_INTMAX;
		++_f;
	}
	if (_f[0] != '\0' and _f[1] == '\0')
		_writer->overAllocate = 0;

	switch (*_f) {
	case 'd': case 'i': case 'o': case 'u': case 'x': case 'X':
		break;
	case 'c': case 'p':
		if (sizemod or width >= 0 or precision >= 0) goto invalid_format;
		break;
	case 's':
	case 'V':
		if (sizemod and sizemod != F_LONG) goto invalid_format;
		break;
	default:
		if (sizemod) goto invalid_format;
		break;
	}

	switch (*_f) {
	case 'c':
	{
		KafIntT ordinal = va_arg(*_vargs, KafIntT);
		if (ordinal < 0 or ordinal > MAX_UNICODE) {
			kafErr_setString(_kafExcOverflowError_,
				"معامل محرف ليس في المدى(0x110000)");
			return nullptr;
		}
		if (kafUStrWriter_writeCharInline(_writer, ordinal) < 0)
			return nullptr;
		break;
	}

	case 'd': case 'i':
	case 'o': case 'u': case 'x': case 'X':
	{
		char buffer[MAX_INTMAX_CHARS];

		// Fill buffer using sprinf, with one of many possible format
		// strings, like "%llX" for `long long` in hexadecimal.
		// The type/size is in `sizemod`; the format is in `*f`.

		// Use macros with nested switches to keep the sprintf format strings
		// as compile-time literals, avoiding warnings and maybe allowing
		// optimizations.

		// `SPRINT` macro does one sprintf
		// Example usage: SPRINT("l", "X", unsigned long) expands to
		// sprintf(buffer, "%" "l" "X", va_arg(*vargs, unsigned long))
	#define SPRINT(SIZE_SPEC, FMT_CHAR, TYPE) \
            sprintf(buffer, "%" SIZE_SPEC FMT_CHAR, va_arg(*_vargs, TYPE))

		// One inner switch to handle all format variants
	#define DO_SPRINTS(SIZE_SPEC, SIGNED_TYPE, UNSIGNED_TYPE)             \
            switch (*_f) {                                                     \
                case 'o': len = SPRINT(SIZE_SPEC, "o", UNSIGNED_TYPE); break; \
                case 'u': len = SPRINT(SIZE_SPEC, "u", UNSIGNED_TYPE); break; \
                case 'x': len = SPRINT(SIZE_SPEC, "x", UNSIGNED_TYPE); break; \
                case 'X': len = SPRINT(SIZE_SPEC, "X", UNSIGNED_TYPE); break; \
                default:  len = SPRINT(SIZE_SPEC, "d", SIGNED_TYPE); break;   \
		}
		switch (sizemod) {
		case F_LONG:     DO_SPRINTS("l", long, unsigned long); break;
		case F_LONGLONG: DO_SPRINTS("ll", long long, unsigned long long); break;
		case F_SIZE:     DO_SPRINTS("z", KafSizeT, KafUSizeT); break;
		case F_PTRDIFF:  DO_SPRINTS("t", ptrdiff_t, ptrdiff_t); break;
		case F_INTMAX:   DO_SPRINTS("j", intmax_t, uintmax_t); break;
		default:         DO_SPRINTS("", KafIntT, KafUIntT); break;
		}
	#undef SPRINT
	#undef DO_SPRINTS

		KafIntT sign = (buffer[0] == '-');
		len -= sign;

		precision = KAF_MAX(precision, len);
		width = KAF_MAX(width, precision + sign);
		if ((flags & F_ZERO) and !(flags & F_LJUST)) {
			precision = width - sign;
		}

		KafSizeT spacepad = KAF_MAX(width - precision - sign, 0);
		KafSizeT zeropad = KAF_MAX(precision - len, 0);

		if (KAFUSTRWRITER_PREPARE(_writer, width, 127) == -1)
			return nullptr;

		if (spacepad and !(flags & F_LJUST)) {
			if (kafUStr_fill(_writer->buffer, _writer->pos, spacepad, ' ') == -1)
				return nullptr;
			_writer->pos += spacepad;
		}

		if (sign) {
			if (kafUStrWriter_writeChar(_writer, '-') == -1)
				return nullptr;
		}

		if (zeropad) {
			if (kafUStr_fill(_writer->buffer, _writer->pos, zeropad, '0') == -1)
				return nullptr;
			_writer->pos += zeropad;
		}

		if (kafUStrWriter_writeASCIIString(_writer, &buffer[sign], len) < 0)
			return nullptr;

		if (spacepad and (flags & F_LJUST)) {
			if (kafUStr_fill(_writer->buffer, _writer->pos, spacepad, ' ') == -1)
				return nullptr;
			_writer->pos += spacepad;
		}
		break;
	}

	case 'p':
	{
		char number[MAX_INTMAX_CHARS]{};

		len = sprintf(number, "%p", va_arg(*_vargs, void*));

		/* %p is ill-defined:  ensure leading 0x. */
		if (number[1] == 'X')
			number[1] = 'x';
		else if (number[1] != 'x') {
			memmove(number + 2, number,
				strlen(number) + 1);
			number[0] = '0';
			number[1] = 'x';
			len += 2;
		}

		if (kafUStrWriter_writeASCIIString(_writer, number, len) < 0)
			return nullptr;
		break;
	}

	case 's':
	{
		if (sizemod) {
			const wchar_t* s = va_arg(*_vargs, const wchar_t*);
			if (uStr_fromFormatWriteWCStr(_writer, s, width, precision, flags) < 0)
				return nullptr;
		}
		else {
			/* UTF-8 */
			const char* s = va_arg(*_vargs, const char*);
			if (uStr_fromFormatWriteUTF8(_writer, s, width, precision, flags) < 0)
				return nullptr;
		}
		break;
	}

	case 'U':
	{
		KafObject* obj = va_arg(*_vargs, KafObject*);

		if (uStr_fromFormatWriteStr(_writer, obj, width, precision, flags) == -1)
			return nullptr;
		break;
	}

	case 'V':
	{
		KafObject* obj = va_arg(*_vargs, KafObject*);
		const char* str{};
		const wchar_t* wstr{};
		if (sizemod) {
			wstr = va_arg(*_vargs, const wchar_t*);
		}
		else {
			str = va_arg(*_vargs, const char*);
		}
		if (obj) {
			if (uStr_fromFormatWriteStr(_writer, obj, width, precision, flags) == -1)
				return nullptr;
		}
		else if (sizemod) {
			if (uStr_fromFormatWriteWCStr(_writer, wstr, width, precision, flags) < 0)
				return nullptr;
		}
		else {
			if (uStr_fromFormatWriteUTF8(_writer, str, width, precision, flags) < 0)
				return nullptr;
		}
		break;
	}

	case 'S':
	{
		KafObject* obj = va_arg(*_vargs, KafObject*);
		KafObject* str;
		str = kafObject_str(obj);
		if (!str)
			return nullptr;
		if (uStr_fromFormatWriteStr(_writer, str, width, precision, flags) == -1) {
			KAF_DECREF(str);
			return nullptr;
		}
		KAF_DECREF(str);
		break;
	}

	case 'R':
	{
		KafObject* obj = va_arg(*_vargs, KafObject*);
		KafObject* repr;
		repr = kafObject_repr(obj);
		if (!repr)
			return nullptr;
		if (uStr_fromFormatWriteStr(_writer, repr, width, precision, flags) == -1) {
			KAF_DECREF(repr);
			return nullptr;
		}
		KAF_DECREF(repr);
		break;
	}

	//case 'A':
	//{
	//	KafObject* obj = va_arg(*_vargs, KafObject*);
	//	KafObject* ascii;
	//	ascii = kafObject_ascii(obj);
	//	if (!ascii)
	//		return nullptr;
	//	if (unicode_fromFormatWriteStr(_writer, ascii, width, precision, flags) == -1) {
	//		KAF_DECREF(ascii);
	//		return nullptr;
	//	}
	//	KAF_DECREF(ascii);
	//	break;
	//}

	//case 'T':
	//{
	//	KafObject* obj = va_arg(*_vargs, KafObject*);
	//	KafTypeObject* type = (KafTypeObject*)KAF_NEWREF(KAF_TYPE(obj));

	//	KafObject* type_name{};
	//	if (flags & F_ALT) {
	//		type_name = _kafType_getFullyQualifiedName(type, ':');
	//	}
	//	else {
	//		type_name = kafType_getFullyQualifiedName(type);
	//	}
	//	KAF_DECREF(type);
	//	if (!type_name) {
	//		return nullptr;
	//	}

	//	if (unicode_fromFormatWriteStr(_writer, type_name,
	//		width, precision, flags) == -1) {
	//		KAF_DECREF(type_name);
	//		return nullptr;
	//	}
	//	KAF_DECREF(type_name);
	//	break;
	//}

	//case 'N':
	//{
	//	KafObject* typeRaw = va_arg(*_vargs, KafObject*);

	//	if (!KAFTYPE_CHECK(typeRaw)) {
	//		//kafErr_setString(_kafExcTypeError_, "%N argument must be a type");
	//		return nullptr;
	//	}
	//	KafTypeObject* type = (KafTypeObject*)typeRaw;

	//	KafObject* typeName{};
	//	if (flags & F_ALT) {
	//		typeName = _kafType_getFullyQualifiedName(type, ':');
	//	}
	//	else {
	//		typeName = kafType_getFullyQualifiedName(type);
	//	}
	//	if (!typeName) {
	//		return nullptr;
	//	}
	//	if (uStr_fromFormatWriteStr(_writer, typeName,
	//		width, precision, flags) == -1) {
	//		KAF_DECREF(typeName);
	//		return nullptr;
	//	}
	//	KAF_DECREF(typeName);
	//	break;
	//}
	
	default:
invalid_format:
		kafErr_format(_kafExcSystemError_, "تنسيق نصي غير صحيح: %s", p);
		return nullptr;
	}

	_f++;
	return _f;
}



static KafIntT uStr_fromFormat(KafUStrWriter* _writer,
	const char* _format, va_list _vargs) { // 3121
	KafSizeT len = strlen(_format);
	_writer->minLength += len + 100;
	_writer->overAllocate = 1;

	va_list vargs2{};
	va_copy(vargs2, _vargs);

	//KafIntT isAscii = (ucs1Lib_findMaxChar((KafUCS1*)_format, (KafUCS1*)_format + len) < 128);
	//if (!isAscii) {
	//	//KafSizeT i{};
	//	//for (i = 0; i < len and (unsigned char)_format[i] <= 127; i++);
	//	//kafErr_format(_kafExcValueError_,
	//	//	"kafUStr_fromFormatV() expects an ASCII-encoded format "
	//	//	"string, got a non-ASCII byte: 0x%02x",
	//	//	(unsigned char)_format[i]);
	//	//goto fail;
	//}

	for (const char* f = _format; *f; ) {
		if (*f == '%') {
			f = uStr_fromFormatArg(_writer, f, &vargs2);
			if (f == nullptr)
				goto fail;
		}
		else {
			const char* p = strchr(f, '%');
			if (p != nullptr) {
				len = p - f;
			}
			else {
				len = strlen(f);
				_writer->overAllocate = 0;
			}

			//if (kafUStrWriter_writeASCIIString(_writer, f, len) < 0) {
			if (kafUStrWriter_writeString(_writer, f, len) < 0) { //* kaf
				goto fail;
			}
			f += len;
		}
	}
	va_end(vargs2);
	return 0;

fail:
	va_end(vargs2);
	return -1;
}


KafObject* kafUStr_fromFormatV(const char* _format, va_list _vargs) { // 3194
	KafUStrWriter writer{};
	_kafUStrWriter_init(&writer);

	if (uStr_fromFormat(&writer, _format, _vargs) < 0) {
		_kafUStrWriter_dealloc(&writer);
		return nullptr;
	}
	return _kafUStrWriter_finish(&writer);
}

KafObject* kafUStr_fromFormat(const char* _format, ...) { // 3188
	KafObject* ret{};
	va_list vargs{};

	va_start(vargs, _format);
	ret = kafUStr_fromFormatV(_format, vargs);
	va_end(vargs);
	return ret;
}

static KafSizeT uStr_getWideCharSize(KafObject* _uStr) { // 3218
	KafSizeT res_{};
	res_ = KAFUSTR_LENGTH(_uStr);
#if SIZEOF_WCHAR_T == 2
	if (KAFUSTR_KIND(_uStr) == KafUStrKind_::KafUStr_4Byte_Kind) {
		const KafUCS4* s_ = KAFUSTR_4BYTE_DATA(_uStr);
		const KafUCS4* end_ = s_ + res_;
		for (; s_ < end_; ++s_) {
			if (*s_ > 0xFFFF) {
				++res_;
			}
		}
	}
#endif
	return res_;
}

static void uStr_copyAsWideChar(KafObject* _uStr, wchar_t* _w, KafSizeT _size) { // 3241

	if (KAFUSTR_KIND(_uStr) == sizeof(wchar_t)) {
		memcpy(_w, KAFUSTR_DATA(_uStr), _size * sizeof(wchar_t));
		return;
	}

	if (KAFUSTR_KIND(_uStr) == KafUStrKind_::KafUStr_1Byte_Kind) {
		const KafUCS1* s_ = KAFUSTR_1BYTE_DATA(_uStr);
		for (; _size--; ++s_, ++_w) {
			*_w = *s_;
		}
	}
	else {
	#if SIZEOF_WCHAR_T == 4
		const KafUCS2* s_ = KAFUSTR_2BYTE_DATA(_uStr);
		for (; _size--; ++s_, ++_w) {
			*_w = *s_;
		}
	#else
		const KafUCS4* s_ = KAFUSTR_4BYTE_DATA(_uStr);
		for (; _size--; ++s_, ++_w) {
			KafUCS4 ch_ = *s_;
			if (ch_ > 0xFFFF) {
				*_w++ = kafUnicode_highSurrogate(ch_);
				if (!_size--)
					break;
				*_w = kafUnicode_lowSurrogate(ch_);
			}
			else {
				*_w = ch_;
			}
		}
	#endif
	}
}

KafSizeT kafUStr_asWideChar(KafObject* _uStr, wchar_t* _w, KafSizeT _size) { // 3296
	KafSizeT res_{};

	if (_uStr == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	if (!KAFUSTR_CHECK(_uStr)) {
		//kafErr_badArgument();
		return -1;
	}

	res_ = uStr_getWideCharSize(_uStr);
	if (_w == nullptr) {
		return res_ + 1;
	}

	if (_size > res_) {
		_size = res_ + 1;
	}
	else {
		res_ = _size;
	}
	uStr_copyAsWideChar(_uStr, _w, _size);

#ifdef HAVE_NON_UNICODE_WCHAR_T_REPRESENTATION
	if (kaf_localeUsesNonUnicodeWchar()) {
		if (kaf_encodeNonUnicodeWcharInPlace(_w, _size) < 0) {
			return -1;
		}
	}
#endif

	return res_;
}


wchar_t* kafUStr_asWideCharString(KafObject* _uStr, KafSizeT* _size) { // 3337
	wchar_t* buffer{};
	KafSizeT buflen{};

	if (_uStr == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	if (!KAFUSTR_CHECK(_uStr)) {
		//kafErr_badArgument();
		return nullptr;
	}

	buflen = uStr_getWideCharSize(_uStr);
	buffer = (wchar_t*)kafMem_dataAlloc((buflen + 1) * sizeof(wchar_t)); // KAFMEM_NEW
	if (buffer == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	uStr_copyAsWideChar(_uStr, buffer, buflen + 1);

	if (_size != nullptr) {
		*_size = buflen;
	}
	else if (wcslen(buffer) != (KafUSizeT)buflen) {
		kafMem_dataFree(buffer);
		kafErr_setString(_kafExcValueError_,
			"يحتوي حرف فارغ");
		return nullptr;
	}
	return buffer;
}

KafObject* kafUStr_fromOrdinal(KafIntT _ordinal) { // 3434
	if (_ordinal < 0 or _ordinal > MAX_UNICODE) {
		kafErr_setString(_kafExcValueError_,
			"معامل chr() ليس في مدى(0x110000)");
		return nullptr;
	}

	return uStr_char((KafUCS4)_ordinal);
}

KafObject* kafUStr_fromObject(KafObject* _obj) { // 3446
	if (KAFUSTR_CHECKEXACT(_obj)) {
		return KAF_NEWREF(_obj);
	}
	if (KAFUSTR_CHECK(_obj)) {
		/* For a Unicode subtype that's not a Unicode object,
		   return a true Unicode object with the same data. */
		return _kafUStr_copy(_obj);
	}
	//kafErr_format(_kafExcTypeError_,
		//"Can't convert '%.100s' object to str implicitly",
		//KAF_TYPE(obj)->name);
	return nullptr;
}

KafObject* kafUStr_fromEncodedObject(KafObject* _obj,
	const char* _encoding, const char* _errors) { // 3483
	KafBuffer buffer{};
	KafObject* v{};

	if (_obj == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}

	/* Decoding bytes objects is the most common case and should be fast */
	if (KAFBYTES_CHECK(_obj)) {
		if (KAFBYTES_GET_SIZE(_obj) == 0) {
			//if (uStr_checkEncodingErrors(_encoding, _errors) < 0) {
			//	return nullptr;
			//}
			KAF_RETURN_UNICODE_EMPTY;
		}
		return kafUStr_decode(
			KAFBYTES_AS_STRING(_obj), KAFBYTES_GET_SIZE(_obj),
			_encoding, _errors);
	}

	if (KAFUSTR_CHECK(_obj)) {
		kafErr_setString(_kafExcTypeError_,
			"فك ترميز النص غير مدعوم");
		return nullptr;
	}

	if (kafObject_getBuffer(_obj, &buffer, KAFBUF_SIMPLE) < 0) {
		kafErr_format(_kafExcTypeError_,
			"فك الترميز إلى نص: يحتاج إلى كائن نوع ثمانيات, %.80s ولكن الممرر",
			KAF_TYPE(_obj)->name);
		return nullptr;
	}

	if (buffer.len == 0) {
		kafBuffer_release(&buffer);
		//if (uStr_checkEncodingErrors(_encoding, _errors) < 0) {
		//	return nullptr;
		//}
		KAF_RETURN_UNICODE_EMPTY;
	}

	v = kafUStr_decode((char*)buffer.buf, buffer.len, _encoding, _errors);
	kafBuffer_release(&buffer);
	return v;
}

KafIntT _kaf_normalizeEncoding(const char* encoding,
	char* lower, KafUSizeT lower_len) { // 3520 //* kaf
	const char* e{};
	char* l{};
	char* l_end{};
	int punct{};

	e = encoding;
	l = lower;
	l_end = &lower[lower_len - 1];
	punct = 0;
	while (1) {
		char c = *e;
		if (c == 0) {
			break;
		}

		if (KAF_ISALNUM(c) or IS_ARABIC_CHAR((unsigned char)c) or c == '.') { //* kaf
			if (punct and l != lower) {
				if (l == l_end) {
					return 0;
				}
				*l++ = '_';
			}
			punct = 0;

			if (l == l_end) {
				return 0;
			}
			*l++ = KAF_TOLOWER(c);
		}
		else {
			punct = 1;
		}

		e++;
	}
	*l = '\0';
	return 1;
}


KafObject* kafUStr_decode(const char* s, KafSizeT size,
	const char* encoding, const char* errors) { // 3566
	KafObject* buffer = nullptr, * unicode{};
	KafBuffer info{};
	char buflower[22]{};

	//if (uStr_checkEncodingErrors(encoding, errors) < 0) {
	//	return nullptr;
	//}

	if (size == 0) {
		KAF_RETURN_UNICODE_EMPTY;
	}

	if (encoding == nullptr) {
		return kafUStr_decodeUTF8Stateful(s, size, errors, nullptr);
	}

	/* Shortcuts for common default encodings */
	if (_kaf_normalizeEncoding(encoding, buflower, sizeof(buflower))) {
		char* lower = buflower;

		/* Fast paths */
		if (lower[0] == 'u' and lower[1] == 't' and lower[2] == 'f') {
			lower += 3;
			if (*lower == '_') {
				/* Match "utf8" and "utf_8" */
				lower++;
			}

			if (lower[0] == '8' && lower[1] == 0) {
				return kafUStr_decodeUTF8Stateful(s, size, errors, nullptr);
			}
			else if (lower[0] == '1' and lower[1] == '6' and lower[2] == 0) {
				return kafUStr_decodeUTF16(s, size, errors, 0);
			}
			else if (lower[0] == '3' and lower[1] == '2' and lower[2] == 0) {
				return kafUStr_decodeUTF32(s, size, errors, 0);
			}
		}
		else {
			if (strcmp(lower, "ascii") == 0
				or strcmp(lower, "us_ascii") == 0) {
				return kafUStr_decodeASCII(s, size, errors);
			}
		#ifdef _WINDOWS
			else if (strcmp(lower, "mbcs") == 0) {
				//return kafUStr_decodeMBCS(s, size, errors);
			}
		#endif
			else if (strcmp(lower, "latin1") == 0
				or strcmp(lower, "latin_1") == 0
				or strcmp(lower, "iso_8859_1") == 0
				or strcmp(lower, "iso8859_1") == 0) {
				//return kafUStr_decodeLatin1(s, size, errors);
			}
		}
	}

	/* Decode via the codec registry */
	buffer = nullptr;
	//if (kafBuffer_fillInfo(&info, nullptr, (void*)s, size, 1, KAFBUF_FULL_RO) < 0)
	//	goto onError;
	//buffer = kafMemoryView_fromBuffer(&info);
	//if (buffer == nullptr)
	//	goto onError;
	unicode = _kafCodec_decodeText(buffer, encoding, errors);
	if (unicode == nullptr)
		goto onError;
	if (!KAFUSTR_CHECK(unicode)) {
		//kafErr_format(_kafExcTypeError_,
		//	"'%.400s' decoder returned '%.400s' instead of 'str'; "
		//	"use codecs.decode() to decode to arbitrary types",
		//	encoding, KAF_TYPE(unicode)->name);
		KAF_DECREF(unicode);
		goto onError;
	}
	// KAF_DECREF(buffer);
	return uStr_result(unicode);

onError:
	KAF_XDECREF(buffer);
	return nullptr;
}


static KafObject* uStr_encodeLocale(KafObject* _uStr,
	KafErrorHandler_ _errorHandler, KafIntT _currentLocale) { // 3749
	KafSizeT wlen{};
	wchar_t* wstr = kafUStr_asWideCharString(_uStr, &wlen);
	if (wstr == nullptr) {
		return nullptr;
	}

	if ((KafUSizeT)wlen != wcslen(wstr)) {
		//kafErr_setString(_kafExcValueError_, "embedded null character");
		kafMem_dataFree(wstr);
		return nullptr;
	}

	char* str{};
	KafUSizeT error_pos{};
	const char* reason{};
	KafIntT res = _kaf_encodeLocaleEx(wstr, &str, &error_pos, &reason,
		_currentLocale, _errorHandler);
	kafMem_dataFree(wstr);

	if (res != 0) {
		if (res == -2) {
			//KafObject* exc{};
			//exc = kafObject_callFunction(_kafExcUStrEncodeError_, "sOnns",
			//	"locale", unicode,
			//	(KafSizeT)error_pos,
			//	(KafSizeT)(error_pos + 1),
			//	reason);
			//if (exc != nullptr) {
			//	kafCodec_strictErrors(exc);
			//	KAF_DECREF(exc);
			//}
		}
		else if (res == -3) {
			//kafErr_setString(_kafExcValueError_, "unsupported error handler");
		}
		else {
			//kafErr_noMemory();
		}
		return nullptr;
	}

	KafObject* bytes = kafBytes_fromString(str);
	kafMem_dataFree(str); //* kaf
	return bytes;
}


KafObject* kafUStr_encodeFSDefault(KafObject* _uStr) { // 3806
	KafInterpreter* interp = _kafInterpreter_get();


	const KafConfig* config = _kafInterpreterState_getConfig(interp);
	//const wchar_t* fileSystemErrors = config->fileSystemErrors;
	const wchar_t* fileSystemErrors = nullptr;
	KafErrorHandler_ errors = get_errorHandlerWide(fileSystemErrors);
	return uStr_encodeLocale(_uStr, errors, 0);
}


KafObject* kafUStr_asEncodedString(KafObject* unicode,
	const char* encoding, const char* errors) { // 3840
	KafObject* v{};
	char buflower[22]{};

	if (!KAFUSTR_CHECK(unicode)) {
		//kafErr_badArgument();
		return nullptr;
	}

	//if (uStr_checkEncodingErrors(encoding, errors) < 0) {
	//	return nullptr;
	//}

	if (encoding == nullptr) {
		return _kafUStr_asUTF8String(unicode, errors);
	}

	/* Shortcuts for common default encodings */
	if (_kaf_normalizeEncoding(encoding, buflower, sizeof(buflower))) {
		char* lower = buflower;

		/* Fast paths */
		if (lower[0] == 'u' and lower[1] == 't' and lower[2] == 'f') {
			lower += 3;
			if (*lower == '_') {
				/* Match "utf8" and "utf_8" */
				lower++;
			}

			if (lower[0] == '8' and lower[1] == 0) {
				return _kafUStr_asUTF8String(unicode, errors);
			}
			else if (lower[0] == '1' and lower[1] == '6' and lower[2] == 0) {
				return _kafUStr_encodeUTF16(unicode, errors, 0);
			}
			else if (lower[0] == '3' and lower[1] == '2' and lower[2] == 0) {
				return _kafUStr_encodeUTF32(unicode, errors, 0);
			}
		}
		else {
			if (strcmp(lower, "ascii") == 0
				or strcmp(lower, "us_ascii") == 0
				or strcmp(lower, "ترميز_بدائي") == 0) {
				return _kafUStr_asASCIIString(unicode, errors);
			}
		#ifdef _WINDOWS
			else if (strcmp(lower, "mbcs") == 0) {
				return kafUStr_encodeCodePage(CP_ACP, unicode, errors);
			}
		#endif
			else if (strcmp(lower, "latin1") == 0 or
				strcmp(lower, "latin_1") == 0 or
				strcmp(lower, "iso_8859_1") == 0 or
				strcmp(lower, "iso8859_1") == 0) {
				return _kafUStr_asLatin1String(unicode, errors);
			}
		}
	}

	/* Encode via the codec registry */
	v = _kafCodec_encodeText(unicode, encoding, errors);
	if (v == nullptr)
		return nullptr;

	/* The normal path */
	if (KAFBYTES_CHECK(v))
		return v;

	/* If the codec returns a buffer, raise a warning and convert to bytes */
	if (KAFBYTEARRAY_CHECK(v)) {
		KafIntT error{};
		KafObject* b{};

		//error = kafErr_warnFormat(_kafExcRuntimeWarning_, 1,
		//	"encoder %s returned bytearray instead of bytes; "
		//	"use codecs.encode() to encode to arbitrary types",
		//	encoding);
		if (error) {
			KAF_DECREF(v);
			return nullptr;
		}

		b = kafBytes_fromStringAndSize(KAFBYTEARRAY_AS_STRING(v),
			KAFBYTEARRAY_GET_SIZE(v));
		KAF_DECREF(v);
		return b;
	}

	kafErr_format(_kafExcTypeError_,
		"المرمز '%.400s' ارجع '%.400s' بدل من 'ثمانيات'; "
		"استخدم الترميزات.ترميز() للترميز إلى انواع مختلفة",
		encoding,
		KAF_TYPE(v)->name);
	KAF_DECREF(v);
	return nullptr;
}


static KafObject* uStr_decodeLocale(const char* _str, KafSizeT _len,
	KafErrorHandler_ _errors, KafIntT _currentLocale) { // 3998
	if (_str[_len] != '\0' or (KafUSizeT)_len != strlen(_str)) {
		kafErr_setString(_kafExcValueError_, "يحتوي على ثمانية فارغة");
		return nullptr;
	}

	wchar_t* wstr{};
	KafUSizeT wlen{};
	const char* reason{};
	KafIntT res = kaf_decodeLocaleEx(_str, &wstr, &wlen, &reason,
		_currentLocale, _errors);
	if (res != 0) {
		if (res == -2) {
			KafObject* exc{};
			//exc = kafObject_callFunction(_kafExcUStrDecodeError_, "sy#nns",
			//	"locale", str, len,
			//	(KafSizeT)wlen,
			//	(KafSizeT)(wlen + 1),
			//	reason);
			if (exc != nullptr) {
				//kafCodec_strictErrors(exc);
				KAF_DECREF(exc);
			}
		}
		else if (res == -3) {
			kafErr_setString(_kafExcValueError_, "معالج خطأ غير مدعوم");
		}
		else {
			//kafErr_noMemory();
		}
		return nullptr;
	}

	KafObject* unicode = kafUStr_fromWideChar(wstr, wlen);
	kafMem_dataFree(wstr);
	return unicode;
}


KafObject* kafUStr_decodeFSDefault(const char* _s) { // 4029
	KafSizeT size = (KafSizeT)strlen(_s);
	return kafUStr_decodeFSDefaultAndSize(_s, size);
}



KafObject* kafUStr_decodeLocale(const char* _str, const char* _errors) { // 4047
	KafSizeT size = (KafSizeT)strlen(_str);
	KafErrorHandler_ error_handler = kaf_getErrorHandler(_errors);
	return uStr_decodeLocale(_str, size, error_handler, 1);
}


KafObject* kafUStr_decodeFSDefaultAndSize(const char* s, KafSizeT size) { // 4062
	KafInterpreter* interp = _kafInterpreter_get();
	KafUnicodeFSCodec* fs_codec = &interp->unicode.fsCodec;
	if (fs_codec->utf8) {
		return unicode_decodeUTF8(s, size,
			fs_codec->errorHandler,
			fs_codec->errors,
			nullptr);
	}
#ifndef KAF_FORCE_UTF8_FS_ENCODING
	else if (fs_codec->encoding) {
		return kafUStr_decode(s, size,
			fs_codec->encoding,
			fs_codec->errors);
	}
#endif
	else {
		const KafConfig* config = _kafInterpreterState_getConfig(interp);
		const wchar_t* filesystem_errors = config->fileSystemErrors;
		KafErrorHandler_ errors = get_errorHandlerWide(filesystem_errors);
	#ifdef KAF_FORCE_UTF8_FS_ENCODING
		return unicode_decodeUTF8(s, size, errors, nullptr, nullptr);
	#else
		return uStr_decodeLocale(s, size, errors, 0);
	#endif
	}
}



KafIntT kafUStr_fsConverter(KafObject* _arg, void* _addr) { // 4079
	KafObject* path = nullptr;
	KafObject* output = nullptr;
	KafSizeT size{};
	const char* data{};
	if (_arg == nullptr) {
		KAF_DECREF(*(KafObject**)_addr);
		*(KafObject**)_addr = nullptr;
		return 1;
	}
	//path = kafOS_fsPath(_arg);
	//if (path == nullptr) {
	//	return 0;
	//}
	//if (KAFBYTES_CHECK(path)) {
	//	output = path;
	//}
	//else {  // kafOS_fsPath() guarantees its returned value is bytes or str.
		//output = kafUStr_encodeFSDefault(path);
	output = kafUStr_encodeFSDefault(_arg);
	//KAF_DECREF(path);
	if (!output) {
		return 0;
	}
	//}

	size = KAFBYTES_GET_SIZE(output);
	data = KAFBYTES_AS_STRING(output);
	if ((KafUSizeT)size != strlen(data)) {
		//kafErr_setString(_kafExcValueError_, "embedded null byte");
		KAF_DECREF(output);
		return 0;
	}
	*(KafObject**)_addr = output;
	return KAF_CLEANUP_SUPPORTED;
}


KafIntT kafUStr_fsDecoder(KafObject* _arg, void* _addr) { // 4138
	if (_arg == nullptr) {
		KAF_DECREF(*(KafObject**)_addr);
		*(KafObject**)_addr = nullptr;
		return 1;
	}

	KafObject* path = kafOS_fsPath(_arg);
	if (path == nullptr) {
		return 0;
	}

	KafObject* output = nullptr;
	if (KAFUSTR_CHECK(path)) {
		output = path;
	}
	else if (KAFBYTES_CHECK(path)) {
		output = kafUStr_decodeFSDefaultAndSize(KAFBYTES_AS_STRING(path),
			KAFBYTES_GET_SIZE(path));
		KAF_DECREF(path);
		if (!output) {
			return 0;
		}
	}
	else {
		//kafErr_format(_kafExcTypeError_,
		//	"path should be string, bytes, or os.PathLike, not %.200s",
		//	KAF_TYPE(_arg)->name);
		KAF_DECREF(path);
		return 0;
	}

	if (find_char(KAFUSTR_DATA(output), KAFUSTR_KIND(output),
		KAFUSTR_GET_LENGTH(output), 0, 1) >= 0) {
		kafErr_setString(_kafExcValueError_, "embedded null character");
		KAF_DECREF(output);
		return 0;
	}
	*(KafObject**)_addr = output;
	return KAF_CLEANUP_SUPPORTED;
}


static KafIntT uStr_fillUTF8(KafObject*); // 4164

const char* kafUStr_asUTF8AndSize(KafObject* _uStr, KafSizeT* _pSize) { // 4167
	if (!KAFUSTR_CHECK(_uStr)) {
		//kafErr_badArgument();
		if (_pSize) {
			*_pSize = -1;
		}
		return nullptr;
	}

	if (KAFUSTR_UTF8(_uStr) == nullptr) {
		if (uStr_fillUTF8(_uStr) == -1) {
			if (_pSize) {
				*_pSize = -1;
			}
			return nullptr;
		}
	}

	if (_pSize) {
		*_pSize = KAFUSTR_UTF8_LENGTH(_uStr);
	}
	return KAFUSTR_UTF8(_uStr);
}

const char* kafUStr_asUTF8(KafObject* _uStr) { // 4193
	return kafUStr_asUTF8AndSize(_uStr, nullptr);
}


const char* _kafUStr_asUTF8NoNUL(KafObject* _unicode) { // 4217
	KafSizeT size{};
	const char* s = kafUStr_asUTF8AndSize(_unicode, &size);
	if (s and strlen(s) != (KafUSizeT)size) {
		kafErr_setString(_kafExcValueError_, "embedded null character");
		return nullptr;
	}
	return s;
}


const char* kafUStr_getDefaultEncoding(void) { // 4277
	return "utf-8";
}


static KafIntT uStrDecode_callErrorHandlerWriter(
	const char* _errors, KafObject** _errorHandler,
	const char* _encoding, const char* _reason,
	const char** _input, const char** _inend, KafSizeT* _startinpos,
	KafSizeT* _endinpos, KafObject** _exceptionObject, const char** _inptr,
	KafUStrWriter* _writer) { // 4455
	static const char* argparse = "Un;decoding error handler must return (str, KafIntT) tuple";

	KafObject* resTuple = nullptr;
	KafObject* repUnicode = nullptr;
	KafSizeT inSize{};
	KafSizeT newPos{};
	KafSizeT replen{};
	KafSizeT remain{};
	KafObject* inputObj = nullptr;
	KafIntT needToGrow = 0;
	const char* newInptr{};

	if (*_errorHandler == nullptr) {
		//*_errorHandler = kafCodec_lookupError(_errors); //* todo
		if (*_errorHandler == nullptr)
			goto onError;
	}

	//make_decodeException(_exceptionObject, _encoding, *_input,
	//	*_inend - *_input, *_startinpos, *_endinpos, _reason); //* todo
	if (*_exceptionObject == nullptr)
		goto onError;

	resTuple = kafObject_callOneArg(*_errorHandler, *_exceptionObject);
	if (resTuple == nullptr)
		goto onError;
	if (!KAFTUPLE_CHECK(resTuple)) {
		//kafErr_setString(kafExcTypeError, &argparse[3]);
		goto onError;
	}
	if (!kafArg_parseTuple(resTuple, argparse, &repUnicode, &newPos))
		goto onError;

	//inputObj = kafUStrDecodeError_getObject(*_exceptionObject);
	//if (!inputObj)
	//	goto onError;
	remain = *_inend - *_input - *_endinpos;
	*_input = KAFBYTES_AS_STRING(inputObj);
	inSize = KAFBYTES_GET_SIZE(inputObj);
	*_inend = *_input + inSize;

	KAF_DECREF(inputObj);

	if (newPos < 0)
		newPos = inSize + newPos;
	if (newPos<0 or newPos>inSize) {
		//kafErr_format(kafExcIndexError, "position %zd from error handler out of bounds", newpos);
		goto onError;
	}

	replen = KAFUSTR_GET_LENGTH(repUnicode);
	if (replen > 1) {
		_writer->minLength += replen - 1;
		needToGrow = 1;
	}
	newInptr = *_input + newPos;
	if (*_inend - newInptr > remain) {
		_writer->minLength += *_inend - newInptr - remain;
		needToGrow = 1;
	}
	if (needToGrow) {
		_writer->overAllocate = 1;
		if (KAFUSTRWRITER_PREPARE(_writer, _writer->minLength - _writer->pos,
			KAFUSTR_MAX_CHAR_VALUE(repUnicode)) == -1)
			goto onError;
	}
	if (_kafUStrWriter_writeStr(_writer, repUnicode) == -1)
		goto onError;

	*_endinpos = newPos;
	*_inptr = newInptr;

	/* we made it! */
	KAF_DECREF(resTuple);
	return 0;

onError:
	KAF_XDECREF(resTuple);
	return -1;
}


#undef IS_BASE64
#undef FROM_BASE64
#undef TO_BASE64
#undef DECODE_DIRECT
#undef ENCODE_DIRECT

/* ------------------------------------------ UTF-8 Codec ------------------------------------------ */

KafObject* kafUStr_decodeUTF8(const char* _str,
	KafSizeT _size, const char* _errors) { // 4938
	return kafUStr_decodeUTF8Stateful(_str, _size, _errors, nullptr);
}

#include "StringLib/ASCIILib.h" // 4946
#include "StringLib/Codecs.h"
#include "StringLib/Undef.h"

#include "StringLib/UCS1Lib.h" // 4950
#include "StringLib/Codecs.h"
#include "StringLib/Undef.h"

#include "StringLib/UCS2Lib.h" // 4954
#include "StringLib/Codecs.h"
#include "StringLib/Undef.h"

#include "StringLib/UCS4Lib.h" // 4958
#include "StringLib/Codecs.h"
#include "StringLib/Undef.h"


// 4964
#if (SIZEOF_SIZE_T == 8)
# define ASCII_CHAR_MASK 0x8080808080808080ULL
#elif (SIZEOF_SIZE_T == 4)
# define ASCII_CHAR_MASK 0x80808080U
#else
# error CPP 'size_t' size should be either 4 or 8!
#endif


static KafSizeT ascii_decode(const char* _start, const char* _end, KafUCS1* _dest) { // 4972
	const char* p = _start;

#if SIZEOF_SIZE_T <= SIZEOF_VOID_P
	if (KAF_IS_ALIGNED(p, ALIGNOF_SIZE_T)
		and KAF_IS_ALIGNED(_dest, ALIGNOF_SIZE_T)) {
		const char* _p = p;
		KafUCS1* q = _dest;
		while (_p + SIZEOF_SIZE_T <= _end) {
			size_t value = *(const size_t*)_p;
			if (value & ASCII_CHAR_MASK)
				break;
			*((size_t*)q) = value;
			_p += SIZEOF_SIZE_T;
			q += SIZEOF_SIZE_T;
		}
		p = _p;
		while (p < _end) {
			if ((unsigned char)*p & 0x80)
				break;
			*q++ = *p++;
		}
		return p - _start;
	}
#endif
	while (p < _end) {
		if (KAF_IS_ALIGNED(p, ALIGNOF_SIZE_T)) {
			const char* _p = p;
			while (_p + SIZEOF_SIZE_T <= _end) {
				KafUSizeT value = *(const KafUSizeT*)_p;
				if (value & ASCII_CHAR_MASK)
					break;
				_p += SIZEOF_SIZE_T;
			}
			p = _p;
			if (_p == _end)
				break;
		}
		if ((unsigned char)*p & 0x80)
			break;
		++p;
	}
	memcpy(_dest, _start, p - _start);
	return p - _start;
}

static KafIntT unicode_decodeUTF8Impl(KafUStrWriter* writer, const char* starts,
	const char* _s, const char* end, KafErrorHandler_ error_handler,
	const char* errors, KafSizeT* consumed) { // 5028

	KafSizeT startInPos{}, endInpos{};
	const char* errMsg = "";
	KafObject* errorHandlerObj = nullptr;
	KafObject* exc = nullptr;

	while (_s < end) {
		KafUCS4 ch_{};
		KafIntT kind = writer->kind;

		if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
			if (KAFUSTR_IS_ASCII(writer->buffer))
				ch_ = asciiLib_utf8Decode(&_s, end, (KafUCS1*)writer->data, &writer->pos);
			else
				ch_ = ucs1Lib_utf8Decode(&_s, end, (KafUCS1*)writer->data, &writer->pos);
		}
		else if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
			ch_ = ucs2Lib_utf8Decode(&_s, end, (KafUCS2*)writer->data, &writer->pos);
		}
		else {
			ch_ = ucs4Lib_utf8Decode(&_s, end, (KafUCS4*)writer->data, &writer->pos);
		}

		switch (ch_) {
		case 0:
			if (_s == end or consumed)
				goto End;
			errMsg = "نهاية بيانات غير صحيحة";
			startInPos = _s - starts;
			endInpos = end - starts;
			break;
		case 1:
			errMsg = "خطأ في ثمانية البداية";
			startInPos = _s - starts;
			endInpos = startInPos + 1;
			break;
		case 2:
			if (consumed and (unsigned char)_s[0] == 0xED and end - _s == 2
				and (unsigned char)_s[1] >= 0xA0 and (unsigned char)_s[1] <= 0xBF) {
				/* Truncated surrogate code in range D800-DFFF */
				goto End;
			}
			KAF_FALLTHROUGH;
		case 3:
		case 4:
			errMsg = "امتداد ثمانيات غير صحيح";
			startInPos = _s - starts;
			endInpos = startInPos + ch_ - 1;
			break;
		default:
			if (kafUStrWriter_writeCharInline(writer, ch_) < 0)
				goto onError;
			continue;
		}

		if (error_handler == KafErrorHandler_::Kaf_Error_Unknown)
			error_handler = kaf_getErrorHandler(errors);

		switch (error_handler) {
		case KafErrorHandler_::Kaf_Error_Ignore:
			_s += (endInpos - startInPos);
			break;

		case KafErrorHandler_::Kaf_Error_Replace:
			if (kafUStrWriter_writeCharInline(writer, 0xfffd) < 0)
				goto onError;
			_s += (endInpos - startInPos);
			break;

		case KafErrorHandler_::Kaf_Error_SurrogateEscape:
		{
			KafSizeT i;

			if (KAFUSTRWRITER_PREPAREKIND(writer, KafUStrKind_::KafUStr_2Byte_Kind) < 0)
				goto onError;
			for (i = startInPos; i < endInpos; i++) {
				ch_ = (KafUCS4)(unsigned char)(starts[i]);
				kafUStr_write(writer->kind, writer->data, writer->pos, ch_ + 0xdc00);
				writer->pos++;
			}
			_s += (endInpos - startInPos);
			break;
		}

		default:
			if (uStrDecode_callErrorHandlerWriter(
				errors, &errorHandlerObj,
				"utf-8", errMsg,
				&starts, &end, &startInPos, &endInpos, &exc, &_s,
				writer)) {
				goto onError;
			}

			if (KAFUSTRWRITER_PREPARE(writer, end - _s, 127) < 0) {
				return -1;
			}
		}
	}

End:
	if (consumed)
		*consumed = _s - starts;

	KAF_XDECREF(errorHandlerObj);
	KAF_XDECREF(exc);
	return 0;

onError:
	KAF_XDECREF(errorHandlerObj);
	KAF_XDECREF(exc);
	return -1;
}

static KafObject* unicode_decodeUTF8(const char* _str, KafSizeT _size,
	KafErrorHandler_ _errorHandler, const char* _errors, KafSizeT* _consumed) { // 5170
	if (_size == 0) {
		if (_consumed) {
			*_consumed = 0;
		}
		KAF_RETURN_UNICODE_EMPTY;
	}

	if (_size == 1 and (unsigned char)_str[0] < 128) {
		if (_consumed) {
			*_consumed = 1;
		}
		return get_latin1Char((unsigned char)_str[0]);
	}

	const char* starts = _str;
	const char* end = _str + _size;
	KafObject* u = kafUStr_new(_size, 127);
	if (u == nullptr) {
		return nullptr;
	}
	KafSizeT decoded = ascii_decode(_str, end, KAFUSTR_1BYTE_DATA(u));
	if (decoded == _size) {
		if (_consumed) {
			*_consumed = _size;
		}
		return u;
	}
	_str += decoded;
	_size -= decoded;

	KafUStrWriter writer{};
	_kafUStrWriter_initWithBuffer(&writer, u);
	writer.pos = decoded;

	if (unicode_decodeUTF8Impl(&writer, starts, _str, end,
		_errorHandler, _errors, _consumed) < 0) {
		_kafUStrWriter_dealloc(&writer);
		return nullptr;
	}
	return _kafUStrWriter_finish(&writer);
}



static KafIntT uStr_decodeUTF8Writer(KafUStrWriter* writer, const char* s,
	KafSizeT size, KafErrorHandler_ error_handler,
	const char* errors, KafSizeT* consumed) { // 5204
	if (size == 0) {
		if (consumed) {
			*consumed = 0;
		}
		return 0;
	}

	// fast path: try ASCII string.
	if (KAFUSTRWRITER_PREPARE(writer, size, 127) < 0) {
		return -1;
	}

	const char* starts = s;
	const char* end = s + size;
	KafSizeT decoded = 0;
	KafUCS1* dest = (KafUCS1*)writer->data + writer->pos * writer->kind;
	if (writer->kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		decoded = ascii_decode(s, end, dest);
		writer->pos += decoded;

		if (decoded == size) {
			if (consumed) {
				*consumed = size;
			}
			return 0;
		}
		s += decoded;
		size -= decoded;
	}

	return unicode_decodeUTF8Impl(writer, starts, s, end,
		error_handler, errors, consumed);
}



KafObject* kafUStr_decodeUTF8Stateful(const char* _s, KafSizeT size,
	const char* errors, KafSizeT* consumed) { // 5245
	return unicode_decodeUTF8(_s, size, KafErrorHandler_::Kaf_Error_Unknown, errors, consumed);
}


KafIntT kaf_decodeUTF8Ex(const char* _s, KafSizeT size, wchar_t** wstr, KafUSizeT* wlen,
	const char** reason, KafErrorHandler_ errors) { // 5267
	const char* origs = _s;
	const char* e_{};
	wchar_t* uStr{};
	KafSizeT outPos{};

	KafIntT surrogateescape = 0;
	KafIntT surrogatepass = 0;
	switch (errors) {
	case KafErrorHandler_::Kaf_Error_Strict:
		break;
	case KafErrorHandler_::Kaf_Error_SurrogateEscape:
		surrogateescape = 1;
		break;
	case KafErrorHandler_::Kaf_Error_SurrogatePass:
		surrogatepass = 1;
		break;
	default:
		return -3;
	}

	if (KAF_SIZET_MAX / (KafSizeT)sizeof(wchar_t) - 1 < size) {
		return -1;
	}

	uStr = (wchar_t*)kafMem_dataAlloc((size + 1) * sizeof(wchar_t));
	if (!uStr) {
		return -1;
	}

	/* Unpack UTF-8 encoded data */
	e_ = _s + size;
	outPos = 0;
	while (_s < e_) {
		KafUCS4 ch_;
	#if SIZEOF_WCHAR_T == 4
		ch_ = ucs4Lib_utf8Decode(&_s, e_, (KafUCS4*)uStr, &outPos);
	#else
		ch_ = ucs2Lib_utf8Decode(&_s, e_, (KafUCS2*)uStr, &outPos);
	#endif
		if (ch_ > 0xFF) {
		#if SIZEOF_WCHAR_T == 4
			KAF_UNREACHABLE();
		#else
			/* write a surrogate pair */
			uStr[outPos++] = (wchar_t)kafUnicode_highSurrogate(ch_);
			uStr[outPos++] = (wchar_t)kafUnicode_lowSurrogate(ch_);
		#endif
		}
		else {
			if (!ch_ and _s == e_) {
				break;
			}

			if (surrogateescape) {
				uStr[outPos++] = 0xDC00 + (unsigned char)*_s++;
			}
			else {
				/* Is it a valid three-byte code? */
				if (surrogatepass
					and (e_ - _s) >= 3
					and (_s[0] & 0xf0) == 0xe0
					and (_s[1] & 0xc0) == 0x80
					and (_s[2] & 0xc0) == 0x80) {
					ch_ = ((_s[0] & 0x0f) << 12) + ((_s[1] & 0x3f) << 6) + (_s[2] & 0x3f);
					_s += 3;
					uStr[outPos++] = ch_;
				}
				else {
					kafMem_dataFree(uStr);
					if (reason != nullptr) {
						switch (ch_) {
						case 0:
							*reason = "unexpected end of data";
							break;
						case 1:
							*reason = "invalid start byte";
							break;
							/* 2, 3, 4 */
						default:
							*reason = "invalid continuation byte";
							break;
						}
					}
					if (wlen != nullptr) {
						*wlen = _s - origs;
					}
					return -2;
				}
			}
		}
	}
	uStr[outPos] = L'\0';
	if (wlen) {
		*wlen = outPos;
	}
	*wstr = uStr;
	return 0;
}

wchar_t* _kafDecodeUTF8_surrogateEscape(const char* _arg, KafSizeT _argLen,
	KafUSizeT* _wlen) { // 5395
	wchar_t* wstr{};
	KafIntT res = kaf_decodeUTF8Ex(_arg, _argLen,
		&wstr, _wlen,
		nullptr, KafErrorHandler_::Kaf_Error_SurrogateEscape);
	if (res != 0) {
		if (_wlen) {
			*_wlen = (KafUSizeT)res;
		}
		return nullptr;
	}
	return wstr;
}

KafIntT _kaf_encodeUTF8Ex(const wchar_t* _text, char** _str, KafUSizeT* _errorPos,
	const char** _reason, KafIntT _rawAlloc, KafErrorHandler_ _errors) { // 5425
	const KafSizeT maxCharSize = 4;
	KafSizeT len = wcslen(_text);

	KafIntT surrogateescape = 0;
	KafIntT surrogatepass = 0;
	switch (_errors) {
	case KafErrorHandler_::Kaf_Error_Strict:
		break;
	case KafErrorHandler_::Kaf_Error_SurrogateEscape:
		surrogateescape = 1;
		break;
	case KafErrorHandler_::Kaf_Error_SurrogatePass:
		surrogatepass = 1;
		break;
	default:
		return -3;
	}

	if (len > KAF_SIZET_MAX / maxCharSize - 1) {
		return -1;
	}
	char* bytes{};
	if (_rawAlloc) {
		bytes = (char*)kafMem_dataAlloc((len + 1) * maxCharSize);
	}
	else {
		bytes = (char*)kafMem_dataAlloc((len + 1) * maxCharSize);
	}
	if (bytes == nullptr) {
		return -1;
	}

	char* p = bytes;
	KafSizeT i{};
	for (i = 0; i < len; ) {
		KafSizeT ch_pos = i;
		KafUCS4 ch = _text[i];
		i++;
	#if KAF_UNICODE_SIZE == 2
		if (kafUnicode_isHighSurrogate(ch)
			and i < len
			and kafUnicode_isLowSurrogate(_text[i])) {
			ch = kafUnicode_joinSurrogates(ch, _text[i]);
			i++;
		}
	#endif

		if (ch < 0x80) {
			/* Encode ASCII */
			*p++ = (char)ch;

		}
		else if (ch < 0x0800) {
			/* Encode Latin-1 */
			*p++ = (char)(0xc0 | (ch >> 6));
			*p++ = (char)(0x80 | (ch & 0x3f));
		}
		else if (kafUnicode_isSurrogate(ch) && !surrogatepass) {
			/* surrogateescape error handler */
			if (!surrogateescape or !(0xDC80 <= ch && ch <= 0xDCFF)) {
				if (_errorPos != nullptr) {
					*_errorPos = (size_t)ch_pos;
				}
				if (_reason != nullptr) {
					*_reason = "encoding error";
				}
				if (_rawAlloc) {
					kafMem_dataFree(bytes);
				}
				else {
					kafMem_dataFree(bytes);
				}
				return -2;
			}
			*p++ = (char)(ch & 0xff);
		}
		else if (ch < 0x10000) {
			*p++ = (char)(0xe0 | (ch >> 12));
			*p++ = (char)(0x80 | ((ch >> 6) & 0x3f));
			*p++ = (char)(0x80 | (ch & 0x3f));
		}
		else {  /* ch >= 0x10000 */
			/* Encode UCS4 Unicode ordinals */
			*p++ = (char)(0xf0 | (ch >> 18));
			*p++ = (char)(0x80 | ((ch >> 12) & 0x3f));
			*p++ = (char)(0x80 | ((ch >> 6) & 0x3f));
			*p++ = (char)(0x80 | (ch & 0x3f));
		}
	}
	*p++ = '\0';

	KafUSizeT finalSize = (p - bytes);
	char* bytes2{};
	if (_rawAlloc) {
		bytes2 = (char*)kafMem_dataRealloc(bytes, finalSize);
	}
	else {
		bytes2 = (char*)kafMem_dataRealloc(bytes, finalSize);
	}
	if (bytes2 == nullptr) {
		if (_errorPos != nullptr) {
			*_errorPos = (KafUSizeT)-1;
		}
		if (_rawAlloc) {
			kafMem_dataFree(bytes);
		}
		else {
			kafMem_dataFree(bytes);
		}
		return -1;
	}
	*_str = bytes2;
	return 0;
}


static KafObject* uStr_encodeUtf8(KafObject* unicode,
	KafErrorHandler_ error_handler, const char* errors) { // 5557
	if (!KAFUSTR_CHECK(unicode)) {
		//kafErr_badArgument();
		return nullptr;
	}

	if (KAFUSTR_UTF8(unicode)) {
		return kafBytes_fromStringAndSize(KAFUSTR_UTF8(unicode),
			KAFUSTR_UTF8_LENGTH(unicode));
	}

	KafIntT kind = KAFUSTR_KIND(unicode);
	const void* data = KAFUSTR_DATA(unicode);
	KafSizeT size = KAFUSTR_GET_LENGTH(unicode);

	KafBytesWriter writer{};
	char* end{};

	switch (kind) {
	default:
		KAF_UNREACHABLE();
	case KafUStrKind_::KafUStr_1Byte_Kind:
		end = ucs1Lib_utf8Encoder(&writer, unicode, (KafUCS1*)data, size, error_handler, errors);
		break;
	case KafUStrKind_::KafUStr_2Byte_Kind:
		end = ucs2Lib_utf8Encoder(&writer, unicode, (KafUCS2*)data, size, error_handler, errors);
		break;
	case KafUStrKind_::KafUStr_4Byte_Kind:
		end = ucs4Lib_utf8Encoder(&writer, unicode, (KafUCS4*)data, size, error_handler, errors);
		break;
	}

	if (end == nullptr) {
		_kafBytesWriter_dealloc(&writer);
		return nullptr;
	}
	return _kafBytesWriter_finish(&writer, end);
}


static KafIntT uStr_fillUTF8(KafObject* _uStr) { // 5582

	KafIntT kind = KAFUSTR_KIND(_uStr);
	const void* data = KAFUSTR_DATA(_uStr);
	KafSizeT size = KAFUSTR_GET_LENGTH(_uStr);

	KafBytesWriter writer{};
	char* end{};

	switch (kind) {
	default:
		KAF_UNREACHABLE();
	case KafUStrKind_::KafUStr_1Byte_Kind:
		end = ucs1Lib_utf8Encoder(&writer, _uStr, (KafUCS1*)data, size,
			KafErrorHandler_::Kaf_Error_Strict, nullptr);
		break;
	case KafUStrKind_::KafUStr_2Byte_Kind:
		end = ucs2Lib_utf8Encoder(&writer, _uStr, (KafUCS2*)data, size,
			KafErrorHandler_::Kaf_Error_Strict, nullptr);
		break;
	case KafUStrKind_::KafUStr_4Byte_Kind:
		end = ucs4Lib_utf8Encoder(&writer, _uStr, (KafUCS4*)data, size,
			KafErrorHandler_::Kaf_Error_Strict, nullptr);
		break;
	}
	if (end == nullptr) {
		_kafBytesWriter_dealloc(&writer);
		return -1;
	}

	const char* start = writer.useSmallBuffer ? writer.smallBuffer :
		KAFBYTES_AS_STRING(writer.buffer);
	KafSizeT len = end - start;

	char* cache = (char*)kafMem_objAlloc(len + 1);
	if (cache == nullptr) {
		_kafBytesWriter_dealloc(&writer);
		//kafErr_noMemory();
		return -1;
	}
	_KAFUSTR_UTF8(_uStr) = cache;
	KAFUSTR_UTF8_LENGTH(_uStr) = len;
	memcpy(cache, start, len);
	cache[len] = '\0';
	_kafBytesWriter_dealloc(&writer);
	return 0;
}



KafObject* _kafUStr_asUTF8String(KafObject* _unicode, const char* errors) { // 5633
	return uStr_encodeUtf8(_unicode, KafErrorHandler_::Kaf_Error_Unknown, errors);
}

KafObject* kafUStr_asUTF8String(KafObject* _unicode) {
	return _kafUStr_asUTF8String(_unicode, nullptr);
}


KafObject* _kafUStr_encodeUTF32(KafObject* str,
	const char* errors, KafIntT byteorder) { // 5802
	KafIntT kind{};
	const void* data{};
	KafSizeT len{};
	KafObject* v{};
	uint32_t* out;
#if KAF_LITTLE_ENDIAN
	KafIntT native_ordering = byteorder <= 0;
#else
	KafIntT native_ordering = byteorder >= 0;
#endif
	const char* encoding{};
	KafSizeT nsize{}, pos{};
	KafObject* errorHandler = nullptr;
	KafObject* exc = nullptr;
	KafObject* rep = nullptr;

	if (!KAFUSTR_CHECK(str)) {
		//kafErr_badArgument();
		return nullptr;
	}
	kind = KAFUSTR_KIND(str);
	data = KAFUSTR_DATA(str);
	len = KAFUSTR_GET_LENGTH(str);

	if (len > KAF_SIZET_MAX / 4 - (byteorder == 0)) {
		//return kafErr_noMemory();
	}
	nsize = len + (byteorder == 0);
	v = kafBytes_fromStringAndSize(nullptr, nsize * 4);
	if (v == nullptr)
		return nullptr;

	/* output buffer is 4-bytes aligned */
	out = (uint32_t*)KAFBYTES_AS_STRING(v);
	if (byteorder == 0)
		*out++ = 0xFEFF;
	if (len == 0)
		goto done;

	if (byteorder == -1)
		encoding = "utf-32-le";
	else if (byteorder == 1)
		encoding = "utf-32-be";
	else
		encoding = "utf-32";

	if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		ucs1Lib_utf32Encode((const KafUCS1*)data, len, &out, native_ordering);
		goto done;
	}

	pos = 0;
	while (pos < len) {
		KafSizeT newpos{}, repsize{}, moreunits{};

		if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
			pos += ucs2Lib_utf32Encode((const KafUCS2*)data + pos, len - pos,
				&out, native_ordering);
		}
		else {
			pos += ucs4Lib_utf32Encode((const KafUCS4*)data + pos, len - pos,
				&out, native_ordering);
		}
		if (pos == len)
			break;

		rep = uStr_encodeCallErrorhandler(
			errors, &errorHandler,
			encoding, "surrogates not allowed",
			str, &exc, pos, pos + 1, &newpos);
		if (!rep)
			goto error;

		if (KAFBYTES_CHECK(rep)) {
			repsize = KAFBYTES_GET_SIZE(rep);
			if (repsize & 3) {
				//raise_encodeException(&exc, encoding,
				//	str, pos, pos + 1,
				//	"surrogates not allowed");
				goto error;
			}
			moreunits = repsize / 4;
		}
		else {
			moreunits = repsize = KAFUSTR_GET_LENGTH(rep);
			if (!KAFUSTR_IS_ASCII(rep)) {
				//raise_encodeException(&exc, encoding,
				//	str, pos, pos + 1,
				//	"surrogates not allowed");
				goto error;
			}
		}
		moreunits += pos - newpos;
		pos = newpos;

		/* four bytes are reserved for each surrogate */
		if (moreunits > 0) {
			KafSizeT outpos = out - (uint32_t*)KAFBYTES_AS_STRING(v);
			if (moreunits >= (KAF_SIZET_MAX - KAFBYTES_GET_SIZE(v)) / 4) {
				/* integer overflow */
				//kafErr_noMemory();
				goto error;
			}
			if (_kafBytes_resize(&v, KAFBYTES_GET_SIZE(v) + 4 * moreunits) < 0)
				goto error;
			out = (uint32_t*)KAFBYTES_AS_STRING(v) + outpos;
		}

		if (KAFBYTES_CHECK(rep)) {
			memcpy(out, KAFBYTES_AS_STRING(rep), repsize);
			out += repsize / 4;
		}
		else /* rep is unicode */ {
			ucs1Lib_utf32Encode(KAFUSTR_1BYTE_DATA(rep), repsize,
				&out, native_ordering);
		}

		KAF_CLEAR(rep);
	}

	nsize = (unsigned char*)out - (unsigned char*)KAFBYTES_AS_STRING(v);
	if (nsize != KAFBYTES_GET_SIZE(v))
		_kafBytes_resize(&v, nsize);
	KAF_XDECREF(errorHandler);
	KAF_XDECREF(exc);
done:
	return v;
error:
	KAF_XDECREF(rep);
	KAF_XDECREF(errorHandler);
	KAF_XDECREF(exc);
	KAF_XDECREF(v);
	return nullptr;
}





KafObject* kafUStr_decodeUTF32(const char* s, KafSizeT size,
	const char* errors, KafIntT* byteorder) { // 5667
	return kafUStr_decodeUTF32Stateful(s, size, errors, byteorder, nullptr);
}

KafObject* kafUStr_decodeUTF32Stateful(const char* _s, KafSizeT _size,
	const char* _errors, KafIntT* _byteOrder, KafSizeT* _consumed) { // 5676
	const char* starts = _s;
	KafSizeT startInPos{};
	KafSizeT endInPos{};
	KafUStrWriter writer{};
	const unsigned char* q_{}, * e{};
	KafIntT le_, bo_ = 0;       /* assume native ordering by default */
	const char* encoding{};
	const char* errmsg = "";
	KafObject* errorHandler = nullptr;
	KafObject* exc_ = nullptr;

	q_ = (const unsigned char*)_s;
	e = q_ + _size;

	if (_byteOrder)
		bo_ = *_byteOrder;
	if (bo_ == 0 and _size >= 4) {
		KafUCS4 bom_ = ((unsigned int)q_[3] << 24) | (q_[2] << 16) | (q_[1] << 8) | q_[0];
		if (bom_ == 0x0000FEFF) {
			bo_ = -1;
			q_ += 4;
		}
		else if (bom_ == 0xFFFE0000) {
			bo_ = 1;
			q_ += 4;
		}
		if (_byteOrder)
			*_byteOrder = bo_;
	}

	if (q_ == e) {
		if (_consumed)
			*_consumed = _size;
		KAF_RETURN_UNICODE_EMPTY;
	}

#ifdef WORDS_BIGENDIAN
	le_ = bo_ < 0;
#else
	le_ = bo_ <= 0;
#endif
	encoding = le_ ? "utf-32-le" : "utf-32-be";

	_kafUStrWriter_init(&writer);
	writer.minLength = (e - q_ + 3) / 4;
	if (KAFUSTRWRITER_PREPARE(&writer, writer.minLength, 127) == -1)
		goto onError;

	while (1) {
		KafUCS4 ch_ = 0;
		KafUCS4 maxCh = KAFUSTR_MAX_CHAR_VALUE(writer.buffer);

		if (e - q_ >= 4) {
			KafIntT kind = writer.kind;
			void* data = writer.data;
			const unsigned char* last = e - 4;
			KafSizeT pos_ = writer.pos;
			if (le_) {
				do {
					ch_ = ((unsigned int)q_[3] << 24) | (q_[2] << 16) | (q_[1] << 8) | q_[0];
					if (ch_ > maxCh)
						break;
					if (kind != KafUStrKind_::KafUStr_1Byte_Kind and
						kafUnicode_isSurrogate(ch_))
						break;
					KAFUSTR_WRITE(kind, data, pos_++, ch_);
					q_ += 4;
				}
				while (q_ <= last);
			}
			else {
				do {
					ch_ = ((unsigned int)q_[0] << 24) | (q_[1] << 16) | (q_[2] << 8) | q_[3];
					if (ch_ > maxCh)
						break;
					if (kind != KafUStrKind_::KafUStr_1Byte_Kind and
						kafUnicode_isSurrogate(ch_))
						break;
					KAFUSTR_WRITE(kind, data, pos_++, ch_);
					q_ += 4;
				}
				while (q_ <= last);
			}
			writer.pos = pos_;
		}

		if (kafUnicode_isSurrogate(ch_)) {
			errmsg = "code point in surrogate code point range(0xd800, 0xe000)";
			startInPos = ((const char*)q_) - starts;
			endInPos = startInPos + 4;
		}
		else if (ch_ <= maxCh) {
			if (q_ == e or _consumed)
				break;
			errmsg = "truncated data";
			startInPos = ((const char*)q_) - starts;
			endInPos = ((const char*)e) - starts;
		}
		else {
			if (ch_ < 0x110000) {
				if (kafUStrWriter_writeCharInline(&writer, ch_) < 0)
					goto onError;
				q_ += 4;
				continue;
			}
			errmsg = "code point not in range(0x110000)";
			startInPos = ((const char*)q_) - starts;
			endInPos = startInPos + 4;
		}

		if (uStrDecode_callErrorHandlerWriter(
			_errors, &errorHandler,
			encoding, errmsg,
			&starts, (const char**)&e, &startInPos, &endInPos, &exc_, (const char**)&q_,
			&writer))
			goto onError;
	}

	if (_consumed)
		*_consumed = (const char*)q_ - starts;

	KAF_XDECREF(errorHandler);
	KAF_XDECREF(exc_);
	return _kafUStrWriter_finish(&writer);

onError:
	_kafUStrWriter_dealloc(&writer);
	KAF_XDECREF(errorHandler);
	KAF_XDECREF(exc_);
	return nullptr;
}






KafObject* kafUStr_decodeUTF16(const char* s, KafSizeT size,
	const char* errors, KafIntT* byteorder) { // 5974
	return kafUStr_decodeUTF16Stateful(s, size, errors, byteorder, nullptr);
}

KafObject* kafUStr_decodeUTF16Stateful(const char* s, KafSizeT size,
	const char* errors, KafIntT* byteorder, KafSizeT* consumed) { // 5983
	const char* starts = s;
	KafSizeT startinpos{};
	KafSizeT endinpos{};
	KafUStrWriter writer{};
	const unsigned char* q{}, * e{};
	KafIntT bo = 0;       /* assume native ordering by default */
	KafIntT native_ordering;
	const char* errmsg = "";
	KafObject* errorHandler = nullptr;
	KafObject* exc = nullptr;
	const char* encoding{};

	q = (const unsigned char*)s;
	e = q + size;

	if (byteorder)
		bo = *byteorder;

	if (bo == 0 and size >= 2) {
		const KafUCS4 bom = (q[1] << 8) | q[0];
		if (bom == 0xFEFF) {
			q += 2;
			bo = -1;
		}
		else if (bom == 0xFFFE) {
			q += 2;
			bo = 1;
		}
		if (byteorder)
			*byteorder = bo;
	}

	if (q == e) {
		if (consumed)
			*consumed = size;
		KAF_RETURN_UNICODE_EMPTY;
	}

#if KAF_LITTLE_ENDIAN
	native_ordering = bo <= 0;
	encoding = bo <= 0 ? "utf-16-le" : "utf-16-be";
#else
	native_ordering = bo >= 0;
	encoding = bo >= 0 ? "utf-16-be" : "utf-16-le";
#endif

	_kafUStrWriter_init(&writer);
	writer.minLength = (e - q + 1) / 2;
	if (KAFUSTRWRITER_PREPARE(&writer, writer.minLength, 127) == -1)
		goto onError;

	while (1) {
		KafUCS4 ch = 0;
		if (e - q >= 2) {
			int kind = writer.kind;
			if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
				if (KAFUSTR_IS_ASCII(writer.buffer))
					ch = asciiLib_utf16Decode(&q, e,
						(KafUCS1*)writer.data, &writer.pos,
						native_ordering);
				else
					ch = ucs1Lib_utf16Decode(&q, e,
						(KafUCS1*)writer.data, &writer.pos,
						native_ordering);
			}
			else if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
				ch = ucs2Lib_utf16Decode(&q, e,
					(KafUCS2*)writer.data, &writer.pos,
					native_ordering);
			}
			else {
				ch = ucs4Lib_utf16Decode(&q, e,
					(KafUCS4*)writer.data, &writer.pos,
					native_ordering);
			}
		}

		switch (ch) {
		case 0:
			/* remaining byte at the end? (size should be even) */
			if (q == e or consumed)
				goto End;
			errmsg = "truncated data";
			startinpos = ((const char*)q) - starts;
			endinpos = ((const char*)e) - starts;
			break;
			/* The remaining input chars are ignored if the callback
			   chooses to skip the input */
		case 1:
			q -= 2;
			if (consumed)
				goto End;
			errmsg = "unexpected end of data";
			startinpos = ((const char*)q) - starts;
			endinpos = ((const char*)e) - starts;
			break;
		case 2:
			errmsg = "illegal encoding";
			startinpos = ((const char*)q) - 2 - starts;
			endinpos = startinpos + 2;
			break;
		case 3:
			errmsg = "illegal UTF-16 surrogate";
			startinpos = ((const char*)q) - 4 - starts;
			endinpos = startinpos + 2;
			break;
		default:
			if (kafUStrWriter_writeCharInline(&writer, ch) < 0)
				goto onError;
			continue;
		}

		if (uStrDecode_callErrorHandlerWriter(
			errors, &errorHandler, encoding, errmsg, &starts,
			(const char**)&e, &startinpos, &endinpos,
			&exc, (const char**)&q, &writer))
			goto onError;
	}

End:
	if (consumed)
		*consumed = (const char*)q - starts;

	KAF_XDECREF(errorHandler);
	KAF_XDECREF(exc);
	return _kafUStrWriter_finish(&writer);

onError:
	_kafUStrWriter_dealloc(&writer);
	KAF_XDECREF(errorHandler);
	KAF_XDECREF(exc);
	return nullptr;
}



KafObject* _kafUStr_encodeUTF16(KafObject* str,
	const char* errors, KafIntT byteorder) { // 6119
	KafIntT kind{};
	const void* data{};
	KafSizeT len{};
	KafObject* v{};
	unsigned short* out{};
	KafSizeT pairs{};
#if KAF_BIG_ENDIAN
	KafIntT native_ordering = byteorder >= 0;
#else
	KafIntT native_ordering = byteorder <= 0;
#endif
	const char* encoding{};
	KafSizeT nsize{}, pos{};
	KafObject* errorHandler = nullptr;
	KafObject* exc = nullptr;
	KafObject* rep = nullptr;

	if (!KAFUSTR_CHECK(str)) {
		//kafErr_badArgument();
		return nullptr;
	}
	kind = KAFUSTR_KIND(str);
	data = KAFUSTR_DATA(str);
	len = KAFUSTR_GET_LENGTH(str);

	pairs = 0;
	if (kind == KafUStrKind_::KafUStr_4Byte_Kind) {
		const KafUCS4* in = (const KafUCS4*)data;
		const KafUCS4* end = in + len;
		while (in < end) {
			if (*in++ >= 0x10000) {
				pairs++;
			}
		}
	}
	if (len > KAF_SIZET_MAX / 2 - pairs - (byteorder == 0)) {
		//return kafErr_noMemory();
	}
	nsize = len + pairs + (byteorder == 0);
	v = kafBytes_fromStringAndSize(nullptr, nsize * 2);
	if (v == nullptr) {
		return nullptr;
	}

	/* output buffer is 2-bytes aligned */
	out = (unsigned short*)KAFBYTES_AS_STRING(v);
	if (byteorder == 0) {
		*out++ = 0xFEFF;
	}
	if (len == 0) {
		goto done;
	}

	if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		ucs1Lib_utf16Encode((const KafUCS1*)data, len, &out, native_ordering);
		goto done;
	}

	if (byteorder < 0) {
		encoding = "utf-16-le";
	}
	else if (byteorder > 0) {
		encoding = "utf-16-be";
	}
	else {
		encoding = "utf-16";
	}

	pos = 0;
	while (pos < len) {
		KafSizeT newpos{}, repsize{}, moreunits{};

		if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
			pos += ucs2Lib_utf16Encode((const KafUCS2*)data + pos, len - pos,
				&out, native_ordering);
		}
		else {
			pos += ucs4Lib_utf16Encode((const KafUCS4*)data + pos, len - pos,
				&out, native_ordering);
		}
		if (pos == len)
			break;

		rep = uStr_encodeCallErrorhandler(
			errors, &errorHandler,
			encoding, "surrogates not allowed",
			str, &exc, pos, pos + 1, &newpos);
		if (!rep)
			goto error;

		if (KAFBYTES_CHECK(rep)) {
			repsize = KAFBYTES_GET_SIZE(rep);
			if (repsize & 1) {
				//raise_encodeException(&exc, encoding,
				//	str, pos, pos + 1,
				//	"surrogates not allowed");
				goto error;
			}
			moreunits = repsize / 2;
		}
		else {
			moreunits = repsize = KAFUSTR_GET_LENGTH(rep);
			if (!KAFUSTR_IS_ASCII(rep)) {
				//raise_encodeException(&exc, encoding,
				//	str, pos, pos + 1,
				//	"surrogates not allowed");
				goto error;
			}
		}
		moreunits += pos - newpos;
		pos = newpos;

		/* two bytes are reserved for each surrogate */
		if (moreunits > 0) {
			KafSizeT outpos = out - (unsigned short*)KAFBYTES_AS_STRING(v);
			if (moreunits >= (KAF_SIZET_MAX - KAFBYTES_GET_SIZE(v)) / 2) {
				/* integer overflow */
				//kafErr_noMemory();
				goto error;
			}
			if (_kafBytes_resize(&v, KAFBYTES_GET_SIZE(v) + 2 * moreunits) < 0)
				goto error;
			out = (unsigned short*)KAFBYTES_AS_STRING(v) + outpos;
		}

		if (KAFBYTES_CHECK(rep)) {
			memcpy(out, KAFBYTES_AS_STRING(rep), repsize);
			out += repsize / 2;
		}
		else /* rep is unicode */ {
			ucs1Lib_utf16Encode(KAFUSTR_1BYTE_DATA(rep), repsize,
				&out, native_ordering);
		}

		KAF_CLEAR(rep);
	}

	nsize = (unsigned char*)out - (unsigned char*)KAFBYTES_AS_STRING(v);
	if (nsize != KAFBYTES_GET_SIZE(v))
		_kafBytes_resize(&v, nsize);
	KAF_XDECREF(errorHandler);
	KAF_XDECREF(exc);
done:
	return v;
error:
	KAF_XDECREF(rep);
	KAF_XDECREF(errorHandler);
	KAF_XDECREF(exc);
	KAF_XDECREF(v);
	return nullptr;
#undef STORECHAR
}


/* --- Unicode Escape Codec ----------------------------------------------- */

KafObject* kafUStr_decodeUStrEscapeInternal(const char* _str, KafSizeT _size,
	const char* _errors, KafSizeT* _consumed, const char** _firstInvalidEscape) { // 6308
	const char* starts = _str;
	KafUStrWriter writer{};
	const char* end{};
	KafObject* errorHandler = nullptr;
	KafObject* exc = nullptr;
	//KafUStrNameCAPI* ucnhash_capi{};
	bool escape = false; //* kaf

	// so we can remember if we've seen an invalid escape char or not
	*_firstInvalidEscape = nullptr;

	if (_size == 0) {
		if (_consumed) {
			*_consumed = 0;
		}
		KAF_RETURN_UNICODE_EMPTY
	}
	/* Escaped strings will always be longer than the resulting
	   Unicode string, so we start with size here and then reduce the
	   length after conversion to the true value.
	   (but if the error callback returns a long replacement string
	   we'll have to allocate more space) */
	_kafUStrWriter_init(&writer);
	writer.minLength = _size;
	if (KAFUSTRWRITER_PREPARE(&writer, _size, 127) < 0) {
		goto onError;
	}

	end = _str + _size;
	while (_str < end) {
		unsigned char c = (unsigned char)*_str++;
		KafUCS4 ch{};
		KafIntT count{};
		const char* message{};

	#define WRITE_ASCII_CHAR(_ch)                                                  \
            do {                                                              \
                KAFUSTR_WRITE(writer.kind, writer.data, writer.pos++, _ch);  \
            } while(0)

	#define WRITE_CHAR(_ch)                                                        \
            do {                                                              \
                if (ch <= writer.maxChar) {                                   \
                    KAFUSTR_WRITE(writer.kind, writer.data, writer.pos++, _ch); \
                }                                                             \
                else if (kafUStrWriter_writeCharInline(&writer, _ch) < 0) { \
                    goto onError;                                             \
                }                                                             \
            } while(0)

		/* Non-escape characters are interpreted as Unicode ordinals */
		if (c != '\\') {
			WRITE_CHAR(c);
			continue;
		}

		KafSizeT startinpos = _str - starts - 1;
		/* \ - Escapes */
		if (_str >= end) {
			message = "\\ at end of string";
			goto incomplete;
		}
		c = (unsigned char)*_str++;

		switch (c) {

			/* \x escapes */
		case '\n': continue;
		case '\\': WRITE_ASCII_CHAR('\\'); continue;
		case '\'': WRITE_ASCII_CHAR('\''); continue;
		case '\"': WRITE_ASCII_CHAR('\"'); continue;
		case 'b': WRITE_ASCII_CHAR('\b'); continue;
			/* FF */
		case 'f': WRITE_ASCII_CHAR('\014'); continue;
		case 't': WRITE_ASCII_CHAR('\t'); continue;
		case 'n': WRITE_ASCII_CHAR('\n'); continue;
		case 'r': WRITE_ASCII_CHAR('\r'); continue;
			/* VT */
		case 'v': WRITE_ASCII_CHAR('\013'); continue;
			/* BEL, not classic C */
		case 'a': WRITE_ASCII_CHAR('\007'); continue;

			/* \OOO (octal) escapes */
		case '0': case '1': case '2': case '3':
		case '4': case '5': case '6': case '7':
			ch = c - '0';
			if (_str < end and '0' <= *_str and *_str <= '7') {
				ch = (ch << 3) + *_str++ - '0';
				if (_str < end and '0' <= *_str and *_str <= '7') {
					ch = (ch << 3) + *_str++ - '0';
				}
			}
			if (ch > 0377) {
				if (*_firstInvalidEscape == nullptr) {
					*_firstInvalidEscape = _str - 3; /* Back up 3 chars, since we've
													already incremented _s. */
				}
			}
			WRITE_CHAR(ch);
			continue;

			/* hex escapes */
			/* \xXX */
		case 'x':
			count = 2;
			message = "truncated \\xXX escape";
			goto hexescape;

			/* \uXXXX */
		case 'u':
			count = 4;
			message = "truncated \\uXXXX escape";
			goto hexescape;

			/* \UXXXXXXXX */
		case 'U':
			count = 8;
			message = "truncated \\UXXXXXXXX escape";
hexescape:
			for (ch = 0; count; ++_str, --count) {
				if (_str >= end) {
					goto incomplete;
				}
				c = (unsigned char)*_str;
				ch <<= 4;
				if (c >= '0' and c <= '9') {
					ch += c - '0';
				}
				else if (c >= 'a' and c <= 'f') {
					ch += c - ('a' - 10);
				}
				else if (c >= 'A' and c <= 'F') {
					ch += c - ('A' - 10);
				}
				else {
					goto error;
				}
			}

			/* when we get here, ch is a 32-bit unicode character */
			if (ch > MAX_UNICODE) {
				message = "illegal Unicode character";
				goto error;
			}

			//* kaf
			if (ch == 92) { // تخطى حرف '\\'
				escape = true;
				continue;
			}
			if (ch == 1587 and escape) { // اذا \س قم بحقن سطر جديد
				escape = false;
				WRITE_ASCII_CHAR('\n');
				continue;
			}
			if (ch == 1585 and escape) { // اذا \ر قم بحقن نقل-رجعي
				escape = false;
				WRITE_ASCII_CHAR('\r');
				continue;
			}
			//* kaf

			WRITE_CHAR(ch);
			continue;

			/* \N{name} */
		case 'N':
			//ucnhash_capi = _kafUStr_getNameCAPI();
			//if (ucnhash_capi == nullptr) {
			//	kafErr_setString(
			//		_kafExcUnicodeError_,
			//		"\\N escapes not supported (can't load unicodedata module)"
			//	);
			//	goto onError;
			//}

			message = "malformed \\N character escape";
			if (_str >= end) {
				goto incomplete;
			}
			if (*_str == '{') {
				const char* start = ++_str;
				size_t namelen;
				/* look for the closing brace */
				while (_str < end and *_str != '}')
					_str++;
				if (_str >= end) {
					goto incomplete;
				}
				namelen = _str - start;
				if (namelen) {
					/* found a name.  look it up in the unicode database */
					_str++;
					ch = 0xffffffff; /* in case 'getcode' messes up */
					if (namelen <= INT_MAX) {
						WRITE_CHAR(ch);
						continue;
					}
					message = "unknown Unicode character name";
				}
			}
			goto error;

		default:
			if (*_firstInvalidEscape == nullptr) {
				*_firstInvalidEscape = _str - 1; /* Back up one char, since we've
												already incremented _str. */
			}
			WRITE_ASCII_CHAR('\\');
			WRITE_CHAR(c);
			continue;
		}

incomplete:
		if (_consumed) {
			*_consumed = startinpos;
			break;
		}
error:
		KafSizeT endinpos = _str - starts;
		writer.minLength = end - _str + writer.pos;
		if (uStrDecode_callErrorHandlerWriter(
			_errors, &errorHandler,
			"unicodeescape", message,
			&starts, &end, &startinpos, &endinpos, &exc, &_str,
			&writer)) {
			goto onError;
		}

	#undef WRITE_ASCII_CHAR
	#undef WRITE_CHAR
	}

	KAF_XDECREF(errorHandler);
	KAF_XDECREF(exc);
	return _kafUStrWriter_finish(&writer);

onError:
	_kafUStrWriter_dealloc(&writer);
	KAF_XDECREF(errorHandler);
	KAF_XDECREF(exc);
	return nullptr;
}



static KafObject* uStr_encodeCallErrorhandler(const char* errors,
	KafObject** errorHandler, const char* encoding, const char* reason,
	KafObject* unicode, KafObject** exceptionObject, KafSizeT startpos,
	KafSizeT endpos, KafSizeT* newpos) { // 6988
	static const char* argparse = "On;encoding error handler must return (str/bytes, int) tuple";
	KafSizeT len{};
	KafObject* restuple{};
	KafObject* resunicode{};

	if (*errorHandler == nullptr) {
		//*errorHandler = kafCodec_lookupError(errors);
		if (*errorHandler == nullptr)
			return nullptr;
	}

	len = KAFUSTR_GET_LENGTH(unicode);

	//make_encodeException(exceptionObject,
	//	encoding, unicode, startpos, endpos, reason);
	if (*exceptionObject == nullptr)
		return nullptr;

	restuple = kafObject_callOneArg(*errorHandler, *exceptionObject);
	if (restuple == nullptr)
		return nullptr;
	if (!KAFTUPLE_CHECK(restuple)) {
		//kafErr_setString(_kafExcTypeError_, &argparse[3]);
		KAF_DECREF(restuple);
		return nullptr;
	}
	if (!kafArg_parseTuple(restuple, argparse,
		&resunicode, newpos)) {
		KAF_DECREF(restuple);
		return nullptr;
	}
	if (!KAFUSTR_CHECK(resunicode) and !KAFBYTES_CHECK(resunicode)) {
		kafErr_setString(_kafExcTypeError_, &argparse[3]);
		KAF_DECREF(restuple);
		return nullptr;
	}
	if (*newpos < 0)
		*newpos = len + *newpos;
	if (*newpos<0 || *newpos>len) {
		kafErr_format(_kafExcIndexError_, "موقع %zd من معالج الأخطاء أصبح خارج الحد", *newpos);
		KAF_DECREF(restuple);
		return nullptr;
	}
	KAF_INCREF(resunicode);
	KAF_DECREF(restuple);
	return resunicode;
}


/* create or adjust a UnicodeEncodeError */
static void make_encodeException(KafObject** _exceptionObject,
	const char* _encoding, KafObject* _unicode, KafSizeT _startpos,
	KafSizeT _endpos, const char* _reason) { // 6965
	if (*_exceptionObject == nullptr) {
		*_exceptionObject = kafObject_callFunction(
			_kafExcUnicodeEncodeError_, "sOnns",
			_encoding, _unicode, _startpos, _endpos, _reason);
	}
	else {
		if (kafUnicodeEncodeError_setStart(*_exceptionObject, _startpos))
			goto onError;
		if (kafUnicodeEncodeError_setEnd(*_exceptionObject, _endpos))
			goto onError;
		if (kafUnicodeEncodeError_setReason(*_exceptionObject, _reason))
			goto onError;
		return;
onError:
		KAF_CLEAR(*_exceptionObject);
	}
}

/* raises a UnicodeEncodeError */
static void raise_encodeException(KafObject** _exceptionObject,
	const char* _encoding, KafObject* _unicode, KafSizeT _startpos,
	KafSizeT _endpos, const char* _reason) { // 6991
	make_encodeException(_exceptionObject,
		_encoding, _unicode, _startpos, _endpos, _reason);
	if (*_exceptionObject != nullptr)
		kafCodec_strictErrors(*_exceptionObject);
}



static KafObject* uStr_encodeUcs1(KafObject* unicode,
	const char* errors, const KafUCS4 limit) { // 7044
	/* input state */
	KafSizeT pos = 0, size{};
	KafIntT kind{};
	const void* data{};
	/* pointer into the output */
	char* str{};
	const char* encoding = (limit == 256) ? "latin-1" : "ascii";
	const char* reason = (limit == 256) ? "الرمز ليس ضمن المدى(256)" : "الرمز ليس ضمن المدى(128)";
	KafObject* error_handler_obj = nullptr;
	KafObject* exc = nullptr;
	KafErrorHandler_ error_handler = KafErrorHandler_::Kaf_Error_Unknown;
	KafObject* rep = nullptr;
	/* output object */
	KafBytesWriter writer{};

	size = KAFUSTR_GET_LENGTH(unicode);
	kind = KAFUSTR_KIND(unicode);
	data = KAFUSTR_DATA(unicode);
	/* allocate enough for a simple encoding without
	   replacements, if we need more, we'll resize */
	if (size == 0)
		return kafBytes_fromStringAndSize(nullptr, 0);

	_kafBytesWriter_init(&writer);
	str = (char*)_kafBytesWriter_alloc(&writer, size);
	if (str == nullptr)
		return nullptr;

	while (pos < size) {
		KafUCS4 ch = KAFUSTR_READ(kind, data, pos);

		/* can we encode this? */
		if (ch < limit) {
			/* no overflow check, because we know that the space is enough */
			*str++ = (char)ch;
			++pos;
		}
		else {
			KafSizeT newpos{}, i{};
			/* startpos for collecting unencodable chars */
			KafSizeT collstart = pos;
			KafSizeT collend = collstart + 1;
			/* find all unecodable characters */

			while ((collend < size) and (KAFUSTR_READ(kind, data, collend) >= limit))
				++collend;

			/* Only overallocate the buffer if it's not the last write */
			writer.overAllocate = (collend < size);

			/* cache callback name lookup (if not done yet, i.e. it's the first error) */
			if (error_handler == KafErrorHandler_::Kaf_Error_Unknown)
				error_handler = kaf_getErrorHandler(errors);

			switch (error_handler) {
			case KafErrorHandler_::Kaf_Error_Strict:
				raise_encodeException(&exc, encoding, unicode, collstart, collend, reason);
				goto onError;

			case KafErrorHandler_::Kaf_Error_Replace:
				memset(str, '?', collend - collstart);
				str += (collend - collstart);
				KAF_FALLTHROUGH;
			case KafErrorHandler_::Kaf_Error_Ignore:
				pos = collend;
				break;

			case KafErrorHandler_::Kaf_Error_BackSlashReplace:
				/* subtract preallocated bytes */
				writer.minSize -= (collend - collstart);
				str = backSlash_replace(&writer, str,
					unicode, collstart, collend);
				if (str == nullptr)
					goto onError;
				pos = collend;
				break;

			case KafErrorHandler_::Kaf_Error_XMLCharRefReplace:
				/* subtract preallocated bytes */
				writer.minSize -= (collend - collstart);
				str = xmlCharRef_replace(&writer, str,
					unicode, collstart, collend);
				if (str == nullptr)
					goto onError;
				pos = collend;
				break;

			case KafErrorHandler_::Kaf_Error_SurrogateEscape:
				for (i = collstart; i < collend; ++i) {
					ch = KAFUSTR_READ(kind, data, i);
					if (ch < 0xdc80 || 0xdcff < ch) {
						/* Not a UTF-8b surrogate */
						break;
					}
					*str++ = (char)(ch - 0xdc00);
					++pos;
				}
				if (i >= collend)
					break;
				collstart = pos;
				KAF_FALLTHROUGH;

			default:
				rep = uStr_encodeCallErrorhandler(errors, &error_handler_obj,
					encoding, reason, unicode, &exc,
					collstart, collend, &newpos);
				if (rep == nullptr)
					goto onError;

				if (newpos < collstart) {
					writer.overAllocate = 1;
					str = (char*)_kafBytesWriter_prepare(&writer, str,
						collstart - newpos);
					if (str == nullptr)
						goto onError;
				}
				else {
					/* subtract preallocated bytes */
					writer.minSize -= newpos - collstart;
					/* Only overallocate the buffer if it's not the last write */
					writer.overAllocate = (newpos < size);
				}

				if (KAFBYTES_CHECK(rep)) {
					/* Directly copy bytes result to output. */
					str = (char*)_kafBytesWriter_writeBytes(&writer, str,
						KAFBYTES_AS_STRING(rep),
						KAFBYTES_GET_SIZE(rep));
				}
				else {

					if (limit == 256 ?
						KAFUSTR_KIND(rep) != KafUStrKind_::KafUStr_1Byte_Kind :
						!KAFUSTR_IS_ASCII(rep)) {
						/* Not all characters are smaller than limit */
						//raise_encodeException(&exc, encoding, unicode,
						//	collstart, collend, reason);
						goto onError;
					}
					str = (char*)_kafBytesWriter_writeBytes(&writer, str,
						KAFUSTR_DATA(rep),
						KAFUSTR_GET_LENGTH(rep));
				}
				if (str == nullptr)
					goto onError;

				pos = newpos;
				KAF_CLEAR(rep);
			}
		}
	}

	KAF_XDECREF(error_handler_obj);
	KAF_XDECREF(exc);
	return _kafBytesWriter_finish(&writer, str);

onError:
	KAF_XDECREF(rep);
	_kafBytesWriter_dealloc(&writer);
	KAF_XDECREF(error_handler_obj);
	KAF_XDECREF(exc);
	return nullptr;
}


KafObject* _kafUStr_asLatin1String(KafObject* unicode, const char* errors) { // 7221
	if (!KAFUSTR_CHECK(unicode)) {
		//kafErr_badArgument();
		return nullptr;
	}
	if (KAFUSTR_KIND(unicode) == KafUStrKind_::KafUStr_1Byte_Kind)
		return kafBytes_fromStringAndSize((const char*)KAFUSTR_DATA(unicode),
			KAFUSTR_GET_LENGTH(unicode));
	return uStr_encodeUcs1(unicode, errors, 256);
}


/* --- 7-bit ASCII Codec -------------------------------------------------- */

KafObject* kafUStr_decodeASCII(const char* _s,
	KafSizeT _size, const char* _errors) { // 7265
	const char* starts = _s;
	const char* e = _s + _size;
	KafObject* error_handler_obj = nullptr;
	KafObject* exc = nullptr;
	KafErrorHandler_ error_handler = KafErrorHandler_::Kaf_Error_Unknown;

	if (_size == 0) {
		KAF_RETURN_UNICODE_EMPTY;
	}

	/* ASCII is equivalent to the first 128 ordinals in Unicode. */
	if (_size == 1 and (unsigned char)_s[0] < 128) {
		return get_latin1Char((unsigned char)_s[0]);
	}

	// Shortcut for simple case
	KafObject* u = kafUStr_new(_size, 127);
	if (u == nullptr) {
		return nullptr;
	}
	KafSizeT outpos = ascii_decode(_s, e, KAFUSTR_1BYTE_DATA(u));
	if (outpos == _size) {
		return u;
	}

	KafUStrWriter writer{};
	_kafUStrWriter_initWithBuffer(&writer, u);
	writer.pos = outpos;

	_s += outpos;
	KafIntT kind = writer.kind;
	void* data = writer.data;
	KafSizeT startinpos{}, endinpos{};

	while (_s < e) {
		unsigned char c = (unsigned char)*_s;
		if (c < 128) {
			KAFUSTR_WRITE(kind, data, writer.pos, c);
			writer.pos++;
			++_s;
			continue;
		}

		/* byte outsize range 0x00..0x7f: call the error handler */

		if (error_handler == KafErrorHandler_::Kaf_Error_Unknown)
			error_handler = kaf_getErrorHandler(_errors);

		switch (error_handler) {
		case KafErrorHandler_::Kaf_Error_Replace:
		case KafErrorHandler_::Kaf_Error_SurrogateEscape:
			/* Fast-path: the error handler only writes one character,
			but we may switch to UCS2 at the first write */
			if (KAFUSTRWRITER_PREPAREKIND(&writer, KafUStrKind_::KafUStr_2Byte_Kind) < 0)
				goto onError;
			kind = writer.kind;
			data = writer.data;

			if (error_handler == KafErrorHandler_::Kaf_Error_Replace)
				KAFUSTR_WRITE(kind, data, writer.pos, 0xfffd);
			else
				KAFUSTR_WRITE(kind, data, writer.pos, c + 0xdc00);
			writer.pos++;
			++_s;
			break;

		case KafErrorHandler_::Kaf_Error_Ignore:
			++_s;
			break;

		default:
			startinpos = _s - starts;
			endinpos = startinpos + 1;
			if (uStrDecode_callErrorHandlerWriter(
				_errors, &error_handler_obj,
				"ascii", "الرمز ليس في المدى(128)",
				&starts, &e, &startinpos, &endinpos, &exc, &_s,
				&writer))
				goto onError;
			kind = writer.kind;
			data = writer.data;
		}
	}
	KAF_XDECREF(error_handler_obj);
	KAF_XDECREF(exc);
	return _kafUStrWriter_finish(&writer);

onError:
	_kafUStrWriter_dealloc(&writer);
	KAF_XDECREF(error_handler_obj);
	KAF_XDECREF(exc);
	return nullptr;
}


KafObject* _kafUStr_asASCIIString(KafObject* unicode, const char* errors) { // 7345
	if (!KAFUSTR_CHECK(unicode)) {
		//kafErr_badArgument();
		return nullptr;
	}
	/* Fast path: if it is an ASCII-only string, construct bytes object
	   directly. Else defer to above function to raise the exception. */
	if (KAFUSTR_IS_ASCII(unicode))
		return kafBytes_fromStringAndSize((const char*)KAFUSTR_DATA(unicode),
			KAFUSTR_GET_LENGTH(unicode));
	return uStr_encodeUcs1(unicode, errors, 128);
}



#ifdef _WINDOWS // 7366

/* --- MBCS codecs for Windows -------------------------------------------- */


 // 7370
#if SIZEOF_INT < SIZEOF_SIZE_T
#define NEED_RETRY
#endif

 // 7378
#define DECODING_CHUNK_SIZE (INT_MAX/4)




static DWORD encode_codePageFlags(UINT code_page, const char* errors) { // 7684
	if (code_page == CP_UTF8) {
		return WC_ERR_INVALID_CHARS;
	}
	else if (code_page == CP_UTF7) {
		/* CP_UTF7 only supports flags=0 */
		return 0;
	}
	else {
		if (errors != nullptr and strcmp(errors, "replace") == 0)
			return 0;
		else
			return WC_NO_BEST_FIT_CHARS;
	}
}


static KafIntT encode_codePageStrict(UINT code_page, KafObject** outbytes,
	KafObject* unicode, KafSizeT offset, KafIntT len, const char* errors) { // 7712
	BOOL usedDefaultChar = FALSE;
	BOOL* pusedDefaultChar = &usedDefaultChar;
	KafIntT outsize{};
	wchar_t* p{};
	KafSizeT size;
	const DWORD flags = encode_codePageFlags(code_page, nullptr);
	char* out{};
	KafObject* substring{};
	KafIntT ret = -1;


	if (code_page != CP_UTF8 && code_page != CP_UTF7)
		pusedDefaultChar = &usedDefaultChar;
	else
		pusedDefaultChar = nullptr;

	substring = kafUStr_subString(unicode, offset, offset + len);
	if (substring == nullptr)
		return -1;
	p = kafUStr_asWideCharString(substring, &size);
	KAF_CLEAR(substring);
	if (p == nullptr) {
		return -1;
	}

	/* First get the size of the result */
	outsize = WideCharToMultiByte(code_page, flags,
		p, (int)size,
		nullptr, 0,
		nullptr, pusedDefaultChar);
	if (outsize <= 0)
		goto error;
	/* If we used a default char, then we failed! */
	if (pusedDefaultChar and *pusedDefaultChar) {
		ret = -2;
		goto done;
	}

	if (*outbytes == nullptr) {
		/* Create string object */
		*outbytes = kafBytes_fromStringAndSize(nullptr, outsize);
		if (*outbytes == nullptr) {
			goto done;
		}
		out = KAFBYTES_AS_STRING(*outbytes);
	}
	else {
		/* Extend string object */
		const KafSizeT n = kafBytes_size(*outbytes);
		if (outsize > KAF_SIZET_MAX - n) {
			//kafErr_noMemory();
			goto done;
		}
		if (_kafBytes_resize(outbytes, n + outsize) < 0) {
			goto done;
		}
		out = KAFBYTES_AS_STRING(*outbytes) + n;
	}

	/* Do the conversion */
	outsize = WideCharToMultiByte(code_page, flags,
		p, (int)size,
		out, outsize,
		nullptr, pusedDefaultChar);
	if (outsize <= 0)
		goto error;
	if (pusedDefaultChar && *pusedDefaultChar) {
		ret = -2;
		goto done;
	}
	ret = 0;

done:
	kafMem_dataFree(p);
	return ret;

error:
	if (GetLastError() == ERROR_NO_UNICODE_TRANSLATION) {
		ret = -2;
		goto done;
	}
	//kafErr_setFromWindowsErr(0);
	goto done;
}


static KafObject* encode_codePage(KafIntT code_page,
	KafObject* unicode, const char* errors) { // 7992
	KafSizeT len{};
	KafObject* outbytes = nullptr;
	KafSizeT offset{};
	KafIntT chunk_len{}, ret{}, done{};

	if (!KAFUSTR_CHECK(unicode)) {
		//kafErr_badArgument();
		return nullptr;
	}

	len = KAFUSTR_GET_LENGTH(unicode);

	if (code_page < 0) {
		//kafErr_setString(_kafExcValueError_, "invalid code page number");
		return nullptr;
	}

	if (len == 0)
		return kafBytes_fromStringAndSize(nullptr, 0);

	offset = 0;
	do {
	#ifdef NEED_RETRY
		if (len > DECODING_CHUNK_SIZE) {
			chunk_len = DECODING_CHUNK_SIZE;
			done = 0;
		}
		else
		#endif
		{
			chunk_len = (int)len;
			done = 1;
		}

		ret = encode_codePageStrict(code_page, &outbytes,
			unicode, offset, chunk_len,
			errors);
		//if (ret == -2)
		//	ret = encode_codePageErrors(code_page, &outbytes,
		//		unicode, offset,
		//		chunk_len, errors);
		if (ret < 0) {
			KAF_XDECREF(outbytes);
			return nullptr;
		}

		offset += chunk_len;
		len -= chunk_len;
	}
	while (!done);

	return outbytes;
}





KafObject* kafUStr_encodeCodePage(KafIntT code_page,
	KafObject* unicode, const char* errors) { // 8051
	return encode_codePage(code_page, unicode, errors);
}




#endif /* _WINDOWS */ // 8067








KafObject* _kafUStr_transformDecimalAndSpaceToASCII(KafObject* unicode) { // 9285
	if (!KAFUSTR_CHECK(unicode)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	if (KAFUSTR_CHECK(unicode) //* kaf //* review //* todo
		or KAFUSTR_IS_ASCII(unicode)) {
		/* If the string is already ASCII, just return the same string */
		return KAF_NEWREF(unicode);
	}

	KafSizeT len = KAFUSTR_GET_LENGTH(unicode);
	KafObject* result = kafUStr_new(len, 127);
	if (result == nullptr) {
		return nullptr;
	}

	KafUCS1* out = KAFUSTR_1BYTE_DATA(result);
	KafIntT kind = KAFUSTR_KIND(unicode);
	const void* data = KAFUSTR_DATA(unicode);
	KafSizeT i{};
	for (i = 0; i < len; ++i) {
		KafUCS4 ch = KAFUSTR_READ(kind, data, i);
		if (ch < 127) {
			out[i] = ch;
		}
		else if (kafUStr_isSpace(ch)) {
			out[i] = ' ';
		}
		else {
			KafIntT decimal = KAF_USTR_TODECIMAL(ch);
			if (decimal < 0) {
				out[i] = '?';
				out[i + 1] = '\0';
				KAFUSTR_LENGTH(result) = i + 1;
				break;
			}
			out[i] = '0' + decimal;
		}
	}

	return result;
}



/* ------------------------------------------ Helpers ------------------------------------------ */

// 9318
#define ADJUST_INDICES(_start, _end, _len) \
    do {                                \
        if (_end > _len) {                \
            _end = _len;                  \
        }                               \
        else if (_end < 0) {             \
            _end += _len;                 \
            if (_end < 0) {              \
                _end = 0;                \
            }                           \
        }                               \
        if (_start < 0) {                \
            _start += _len;               \
            if (_start < 0) {            \
                _start = 0;              \
            }                           \
        }                               \
    } while (0)


static KafSizeT any_findSlice(KafObject* s1, KafObject* s2,
	KafSizeT start, KafSizeT end, KafIntT direction) { // 9372
	KafIntT kind1{}, kind2{};
	const void *buf1{}, * buf2{};
	KafSizeT len1{}, len2{}, result{};

	kind1 = KAFUSTR_KIND(s1);
	kind2 = KAFUSTR_KIND(s2);
	if (kind1 < kind2)
		return -1;

	len1 = KAFUSTR_GET_LENGTH(s1);
	len2 = KAFUSTR_GET_LENGTH(s2);
	ADJUST_INDICES(start, end, len1);
	if (end - start < len2)
		return -1;

	buf1 = KAFUSTR_DATA(s1);
	buf2 = KAFUSTR_DATA(s2);
	if (len2 == 1) {
		KafUCS4 ch = KAFUSTR_READ(kind2, buf2, 0);
		result = find_char((const char *)buf1 + kind1*start,
			kind1, end - start, ch, direction);
		if (result == -1)
			return -1;
		else
			return start + result;
	}

	if (kind2 != kind1) {
		buf2 = uStr_asKind(kind2, buf2, len2, kind1);
		if (!buf2)
			return -2;
	}

	if (direction > 0) {
		switch (kind1) {
		case KafUStrKind_::KafUStr_1Byte_Kind:
			if (KAFUSTR_IS_ASCII(s1) and KAFUSTR_IS_ASCII(s2))
				result = asciiLib_findSlice((KafUCS1*)buf1, len1, (KafUCS1*)buf2, len2, start, end);
			else
				result = ucs1Lib_findSlice((KafUCS1*)buf1, len1, (KafUCS1*)buf2, len2, start, end);
			break;
		case KafUStrKind_::KafUStr_2Byte_Kind:
			result = ucs2Lib_findSlice((KafUCS2*)buf1, len1, (KafUCS2*)buf2, len2, start, end);
			break;
		case KafUStrKind_::KafUStr_4Byte_Kind:
			result = ucs4Lib_findSlice((KafUCS4*)buf1, len1, (KafUCS4*)buf2, len2, start, end);
			break;
		default:
			KAF_UNREACHABLE();
		}
	}
	else {
		switch (kind1) {
		case KafUStrKind_::KafUStr_1Byte_Kind:
			if (KAFUSTR_IS_ASCII(s1) and KAFUSTR_IS_ASCII(s2))
				result = asciiLib_rfindSlice((KafUCS1*)buf1, len1, (KafUCS1*)buf2, len2, start, end);
			else
				result = ucs1Lib_rfindSlice((KafUCS1*)buf1, len1, (KafUCS1*)buf2, len2, start, end);
			break;
		case KafUStrKind_::KafUStr_2Byte_Kind:
			result = ucs2Lib_rfindSlice((KafUCS2*)buf1, len1, (KafUCS2*)buf2, len2, start, end);
			break;
		case KafUStrKind_::KafUStr_4Byte_Kind:
			result = ucs4Lib_rfindSlice((KafUCS4*)buf1, len1, (KafUCS4*)buf2, len2, start, end);
			break;
		default:
			KAF_UNREACHABLE();
		}
	}

	if (kind2 != kind1)
		kafMem_dataFree((void *)buf2);

	return result;
}



#include "StringLib/LocaleUtil.h" // 9456

KafSizeT _kafUStr_insertThousandsGrouping(
	KafUStrWriter* _writer, KafSizeT _nBuffer,
	KafObject* _digits, KafSizeT _dPos,
	KafSizeT _nDigits, KafSizeT _minWidth,
	const char* _grouping, KafObject* _thousandsSep,
	KafUCS4* _maxchar) { // 9481

	_minWidth = KAF_MAX(0, _minWidth);

	KafSizeT count = 0;
	KafSizeT nZeros{};
	KafIntT loopBroken = 0;
	KafIntT useSeparator = 0; /* First time through, don't append the
	separator. They only go between
	groups. */
	KafSizeT bufferPos{};
	KafSizeT digitsPos{};
	KafSizeT len{};
	KafSizeT nChars{};
	KafSizeT remaining = _nDigits; /* Number of chars remaining to
	be looked at */
	/* A generator that returns all of the grouping widths, until it
	returns 0. */
	GroupGenerator groupgen{};
	groupGenerator_init(&groupgen, _grouping);
	const KafSizeT thousandsSepLen = KAFUSTR_GET_LENGTH(_thousandsSep);

	digitsPos = _dPos + _nDigits;
	if (_writer) {
		bufferPos = _writer->pos + _nBuffer;
	}
	else {
		bufferPos = _nBuffer;
	}

	if (!_writer) {
		*_maxchar = 127;
	}

	while ((len = groupGenerator_next(&groupgen)) > 0) {
		len = KAF_MIN(len, KAF_MAX(KAF_MAX(remaining, _minWidth), 1));
		nZeros = KAF_MAX(0, len - remaining);
		nChars = KAF_MAX(0, KAF_MIN(remaining, len));

		/* Use nZero zero's and nChars chars */

		/* Count only, don't do anything. */
		count += (useSeparator ? thousandsSepLen : 0) + nZeros + nChars;

		/* Copy into the writer. */
		insertThousandsGrouping_fill(_writer, &bufferPos,
			_digits, &digitsPos,
			nChars, nZeros,
			useSeparator ? _thousandsSep : nullptr,
			thousandsSepLen, _maxchar);

		/* Use a separator next time. */
		useSeparator = 1;

		remaining -= nChars;
		_minWidth -= len;

		if (remaining <= 0 and _minWidth <= 0) {
			loopBroken = 1;
			break;
		}
		_minWidth -= thousandsSepLen;
	}
	if (!loopBroken) {
		/* We left the loop without using a break statement. */

		len = KAF_MAX(KAF_MAX(remaining, _minWidth), 1);
		nZeros = KAF_MAX(0, len - remaining);
		nChars = KAF_MAX(0, KAF_MIN(remaining, len));

		/* Use nZero zero's and nChars chars */
		count += (useSeparator ? thousandsSepLen : 0) + nZeros + nChars;

		/* Copy into the writer. */
		insertThousandsGrouping_fill(_writer, &bufferPos,
			_digits, &digitsPos,
			nChars, nZeros,
			useSeparator ? _thousandsSep : nullptr,
			thousandsSepLen, _maxchar);
	}
	return count;
}





KafSizeT kafUStr_findChar(KafObject* _str, KafUCS4 _ch,
	KafSizeT _start, KafSizeT _end, KafIntT _direction) { // 9582
	KafIntT kind{};
	KafSizeT len_{}, result{};
	len_ = KAFUSTR_GET_LENGTH(_str);
	ADJUST_INDICES(_start, _end, len_);
	if (_end - _start < 1)
		return -1;
	kind = KAFUSTR_KIND(_str);
	result = find_char(KAFUSTR_1BYTE_DATA(_str) + kind * _start,
		kind, _end - _start, _ch, _direction);
	if (result == -1)
		return -1;
	else
		return _start + result;
}




static KafIntT tail_match(KafObject* _self,
	KafObject* _subString, KafSizeT _start,
	KafSizeT _end, KafIntT _direction) { // 9636
	KafIntT kindSelf{};
	KafIntT kindSub{};
	const void* dataSelf{};
	const void* dataSub{};
	KafSizeT offset{};
	KafSizeT i{};
	KafSizeT endSub{};

	ADJUST_INDICES(_start, _end, KAFUSTR_GET_LENGTH(_self));
	_end -= KAFUSTR_GET_LENGTH(_subString);
	if (_end < _start)
		return 0;

	if (KAFUSTR_GET_LENGTH(_subString) == 0)
		return 1;

	kindSelf = KAFUSTR_KIND(_self);
	dataSelf = KAFUSTR_DATA(_self);
	kindSub = KAFUSTR_KIND(_subString);
	dataSub = KAFUSTR_DATA(_subString);
	endSub = KAFUSTR_GET_LENGTH(_subString) - 1;

	if (_direction > 0)
		offset = _end;
	else
		offset = _start;

	if (KAFUSTR_READ(kindSelf, dataSelf, offset) ==
		KAFUSTR_READ(kindSub, dataSub, 0) &&
		KAFUSTR_READ(kindSelf, dataSelf, offset + endSub) ==
		KAFUSTR_READ(kindSub, dataSub, endSub)) {
		/* If both are of the same kind, memcmp is sufficient */
		if (kindSelf == kindSub) {
			return ! memcmp((char *)dataSelf +
				(offset * KAFUSTR_KIND(_subString)),
				dataSub,
				KAFUSTR_GET_LENGTH(_subString) *
				KAFUSTR_KIND(_subString));
		}
		/* otherwise we have to compare each character by first accessing it */
		else {
			/* We do not need to compare 0 and len(substring)-1 because
			the if statement above ensured already that they are equal
			when we end up here. */
			for (i = 1; i < endSub; ++i) {
				if (KAFUSTR_READ(kindSelf, dataSelf, offset + i) !=
					KAFUSTR_READ(kindSub, dataSub, i))
					return 0;
			}
			return 1;
		}
	}

	return 0;
}


static KafObject* ascii_upperOrLower(KafObject* self, KafIntT lower) { // 9713
	KafSizeT len = KAFUSTR_GET_LENGTH(self);
	const char* data = (const char*)KAFUSTR_DATA(self);
	char* resdata{};
	KafObject* res{};

	res = kafUStr_new(len, 127);
	if (res == nullptr)
		return nullptr;
	resdata = (char*)KAFUSTR_DATA(res);
	if (lower)
		_kafBytes_lower(resdata, data, len);
	else
		_kafBytes_upper(resdata, data, len);
	return res;
}

static KafUCS4 handle_capitalSigma(KafIntT kind, const void* data,
	KafSizeT length, KafSizeT i) { // 9732
	KafSizeT j{};
	KafIntT final_sigma{};
	KafUCS4 c = 0;
	for (j = i - 1; j >= 0; j--) {
		c = KAFUSTR_READ(kind, data, j);
		if (!_kafUStr_isCaseIgnorable(c))
			break;
	}
	final_sigma = j >= 0 and _kafUStr_isCased(c);
	if (final_sigma) {
		for (j = i + 1; j < length; j++) {
			c = KAFUSTR_READ(kind, data, j);
			if (!_kafUStr_isCaseIgnorable(c))
				break;
		}
		final_sigma = j == length or !_kafUStr_isCased(c);
	}
	return (final_sigma) ? 0x3C2 : 0x3C3;
}

static KafIntT lower_ucs4(KafIntT _kind, const void* _data, KafSizeT _length,
	KafSizeT _i, KafUCS4 _c, KafUCS4* _mapped) { // 9761
	/* Obscure special case. */
	if (_c == 0x3A3) {
		_mapped[0] = handle_capitalSigma(_kind, _data, _length, _i);
		return 1;
	}
	return _kafUStr_toLowerFull(_c, _mapped);
}

static KafSizeT do_upperOrLower(KafIntT _kind, const void* _data, KafSizeT _length,
	KafUCS4* _res, KafUCS4* _maxchar, KafIntT _lower) { // 9822
	KafSizeT i{}, k = 0;

	for (i = 0; i < _length; i++) {
		KafUCS4 c = KAFUSTR_READ(_kind, _data, i), mapped[3];
		KafIntT n_res{}, j{};
		if (_lower)
			n_res = lower_ucs4(_kind, _data, _length, i, c, mapped);
		else
			n_res = _kafUStr_toUpperFull(c, mapped);
		for (j = 0; j < n_res; j++) {
			*_maxchar = KAF_MAX(*_maxchar, mapped[j]);
			_res[k++] = mapped[j];
		}
	}
	return k;
}




static KafSizeT do_lower(KafIntT _kind, const void* _data,
	KafSizeT _length, KafUCS4* _res, KafUCS4* _maxchar) { // 9849
	return do_upperOrLower(_kind, _data, _length, _res, _maxchar, 1);
}

static KafObject* case_operation(KafObject* self,
	KafSizeT(*perform)(KafIntT, const void*, KafSizeT, KafUCS4*, KafUCS4*)) { // 9899
	KafObject* res = nullptr;
	KafSizeT length, newlength = 0;
	KafIntT kind{}, outkind{};
	const void* data{};
	void* outdata{};
	KafUCS4 maxchar = 0, * tmp{}, * tmpend{};

	kind = KAFUSTR_KIND(self);
	data = KAFUSTR_DATA(self);
	length = KAFUSTR_GET_LENGTH(self);
	if ((size_t)length > KAF_SIZET_MAX / (3 * sizeof(KafUCS4))) {
		kafErr_setString(_kafExcOverflowError_, "النص طويل جداً");
		return nullptr;
	}
	tmp = (KafUCS4*)kafMem_dataAlloc(sizeof(KafUCS4) * 3 * length);
	//if (tmp == nullptr)
	//	return kafErr_noMemory();
	newlength = perform(kind, data, length, tmp, &maxchar);
	res = kafUStr_new(newlength, maxchar);
	if (res == nullptr)
		goto leave;
	tmpend = tmp + newlength;
	outdata = KAFUSTR_DATA(res);
	outkind = KAFUSTR_KIND(res);
	switch (outkind) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		KAFUSTR_CONVERT_BYTES(KafUCS4, KafUCS1, tmp, tmpend, outdata); //* review
		break;
	case KafUStrKind_::KafUStr_2Byte_Kind:
		KAFUSTR_CONVERT_BYTES(KafUCS4, KafUCS2, tmp, tmpend, outdata); //* review
		break;
	case KafUStrKind_::KafUStr_4Byte_Kind:
		memcpy(outdata, tmp, sizeof(KafUCS4) * newlength);
		break;
	default:
		KAF_UNREACHABLE();
	}
leave:
	kafMem_dataFree(tmp);
	return res;
}

KafObject* kafUStr_join(KafObject* _separator, KafObject* _seq) { // 9910
	KafObject* res{};
	KafObject* fSeq{};
	KafSizeT seqLen{};
	KafObject** items{};

	fSeq = kafSequence_fast(_seq, "يمكن ربط أنواع يمكن التكرار عليها فقط مثل الحاويات 'مصفوفة، مترابطة ...'");
	if (fSeq == nullptr) {
		return nullptr;
	}

	KAF_BEGIN_CRITICAL_SECTION_SEQUENCE_FAST(_seq);

	items = KAFSEQUENCE_FAST_ITEMS(fSeq);
	seqLen = KAFSEQUENCE_FAST_GET_SIZE(fSeq);
	res = kafUStr_joinArray(_separator, items, seqLen);

	KAF_END_CRITICAL_SECTION_SEQUENCE_FAST();

	KAF_DECREF(fSeq);
	return res;
}

KafObject* kafUStr_joinArray(KafObject* _separator,
	KafObject* const* _items, KafSizeT _seqLen) { // 9935
	KafObject* res_ = nullptr; /* the result */
	KafObject* sep_ = nullptr;
	KafSizeT sepLen{};
	KafObject* item{};
	KafSizeT sz_{}, i_{}, resOffset{};
	KafUCS4 maxChar{};
	KafUCS4 itemMaxChar{};
	KafIntT useMemCpy{};
	unsigned char* resData = nullptr, * sepData = nullptr;
	KafObject* lastObj{};
	KafIntT kind = 0;

	if (_seqLen == 0) {
		KAF_RETURN_UNICODE_EMPTY;
	}

	lastObj = nullptr;
	if (_seqLen == 1) {
		if (KAFUSTR_CHECKEXACT(_items[0])) {
			res_ = _items[0];
			return KAF_NEWREF(res_);
		}
		sepLen = 0;
		maxChar = 0;
	}
	else {
		if (_separator == nullptr) {
			sep_ = kafUStr_fromOrdinal(' ');
			if (!sep_)
				goto onError;
			sepLen = 1;
			maxChar = 32;
		}
		else {
			if (!KAFUSTR_CHECK(_separator)) {
				//kafErr_format(_kafExcTypeError_,
					//"separator: expected str instance,"
					//" %.80s found",
					//KAF_TYPE(_separator)->name);
				goto onError;
			}
			sep_ = _separator;
			sepLen = KAFUSTR_GET_LENGTH(_separator);
			maxChar = KAFUSTR_MAX_CHAR_VALUE(_separator);

			KAF_INCREF(sep_);
		}
		lastObj = sep_;
	}

	sz_ = 0;
	useMemCpy = 1;
	for (i_ = 0; i_ < _seqLen; i_++) {
		KafUSizeT addSZ{};
		item = _items[i_];
		if (!KAFUSTR_CHECK(item)) {
			//kafErr_format(_kafExcTypeError_,
				//"sequence item %zd: expected str instance,"
				//" %.80s found",
				//i, KAF_TYPE(item)->name);
			goto onError;
		}
		addSZ = KAFUSTR_GET_LENGTH(item);
		itemMaxChar = KAFUSTR_MAX_CHAR_VALUE(item);
		maxChar = KAF_MAX(maxChar, itemMaxChar);
		if (i_ != 0) {
			addSZ += sepLen;
		}
		if (addSZ > (KafUSizeT)(KAF_SIZET_MAX - sz_)) {
			kafErr_setString(_kafExcOverflowError_,
				"نتائج ضم() طويلة جداً ولا يمكن تخزينها في نوع نصوص كاف");
			goto onError;
		}
		sz_ += addSZ;
		if (useMemCpy and lastObj != nullptr) {
			if (KAFUSTR_KIND(lastObj) != KAFUSTR_KIND(item))
				useMemCpy = 0;
		}
		lastObj = item;
	}

	res_ = kafUStr_new(sz_, maxChar);
	if (res_ == nullptr)
		goto onError;

	/* Catenate everything. */
	if (useMemCpy) {
		resData = KAFUSTR_1BYTE_DATA(res_);
		kind = KAFUSTR_KIND(res_);
		if (sepLen != 0)
			sepData = KAFUSTR_1BYTE_DATA(sep_);
	}

	if (useMemCpy) {
		for (i_ = 0; i_ < _seqLen; ++i_) {
			KafSizeT itemlen{};
			item = _items[i_];

			/* Copy item, and maybe the separator. */
			if (i_ and sepLen != 0) {
				memcpy(resData,
					sepData,
					kind * sepLen);
				resData += kind * sepLen;
			}

			itemlen = KAFUSTR_GET_LENGTH(item);
			if (itemlen != 0) {
				memcpy(resData,
					KAFUSTR_DATA(item),
					kind * itemlen);
				resData += kind * itemlen;
			}
		}
	}
	else {
		for (i_ = 0, resOffset = 0; i_ < _seqLen; ++i_) {
			KafSizeT itemlen{};
			item = _items[i_];

			if (i_ and sepLen != 0) {
				_kafUStr_fastCopyCharacters(res_, resOffset, sep_, 0, sepLen);
				resOffset += sepLen;
			}

			itemlen = KAFUSTR_GET_LENGTH(item);
			if (itemlen != 0) {
				_kafUStr_fastCopyCharacters(res_, resOffset, item, 0, itemlen);
				resOffset += itemlen;
			}
		}
	}

	KAF_XDECREF(sep_);
	return res_;

onError:
	KAF_XDECREF(sep_);
	KAF_XDECREF(res_);
	return nullptr;
}



void _kafUStr_fastFill(KafObject* _unicode, KafSizeT _start,
	KafSizeT _length, KafUCS4 _fillChar) { // 10101
	const KafIntT kind = KAFUSTR_KIND(_unicode);
	void* data = KAFUSTR_DATA(_unicode);
	uStr_fill(kind, data, _fillChar, _start, _length);
}

KafSizeT kafUStr_fill(KafObject* _unicode, KafSizeT _start,
	KafSizeT _length, KafUCS4 _fillChar) { // 10114
	KafSizeT maxlen{};

	if (!KAFUSTR_CHECK(_unicode)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	if (uStr_checkModifiable(_unicode))
		return -1;

	if (_start < 0) {
		kafErr_setString(_kafExcIndexError_, "مؤشر النص خارج النطاق");
		return -1;
	}
	if (_fillChar > KAFUSTR_MAX_CHAR_VALUE(_unicode)) {
		kafErr_setString(_kafExcValueError_,
			"الحروف المحشورة اكبر من "
			"الحد الأقصى لعدد حروف النص");
		return -1;
	}

	maxlen = KAFUSTR_GET_LENGTH(_unicode) - _start;
	_length = KAF_MIN(maxlen, _length);
	if (_length <= 0)
		return 0;

	_kafUStr_fastFill(_unicode, _start, _length, _fillChar);
	return _length;
}


static KafObject* split(KafObject* _self,
	KafObject* _subString, KafSizeT _maxCount) { // 10258
	KafIntT kind1{}, kind2{};
	const void* buf1{}, * buf2{};
	KafSizeT len1{}, len2{};
	KafObject* out{};
	len1 = KAFUSTR_GET_LENGTH(_self);
	kind1 = KAFUSTR_KIND(_self);

	if (_subString == nullptr) {
		if (_maxCount < 0) {
			_maxCount = (len1 - 1) / 2 + 1;
		}
		switch (kind1) {
		case KafUStrKind_::KafUStr_1Byte_Kind:
			if (KAFUSTR_IS_ASCII(_self))
				return asciiLib_splitWhitespace(
					_self, KAFUSTR_1BYTE_DATA(_self),
					len1, _maxCount
				);
			else
				return ucs1Lib_splitWhitespace(
					_self, KAFUSTR_1BYTE_DATA(_self),
					len1, _maxCount
				);
		case KafUStrKind_::KafUStr_2Byte_Kind:
			return ucs2Lib_splitWhitespace(
				_self, KAFUSTR_2BYTE_DATA(_self),
				len1, _maxCount
			);
		case KafUStrKind_::KafUStr_4Byte_Kind:
			return ucs4Lib_splitWhitespace(
				_self, KAFUSTR_4BYTE_DATA(_self),
				len1, _maxCount
			);
		default:
			KAF_UNREACHABLE();
		}
	}

	kind2 = KAFUSTR_KIND(_subString);
	len2 = KAFUSTR_GET_LENGTH(_subString);
	if (_maxCount < 0) {
		// if len2 == 0, it will raise ValueError.
		_maxCount = len2 == 0 ? 0 : (len1 / len2) + 1;
		// handle expected overflow case: (KAF_SIZET_MAX / 1) + 1
		_maxCount = _maxCount < 0 ? len1 : _maxCount;
	}
	if (kind1 < kind2 or len1 < len2) {
		out = kafList_new(1);
		if (out == nullptr)
			return nullptr;
		KAFLIST_SET_ITEM(out, 0, KAF_NEWREF(_self));
		return out;
	}
	buf1 = KAFUSTR_DATA(_self);
	buf2 = KAFUSTR_DATA(_subString);
	if (kind2 != kind1) {
		buf2 = uStr_asKind(kind2, buf2, len2, kind1);
		if (!buf2)
			return nullptr;
	}

	switch (kind1) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		if (KAFUSTR_IS_ASCII(_self) and KAFUSTR_IS_ASCII(_subString))
			out = asciiLib_split(
				_self, (const KafUCS1*)buf1, len1, (const KafUCS1*)buf2, len2, _maxCount);
		else
			out = ucs1Lib_split(
				_self, (const KafUCS1*)buf1, len1, (const KafUCS1*)buf2, len2, _maxCount);
		break;
	case KafUStrKind_::KafUStr_2Byte_Kind:
		out = ucs2Lib_split(
			_self, (const KafUCS2*)buf1, len1, (const KafUCS2*)buf2, len2, _maxCount);
		break;
	case KafUStrKind_::KafUStr_4Byte_Kind:
		out = ucs4Lib_split(
			_self, (const KafUCS4*)buf1, len1, (const KafUCS4*)buf2, len2, _maxCount);
		break;
	default:
		out = nullptr;
	}
	if (kind2 != kind1)
		kafMem_dataFree((void*)buf2);
	return out;
}

static KafObject* rsplit(KafObject* self,
	KafObject *substring, KafSizeT maxcount) { // 10350
	KafIntT kind1{}, kind2{};
	const void *buf1{}, * buf2{};
	KafSizeT len1{}, len2{};
	KafObject* out{};

	len1 = KAFUSTR_GET_LENGTH(self);
	kind1 = KAFUSTR_KIND(self);

	if (substring == nullptr) {
		if (maxcount < 0) {
			maxcount = (len1 - 1) / 2 + 1;
		}
		switch (kind1) {
		case KafUStrKind_::KafUStr_1Byte_Kind:
			if (KAFUSTR_IS_ASCII(self))
				return asciiLib_rsplitWhitespace(
					self,  KAFUSTR_1BYTE_DATA(self),
					len1, maxcount
				);
			else
				return ucs1Lib_rsplitWhitespace(
					self,  KAFUSTR_1BYTE_DATA(self),
					len1, maxcount
				);
		case KafUStrKind_::KafUStr_2Byte_Kind:
			return ucs2Lib_rsplitWhitespace(
				self,  KAFUSTR_2BYTE_DATA(self),
				len1, maxcount
			);
		case KafUStrKind_::KafUStr_4Byte_Kind:
			return ucs4Lib_rsplitWhitespace(
				self,  KAFUSTR_4BYTE_DATA(self),
				len1, maxcount
			);
		default:
			KAF_UNREACHABLE();
		}
	}
	kind2 = KAFUSTR_KIND(substring);
	len2 = KAFUSTR_GET_LENGTH(substring);
	if (maxcount < 0) {
		// if len2 == 0, it will raise ValueError.
		maxcount = len2 == 0 ? 0 : (len1 / len2) + 1;
		// handle expected overflow case: (KAF_SIZET_MAX / 1) + 1
		maxcount = maxcount < 0 ? len1 : maxcount;
	}
	if (kind1 < kind2 or len1 < len2) {
		out = kafList_new(1);
		if (out == nullptr)
			return nullptr;
		KAFLIST_SET_ITEM(out, 0, KAF_NEWREF(self));
		return out;
	}
	buf1 = KAFUSTR_DATA(self);
	buf2 = KAFUSTR_DATA(substring);
	if (kind2 != kind1) {
		buf2 = uStr_asKind(kind2, buf2, len2, kind1);
		if (!buf2)
			return nullptr;
	}

	switch (kind1) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		if (KAFUSTR_IS_ASCII(self) and KAFUSTR_IS_ASCII(substring))
			out = asciiLib_rsplit(
				self, (const KafUCS1*)buf1, len1, (const KafUCS1*)buf2, len2, maxcount);
		else
			out = ucs1Lib_rsplit(
				self,  (const KafUCS1*)buf1, len1, (const KafUCS1*)buf2, len2, maxcount);
		break;
	case KafUStrKind_::KafUStr_2Byte_Kind:
		out = ucs2Lib_rsplit(
			self,  (const KafUCS2*)buf1, len1, (const KafUCS2*)buf2, len2, maxcount);
		break;
	case KafUStrKind_::KafUStr_4Byte_Kind:
		out = ucs4Lib_rsplit(
			self,  (const KafUCS4*)buf1, len1, (const KafUCS4*)buf2, len2, maxcount);
		break;
	default:
		out = nullptr;
	}
	if (kind2 != kind1)
		kafMem_dataFree((void*)buf2);
	return out;
}

static KafSizeT anyLib_find(KafIntT _kind, KafObject* _str1,
	const void* _buf1, KafSizeT _len1, KafObject* _str2,
	const void* _buf2, KafSizeT _len2, KafSizeT _offset) { // 10407
	switch (_kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		if (KAFUSTR_IS_ASCII(_str1) and KAFUSTR_IS_ASCII(_str2))
			return asciiLib_find((const KafUCS1*)_buf1, _len1, (const KafUCS1*)_buf2, _len2, _offset);
		else
			return ucs1Lib_find((const KafUCS1*)_buf1, _len1, (const KafUCS1*)_buf2, _len2, _offset);
	case KafUStrKind_::KafUStr_2Byte_Kind:
		return ucs2Lib_find((const KafUCS2*)_buf1, _len1, (const KafUCS2*)_buf2, _len2, _offset);
	case KafUStrKind_::KafUStr_4Byte_Kind:
		return ucs4Lib_find((const KafUCS4*)_buf1, _len1, (const KafUCS4*)_buf2, _len2, _offset);
	}
	KAF_UNREACHABLE();
}

static KafSizeT anyLib_count(KafIntT _kind, KafObject* _sstr,
	const void* _sbuf, KafSizeT _slen, KafObject* _str1,
	const void* _buf1, KafSizeT _len1, KafSizeT _maxCount) { // 10425
	switch (_kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		return ucs1Lib_count((const KafUCS1*)_sbuf, _slen, (const KafUCS1*)_buf1, _len1, _maxCount);
	case KafUStrKind_::KafUStr_2Byte_Kind:
		return ucs2Lib_count((const KafUCS2*)_sbuf, _slen, (const KafUCS2*)_buf1, _len1, _maxCount);
	case KafUStrKind_::KafUStr_4Byte_Kind:
		return ucs4Lib_count((const KafUCS4*)_sbuf, _slen, (const KafUCS4*)_buf1, _len1, _maxCount);
	}
	KAF_UNREACHABLE();
}

static void replace_1charInplace(KafObject* _u, KafSizeT _pos,
	KafUCS4 _u1, KafUCS4 _u2, KafSizeT _maxCount) { // 10440
	KafIntT kind = KAFUSTR_KIND(_u);
	void* data = KAFUSTR_DATA(_u);
	KafSizeT len = KAFUSTR_GET_LENGTH(_u);
	if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		ucs1Lib_replace1CharInplace((KafUCS1*)data + _pos,
			(KafUCS1*)data + len,
			_u1, _u2, _maxCount);
	}
	else if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
		ucs2Lib_replace1CharInplace((KafUCS2*)data + _pos,
			(KafUCS2*)data + len,
			_u1, _u2, _maxCount);
	}
	else {
		ucs4Lib_replace1CharInplace((KafUCS4*)data + _pos,
			(KafUCS4*)data + len,
			_u1, _u2, _maxCount);
	}
}


static KafObject* replace(KafObject* _self, KafObject* _str1,
	KafObject* _str2, KafSizeT _maxCount) { // 10465

	KafObject* u{};
	const char* sbuf = (const char*)KAFUSTR_DATA(_self);
	const void* buf1 = KAFUSTR_DATA(_str1);
	const void* buf2 = KAFUSTR_DATA(_str2);
	KafIntT srelease = 0, release1 = 0, release2 = 0;
	KafIntT skind = KAFUSTR_KIND(_self);
	KafIntT kind1 = KAFUSTR_KIND(_str1);
	KafIntT kind2 = KAFUSTR_KIND(_str2);
	KafSizeT slen = KAFUSTR_GET_LENGTH(_self);
	KafSizeT len1 = KAFUSTR_GET_LENGTH(_str1);
	KafSizeT len2 = KAFUSTR_GET_LENGTH(_str2);
	KafIntT mayshrink{};
	KafUCS4 maxchar{}, maxchar_str1{}, maxchar_str2{};

	if (slen < len1)
		goto nothing;

	if (_maxCount < 0)
		_maxCount = KAF_SIZET_MAX;
	else if (_maxCount == 0)
		goto nothing;

	if (_str1 == _str2)
		goto nothing;

	maxchar = KAFUSTR_MAX_CHAR_VALUE(_self);
	maxchar_str1 = KAFUSTR_MAX_CHAR_VALUE(_str1);
	if (maxchar < maxchar_str1)
		/* substring too wide to be present */
		goto nothing;
	maxchar_str2 = KAFUSTR_MAX_CHAR_VALUE(_str2);
	/* Replacing str1 with str2 may cause a maxchar reduction in the
	   result string. */
	mayshrink = (maxchar_str2 < maxchar_str1) and (maxchar == maxchar_str1);
	maxchar = KAF_MAX(maxchar, maxchar_str2);

	if (len1 == len2) {
		/* same length */
		if (len1 == 0)
			goto nothing;
		if (len1 == 1) {
			/* replace characters */
			KafUCS4 u1{}, u2{};
			KafSizeT pos{};

			u1 = KAFUSTR_READ(kind1, buf1, 0);
			pos = find_char(sbuf, skind, slen, u1, 1);
			if (pos < 0)
				goto nothing;
			u2 = KAFUSTR_READ(kind2, buf2, 0);
			u = kafUStr_new(slen, maxchar);
			if (!u)
				goto error;

			_kafUStr_fastCopyCharacters(u, 0, _self, 0, slen);
			replace_1charInplace(u, pos, u1, u2, _maxCount);
		}
		else {
			KafIntT rkind = skind;
			char* res{};
			KafSizeT i{};

			if (kind1 < rkind) {
				/* widen substring */
				buf1 = uStr_asKind(kind1, buf1, len1, rkind);
				if (!buf1) goto error;
				release1 = 1;
			}
			i = anyLib_find(rkind, _self, sbuf, slen, _str1, buf1, len1, 0);
			if (i < 0)
				goto nothing;
			if (rkind > kind2) {
				/* widen replacement */
				buf2 = uStr_asKind(kind2, buf2, len2, rkind);
				if (!buf2) goto error;
				release2 = 1;
			}
			else if (rkind < kind2) {
				/* widen self and buf1 */
				rkind = kind2;
				if (release1) {
					kafMem_dataFree((void*)buf1);
					buf1 = KAFUSTR_DATA(_str1);
					release1 = 0;
				}
				sbuf = (const char*)uStr_asKind(skind, sbuf, slen, rkind);
				if (!sbuf) goto error;
				srelease = 1;
				buf1 = uStr_asKind(kind1, buf1, len1, rkind);
				if (!buf1) goto error;
				release1 = 1;
			}
			u = kafUStr_new(slen, maxchar);
			if (!u)
				goto error;
			res = (char*)KAFUSTR_DATA(u);

			memcpy(res, sbuf, rkind * slen);
			/* change everything in-place, starting with this one */
			memcpy(res + rkind * i,
				buf2,
				rkind * len2);
			i += len1;

			while (--_maxCount > 0) {
				i = anyLib_find(rkind, _self,
					sbuf + rkind * i, slen - i,
					_str1, buf1, len1, i);
				if (i == -1)
					break;
				memcpy(res + rkind * i,
					buf2,
					rkind * len2);
				i += len1;
			}
		}
	}
	else {
		KafSizeT n, i, j, ires;
		KafSizeT new_size;
		KafIntT rkind = skind;
		char* res;

		if (kind1 < rkind) {
			/* widen substring */
			buf1 = uStr_asKind(kind1, buf1, len1, rkind);
			if (!buf1) goto error;
			release1 = 1;
		}
		n = anyLib_count(rkind, _self, sbuf, slen, _str1, buf1, len1, _maxCount);
		if (n == 0)
			goto nothing;
		if (kind2 < rkind) {
			/* widen replacement */
			buf2 = uStr_asKind(kind2, buf2, len2, rkind);
			if (!buf2) goto error;
			release2 = 1;
		}
		else if (kind2 > rkind) {
			/* widen self and buf1 */
			rkind = kind2;
			sbuf = (const char*)uStr_asKind(skind, sbuf, slen, rkind);
			if (!sbuf) goto error;
			srelease = 1;
			if (release1) {
				kafMem_dataFree((void*)buf1);
				buf1 = KAFUSTR_DATA(_str1);
				release1 = 0;
			}
			buf1 = uStr_asKind(kind1, buf1, len1, rkind);
			if (!buf1) goto error;
			release1 = 1;
		}
		/* new_size = KAFUSTR_GET_LENGTH(self) + n * (KAFUSTR_GET_LENGTH(str2) -
		   KAFUSTR_GET_LENGTH(str1)); */
		if (len1 < len2 and len2 - len1 >(KAF_SIZET_MAX - slen) / n) {
			kafErr_setString(_kafExcOverflowError_,
				"إستبدال نص طويل جداً");
			goto error;
		}
		new_size = slen + n * (len2 - len1);
		if (new_size == 0) {
			u = uStr_getEmpty();
			goto done;
		}
		if (new_size > (KAF_SIZET_MAX / rkind)) {
			kafErr_setString(_kafExcOverflowError_,
				"إستبدال نص طويل جداً");
			goto error;
		}
		u = kafUStr_new(new_size, maxchar);
		if (!u)
			goto error;
		res = (char*)KAFUSTR_DATA(u);
		ires = i = 0;
		if (len1 > 0) {
			while (n-- > 0) {
				/* look for next match */
				j = anyLib_find(rkind, _self,
					sbuf + rkind * i, slen - i,
					_str1, buf1, len1, i);
				if (j == -1)
					break;
				else if (j > i) {
					/* copy unchanged part [i:j] */
					memcpy(res + rkind * ires,
						sbuf + rkind * i,
						rkind * (j - i));
					ires += j - i;
				}
				/* copy substitution string */
				if (len2 > 0) {
					memcpy(res + rkind * ires,
						buf2,
						rkind * len2);
					ires += len2;
				}
				i = j + len1;
			}
			if (i < slen)
				/* copy tail [i:] */
				memcpy(res + rkind * ires,
					sbuf + rkind * i,
					rkind * (slen - i));
		}
		else {
			/* interleave */
			while (n > 0) {
				memcpy(res + rkind * ires,
					buf2,
					rkind * len2);
				ires += len2;
				if (--n <= 0)
					break;
				memcpy(res + rkind * ires,
					sbuf + rkind * i,
					rkind);
				ires++;
				i++;
			}
			memcpy(res + rkind * ires,
				sbuf + rkind * i,
				rkind * (slen - i));
		}
	}

	if (mayshrink) {
		uStr_adjustMaxChar(&u);
		if (u == nullptr)
			goto error;
	}

done:
	if (srelease)
		kafMem_dataFree((void*)sbuf);
	if (release1)
		kafMem_dataFree((void*)buf1);
	if (release2)
		kafMem_dataFree((void*)buf2);
	return u;

nothing:
	/* nothing to replace; return original string (when possible) */
	if (srelease)
		kafMem_dataFree((void*)sbuf);
	if (release1)
		kafMem_dataFree((void*)buf1);
	if (release2)
		kafMem_dataFree((void*)buf2);
	return uStr_resultUnchanged(_self);

error:
	if (srelease)
		kafMem_dataFree((void*)sbuf);
	if (release1)
		kafMem_dataFree((void*)buf1);
	if (release2)
		kafMem_dataFree((void*)buf2);
	return nullptr;
}



static KafIntT uStr_compare(KafObject* _str1, KafObject* _str2) { // 10847
#define COMPARE(_type1, _type2) \
    do { \
        _type1* p1 = (_type1 *)data1; \
        _type2* p2 = (_type2 *)data2; \
        _type1* end = p1 + len; \
        KafUCS4 c1, c2; \
        for (; p1 != end; p1++, p2++) { \
            c1 = *p1; \
            c2 = *p2; \
            if (c1 != c2) \
                return (c1 < c2) ? -1 : 1; \
        } \
    } \
    while (0)

	KafIntT kind1{}, kind2{};
	const void* data1{}, * data2{};
	KafSizeT len1{}, len2{}, len{};

	kind1 = KAFUSTR_KIND(_str1);
	kind2 = KAFUSTR_KIND(_str2);
	data1 = KAFUSTR_DATA(_str1);
	data2 = KAFUSTR_DATA(_str2);
	len1 = KAFUSTR_GET_LENGTH(_str1);
	len2 = KAFUSTR_GET_LENGTH(_str2);
	len = KAF_MIN(len1, len2);

	switch (kind1) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
	{
		switch (kind2) {
		case KafUStrKind_::KafUStr_1Byte_Kind:
		{
			KafIntT cmp_ = memcmp(data1, data2, len);
			if (cmp_ < 0)
				return -1;
			if (cmp_ > 0)
				return 1;
			break;
		}
		case KafUStrKind_::KafUStr_2Byte_Kind:
			COMPARE(KafUCS1, KafUCS2);
			break;
		case KafUStrKind_::KafUStr_4Byte_Kind:
			COMPARE(KafUCS1, KafUCS4);
			break;
		default:
			KAF_UNREACHABLE();
		}
		break;
	}
	case KafUStrKind_::KafUStr_2Byte_Kind:
	{
		switch (kind2) {
		case KafUStrKind_::KafUStr_1Byte_Kind:
			COMPARE(KafUCS2, KafUCS1);
			break;
		case KafUStrKind_::KafUStr_2Byte_Kind:
		{
			COMPARE(KafUCS2, KafUCS2);
			break;
		}
		case KafUStrKind_::KafUStr_4Byte_Kind:
			COMPARE(KafUCS2, KafUCS4);
			break;
		default:
			KAF_UNREACHABLE();
		}
		break;
	}
	case KafUStrKind_::KafUStr_4Byte_Kind:
	{
		switch (kind2) {
		case KafUStrKind_::KafUStr_1Byte_Kind:
			COMPARE(KafUCS4, KafUCS1);
			break;
		case KafUStrKind_::KafUStr_2Byte_Kind:
			COMPARE(KafUCS4, KafUCS2);
			break;
		case KafUStrKind_::KafUStr_4Byte_Kind:
		{
		#if defined(HAVE_WMEMCMP) and SIZEOF_WCHAR_T == 4
			KafIntT cmp_ = wmemcmp((wchar_t*)data1, (wchar_t*)data2, len);
			if (cmp_ < 0)
				return -1;
			if (cmp_ > 0)
				return 1;
		#else
			COMPARE(KafUCS4, KafUCS4);
		#endif
			break;
		}
		default:
			KAF_UNREACHABLE();
		}
		break;
	}
	default:
		KAF_UNREACHABLE();
	}

	if (len1 == len2)
		return 0;
	if (len1 < len2)
		return -1;
	else
		return 1;

#undef COMPARE
}





KafIntT _kafUStr_equal(KafObject* _str1, KafObject* _str2) { // 10984
	if (_str1 == _str2) {
		return 1;
	}
	return uStr_eq(_str1, _str2);
}


KafIntT kafUStr_compare(KafObject* _left, KafObject* _right) { // 10996
	if (KAFUSTR_CHECK(_left) and KAFUSTR_CHECK(_right)) {
		if (_left == _right)
			return 0;

		return uStr_compare(_left, _right);
	}
	//kafErr_format(_kafExcTypeError_,
		//"Can't compare %.100s and %.100s",
		//KAF_TYPE(_left)->name,
		//KAF_TYPE(right)->name);
	return -1;
}

KafIntT kafUStr_compareWithASCIIString(KafObject* _uni, const char* _str) { // 11013
	KafSizeT i_{};
	KafIntT kind{};
	KafUCS4 chr{};

	kind = KAFUSTR_KIND(_uni);
	if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		const void* data = KAFUSTR_1BYTE_DATA(_uni);
		KafUSizeT len1 = (KafUSizeT)KAFUSTR_GET_LENGTH(_uni);
		KafUSizeT len, len2 = strlen(_str);
		KafIntT cmp_{};

		len = KAF_MIN(len1, len2);
		cmp_ = memcmp(data, _str, len);
		if (cmp_ != 0) {
			if (cmp_ < 0)
				return -1;
			else
				return 1;
		}
		if (len1 > len2)
			return 1; /* _uni is longer */
		if (len1 < len2)
			return -1; /* _str is longer */
		return 0;
	}
	else {
		const void* data = KAFUSTR_DATA(_uni);
		/* Compare Unicode string and source character set string */
		for (i_ = 0; (chr = KAFUSTR_READ(kind, data, i_)) and _str[i_]; i_++)
			if (chr != (unsigned char)_str[i_])
				return (chr < (unsigned char)(_str[i_])) ? -1 : 1;
		if (KAFUSTR_GET_LENGTH(_uni) != i_ or chr)
			return 1; /* _uni is longer */
		if (_str[i_])
			return -1; /* _str is longer */
		return 0;
	}
}

KafIntT kafUStr_equalToUTF8(KafObject* _uStr, const char* _str) { // 11058
	return kafUStr_equalToUTF8AndSize(_uStr, _str, strlen(_str));
}

KafIntT kafUStr_equalToUTF8AndSize(KafObject* _uStr,
	const char* _str, KafSizeT _size) { // 11064

	if (KAFUSTR_IS_ASCII(_uStr)) {
		KafSizeT len = KAFUSTR_GET_LENGTH(_uStr);
		return _size == len and
			memcmp(KAFUSTR_1BYTE_DATA(_uStr), _str, len) == 0;
	}
	if (KAFUSTR_UTF8(_uStr) != nullptr) {
		KafSizeT len = KAFUSTR_UTF8_LENGTH(_uStr);
		return _size == len and
			memcmp(KAFUSTR_UTF8(_uStr), _str, len) == 0;
	}

	KafSizeT len = KAFUSTR_GET_LENGTH(_uStr);
	if ((KafUSizeT)len >= (KafUSizeT)_size or (KafUSizeT)len < (KafUSizeT)_size / 4) {
		return 0;
	}
	const unsigned char* s_ = (const unsigned char*)_str;
	const unsigned char* ends = s_ + (KafUSizeT)_size;
	KafIntT kind = KAFUSTR_KIND(_uStr);
	const void* data = KAFUSTR_DATA(_uStr);
	/* Compare Unicode string and UTF-8 string */
	for (KafSizeT i = 0; i < len; i++) {
		KafUCS4 ch = KAFUSTR_READ(kind, data, i);
		if (ch < 0x80) {
			if (ends == s_ or s_[0] != ch) {
				return 0;
			}
			s_ += 1;
		}
		else if (ch < 0x800) {
			if ((ends - s_) < 2 or
				s_[0] != (0xc0 | (ch >> 6)) or
				s_[1] != (0x80 | (ch & 0x3f))) {
				return 0;
			}
			s_ += 2;
		}
		else if (ch < 0x10000) {
			if (kafUnicode_isSurrogate(ch) or
				(ends - s_) < 3 or
				s_[0] != (0xe0 | (ch >> 12)) or
				s_[1] != (0x80 | ((ch >> 6) & 0x3f)) or
				s_[2] != (0x80 | (ch & 0x3f))) {
				return 0;
			}
			s_ += 3;
		}
		else {
			if ((ends - s_) < 4 or
				s_[0] != (0xf0 | (ch >> 18)) or
				s_[1] != (0x80 | ((ch >> 12) & 0x3f)) or
				s_[2] != (0x80 | ((ch >> 6) & 0x3f)) or
				s_[3] != (0x80 | (ch & 0x3f))) {
				return 0;
			}
			s_ += 4;
		}
	}
	return s_ == ends;
}

KafIntT _kafUStr_equalToASCIIString(KafObject* _uStr, const char* _str) { // 11135
	KafUSizeT len_{};
	if (!KAFUSTR_IS_ASCII(_uStr))
		return 0;
	len_ = (KafUSizeT)KAFUSTR_GET_LENGTH(_uStr);
	return strlen(_str) == len_ and
		memcmp(KAFUSTR_1BYTE_DATA(_uStr), _str, len_) == 0;
}


KafObject* kafUStr_richCompare(KafObject* _left, KafObject* _right, KafIntT _op) { // 11193
	KafIntT result{};

	if (!KAFUSTR_CHECK(_left) or !KAFUSTR_CHECK(_right))
		return KAF_NOTIMPLEMENTED;

	if (_left == _right) {
		switch (_op) {
		case KAF_EQ:
		case KAF_LE:
		case KAF_GE:
			/* a string is equal to itself */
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
		result = uStr_eq(_left, _right);
		result ^= (_op == KAF_NE);
		return kafBool_fromLong(result);
	}
	else {
		result = uStr_compare(_left, _right);
		KAF_RETURN_RICHCOMPARE(result, 0, _op);
	}
}



KafIntT kafUStr_eq(KafObject* _aa, KafObject* _bb) { // 11229
	return uStr_eq(_aa, _bb);
}



KafObject* kafUStr_concat(KafObject* _left, KafObject* _right) { // 11295
	KafObject* result{};
	KafUCS4 maxChar{}, maxChar2{};
	KafSizeT leftLen{}, rightLen{}, newLen{};

	if (ensure_uStr(_left) < 0)
		return nullptr;

	if (!KAFUSTR_CHECK(_right)) {
		//kafErr_format(_kafExcTypeError_,
		//	"can only concatenate str (not \"%.200s\") to str",
		//	KAF_TYPE(_right)->name);
		return nullptr;
	}

	/* Shortcuts */
	KafObject* empty = uStr_getEmpty();  // Borrowed reference
	if (_left == empty) {
		return kafUStr_fromObject(_right);
	}
	if (_right == empty) {
		return kafUStr_fromObject(_left);
	}

	leftLen = KAFUSTR_GET_LENGTH(_left);
	rightLen = KAFUSTR_GET_LENGTH(_right);
	if (leftLen > KAF_SIZET_MAX - rightLen) {
		kafErr_setString(_kafExcOverflowError_,
			"النص طويل جداً ولا يمكن ضمه مع بعضه");
		return nullptr;
	}
	newLen = leftLen + rightLen;

	maxChar = KAFUSTR_MAX_CHAR_VALUE(_left);
	maxChar2 = KAFUSTR_MAX_CHAR_VALUE(_right);
	maxChar = KAF_MAX(maxChar, maxChar2);

	/* Concat the two Unicode strings */
	result = kafUStr_new(newLen, maxChar);
	if (result == nullptr) return nullptr;
	_kafUStr_fastCopyCharacters(result, 0, _left, 0, leftLen);
	_kafUStr_fastCopyCharacters(result, leftLen, _right, 0, rightLen);
	return result;
}

void kafUStr_append(KafObject** _pLeft, KafObject* _right) { // 11344
	KafObject* left{}, * res{};
	KafUCS4 maxChar{}, maxChar2{};
	KafSizeT leftLen{}, rightLen{}, newLen{};
	KafObject* empty{};

	if (_pLeft == nullptr) {
		//if (!kafErr_occurred())
		//	KAFERR_BADINTERNALCALL();
		return;
	}
	left = *_pLeft;
	if (_right == nullptr or left == nullptr
		or !KAFUSTR_CHECK(left) or !KAFUSTR_CHECK(_right)) {
		//if (!kafErr_occurred())
		//	KAFERR_BADINTERNALCALL();
		goto error;
	}

	/* Shortcuts */
	empty = uStr_getEmpty();  // Borrowed reference
	if (left == empty) {
		KAF_DECREF(left);
		*_pLeft = KAF_NEWREF(_right);
		return;
	}
	if (_right == empty) {
		return;
	}

	leftLen = KAFUSTR_GET_LENGTH(left);
	rightLen = KAFUSTR_GET_LENGTH(_right);
	if (leftLen > KAF_SIZET_MAX - rightLen) {
		kafErr_setString(_kafExcOverflowError_,
			"النص طويل جداً ولا يمكن ضمه مع بعضه");
		goto error;
	}
	newLen = leftLen + rightLen;

	if (uStr_modifiable(left)
		and KAFUSTR_CHECKEXACT(_right)
		and KAFUSTR_KIND(_right) <= KAFUSTR_KIND(left)
		and !(KAFUSTR_IS_ASCII(left) and !KAFUSTR_IS_ASCII(_right))) {
		/* append inplace */
		if (uStr_resize(_pLeft, newLen) != 0)
			goto error;

		/* copy 'right' into the newly allocated area of 'left' */
		_kafUStr_fastCopyCharacters(*_pLeft, leftLen, _right, 0, rightLen);
	}
	else {
		maxChar = KAFUSTR_MAX_CHAR_VALUE(left);
		maxChar2 = KAFUSTR_MAX_CHAR_VALUE(_right);
		maxChar = KAF_MAX(maxChar, maxChar2);

		/* Concat the two Unicode strings */
		res = kafUStr_new(newLen, maxChar);
		if (res == nullptr) goto error;
		_kafUStr_fastCopyCharacters(res, 0, left, 0, leftLen);
		_kafUStr_fastCopyCharacters(res, leftLen, _right, 0, rightLen);
		KAF_DECREF(left);
		*_pLeft = res;
	}
	return;

error:
	KAF_CLEAR(*_pLeft);
}


void kafUStr_appendAndDel(KafObject** _pleft, KafObject* _right) { // 11448
	kafUStr_append(_pleft, _right);
	KAF_XDECREF(_right);
}


static KafSizeT uStr_countImpl(KafObject* str, KafObject* substr,
	KafSizeT start, KafSizeT end) { // 11470
	KafSizeT result{};
	KafIntT kind1{}, kind2;
	const void* buf1{}, *buf2{};
	KafSizeT len1{}, len2{};

	kind1 = KAFUSTR_KIND(str);
	kind2 = KAFUSTR_KIND(substr);
	if (kind1 < kind2)
		return 0;

	len1 = KAFUSTR_GET_LENGTH(str);
	len2 = KAFUSTR_GET_LENGTH(substr);
	ADJUST_INDICES(start, end, len1);
	if (end - start < len2)
		return 0;

	buf1 = KAFUSTR_DATA(str);
	buf2 = KAFUSTR_DATA(substr);
	if (kind2 != kind1) {
		buf2 = uStr_asKind(kind2, buf2, len2, kind1);
		if (!buf2)
			goto onError;
	}

	// We don't reuse `anyLib_count` here because of the explicit casts.
	switch (kind1) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		result = ucs1Lib_count(
			((const KafUCS1*)buf1) + start, end - start,
			(KafUCS1*)buf2, len2, KAF_SIZET_MAX
		);
		break;
	case KafUStrKind_::KafUStr_2Byte_Kind:
		result = ucs2Lib_count(
			((const KafUCS2*)buf1) + start, end - start,
			(KafUCS2*)buf2, len2, KAF_SIZET_MAX
		);
		break;
	case KafUStrKind_::KafUStr_4Byte_Kind:
		result = ucs4Lib_count(
			((const KafUCS4*)buf1) + start, end - start,
			(KafUCS4*)buf2, len2, KAF_SIZET_MAX
		);
		break;
	default:
		KAF_UNREACHABLE();
	}

	if (kind2 != kind1)
		kafMem_dataFree((void *)buf2);

	return result;
onError:
	if (kind2 != kind1)
		kafMem_dataFree((void *)buf2);
	return -1;
}



static KafSizeT uStr_findImpl(KafObject* str, KafObject* substr, KafSizeT start,
	KafSizeT end) { // 11655
	KafSizeT result = any_findSlice(str, substr, start, end, 1);
	if (result < 0) {
		return -1;
	}
	return result;
}


static KafObject* uStr_getItem(KafObject* self,
	KafSizeT index) { // 11688
	const void* data{};
	KafIntT kind{};
	KafUCS4 ch{};

	if (!KAFUSTR_CHECK(self)) {
		//kafErr_badArgument();
		return nullptr;
	}
	if (index < 0 or index >= KAFUSTR_GET_LENGTH(self)) {
		kafErr_setString(_kafExcIndexError_, "مؤشر النص خارج النطاق");
		return nullptr;
	}
	kind = KAFUSTR_KIND(self);
	data = KAFUSTR_DATA(self);
	ch = KAFUSTR_READ(kind, data, index);
	return uStr_char(ch);
}

static KafHashT uStr_hash(KafObject* _self) { // 11663
	KafUHashT x{};  /* Unsigned for defined overflow behavior. */

	KafHashT hash = kafAtomic_loadSizeRelaxed(&KAFUSTR_HASH(_self));
	if (hash != -1) {
		return hash;
	}
	x = kaf_hashBuffer(KAFUSTR_DATA(_self),
		KAFUSTR_GET_LENGTH(_self) * KAFUSTR_KIND(_self));

	kafAtomic_storeSizeRelaxed(&KAFUSTR_HASH(_self), x);
	return x;
}


static KafObject* uStr_isasciiImpl(KafObject* _self) { // 11743
	return kafBool_fromLong(KAFUSTR_IS_ASCII(_self));
}


static KafObject* uStr_isalnumImpl(KafObject* _self) { // 11976
	KafIntT kind{};
	const void* data{};
	KafSizeT len{}, i{};

	kind = KAFUSTR_KIND(_self);
	data = KAFUSTR_DATA(_self);
	len = KAFUSTR_GET_LENGTH(_self);

	/* Shortcut for single character strings */
	if (len == 1) {
		const KafUCS4 ch = KAFUSTR_READ(kind, data, 0);
		return kafBool_fromLong(kafUStr_isalnum(ch));
	}

	/* Special case for empty strings */
	if (len == 0)
		KAF_RETURN_FALSE;

	for (i = 0; i < len; i++) {
		const KafUCS4 ch = KAFUSTR_READ(kind, data, i);
		if (!kafUStr_isalnum(ch))
			KAF_RETURN_FALSE;
	}
	KAF_RETURN_TRUE;
}



KafSizeT _kafUStr_scanIdentifier(KafObject* _self) { // 12090
	KafSizeT i{};
	KafSizeT len = KAFUSTR_GET_LENGTH(_self);
	if (len == 0) {
		/* an empty string is not a valid identifier */
		return 0;
	}

	int kind = KAFUSTR_KIND(_self);
	const void* data = KAFUSTR_DATA(_self);
	KafUCS4 ch = KAFUSTR_READ(kind, data, 0);
	if (!_kafUStr_isXIDStart(ch) and ch != 0x5F /* LOW LINE */) {
		return 0;
	}

	for (i = 1; i < len; i++) {
		ch = KAFUSTR_READ(kind, data, i);
		if (!_kafUStr_isXIDContinue(ch)) {
			return i;
		}
	}
	return i;
}


KafIntT kafUStr_isIdentifier(KafObject* _self) { // 12124
	KafSizeT i = _kafUStr_scanIdentifier(_self);
	KafSizeT len = KAFUSTR_GET_LENGTH(_self);
	/* an empty string is not a valid identifier */
	return len and i == len;
}

static KafObject* uStr_join(KafObject* _self, KafObject* _iterable) { // 12224
	return kafUStr_join(_self, _iterable);
}

static KafSizeT uStr_length(KafObject* _self) { // 12231
	return KAFUSTR_GET_LENGTH(_self);
}



static KafObject* uStr_lowerImpl(KafObject* _self) { // 12266
	if (KAFUSTR_IS_ASCII(_self))
		return ascii_upperOrLower(_self, 1);
	return case_operation(_self, do_lower);
}

// 12275
#define LEFTSTRIP 0
#define RIGHTSTRIP 1
#define BOTHSTRIP 2

/* Arrays indexed by above */
static const char* _stripFuncNames_[] = {"جرد_يسار", "جرد_يمين", "جرد"};

#define STRIPNAME(i) (_stripFuncNames_[i])

KafObject* _kafUStr_xStrip(KafObject* _self,
	KafIntT _stripType, KafObject* _sepObj) { // 12285
	const void* data{};
	KafIntT kind{};
	KafSizeT i{}, j{}, len{};
	BLOOM_MASK sepmask{};
	KafSizeT seplen{};

	kind = KAFUSTR_KIND(_self);
	data = KAFUSTR_DATA(_self);
	len = KAFUSTR_GET_LENGTH(_self);
	seplen = KAFUSTR_GET_LENGTH(_sepObj);
	sepmask = make_bloomMask(KAFUSTR_KIND(_sepObj),
		KAFUSTR_DATA(_sepObj),
		seplen);

	i = 0;
	if (_stripType != RIGHTSTRIP) {
		while (i < len) {
			KafUCS4 ch = KAFUSTR_READ(kind, data, i);
			if (!BLOOM(sepmask, ch))
				break;
			if (kafUStr_findChar(_sepObj, ch, 0, seplen, 1) < 0)
				break;
			i++;
		}
	}

	j = len;
	if (_stripType != LEFTSTRIP) {
		j--;
		while (j >= i) {
			KafUCS4 ch = KAFUSTR_READ(kind, data, j);
			if (!BLOOM(sepmask, ch))
				break;
			if (kafUStr_findChar(_sepObj, ch, 0, seplen, 1) < 0)
				break;
			j--;
		}

		j++;
	}

	return kafUStr_subString(_self, i, j);
}

KafObject* kafUStr_subString(KafObject* _self,
	KafSizeT _start, KafSizeT _end) { // 12304
	const unsigned char* data{};
	KafIntT kind{};
	KafSizeT length{};

	length = KAFUSTR_GET_LENGTH(_self);
	_end = KAF_MIN(_end, length);

	if (_start == 0 and _end == length)
		return uStr_resultUnchanged(_self);

	if (_start < 0 or _end < 0) {
		kafErr_setString(_kafExcIndexError_, "مؤشر النص تجاوز الحد");
		return nullptr;
	}
	if (_start >= length or _end < _start)
		KAF_RETURN_UNICODE_EMPTY;

	length = _end - _start;
	if (KAFUSTR_IS_ASCII(_self)) {
		data = KAFUSTR_1BYTE_DATA(_self);
		return _kafUStr_fromASCII((const char*)(data + _start), length);
	}
	else {
		kind = KAFUSTR_KIND(_self);
		data = KAFUSTR_1BYTE_DATA(_self);
		return kafUStr_fromKindAndData(kind,
			data + kind * _start, length);
	}
}

static KafObject* do_strip(KafObject* self, KafIntT striptype) { // 12366
	KafSizeT len{}, i{}, j{};

	len = KAFUSTR_GET_LENGTH(self);

	if (KAFUSTR_IS_ASCII(self)) {
		const KafUCS1* data = KAFUSTR_1BYTE_DATA(self);

		i = 0;
		if (striptype != RIGHTSTRIP) {
			while (i < len) {
				KafUCS1 ch = data[i];
				if (!_kafASCIIWhitespace_[ch])
					break;
				i++;
			}
		}

		j = len;
		if (striptype != LEFTSTRIP) {
			j--;
			while (j >= i) {
				KafUCS1 ch = data[j];
				if (!_kafASCIIWhitespace_[ch])
					break;
				j--;
			}
			j++;
		}
	}
	else {
		KafIntT kind = KAFUSTR_KIND(self);
		const void* data = KAFUSTR_DATA(self);

		i = 0;
		if (striptype != RIGHTSTRIP) {
			while (i < len) {
				KafUCS4 ch = KAFUSTR_READ(kind, data, i);
				if (!kafUStr_isSpace(ch))
					break;
				i++;
			}
		}

		j = len;
		if (striptype != LEFTSTRIP) {
			j--;
			while (j >= i) {
				KafUCS4 ch = KAFUSTR_READ(kind, data, j);
				if (!kafUStr_isSpace(ch))
					break;
				j--;
			}
			j++;
		}
	}

	return kafUStr_subString(self, i, j);
}


static KafObject* do_argStrip(KafObject* _self,
	KafIntT _stripType, KafObject* _sep) { // 12429
	if (_sep != KAF_NONE) {
		if (KAFUSTR_CHECK(_sep))
			return _kafUStr_xStrip(_self, _stripType, _sep);
		else {
			kafErr_format(_kafExcTypeError_,
				"%s المعامل يجب أن يكون نص او عدم",
				STRIPNAME(_stripType));
			return NULL;
		}
	}

	return do_strip(_self, _stripType);
}


static KafObject* uStr_stripImpl(KafObject* _self,
	KafObject* _chars) { // 12458
	return do_argStrip(_self, BOTHSTRIP, _chars);
}


static KafObject* uStr_lStripImpl(KafObject* _self,
	KafObject* _chars) { // 12477
	return do_argStrip(_self, LEFTSTRIP, _chars);
}


static KafObject* uStr_rStripImpl(KafObject* _self,
	KafObject* _chars) { // 12496
	return do_argStrip(_self, RIGHTSTRIP, _chars);
}



static KafObject* uStr_repeat(KafObject* str, KafSizeT len) { // 12503
	KafObject* u{};
	KafSizeT nchars{}, n{};

	if (len < 1) {
		KAF_RETURN_UNICODE_EMPTY;
	}

	/* no repeat, return original string */
	if (len == 1)
		return uStr_resultUnchanged(str);

	if (KAFUSTR_GET_LENGTH(str) > KAF_SIZET_MAX / len) {
		kafErr_setString(_kafExcOverflowError_,
			"النص المكرر طويل جداً");
		return nullptr;
	}
	nchars = len * KAFUSTR_GET_LENGTH(str);

	u = kafUStr_new(nchars, KAFUSTR_MAX_CHAR_VALUE(str));
	if (!u)
		return nullptr;

	if (KAFUSTR_GET_LENGTH(str) == 1) {
		KafIntT kind = KAFUSTR_KIND(str);
		KafUCS4 fill_char = KAFUSTR_READ(kind, KAFUSTR_DATA(str), 0);
		if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
			void* to = KAFUSTR_DATA(u);
			memset(to, (unsigned char)fill_char, len);
		}
		else if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
			KafUCS2* ucs2 = KAFUSTR_2BYTE_DATA(u);
			for (n = 0; n < len; ++n)
				ucs2[n] = fill_char;
		}
		else {
			KafUCS4* ucs4 = KAFUSTR_4BYTE_DATA(u);
			for (n = 0; n < len; ++n)
				ucs4[n] = fill_char;
		}
	}
	else {
		KafSizeT charSize = KAFUSTR_KIND(str);
		char* to = (char*)KAFUSTR_DATA(u);
		_kafBytes_repeat(to, nchars * charSize, (const char*)KAFUSTR_DATA(str),
			KAFUSTR_GET_LENGTH(str) * charSize);
	}

	return u;
}



KafObject* kafUStr_replace(KafObject* _str,
	KafObject* _subStr, KafObject* _replstr, KafSizeT _maxCount) { // 12530
	if (ensure_uStr(_str) < 0 or ensure_uStr(_subStr) < 0 or
		ensure_uStr(_replstr) < 0)
		return nullptr;
	return replace(_str, _subStr, _replstr, _maxCount);
}



static KafObject* unicode_replaceImpl(KafObject* _self,
	KafObject* _old, KafObject* _new, KafSizeT _count) { // 12585
	return replace(_self, _old, _new, _count);
}






static KafObject* uStr_removePrefixImpl(KafObject* _self,
	KafObject* _prefix) { // 12606
    KafIntT match = tail_match(_self, _prefix, 0, KAF_SIZET_MAX, -1);
    if (match == -1) {
        return nullptr;
    }
    if (match) {
        return kafUStr_subString(_self, KAFUSTR_GET_LENGTH(_prefix),
                                   KAFUSTR_GET_LENGTH(_self));
    }
    return uStr_resultUnchanged(_self);
}


static KafObject* uStr_removeSuffixImpl(KafObject* _self,
	KafObject* _suffix) { // 12634
    KafIntT match = tail_match(_self, _suffix, 0, KAF_SIZET_MAX, +1);
    if (match == -1) {
        return nullptr;
    }
    if (match) {
        return kafUStr_subString(_self, 0, KAFUSTR_GET_LENGTH(_self)
                                            - KAFUSTR_GET_LENGTH(_suffix));
    }
    return uStr_resultUnchanged(_self);
}





static KafObject* uStr_repr(KafObject* _UStr) { // 12621
	KafSizeT isize = KAFUSTR_GET_LENGTH(_UStr);
	const void* idata = KAFUSTR_DATA(_UStr);

	/* Compute length of output, quote characters, and
	   maximum character */
	KafSizeT osize = 0;
	KafUCS4 maxch = 127;
	KafSizeT squote = 0;
	KafSizeT dquote = 0;
	KafIntT ikind = KAFUSTR_KIND(_UStr);
	for (KafSizeT i = 0; i < isize; i++) {
		KafUCS4 ch = KAFUSTR_READ(ikind, idata, i);
		KafSizeT incr = 1;
		switch (ch) {
		case '\'': squote++; break;
		case '"':  dquote++; break;
		case '\\': case '\t': case '\r': case '\n':
			incr = 2;
			break;
		default:
			/* Fast-path ASCII */
			if (ch < ' ' || ch == 0x7f)
				incr = 4; /* \xHH */
			else if (ch < 0x7f)
				;
			else if (KAF_USTR_ISPRINTABLE(ch))
				maxch = (ch > maxch) ? ch : maxch;
			else if (ch < 0x100)
				incr = 4; /* \xHH */
			else if (ch < 0x10000)
				incr = 6; /* \uHHHH */
			else
				incr = 10; /* \uHHHHHHHH */
		}
		if (osize > KAF_SIZET_MAX - incr) {
			kafErr_setString(_kafExcOverflowError_,
				"النص طويل جداً ولا يمكن طباعته او إنشاء عرض له");
			return nullptr;
		}
		osize += incr;
	}

	KafUCS4 quote = '\'';
	KafIntT changed = (osize != isize);
	if (squote) {
		changed = 1;
		if (dquote)
			/* Both squote and dquote present. Use squote,
			   and escape them */
			osize += squote;
		else
			quote = '"';
	}
	osize += 2;   /* quotes */

	KafObject* repr = kafUStr_new(osize, maxch);
	if (repr == nullptr)
		return nullptr;
	KafIntT okind = KAFUSTR_KIND(repr);
	void* odata = KAFUSTR_DATA(repr);

	if (!changed) {
		KAFUSTR_WRITE(okind, odata, 0, quote);

		_kafUStr_fastCopyCharacters(repr, 1,
			_UStr, 0,
			isize);

		KAFUSTR_WRITE(okind, odata, osize - 1, quote);
	}
	else {
		switch (okind) {
		case KafUStrKind_::KafUStr_1Byte_Kind:
			ucs1Lib_repr(_UStr, quote, (KafUCS1*)odata);
			break;
		case KafUStrKind_::KafUStr_2Byte_Kind:
			ucs2Lib_repr(_UStr, quote, (KafUCS2*)odata);
			break;
		default:
			ucs4Lib_repr(_UStr, quote, (KafUCS4*)odata);
		}
	}

	return repr;
}






static KafObject* uStr_splitImpl(KafObject* _self,
	KafObject* _sep, KafSizeT _maxSplit) { // 12838
	if (_sep == KAF_NONE)
		return split(_self, nullptr, _maxSplit);
	if (KAFUSTR_CHECK(_sep))
		return split(_self, _sep, _maxSplit);

	kafErr_format(_kafExcTypeError_,
		"يجب أن يكون نص او عدم, وليس %.100s",
		KAF_TYPE(_sep)->name);
	return nullptr;
}


KafObject* kafUStr_partition(KafObject* _strObj, KafObject* _sepObj) { // 12853
	KafObject* out{};
	KafIntT kind1{}, kind2{};
	const void* buf1{}, * buf2{};
	KafSizeT len1{}, len2{};

	if (ensure_uStr(_strObj) < 0 or ensure_uStr(_sepObj) < 0)
		return nullptr;

	kind1 = KAFUSTR_KIND(_strObj);
	kind2 = KAFUSTR_KIND(_sepObj);
	len1 = KAFUSTR_GET_LENGTH(_strObj);
	len2 = KAFUSTR_GET_LENGTH(_sepObj);
	if (kind1 < kind2 or len1 < len2) {
		KafObject* empty = uStr_getEmpty();  // Borrowed reference
		return kafTuple_pack(3, _strObj, empty, empty);
	}
	buf1 = KAFUSTR_DATA(_strObj);
	buf2 = KAFUSTR_DATA(_sepObj);
	if (kind2 != kind1) {
		buf2 = uStr_asKind(kind2, buf2, len2, kind1);
		if (!buf2)
			return nullptr;
	}

	switch (kind1) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		if (KAFUSTR_IS_ASCII(_strObj) and KAFUSTR_IS_ASCII(_sepObj))
			out = asciiLib_partition(_strObj, (const KafUCS1*)buf1, len1, _sepObj, (const KafUCS1*)buf2, len2);
		else
			out = ucs1Lib_partition(_strObj, (const KafUCS1*)buf1, len1, _sepObj, (const KafUCS1*)buf2, len2);
		break;
	case KafUStrKind_::KafUStr_2Byte_Kind:
		out = ucs2Lib_partition(_strObj, (const KafUCS2*)buf1, len1, _sepObj, (const KafUCS2*)buf2, len2);
		break;
	case KafUStrKind_::KafUStr_4Byte_Kind:
		out = ucs4Lib_partition(_strObj, (const KafUCS4*)buf1, len1, _sepObj, (const KafUCS4*)buf2, len2);
		break;
	default:
		KAF_UNREACHABLE();
	}

	if (kind2 != kind1)
		kafMem_dataFree((void*)buf2);

	return out;
}

KafObject* kafUStr_rpartition(KafObject* _strObj,
	KafObject* _sepObj) { // 12905
	KafObject* out{};
	KafIntT kind1{}, kind2{};
	const void* buf1{}, * buf2{};
	KafSizeT len1{}, len2{};

	if (ensure_uStr(_strObj) < 0 or ensure_uStr(_sepObj) < 0)
		return nullptr;

	kind1 = KAFUSTR_KIND(_strObj);
	kind2 = KAFUSTR_KIND(_sepObj);
	len1 = KAFUSTR_GET_LENGTH(_strObj);
	len2 = KAFUSTR_GET_LENGTH(_sepObj);
	if (kind1 < kind2 or len1 < len2) {
		KafObject *empty = uStr_getEmpty();  // Borrowed reference
		return kafTuple_pack(3, empty, empty, _strObj);
	}
	buf1 = KAFUSTR_DATA(_strObj);
	buf2 = KAFUSTR_DATA(_sepObj);
	if (kind2 != kind1) {
		buf2 = uStr_asKind(kind2, buf2, len2, kind1);
		if (!buf2)
			return nullptr;
	}

	switch (kind1) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
		if (KAFUSTR_IS_ASCII(_strObj) and KAFUSTR_IS_ASCII(_sepObj))
			out = asciiLib_rpartition(_strObj, (const KafUCS1*)buf1, len1, _sepObj, (const KafUCS1*)buf2, len2);
		else
			out = ucs1Lib_rpartition(_strObj, (const KafUCS1*)buf1, len1, _sepObj, (const KafUCS1*)buf2, len2);
		break;
	case KafUStrKind_::KafUStr_2Byte_Kind:
		out = ucs2Lib_rpartition(_strObj, (const KafUCS2*)buf1, len1, _sepObj, (const KafUCS2*)buf2, len2);
		break;
	case KafUStrKind_::KafUStr_4Byte_Kind:
		out = ucs4Lib_rpartition(_strObj, (const KafUCS4*)buf1, len1, _sepObj, (const KafUCS4*)buf2, len2);
		break;
	default:
		KAF_UNREACHABLE();
	}

	if (kind2 != kind1)
		kafMem_dataFree((void *)buf2);

	return out;
}

static KafObject* uStr_partition(KafObject* _self, KafObject* _sep) { // 12972
	return kafUStr_partition(_self, _sep);
}

static KafObject* uStr_rpartition(KafObject* _self, KafObject* _sep) { // 12992
	return kafUStr_rpartition(_self, _sep);
}

static KafObject* uStr_rsplitImpl(KafObject* self, KafObject* sep,
	KafSizeT maxsplit) { // 13016
	if (sep == KAF_NONE)
		return rsplit(self, nullptr, maxsplit);
	if (KAFUSTR_CHECK(sep))
		return rsplit(self, sep, maxsplit);

	kafErr_format(_kafExcTypeError_,
		"يجب أن يكون نص او عدم, وليس %.100s",
		KAF_TYPE(sep)->name);
	return nullptr;
}



static KafObject* uStr_startsWithImpl(KafObject* _self,
	KafObject* _subObj, KafSizeT _start, KafSizeT _end) { // 13295
	if (KAFTUPLE_CHECK(_subObj)) {
		KafSizeT i{};
		for (i = 0; i < KAFTUPLE_GET_SIZE(_subObj); i++) {
			KafObject* substring = KAFTUPLE_GET_ITEM(_subObj, i);
			if (!KAFUSTR_CHECK(substring)) {
				kafErr_format(_kafExcTypeError_,
					"المترابطة الخاصة بـ يبدا_ب() يجب أن تحتوي فقط نص, "
					"وليس %.100s",
					KAF_TYPE(substring)->name);
				return nullptr;
			}
			KafIntT result = tail_match(_self, substring, _start, _end, -1);
			if (result < 0) {
				return nullptr;
			}
			if (result) {
				KAF_RETURN_TRUE;
			}
		}
		/* nothing matched */
		KAF_RETURN_FALSE;
	}
	if (!KAFUSTR_CHECK(_subObj)) {
		kafErr_format(_kafExcTypeError_,
			"اول معامل في يبدا_ب() يجب ان يكون نص او "
			"مترابطة من النصوص, وليس %.100s", KAF_TYPE(_subObj)->name);
		return nullptr;
	}
	KafIntT result = tail_match(_self, _subObj, _start, _end, -1);
	if (result < 0) {
		return nullptr;
	}
	return kafBool_fromLong(result);
}

static KafObject* uStr_endsWithImpl(KafObject* _self,
	KafObject* _subobj, KafSizeT _start, KafSizeT _end) { // 13352
	if (KAFTUPLE_CHECK(_subobj)) {
		KafSizeT i{};
		for (i = 0; i < KAFTUPLE_GET_SIZE(_subobj); i++) {
			KafObject* substring = KAFTUPLE_GET_ITEM(_subobj, i);
			if (!KAFUSTR_CHECK(substring)) {
				kafErr_format(_kafExcTypeError_,
					"لاستخدام ينتهي_ب مع مترابطة يجب أن تكون كل محتوياتها نصوص, "
					"وليس %.100s",
					KAF_TYPE(substring)->name);
				return nullptr;
			}
			int result = tail_match(_self, substring, _start, _end, +1);
			if (result < 0) {
				return nullptr;
			}
			if (result) {
				KAF_RETURN_TRUE;
			}
		}
		KAF_RETURN_FALSE;
	}
	if (!KAFUSTR_CHECK(_subobj)) {
		kafErr_format(_kafExcTypeError_,
			"اول معامل ل ينتهي_ب يجب أن يكون نص او "
			"مترابطة من النصوص, وليس %.100s", KAF_TYPE(_subobj)->name);
		return nullptr;
	}
	int result = tail_match(_self, _subobj, _start, _end, +1);
	if (result < 0) {
		return nullptr;
	}
	return kafBool_fromLong(result);
}

static inline void kafUStrWriter_update(KafUStrWriter* _writer) { // 13364
	_writer->maxChar = KAFUSTR_MAX_CHAR_VALUE(_writer->buffer);
	_writer->data = KAFUSTR_DATA(_writer->buffer);

	if (!_writer->readOnly) {
		_writer->kind = KAFUSTR_KIND(_writer->buffer);
		_writer->size = KAFUSTR_GET_LENGTH(_writer->buffer);
	}
	else {
		_writer->kind = 0;
		_writer->size = 0;
	}
}


void _kafUStrWriter_init(KafUStrWriter* _writer) { // 13414
	memset(_writer, 0, sizeof(*_writer));
	/* ASCII is the bare minimum */
	_writer->minChar = 127;
}


KafUStrWriter* kafUStrWriter_create(KafSizeT _length) { // 13429
	if (_length < 0) {
		kafErr_setString(_kafExcValueError_,
			"متغير length يجب أن يكون موجب");
		return nullptr;
	}

	const KafUSizeT size = sizeof(KafUStrWriter);
	KafUStrWriter* pub_writer = (KafUStrWriter*)kafMem_dataAlloc(size);
	if (pub_writer == nullptr) {
		//return (KafUStrWriter*)kafErr_noMemory();
	}
	KafUStrWriter* writer = (KafUStrWriter*)pub_writer;

	_kafUStrWriter_init(writer);
	if (KAFUSTRWRITER_PREPARE(writer, _length, 127) < 0) {
		kafUStrWriter_discard(pub_writer);
		return nullptr;
	}
	writer->overAllocate = 1;

	return pub_writer;
}


void kafUStrWriter_discard(KafUStrWriter* _writer) { // 13456
	if (_writer == nullptr) {
		return;
	}
	_kafUStrWriter_dealloc((KafUStrWriter*)_writer);
	KAF_FREELIST_FREE(uStrWriters, USTR_WRITERS, _writer, kafMem_dataFree);
}



static inline void _kafUStrWriter_initWithBuffer(KafUStrWriter* _writer,
	KafObject* _buffer) { // 13439
	memset(_writer, 0, sizeof(*_writer));
	_writer->buffer = _buffer;
	kafUStrWriter_update(_writer);
	_writer->minLength = _writer->size;
}

KafIntT kafUStrWriter_prepareInternal(KafUStrWriter* _writer,
	KafSizeT _length, KafUCS4 _maxChar) { // 13448

	KafSizeT newlen{};
	KafObject* newbuffer{};

	if (_length > KAF_SIZET_MAX - _writer->pos) {
		//kafErr_noMemory();
		return -1;
	}
	newlen = _writer->pos + _length;

	_maxChar = KAF_MAX(_maxChar, _writer->minChar);

	if (_writer->buffer == nullptr) {
		if (_writer->overAllocate
			and newlen <= (KAF_SIZET_MAX - newlen / OVERALLOCATE_FACTOR)) {
			newlen += newlen / OVERALLOCATE_FACTOR;
		}
		if (newlen < _writer->minLength)
			newlen = _writer->minLength;

		_writer->buffer = kafUStr_new(newlen, _maxChar);
		if (_writer->buffer == nullptr)
			return -1;
	}
	else if (newlen > _writer->size) {
		if (_writer->overAllocate
			and newlen <= (KAF_SIZET_MAX - newlen / OVERALLOCATE_FACTOR)) {
			newlen += newlen / OVERALLOCATE_FACTOR;
		}
		if (newlen < _writer->minLength)
			newlen = _writer->minLength;

		if (_maxChar > _writer->maxChar or _writer->readOnly) {
			/* resize + widen */
			_maxChar = KAF_MAX(_maxChar, _writer->maxChar);
			newbuffer = kafUStr_new(newlen, _maxChar);
			if (newbuffer == nullptr)
				return -1;
			_kafUStr_fastCopyCharacters(newbuffer, 0,
				_writer->buffer, 0, _writer->pos);
			KAF_DECREF(_writer->buffer);
			_writer->readOnly = 0;
		}
		else {
			newbuffer = resize_compact(_writer->buffer, newlen);
			if (newbuffer == nullptr)
				return -1;
		}
		_writer->buffer = newbuffer;
	}
	else if (_maxChar > _writer->maxChar) {
		newbuffer = kafUStr_new(_writer->size, _maxChar);
		if (newbuffer == nullptr) return -1;

		_kafUStr_fastCopyCharacters(newbuffer, 0, _writer->buffer, 0, _writer->pos);
		KAF_SETREF(_writer->buffer, newbuffer);
	}
	kafUStrWriter_update(_writer);
	return 0;

#undef OVERALLOCATE_FACTOR
}

KafIntT kafUStrWriter_prepareKindInternal(KafUStrWriter* _writer, KafIntT _kind) { // 13526
	KafUCS4 maxChar{};

	switch (_kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind: maxChar = 0xff; break;
	case KafUStrKind_::KafUStr_2Byte_Kind: maxChar = 0xffff; break;
	case KafUStrKind_::KafUStr_4Byte_Kind: maxChar = MAX_UNICODE; break;
	default:
		KAF_UNREACHABLE();
	}

	return kafUStrWriter_prepareInternal(_writer, 0, maxChar);
}

static inline KafIntT kafUStrWriter_writeCharInline(KafUStrWriter* _writer, KafUCS4 _ch) { // 13547
	if (KAFUSTRWRITER_PREPARE(_writer, 1, _ch) < 0)
		return -1;
	KAFUSTR_WRITE(_writer->kind, _writer->data, _writer->pos, _ch);
	_writer->pos++;
	return 0;
}

KafIntT kafUStrWriter_writeChar(KafUStrWriter* _writer,
	KafUCS4 _ch) { // 13558
	return kafUStrWriter_writeCharInline(_writer, _ch);
}


KafIntT _kafUStrWriter_writeStr(KafUStrWriter* _writer, KafObject* _str) { // 13610
	KafUCS4 maxChar{};
	KafSizeT len{};

	len = KAFUSTR_GET_LENGTH(_str);
	if (len == 0) return 0;
	maxChar = KAFUSTR_MAX_CHAR_VALUE(_str);
	if (maxChar > _writer->maxChar or len > _writer->size - _writer->pos) {
		if (_writer->buffer == nullptr and !_writer->overAllocate) {
			_writer->readOnly = 1;
			_writer->buffer = KAF_NEWREF(_str);
			kafUStrWriter_update(_writer);
			_writer->pos += len;
			return 0;
		}
		if (kafUStrWriter_prepareInternal(_writer, len, maxChar) == -1)
			return -1;
	}
	_kafUStr_fastCopyCharacters(_writer->buffer, _writer->pos, _str, 0, len);
	_writer->pos += len;
	return 0;
}

KafIntT kafUStrWriter_writeStr(KafUStrWriter* _writer, KafObject* _obj) { // 13640
	if (KAF_TYPE(_obj) == &_kafLongType_) {
		return _kafLong_formatWriter((KafUStrWriter*)_writer, _obj, 10, 0);
	}

	KafObject* str = kafObject_str(_obj);
	if (str == nullptr) {
		return -1;
	}

	KafIntT res = _kafUStrWriter_writeStr((KafUStrWriter*)_writer, str);
	KAF_DECREF(str);
	return res;
}

KafIntT kafUStrWriter_writeRepr(KafUStrWriter* _writer, KafObject* _obj) { // 13658
	if (KAF_TYPE(_obj) == &_kafLongType_) {
		return _kafLong_formatWriter((KafUStrWriter*)_writer, _obj, 10, 0);
	}

	KafObject* repr = kafObject_repr(_obj);
	if (repr == nullptr) {
		return -1;
	}

	KafIntT res = _kafUStrWriter_writeStr((KafUStrWriter*)_writer, repr);
	KAF_DECREF(repr);
	return res;
}


KafIntT _kafUStrWriter_writeSubString(KafUStrWriter* writer, KafObject* str,
	KafSizeT start, KafSizeT end) { // 13660
	if (start == 0 and end == KAFUSTR_GET_LENGTH(str))
		return _kafUStrWriter_writeStr(writer, str);

	KafSizeT len = end - start;
	if (len == 0) {
		return 0;
	}

	KafUCS4 maxchar{};
	if (KAFUSTR_MAX_CHAR_VALUE(str) > writer->maxChar) {
		maxchar = _kafUStr_findMaxChar(str, start, end);
	}
	else {
		maxchar = writer->maxChar;
	}
	if (KAFUSTRWRITER_PREPARE(writer, len, maxchar) < 0) {
		return -1;
	}

	_kafUStr_fastCopyCharacters(writer->buffer, writer->pos,
		str, start, len);
	writer->pos += len;
	return 0;
}


KafIntT kafUStrWriter_writeSubString(KafUStrWriter* _writer, KafObject* _str,
	KafSizeT _start, KafSizeT _end) { // 13694
	if (!KAFUSTR_CHECK(_str)) {
		kafErr_format(_kafExcTypeError_, "من المتوقع نوع نص, وليس %T", _str);
		return -1;
	}
	if (_start < 0 or _start > _end) {
		kafErr_format(_kafExcValueError_, "المعامل الاول غير صالح");
		return -1;
	}
	if (_end > KAFUSTR_GET_LENGTH(_str)) {
		kafErr_format(_kafExcValueError_, "المعامل الأخير غير صالح");
		return -1;
	}

	return _kafUStrWriter_writeSubString((KafUStrWriter*)_writer, _str,
		_start, _end);
}


KafIntT kafUStrWriter_writeASCIIString(KafUStrWriter* _writer,
	const char* _ascii, KafSizeT _len) { // 13690
	if (_len == -1)
		_len = strlen(_ascii);

	if (_writer->buffer == nullptr and !_writer->overAllocate) {
		KafObject* str;

		str = _kafUStr_fromASCII(_ascii, _len);
		if (str == nullptr)
			return -1;

		_writer->readOnly = 1;
		_writer->buffer = str;
		kafUStrWriter_update(_writer);
		_writer->pos += _len;
		return 0;
	}

	if (KAFUSTRWRITER_PREPARE(_writer, _len, 127) == -1)
		return -1;

	switch (_writer->kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
	{
		const KafUCS1* str = (const KafUCS1*)_ascii;
		KafUCS1* data = (KafUCS1*)_writer->data;

		memcpy(data + _writer->pos, str, _len);
		break;
	}
	case KafUStrKind_::KafUStr_2Byte_Kind:
	{
		KAFUSTR_CONVERT_BYTES(
			KafUCS1, KafUCS2,
			_ascii, _ascii + _len,
			(KafUCS2*)_writer->data + _writer->pos);
		break;
	}
	case KafUStrKind_::KafUStr_4Byte_Kind:
	{
		KAFUSTR_CONVERT_BYTES(
			KafUCS1, KafUCS4,
			_ascii, _ascii + _len,
			(KafUCS4*)_writer->data + _writer->pos);
		break;
	}
	default:
		KAF_UNREACHABLE();
	}

	_writer->pos += _len;
	return 0;
}
//	^
//	|
//	|
KafIntT kafUStrWriter_writeString(KafUStrWriter* _writer,
	const char* _str, KafSizeT _len) { //* kaf
	if (_len == -1)
		_len = strlen(_str);

	if (_writer->buffer == nullptr and !_writer->overAllocate) {
		KafObject* str;

		str = kafUStr_fromString(_str);
		if (str == nullptr)
			return -1;

		_writer->readOnly = 1;
		_writer->buffer = str;
		kafUStrWriter_update(_writer);
		_writer->pos += _len;
		return 0;
	}

	if (KAFUSTRWRITER_PREPARE(_writer, _len, 256) == -1)
		return -1;

	switch (_writer->kind) {
	case KafUStrKind_::KafUStr_1Byte_Kind:
	{
		_KAFUSTR_CONVERT_BYTES(
			KafUCS1, KafUCS1,
			_str, _str + _len,
			(KafUCS1*)_writer->data + _writer->pos, _len);
		break;
	}
	case KafUStrKind_::KafUStr_2Byte_Kind:
	{
		_KAFUSTR_CONVERT_BYTES(
			KafUCS1, KafUCS2,
			_str, _str + _len,
			(KafUCS2*)_writer->data + _writer->pos, _len);
		break;
	}
	case KafUStrKind_::KafUStr_4Byte_Kind:
	{
		_KAFUSTR_CONVERT_BYTES(
			KafUCS1, KafUCS4,
			_str, _str + _len,
			(KafUCS4*)_writer->data + _writer->pos, _len);
		break;
	}
	default:
		KAF_UNREACHABLE();
	}

	_writer->pos += _len;
	return 0;
}





KafObject* _kafUStrWriter_finish(KafUStrWriter* _writer) { // 13809
	KafObject* str{};

	if (_writer->pos == 0) {
		KAF_CLEAR(_writer->buffer);
		KAF_RETURN_UNICODE_EMPTY;
	}

	str = _writer->buffer;
	_writer->buffer = nullptr;

	if (_writer->readOnly) {
		return str;
	}

	if (KAFUSTR_GET_LENGTH(str) != _writer->pos) {
		KafObject* str2{};
		str2 = resize_compact(str, _writer->pos);
		if (str2 == nullptr) {
			KAF_DECREF(str);
			return nullptr;
		}
		str = str2;
	}

	return uStr_result(str);
}

KafObject* kafUStrWriter_finish(KafUStrWriter* _writer) { // 13884
	KafObject* str = _kafUStrWriter_finish((KafUStrWriter*)_writer);
	KAF_FREELIST_FREE(uStrWriters, USTR_WRITERS, _writer, kafMem_dataFree);
	return str;
}


void _kafUStrWriter_dealloc(KafUStrWriter* _writer) { // 13852
	KAF_CLEAR(_writer->buffer);
}


static KafObject* uStr___format__Impl(KafObject* _self,
	KafObject* _formatSpec) {
	KafUStrWriter writer{};
	KafIntT ret{};

	_kafUStrWriter_init(&writer);
	ret = _kafUStr_formatAdvancedWriter(&writer,
		_self, _formatSpec, 0,
		KAFUSTR_GET_LENGTH(_formatSpec));
	if (ret == -1) {
		_kafUStrWriter_dealloc(&writer);
		return nullptr;
	}
	return _kafUStrWriter_finish(&writer);
}




static KafMethodDef _uStrMethods_[] = { // 13987
	UNICODE_COUNT_METHODDEF
	//UNICODE_CENTER_METHODDEF
	UNICODE_FIND_METHODDEF
	UNICODE_REPLACE_METHODDEF
	UNICODE_SPLIT_METHODDEF
	UNICODE_RSPLIT_METHODDEF
	UNICODE_JOIN_METHODDEF
	//UNICODE_RFIND_METHODDEF
	UNICODE_STRIP_METHODDEF
	UNICODE_LSTRIP_METHODDEF
	UNICODE_RSTRIP_METHODDEF
	UNICODE_ENDSWITH_METHODDEF
	UNICODE_STARTSWITH_METHODDEF
	//UNICODE_ISDECIMAL_METHODDEF
	UNICODE_PARTITION_METHODDEF
	UNICODE_RPARTITION_METHODDEF
	
	UNICODE_REMOVEPREFIX_METHODDEF
	UNICODE_REMOVESUFFIX_METHODDEF

	UNICODE_ISASCII_METHODDEF
	UNICODE_LOWER_METHODDEF
	UNICODE_ISALNUM_METHODDEF

	//{"نسق", KAF_CPPFUNCTION_CAST(do_stringFormat), METHOD_VARARGS | METHOD_KEYWORDS},
	UNICODE___FORMAT___METHODDEF
	{nullptr, nullptr}
};


//static KafObject* uStr_mod(KafObject* v, KafObject* w) { // 13999
//	if (!KAFUSTR_CHECK(v))
//		return KAF_NOTIMPLEMENTED;
//	return kafUStr_format(v, w);
//}

static KafNumberMethods _uStrAsNumber_ = { // 14049
	0,              /*add*/
	0,              /*subtract*/
	0,              /*multiply*/
	//uStr_mod,            /*remainder*/
};


static KafSequenceMethods _uStrAsSequence_ = { // 14056
	0, // (LenFunc)uStr_length,       /* length */
	kafUStr_concat,
	(SizeArgFunc)uStr_repeat,  /* repeat */
	0, // (SizeArgFunc)uStr_getItem,     /* item */
	0,                  /* slice */
	0,                  /* assItem */
	0,                  /* assSlice */
	0, // kafUStr_contains,         /* contains */
};



static KafObject* uStr_subScript(KafObject* self, KafObject* item) { // 14067
	if (_kafIndex_check(item)) {
		KafSizeT i = kafNumber_asSizeT(item, _kafExcIndexError_);
		if (i == -1 and kafErr_occurred())
			return nullptr;
		if (i < 0)
			i += KAFUSTR_GET_LENGTH(self);
		return uStr_getItem(self, i);
	} else if (KAFSLICE_CHECK(item)) {
		KafSizeT start{}, stop{}, step{}, slicelength{}, i{};
		KafUSizeT cur{};
		KafObject* result{};
		const void* src_data{};
		void* dest_data{};
		KafIntT src_kind{}, dest_kind{};
		KafUCS4 ch{}, max_char{}, kind_limit{};

		if (kafSlice_unpack(item, &start, &stop, &step) < 0) {
			return nullptr;
		}
		slicelength = kafSlice_adjustIndices(KAFUSTR_GET_LENGTH(self),
			&start, &stop, step);

		if (slicelength <= 0) {
			KAF_RETURN_UNICODE_EMPTY;
		} else if (start == 0 and step == 1 and
			slicelength == KAFUSTR_GET_LENGTH(self)) {
			return uStr_resultUnchanged(self);
		} else if (step == 1) {
			return kafUStr_subString(self,
				start, start + slicelength);
		}
		/* General case */
		src_kind = KAFUSTR_KIND(self);
		src_data = KAFUSTR_DATA(self);
		if (!KAFUSTR_IS_ASCII(self)) {
			kind_limit = kind_maxCharLimit(src_kind);
			max_char = 0;
			for (cur = start, i = 0; i < slicelength; cur += step, i++) {
				ch = KAFUSTR_READ(src_kind, src_data, cur);
				if (ch > max_char) {
					max_char = ch;
					if (max_char >= kind_limit)
						break;
				}
			}
		}
		else
			max_char = 127;
		result = kafUStr_new(slicelength, max_char);
		if (result == nullptr)
			return nullptr;
		dest_kind = KAFUSTR_KIND(result);
		dest_data = KAFUSTR_DATA(result);

		for (cur = start, i = 0; i < slicelength; cur += step, i++) {
			KafUCS4 ch = KAFUSTR_READ(src_kind, src_data, cur);
			KAFUSTR_WRITE(dest_kind, dest_data, i, ch);
		}
		return result;
	} else {
		kafErr_format(_kafExcTypeError_, "مؤشرات النص يجب أن تكون اعداد صحيحة, وليس '%.200s'",
			KAF_TYPE(item)->name);
		return nullptr;
	}
}

static KafMappingMethods _uStrAsMapping_ = { // 14137
	(LenFunc)uStr_length,
	(BinaryFunc)uStr_subScript,
};



static KafObject* uStr_subTypeNew(KafTypeObject*, KafObject*); // 15085

static KafObject* uStr_newImpl(KafTypeObject* _type, KafObject* _x,
	const char* _encoding, const char* _errors) { // 15098
	KafObject* unicode{};
	if (_x == nullptr) {
		unicode = uStr_getEmpty();
	}
	else if (_encoding == nullptr and _errors == nullptr) {
		unicode = kafObject_str(_x);
	}
	else {
		unicode = kafUStr_fromEncodedObject(_x, _encoding, _errors);
	}

	if (unicode != nullptr and _type != &_kafUStrType_) {
		KAF_SETREF(unicode, uStr_subTypeNew(_type, unicode));
	}
	return unicode;
}

static const char* arg_asUTF8(KafObject* _obj, const char* _name) { // 15120
	if (!KAFUSTR_CHECK(_obj)) {
		kafErr_format(_kafExcTypeError_,
			"معامل نص() '%s' يجب أن يكون نص, وليس %T",
			_name, _obj);
		return nullptr;
	}
	return _kafUStr_asUTF8NoNUL(_obj);
}

static KafObject* uStr_vectorCall(KafObject* _type, KafObject* const* _args,
	KafUSizeT _nargsf, KafObject* _kwnames) { // 15132
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (_kwnames != nullptr and KAFTUPLE_GET_SIZE(_kwnames) != 0) {
		// Fallback to uStr_new()
		KafObject* tuple = _kafTuple_fromArray(_args, nargs);
		if (tuple == nullptr) {
			return nullptr;
		}
		KafObject* dict = _kafStack_asDict(_args + nargs, _kwnames);
		if (dict == nullptr) {
			KAF_DECREF(tuple);
			return nullptr;
		}
		KafObject* ret = uStr_new(KAFTYPE_CAST(_type), tuple, dict);
		KAF_DECREF(tuple);
		KAF_DECREF(dict);
		return ret;
	}
	if (!_KAFARG_CHECKPOSITIONAL("نص", nargs, 0, 3)) {
		return nullptr;
	}
	if (nargs == 0) {
		return uStr_getEmpty();
	}
	KafObject* object = _args[0];
	if (nargs == 1) {
		return kafObject_str(object);
	}
	const char* encoding = arg_asUTF8(_args[1], "encoding");
	if (encoding == nullptr) {
		return nullptr;
	}
	const char* errors = nullptr;
	if (nargs == 3) {
		errors = arg_asUTF8(_args[2], "errors");
		if (errors == nullptr) {
			return nullptr;
		}
	}
	return kafUStr_fromEncodedObject(object, encoding, errors);
}


static KafObject* uStr_subTypeNew(KafTypeObject* _type,
	KafObject* _unicode) { // 15179
	KafObject* self{};
	KafSizeT length{}, charSize{};
	KafIntT shareUTF8{};
	KafIntT kind{};
	void* data{};

	self = _type->alloc(_type, 0);
	if (self == nullptr) {
		return nullptr;
	}
	kind = KAFUSTR_KIND(_unicode);
	length = KAFUSTR_GET_LENGTH(_unicode);

	KAFUSTR_LENGTH(self) = length;
#ifdef KAF_DEBUG
	KAFUSTR_HASH(self) = -1;
#else
	KAFUSTR_HASH(self) = KAFUSTR_HASH(_unicode);
#endif
	KAFUSTR_STATE(self).interned = 0;
	KAFUSTR_STATE(self).kind = kind;
	KAFUSTR_STATE(self).compact = 0;
	KAFUSTR_STATE(self).ascii = KAFUSTR_STATE(_unicode).ascii;
	KAFUSTR_STATE(self).staticallyAllocated = 0;
	_KAFUSTR_UTF8_LENGTH(self) = 0;
	_KAFUSTR_UTF8(self) = nullptr;
	KAFUSTR_DATA_ANY(self) = nullptr;

	shareUTF8 = 0;
	if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		charSize = 1;
		if (KAFUSTR_MAX_CHAR_VALUE(_unicode) < 128)
			shareUTF8 = 1;
	}
	else if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
		charSize = 2;
	}
	else {
		charSize = 4;
	}

	/* Ensure we won't overflow the length. */
	if (length > (KAF_SIZET_MAX / charSize - 1)) {
		//kafErr_noMemory();
		goto onError;
	}
	data = kafMem_dataAlloc((length + 1) * charSize);
	if (data == nullptr) {
		//kafErr_noMemory();
		goto onError;
	}

	KAFUSTR_DATA_ANY(self) = data;
	if (shareUTF8) {
		_KAFUSTR_UTF8_LENGTH(self) = length;
		_KAFUSTR_UTF8(self) = (char*)data;
	}

	memcpy(data, KAFUSTR_DATA(_unicode), kind * (length + 1));
#ifdef KAF_DEBUG
	KAFUSTR_HASH(self) = KAFUSTR_HASH(unicode);
#endif
	return self;

onError:
	KAF_DECREF(self);
	return nullptr;
}

void _kafUStr_exactDealloc(KafObject* _op) { // 15256
	uStr_dealloc(_op);
}


static KafObject* uStr_iter(KafObject*); // 15275

KafTypeObject _kafUStrType_ = { // 15235
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "نص",
	.basicSize = sizeof(KafUStrObject),
	.itemSize = 0,
	.dealloc = uStr_dealloc,
	.repr = uStr_repr,
	.asNumber = &_uStrAsNumber_,
	.asSequence = &_uStrAsSequence_,
	.asMapping = &_uStrAsMapping_,
	.hash = (HashFunc)uStr_hash,
	//.str = (ReprFunc)uStr_str,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE |
		KAF_TPFLAGS_UNICODE_SUBCLASS |
		_KAF_TPFLAGS_MATCH_SELF,
	.richCompare = kafUStr_richCompare,
	.iter = uStr_iter,
	.methods = _uStrMethods_,
	.new_ = uStr_new,
	.free = kafMem_objFree,
	.vectorCall = uStr_vectorCall,
};


KafStatus kafUStr_initGlobalObjects(KafInterpreter* _interp) { // 15318
	if (kaf_isMainInterpreter(_interp)) {
		KafStatus status = initGlobal_internedStrings(_interp);
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}

	if (init_internedDict(_interp)) {
		kafErr_clear();
		return KAFSTATUS_ERR("failed to create interned dict");
	}

	return KAFSTATUS_OK();
}




static KafObject* intern_static(KafInterpreter* interp, KafObject* s /* stolen */) { // 15398
	KafObject* r = (KafObject*)_kafHashTable_get(INTERNED_STRINGS, s);
	if (r != nullptr and r != s) {
		KAF_DECREF(s);
		return KAF_NEWREF(r);
	}

	if (_kafHashTable_set(INTERNED_STRINGS, s, s) < -1) {
		kaf_fatalError("فشل أثناء تضمين النصوص الثابتة");
	}

	KAFUSTR_STATE(s).interned = SSTATE_INTERNED_IMMORTAL_STATIC;
	return s;
}

void _kafUStr_internStatic(KafInterpreter* interp, KafObject** p) { // 15437
	*p = intern_static(interp, *p);
}


static void immortalize_interned(KafObject* _s) { // 15405

	KAFUSTR_STATE(_s).interned = SSTATE_INTERNED_IMMORTAL;
	_kaf_setImmortal(_s);
}


static KafObject* intern_common(KafInterpreter* _interp,
	KafObject* _s, bool _immortalize) { // 15423

	if (_s == nullptr or !KAFUSTR_CHECK(_s)) {
		return _s;
	}

	if (!KAFUSTR_CHECKEXACT(_s)) {
		return _s;
	}

	switch (KAFUSTR_CHECK_INTERNED(_s)) {
	case SSTATE_NOT_INTERNED:
		break;
	case SSTATE_INTERNED_MORTAL:
		if (_immortalize) {
			immortalize_interned(_s);
		}
		return _s;
	default:
		return _s;
	}

	_immortalize = 1;

	if (KAF_ISIMMORTAL(_s)) {
		_immortalize = 1;
	}

	if (KAFUSTR_GET_LENGTH(_s) == 1 and
		KAFUSTR_KIND(_s) == KafUStrKind_::KafUStr_1Byte_Kind) {
		KafObject* r = LATIN1(*(unsigned char*)KAFUSTR_DATA(_s));
		KAF_DECREF(_s);
		return r;
	}

	{
		KafObject* r = (KafObject*)_kafHashTable_get(INTERNED_STRINGS, _s);
		if (r != nullptr) {
			KAF_DECREF(_s);
			return KAF_NEWREF(r);
		}
	}

	KafObject* interned = get_internedDict(_interp);

	KafObject* t{};
	{
		KafIntT res = kafDict_setDefaultRef(interned, _s, _s, &t);
		if (res < 0) {
			kafErr_clear();
			return _s;
		}
		else if (res == 1) {
			KAF_DECREF(_s);
			if (_immortalize and
				KAFUSTR_CHECK_INTERNED(t) == SSTATE_INTERNED_MORTAL) {
				immortalize_interned(t);
			}
			return t;
		}
		else {
			KAF_DECREF(t);
		}
	}
	if (!KAF_ISIMMORTAL(_s)) {
		KAF_SET_REFCNT(_s, KAF_REFCNT(_s) - 2);
	}
	KAFUSTR_STATE(_s).interned = SSTATE_INTERNED_MORTAL;


	if (_immortalize) {
		immortalize_interned(_s);
	}

	return _s;
}


void _kafUStr_internImmortal(KafInterpreter* _interp, KafObject** _p) { // 15553
	*_p = intern_common(_interp, *_p, 1);
}

void _kafUStr_internMortal(KafInterpreter* _interp, KafObject** _p) { // 15561
	*_p = intern_common(_interp, *_p, 0);
}

KafObject* kafUStr_internFromString(const char* _cp) { // 15592
	KafObject* s_ = kafUStr_fromString(_cp);
	if (s_ == nullptr) {
		return nullptr;
	}
	KafInterpreter* interp = _kafInterpreter_get();
	_kafUStr_internMortal(interp, &s_);
	return s_;
}


/* ---------------------------- UStr Iterator ---------------------------- */

class UStrIterObject { // 15746
public:
	KAFOBJECT_HEAD;
	KafSizeT itIndex{};
	KafObject* itSeq{};
};

static void uStrIter_dealloc(UStrIterObject* _it) { // 15752
	KAFOBJECT_GC_UNTRACK(_it);
	KAF_XDECREF(_it->itSeq);
	kafObject_gcDel(_it);
}

static KafObject* UStrIter_next(UStrIterObject* it) { // 15767
	KafObject* seq{};

	seq = it->itSeq;
	if (seq == nullptr)
		return nullptr;

	if (it->itIndex < KAFUSTR_GET_LENGTH(seq)) {
		KafIntT kind = KAFUSTR_KIND(seq);
		const void* data = KAFUSTR_DATA(seq);
		KafUCS4 chr = KAFUSTR_READ(kind, data, it->itIndex);
		it->itIndex++;
		return uStr_char(chr);
	}

	it->itSeq = nullptr;
	KAF_DECREF(seq);
	return nullptr;
}

static KafObject* uStr_asciiIterNext(UStrIterObject* _it) { // 15791
	KafObject* seq = _it->itSeq;
	if (seq == nullptr) {
		return nullptr;
	}
	if (_it->itIndex < KAFUSTR_GET_LENGTH(seq)) {
		const void* data = ((void*)(KAFASCIIOBJECT_CAST(seq) + 1));
		KafUCS1 chr = (KafUCS1)KAFUSTR_READ(KafUStrKind_::KafUStr_1Byte_Kind,
			data, _it->itIndex);
		_it->itIndex++;
		return (KafObject*)&KAF_SINGLETON(strings).ascii[chr];
	}
	_it->itSeq = nullptr;
	KAF_DECREF(seq);
	return nullptr;
}

KafTypeObject _kafUStrIterType_ = { // 15875
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "تكرار_نص",
	.basicSize = sizeof(UStrIterObject),
	/* methods */
	.dealloc = (Destructor)uStrIter_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,/* tp_flags */
	//.traverse = (TraverseProc)UStrIter_traverse,
	.iter = kafObject_selfIter,
	.iterNext = (IterNextFunc)UStrIter_next,
	//.methods = _UStrIterMethods_,
};

KafTypeObject _kafUStrASCIIIterType_ = { // 15908
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "تكرار_نص_ضيق",
	.basicSize = sizeof(UStrIterObject),
	.dealloc = (Destructor)uStrIter_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = (TraverseProc)uStrIter_traverse,
	.iter = kafObject_selfIter,
	.iterNext = (IterNextFunc)uStr_asciiIterNext,
	//.methods = _uStrIterMethods_,
};

static KafObject* uStr_iter(KafObject* _seq) { // 15921
	UStrIterObject* it{};

	if (!KAFUSTR_CHECK(_seq)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	if (KAFUSTR_IS_COMPACT_ASCII(_seq)) {
		it = KAFOBJECT_GC_NEW(UStrIterObject, &_kafUStrASCIIIterType_);
	}
	else {
		it = KAFOBJECT_GC_NEW(UStrIterObject, &_kafUStrIterType_);
	}
	if (it == nullptr)
		return nullptr;
	it->itIndex = 0;
	it->itSeq = KAF_NEWREF(_seq);
	KAFOBJECT_GC_TRACK(it);
	return (KafObject*)it;
}

static KafIntT encode_wstrUTF8(wchar_t* _wstr,
	char** _str, const char* _name) { // 15944
	KafIntT res{};
	res = _kaf_encodeUTF8Ex(_wstr, _str, nullptr,
		nullptr, 1, KafErrorHandler_::Kaf_Error_Strict);
	if (res == -2) {
		//kafErr_format(_kafExcRuntimeWarning_, "cannot encode %s", _name);
		return -1;
	}
	if (res < 0) {
		//kafErr_noMemory();
		return -1;
	}
	return 0;
}

static KafIntT config_getCodecName(wchar_t** _configEncoding) { // 15961
	char* encoding{};
	if (encode_wstrUTF8(*_configEncoding, &encoding, "stdioEncoding") < 0) {
		return -1;
	}

	KafObject* name_obj = nullptr;
	KafObject* codec = _kafCodec_lookup(encoding);
	kafMem_dataFree(encoding);

	if (!codec)
		goto error;

	name_obj = kafObject_getAttrString(codec, "اسم");
	KAF_CLEAR(codec);
	if (!name_obj) {
		goto error;
	}

	wchar_t* wname; wname = kafUStr_asWideCharString(name_obj, nullptr);
	KAF_DECREF(name_obj);
	if (wname == nullptr) {
		goto error;
	}

	wchar_t* raw_wname; raw_wname = kafMem_wcsDup(wname);
	if (raw_wname == nullptr) {
		kafMem_dataFree(wname);
		//kafErr_noMemory();
		goto error;
	}

	kafMem_dataFree(*_configEncoding);
	*_configEncoding = raw_wname;

	kafMem_dataFree(wname);
	return 0;

error:
	KAF_XDECREF(codec);
	KAF_XDECREF(name_obj);
	return -1;
}

static KafStatus init_stdioEncoding(KafInterpreter* interp) { // 16008
	KafConfig* config = (KafConfig*)_kafInterpreterState_getConfig(interp);
	if (config_getCodecName(&config->stdioEncoding) < 0) {
		return KAFSTATUS_ERR("failed to get the Kaf codec name "
			"of the stdio encoding");
	}
	return KAFSTATUS_OK();
}

static KafIntT init_fsCodec(KafInterpreter* _interp) { // 16021
	const KafConfig* config = _kafInterpreterState_getConfig(_interp);

	KafErrorHandler_ error_handler{};
	error_handler = get_errorHandlerWide(config->fileSystemErrors);
	if (error_handler == KafErrorHandler_::Kaf_Error_Unknown) {
		kafErr_setString(_kafExcRuntimeError_, "خطأ غير معروف في معالج أخطاء ملف-النظام");
		return -1;
	}

	char* encoding{}, * errors{};
	if (encode_wstrUTF8(config->fileSystemEncoding,
		&encoding,
		"fileSystemEncoding") < 0) {
		return -1;
	}

	if (encode_wstrUTF8(config->fileSystemErrors,
		&errors,
		"fileSystemErrors") < 0) {
		kafMem_dataFree(encoding);
		return -1;
	}

	KafUnicodeFSCodec* fsCodec = &_interp->unicode.fsCodec;
	kafMem_dataFree(fsCodec->encoding);
	fsCodec->encoding = encoding;
	fsCodec->utf8 = (strcmp(encoding, "utf-8") == 0);
	kafMem_dataFree(fsCodec->errors);
	fsCodec->errors = errors;
	fsCodec->errorHandler = error_handler;

	if (kaf_isMainInterpreter(_interp)) {

		if (_kaf_setFileSystemEncoding(fsCodec->encoding,
			fsCodec->errors) < 0) {
			//kafErr_noMemory();
			return -1;
		}
	}
	return 0;
}

static KafStatus init_fsEncoding(KafThread* _thread) { // 16078
	KafInterpreter* interp = _thread->interpreter;

	KafConfig* config = (KafConfig*)_kafInterpreterState_getConfig(interp);
	//if (config_getCodecName(&config->fileSystemEncoding) < 0) {
	//	//_kaf_dumpPathConfig(_thread);
	//	return KAFSTATUS_ERR("failed to get the Kaf codec "
	//		"of the filesystem encoding");
	//}

	if (init_fsCodec(interp) < 0) {
		return KAFSTATUS_ERR("cannot initialize filesystem codec");
	}
	return KAFSTATUS_OK();
}


KafStatus _kafUnicode_initEncodings(KafThread* _thread) { // 16100
	KafStatus status = _kafCodec_initRegistry(_thread->interpreter);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}
	status = init_fsEncoding(_thread);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	//return init_stdioEncoding(_thread->interpreter); //* todo
	return KAFSTATUS_OK(); //* kaf
}
