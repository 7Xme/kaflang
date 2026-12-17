#pragma once







#define KAF_UNICODE_SIZE SIZEOF_WCHAR_T


// 94
using KafUCS4 = uint32_t;
using KafUCS2 = uint16_t;
using KafUCS1 = uint8_t;



KAFAPI_DATA(KafTypeObject) _kafUStrType_; // 103

// 106
#define KAFUSTR_CHECK(op) \
    KAFTYPE_FASTSUBCLASS(KAF_TYPE(op), KAF_TPFLAGS_UNICODE_SUBCLASS)
#define KAFUSTR_CHECKEXACT(op) KAF_IS_TYPE((op), &_kafUStrType_) // 108


KAFAPI_FUNC(KafObject*) kafUStr_fromStringAndSize(const char*, KafSizeT); // 122


KAFAPI_FUNC(KafObject*) kafUStr_fromString(const char*); // 129

KAFAPI_FUNC(KafObject*) kafUStr_subString(KafObject*, KafSizeT, KafSizeT); // 134

KAFAPI_FUNC(KafObject*) kafUStr_fromFormatV(const char*, va_list); // 237

KAFAPI_FUNC(KafObject*) kafUStr_fromFormat(const char*, ...); // 241

#ifdef HAVE_WCHAR_H // 253

KAFAPI_FUNC(KafObject*) kafUStr_fromWideChar(const wchar_t*, KafSizeT); // 260

KAFAPI_FUNC(KafSizeT) kafUStr_asWideChar(KafObject*, wchar_t*, KafSizeT); // 277


KAFAPI_FUNC(wchar_t*) kafUStr_asWideCharString(KafObject*, KafSizeT*); // 291

#endif // 296


KAFAPI_FUNC(KafObject*) kafUStr_fromOrdinal(KafIntT); // 307


const char* kafUStr_getDefaultEncoding(void); // 330



KAFAPI_FUNC(KafObject*) kafUStr_decode(const char*, KafSizeT, const char*, const char*); // 337


KAFAPI_FUNC(KafObject*) kafUStr_asEncodedString(KafObject*, const char*, const char*); // 387



/* --- UTF-8 Codecs ---------------------------------------------------- */

KAFAPI_FUNC(KafObject*) kafUStr_decodeUTF8(const char*, KafSizeT, const char*); // 429

KAFAPI_FUNC(KafObject*) kafUStr_decodeUTF8Stateful(const char*, KafSizeT, const char*, KafSizeT*); // 435

KAFAPI_FUNC(KafObject*) kafUStr_asUTF8String(KafObject*); // 442

const char* kafUStr_asUTF8AndSize(KafObject*, KafSizeT*); // 458

/* --- UTF-32 Codecs --------------------------------------------------- */

KAFAPI_FUNC(KafObject*) kafUStr_decodeUTF32(const char*, KafSizeT, const char*, KafIntT*); // 488

KAFAPI_FUNC(KafObject*) kafUStr_decodeUTF32Stateful(const char*, KafSizeT, const char*, KafIntT*, KafSizeT*); // 497



KAFAPI_FUNC(KafObject*) kafUStr_decodeUTF16(const char*, KafSizeT, const char*, KafIntT*); // 555



KAFAPI_FUNC(KafObject*) kafUStr_decodeUTF16Stateful(const char*, KafSizeT,
	const char*, KafIntT*, KafSizeT*); // 564


/* --- ASCII Codecs -------------------------------------------------------

Only 7-bit ASCII data is expected. All other codes generate errors.

*/

KAFAPI_FUNC(KafObject*) kafUStr_decodeASCII(const char*, KafSizeT, const char*); // 625


KAFAPI_FUNC(KafObject*) kafUStr_encodeCodePage(KafIntT, KafObject*, const char*); // 695


KAFAPI_FUNC(KafObject*) kafUStr_decodeLocale(const char*, const char*); // 723


KAFAPI_FUNC(KafIntT) kafUStr_fsConverter(KafObject*, void*); // 743


KAFAPI_FUNC(KafIntT) kafUStr_fsDecoder(KafObject*, void*); // 748

KAFAPI_FUNC(KafObject*) kafUStr_decodeFSDefault(const char*); // 754

KAFAPI_FUNC(KafObject*) kafUStr_decodeFSDefaultAndSize(const char*, KafSizeT); // 759

KAFAPI_FUNC(KafObject*) kafUStr_encodeFSDefault(KafObject*); // 766

KAFAPI_FUNC(KafObject*) kafUStr_concat(KafObject*, KafObject*); // 778

KAFAPI_FUNC(void) kafUStr_append(KafObject**, KafObject*); // 786

KAFAPI_FUNC(void) kafUStr_appendAndDel(KafObject**, KafObject*); // 794

KAFAPI_FUNC(KafObject*) kafUStr_join(KafObject*, KafObject*); // 881


KAFAPI_FUNC(KafSizeT) kafUStr_findChar(KafObject*, KafUCS4, KafSizeT, KafSizeT, KafIntT); // 911

KAFAPI_FUNC(KafObject*) kafUStr_replace(KafObject*, KafObject*, KafObject*, KafSizeT); // 932

KAFAPI_FUNC(KafIntT) kafUStr_compareWithASCIIString(KafObject*, const char*); // 955

KAFAPI_FUNC(KafIntT) kafUStr_equalToUTF8(KafObject*, const char*); // 965
KAFAPI_FUNC(KafIntT) kafUStr_equalToUTF8AndSize(KafObject*, const char*, KafSizeT); // 966



KAFAPI_FUNC(KafIntT) kafUStr_isIdentifier(KafObject*); // 1008

/* ---------------------------------------------------------------------------------------------------------- */






/* ------------------------------- Internal Unicode Operations ------------------------------- */

// Static inline functions to work with surrogates
static inline KafIntT kafUnicode_isSurrogate(KafUCS4 _ch) { // 16
	return (0xD800 <= _ch and _ch <= 0xDFFF);
}

static inline KafIntT kafUnicode_isHighSurrogate(KafUCS4 _ch) { // 19
	return (0xD800 <= _ch and _ch <= 0xDBFF);
}
static inline KafIntT kafUnicode_isLowSurrogate(KafUCS4 _ch) { // 22
	return (0xDC00 <= _ch and _ch <= 0xDFFF);
}

static inline KafUCS4 kafUnicode_joinSurrogates(KafUCS4 high, KafUCS4 low) { // 27
	return 0x10000 + (((high & 0x03FF) << 10) | (low & 0x03FF));
}

// High surrogate = top 10 bits added to 0xD800.
// The character must be in the range [U+10000; U+10ffff].
static inline KafUCS4 kafUnicode_highSurrogate(KafUCS4 ch) { // 35
	return (0xD800 - (0x10000 >> 10) + (ch >> 10));
}

// Low surrogate = bottom 10 bits added to 0xDC00.
// The character must be in the range [U+10000; U+10ffff].
static inline KafUCS4 kafUnicode_lowSurrogate(KafUCS4 ch) { // 42
	return (0xDC00 + (ch & 0x3FF));
}


KAFAPI_FUNC(KafObject*) kafUStr_internFromString(const char*); // 247


KAFAPI_FUNC(KafIntT) kafUStr_compare(KafObject*, KafObject*); // 944




/* ---------------------------------------------------- UStr Type ---------------------------------------------------- */

class KafASCIIObject { // 54
public:
	KAFOBJECT_HEAD{};
	KafSizeT length{};
	KafHashT hash{};
	class {
	public:
		KafUIntT interned : 2;
		KafUIntT kind : 3;
		KafUIntT compact : 1;
		KafUIntT ascii : 1;
		KafUIntT staticallyAllocated : 1;
		unsigned int : 24;
	} state{};
};

class KafCompactUStrObject { // 156
public:
	KafASCIIObject base{};
	KafSizeT utf8Length{};
	char* utf8{};
};

class KafUStrObject { // 164
public:
	KafCompactUStrObject base{};
	union {
		void* any;
		KafUCS1* latin1;
		KafUCS2* ucs2;
		KafUCS4* ucs4;
	} data{};
};


// 175
#define KAFASCIIOBJECT_CAST(_op) KAF_CAST(KafASCIIObject*, _op)
#define KAFCOMPACTUSTROBJECT_CAST(_op) KAF_CAST(KafCompactUStrObject*, _op)
#define KAFUSTROBJECT_CAST(_op) KAF_CAST(KafUStrObject*, _op)


// 191
#define SSTATE_NOT_INTERNED 0
#define SSTATE_INTERNED_MORTAL 1
#define SSTATE_INTERNED_IMMORTAL 2
#define SSTATE_INTERNED_IMMORTAL_STATIC 3


static inline KafUIntT kafUStr_checkInterned(KafObject* _op) { // 197
	return KAFASCIIOBJECT_CAST(_op)->state.interned;
}
#define KAFUSTR_CHECK_INTERNED(_op) kafUStr_checkInterned(KAFOBJECT_CAST(_op))

static inline KafUIntT kafUStr_isASCII(KafObject* op) { // 211
	return KAFASCIIOBJECT_CAST(op)->state.ascii;
}
#define KAFUSTR_IS_ASCII(op) kafUStr_isASCII(KAFOBJECT_CAST(op))

static inline KafUIntT kafUstr_isCompact(KafObject* _op) { // 218
	return KAFASCIIOBJECT_CAST(_op)->state.compact;
}
#define KAFUSTR_IS_COMPACT(_op) kafUstr_isCompact(KAFOBJECT_CAST(_op))

static inline KafIntT kafUStr_isCompactASCII(KafObject* _op) { // 225
	return (KAFASCIIOBJECT_CAST(_op)->state.ascii and KAFUSTR_IS_COMPACT(_op));
}
#define KAFUSTR_IS_COMPACT_ASCII(_op) kafUStr_isCompactASCII(KAFOBJECT_CAST(_op))



enum KafUStrKind_ { // 230
	KafUStr_1Byte_Kind = 1,
	KafUStr_2Byte_Kind = 2,
	KafUStr_4Byte_Kind = 4
};



#define KAFUSTR_KIND(_op) KAF_RVALUE(KAFASCIIOBJECT_CAST(_op)->state.kind) // 243

static inline void* kafUStr_compactData(KafObject* _op) { // 246
	if (KAFUSTR_IS_ASCII(_op)) {
		return KAF_STATIC_CAST(void*, (KAFASCIIOBJECT_CAST(_op) + 1));
	}
	return KAF_STATIC_CAST(void*, (KAFCOMPACTUSTROBJECT_CAST(_op) + 1));
}

static inline void* kafUStr_NonCompactData(KafObject* op) { // 253
	void* data;
	data = KAFUSTROBJECT_CAST(op)->data.any;
	return data;
}


static inline void* kafUStr_data(KafObject* _op) { // 261
	if (KAFUSTR_IS_COMPACT(_op)) {
		return kafUStr_compactData(_op);
	}
	return kafUStr_NonCompactData(_op);
}
#define KAFUSTR_DATA(_op) kafUStr_data(KAFOBJECT_CAST(_op))


// 274
#define KAFUSTR_1BYTE_DATA(op) KAF_STATIC_CAST(KafUCS1*, KAFUSTR_DATA(op))
#define KAFUSTR_2BYTE_DATA(op) KAF_STATIC_CAST(KafUCS2*, KAFUSTR_DATA(op))
#define KAFUSTR_4BYTE_DATA(op) KAF_STATIC_CAST(KafUCS4*, KAFUSTR_DATA(op))



static inline KafSizeT kafUStr_getLength(KafObject* _op) { // 279
	return KAFASCIIOBJECT_CAST(_op)->length;
}
#define KAFUSTR_GET_LENGTH(_op) kafUStr_getLength(KAFOBJECT_CAST(_op))


static inline void kafUStr_write(int kind, void* data,
	KafSizeT index, KafUCS4 value) { // 289
	if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		KAF_STATIC_CAST(KafUCS1*, data)[index] = KAF_STATIC_CAST(KafUCS1, value);
	}
	else if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
		KAF_STATIC_CAST(KafUCS2*, data)[index] = KAF_STATIC_CAST(KafUCS2, value);
	}
	else {
		KAF_STATIC_CAST(KafUCS4*, data)[index] = value;
	}
}
#define KAFUSTR_WRITE(kind, data, index, value) \
    kafUStr_write(KAF_STATIC_CAST(int, kind), KAF_CAST(void*, data), (index), KAF_STATIC_CAST(KafUCS4, value))

static inline KafUCS4 kafUStr_read(KafIntT kind,
	const void* data, KafSizeT index) { // 313
	if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		return KAF_STATIC_CAST(const KafUCS1*, data)[index];
	}
	if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
		return KAF_STATIC_CAST(const KafUCS2*, data)[index];
	}
	return KAF_STATIC_CAST(const KafUCS4*, data)[index];
}
#define KAFUSTR_READ(kind, data, index) \
    kafUStr_read(KAF_STATIC_CAST(KafIntT, kind), KAF_STATIC_CAST(const void*, data), (index))


static inline KafUCS4 kafUStr_readChar(KafObject* _unicode, KafSizeT _index) { // 335
	KafIntT kind{};

	kind = KAFUSTR_KIND(_unicode);
	if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		return KAFUSTR_1BYTE_DATA(_unicode)[_index];
	}
	if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
		return KAFUSTR_2BYTE_DATA(_unicode)[_index];
	}
	return KAFUSTR_4BYTE_DATA(_unicode)[_index];
}
#define KAFUSTR_READ_CHAR(_unicode, _index) \
    kafUStr_readChar(KAFOBJECT_CAST(_unicode), (_index))


static inline KafUCS4 kafUStr_maxCharValue(KafObject* _op) { // 359
	KafIntT kind{};

	if (KAFUSTR_IS_ASCII(_op)) {
		return 0x7fU;
	}

	kind = KAFUSTR_KIND(_op);
	if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		return 0xffU;
	}
	if (kind == KafUStrKind_::KafUStr_2Byte_Kind) {
		return 0xffffU;
	}
	return 0x10ffffU;
}
#define KAFUSTR_MAX_CHAR_VALUE(_op) kafUStr_maxCharValue(KAFOBJECT_CAST(_op))



KAFAPI_FUNC(KafObject*) kafUStr_new(KafSizeT, KafUCS4); // 386



KAFAPI_FUNC(KafSizeT) kafUStr_copyCharacters(KafObject*, KafSizeT,
	KafObject*, KafSizeT, KafSizeT); // 416


KAFAPI_FUNC(KafSizeT) kafUStr_fill(KafObject*, KafSizeT, KafSizeT, KafUCS4); // 432

KAFAPI_FUNC(KafObject*) kafUStr_fromKindAndData(KafIntT, const void*, KafSizeT); // 441




typedef class KafUStrWriter KafUStrWriter; // 449

KAFAPI_FUNC(KafObject*) kafUStrWriter_finish(KafUStrWriter*); // 453

KAFAPI_FUNC(KafUStrWriter*) kafUStrWriter_create(KafSizeT); // 451
KAFAPI_FUNC(void) kafUStrWriter_discard(KafUStrWriter*); // 452

KAFAPI_FUNC(KafIntT) kafUStrWriter_writeStr(KafUStrWriter*, KafObject*); // 471

KAFAPI_FUNC(KafIntT) kafUStrWriter_writeRepr(KafUStrWriter*, KafObject*); // 474

KAFAPI_FUNC(KafIntT) kafUStrWriter_writeSubString(KafUStrWriter*, KafObject*, KafSizeT, KafSizeT); // 477



class KafUStrWriter { // 496
public:
	KafObject* buffer{};
	void* data{};
	KafIntT kind{};
	KafUCS4 maxChar{};
	KafSizeT size{};
	KafSizeT pos{};
	KafSizeT minLength{};
	KafUCS4 minChar{};
	unsigned char overAllocate{};
	unsigned char readOnly{};
};



KAFAPI_FUNC(void) _kafUStrWriter_init(KafUStrWriter*); // 523


// 530
#define KAFUSTRWRITER_PREPARE(_writer, _length, _maxChar)             \
    (((_maxChar) <= (_writer)->maxChar                                  \
      && (_length) <= (_writer)->size - (_writer)->pos)                  \
     ? 0                                                              \
     : (((_length) == 0)                                               \
        ? 0                                                           \
        : kafUStrWriter_prepareInternal((_writer), (_length), (_maxChar))))


KAFAPI_FUNC(KafIntT) kafUStrWriter_prepareInternal(KafUStrWriter*, KafSizeT, KafUCS4);



// 549
#define KAFUSTRWRITER_PREPAREKIND(_writer, _kind)                    \
    ((_kind) <= (_writer)->kind                                         \
     ? 0                                                              \
     : kafUStrWriter_prepareKindInternal((_writer), (_kind)))

KAFAPI_FUNC(KafIntT) kafUStrWriter_prepareKindInternal(KafUStrWriter*, KafIntT); // 557

KAFAPI_FUNC(KafIntT) kafUStrWriter_writeChar(KafUStrWriter*, KafUCS4); // 563

KAFAPI_FUNC(KafIntT) _kafUStrWriter_writeStr(KafUStrWriter*, KafObject*); // 570

KAFAPI_FUNC(KafIntT) _kafUStrWriter_writeSubString(KafUStrWriter*, KafObject*, KafSizeT, KafSizeT);

KAFAPI_FUNC(KafIntT) kafUStrWriter_writeASCIIString(KafUStrWriter*, const char*, KafSizeT); // 586
KAFAPI_FUNC(KafIntT) kafUStrWriter_writeString(KafUStrWriter*, const char*, KafSizeT); //* kaf

KAFAPI_FUNC(KafObject*) _kafUStrWriter_finish(KafUStrWriter*); // 602


KAFAPI_FUNC(void) _kafUStrWriter_dealloc(KafUStrWriter*); // 607


KAFAPI_FUNC(const char*) kafUStr_asUTF8(KafObject*); // 625



KAFAPI_FUNC(KafIntT) _kafUStr_isWhitespace(const KafUCS4); // 652



KAFAPI_FUNC(KafIntT) _kafUStr_toDecimalDigit(KafUCS4); // 672

KAFAPI_FUNC(KafIntT)_kafUStr_toDigit(KafUCS4); // 676

KAFAPI_FUNC(KafIntT) _kafUStr_isDecimalDigit(KafUCS4); // 684

KAFAPI_FUNC(KafIntT)_kafUStr_isDigit(KafUCS4); // 688

KAFAPI_FUNC(KafIntT)_kafUStr_isNumeric(KafUCS4); // 692

KAFAPI_FUNC(KafIntT) _kafUStr_isPrintable(KafUCS4); // 696


KAFAPI_FUNC(KafIntT)_kafUStr_isAlpha(KafUCS4); // 700

KAFAPI_DATA(const unsigned char) _kafASCIIWhitespace_[]; // 705


static inline int kafUStr_isSpace(KafUCS4 ch) { // 711
	if (ch < 128) {
		return _kafASCIIWhitespace_[ch];
	}
	return _kafUStr_isWhitespace(ch);
}

#define KAF_USTR_ISPRINTABLE(_ch) _kafUStr_isPrintable(_ch) // 730
#define KAF_USTR_TODECIMAL(_ch) _kafUStr_toDecimalDigit(_ch) // 732


#define KAF_USTR_ISDECIMAL(_ch) _kafUStr_isDecimalDigit(_ch) // 727
#define KAF_USTR_ISDIGIT(_ch) _kafUStr_isDigit(_ch) // 728
#define KAF_USTR_ISNUMERIC(_ch) _kafUStr_isNumeric(_ch) // 729

#define KAF_USTR_ISALPHA(_ch) _kafUStr_isAlpha(_ch) // 736


static inline KafIntT kafUStr_isalnum(KafUCS4 _ch) { // 738
	return (KAF_USTR_ISALPHA(_ch)
		or KAF_USTR_ISDECIMAL(_ch)
		or KAF_USTR_ISDIGIT(_ch)
		or KAF_USTR_ISNUMERIC(_ch));
}
