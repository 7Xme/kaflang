#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_Codecs.h"
#include "KafCore_Interpreter.h"
#include "KafCore_Long.h"
#include "KafCore_Object.h"
#include "KafCore_Errors.h"
#include "KafCore_State.h"

#include "_IOModule.h"









typedef class NLDecoderObject NLDecoderObject;
typedef class TextIO TextIO;


#include "clinic/TextIO.cpp.h" // 33









static KafObject* _io_TextIOBase_errorsGetImpl(KafObject* _self) { // 177
	return KAF_NONE;
}



static KafMethodDef _textIOBaseMethods_[] = { // 185
	{nullptr, nullptr}
};

static KafGetSetDef _textIOBaseGetSet_[] = { // 193
	_IO__TEXTIOBASE_ERRORS_GETSETDEF
	{nullptr}
};


static KafTypeSlot _textIOBaseSlots_[] = { // 200
	{KAF_TP_METHODS, _textIOBaseMethods_},
	{KAF_TP_GETSET, _textIOBaseGetSet_},
	{0, nullptr},
};


KafTypeSpec _textIOBaseSpec_ = { // 208
	.name = "تبادل.قاعدة_نص",
	.flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE |
			  KAF_TPFLAGS_IMMUTABLETYPE),
	.slots = _textIOBaseSlots_,
};


class NLDecoderObject { // 217
public:
	KAFOBJECT_HEAD;
	KafObject* decoder{};
	KafObject* errors{};
	KafUIntT pendingcr : 1;
	KafUIntT translate : 1;
	KafUIntT seennl : 3;
};



static KafIntT _ioIncrementalNewlineDecoder___init__Impl(NLDecoderObject* _self,
	KafObject* _decoder, KafIntT _translate, KafObject* _errors) { // 242

	if (_errors == nullptr) {
		_errors = &KAF_ID(strict);
	}
	else {
		_errors = KAF_NEWREF(_errors);
	}

	KAF_XSETREF(_self->errors, _errors);
	KAF_XSETREF(_self->decoder, KAF_NEWREF(_decoder));
	_self->translate = _translate ? 1 : 0;
	_self->seennl = 0;
	_self->pendingcr = 0;

	return 0;
}


static KafIntT check_decoded(KafObject* _decoded) { // 293
	if (_decoded == nullptr)
		return -1;
	if (!KAFUSTR_CHECK(_decoded)) {
		kafErr_format(_kafExcTypeError_,
			"decoder should return a string result, not '%.200s'",
			KAF_TYPE(_decoded)->name);
		KAF_DECREF(_decoded);
		return -1;
	}
	return 0;
}


#define CHECK_INITIALIZED_DECODER(self) \
    if (self->errors == nullptr) { \
        kafErr_setString(_kafExcValueError_, \
                        "IncrementalNewlineDecoder.__init__() not called"); \
        return nullptr; \
    }

#define SEEN_CR   1
#define SEEN_LF   2
#define SEEN_CRLF 4
#define SEEN_ALL (SEEN_CR | SEEN_LF | SEEN_CRLF)

KafObject* _kafIncrementalNewlineDecoder_decode(KafObject* _mySelf,
	KafObject* _input, KafIntT _final) { // 320
	KafObject* output{};
	KafSizeT outputLen{};
	NLDecoderObject* self = (NLDecoderObject*)_mySelf;

	//* kaf //* todo
	KafBuffer* data = (KafBuffer*)kafMem_dataAlloc(sizeof(KafBuffer));
	KafSizeT consumed = data->len;
	if (kafObject_getBuffer(_input, data, KAFBUF_SIMPLE) != 0) {
		return nullptr;
	}
	output = kafUStr_decodeUTF8Stateful((const char*)data->buf, data->len,
		nullptr, _final ? nullptr : &consumed);
	//* kaf

	//CHECK_INITIALIZED_DECODER(self);

	/* decode input (with the eventual \r from a previous pass) */
	//if (self->decoder != KAF_NONE) {
	//	output = kafObject_callMethodObjArgs(self->decoder,
	//		&KAF_ID(Decode), _input, _final ? KAF_TRUE : KAF_FALSE, nullptr);
	//}
	//else {
		//output = KAF_NEWREF(_input);
	//}

	if (check_decoded(output) < 0)
		return nullptr;

	outputLen = KAFUSTR_GET_LENGTH(output);
	//if (self->pendingcr and (_final or outputLen > 0)) {
	//	KafIntT kind{};
	//	KafObject* modified{};
	//	char* out{};

	//	modified = kafUStr_new(outputLen + 1,
	//		KAFUSTR_MAX_CHAR_VALUE(output));
	//	if (modified == nullptr)
	//		goto error;
	//	kind = KAFUSTR_KIND(modified);
	//	out = (char*)KAFUSTR_DATA(modified);
	//	KAFUSTR_WRITE(kind, out, 0, '\r');
	//	memcpy(out + kind, KAFUSTR_DATA(output), kind * outputLen);
	//	KAF_SETREF(output, modified); /* output remains ready */
	//	self->pendingcr = 0;
	//	outputLen++;
	//}

	if (!_final) {
		if (outputLen > 0
			and KAFUSTR_READ_CHAR(output, outputLen - 1) == '\r') {
			KafObject* modified = kafUStr_subString(output, 0, outputLen - 1);
			if (modified == nullptr)
				goto error;
			KAF_SETREF(output, modified);
			self->pendingcr = 1;
		}
	}

	{
		const void* inStr{};
		KafSizeT len{};
		KafIntT seennl = self->seennl;
		KafIntT onlyIf = 0;
		KafIntT kind{};

		inStr = KAFUSTR_DATA(output);
		len = KAFUSTR_GET_LENGTH(output);
		kind = KAFUSTR_KIND(output);

		if (len == 0)
			return output;
		if (seennl == SEEN_LF or seennl == 0) {
			onlyIf = (memchr(inStr, '\r', kind * len) == nullptr);
		}

		if (onlyIf) {
			if (seennl == 0 and
				memchr(inStr, '\n', kind * len) != nullptr) {
				if (kind == KafUStr_1Byte_Kind)
					seennl |= SEEN_LF;
				else {
					KafSizeT i = 0;
					for (;;) {
						KafUCS4 c;
						while (KAFUSTR_READ(kind, inStr, i) > '\n')
							i++;
						c = KAFUSTR_READ(kind, inStr, i++);
						if (c == '\n') {
							seennl |= SEEN_LF;
							break;
						}
						if (i >= len)
							break;
					}
				}
			}
			/* Finished: we have scanned for newlines, and none of them
			   need translating */
		}
		else if (!self->translate) {
			KafSizeT i = 0;
			/* We have already seen all newline types, no need to scan again */
			if (seennl == SEEN_ALL)
				goto endScan;
			for (;;) {
				KafUCS4 c;
				/* Fast loop for non-control characters */
				while (KAFUSTR_READ(kind, inStr, i) > '\r')
					i++;
				c = KAFUSTR_READ(kind, inStr, i++);
				if (c == '\n')
					seennl |= SEEN_LF;
				else if (c == '\r') {
					if (KAFUSTR_READ(kind, inStr, i) == '\n') {
						seennl |= SEEN_CRLF;
						i++;
					}
					else
						seennl |= SEEN_CR;
				}
				if (i >= len)
					break;
				if (seennl == SEEN_ALL)
					break;
			}
endScan:
			;
		}
		else {
			void* translated{};
			KafIntT kind = KAFUSTR_KIND(output);
			const void* inStr = KAFUSTR_DATA(output);
			KafSizeT in{}, out{};

			translated = kafMem_dataAlloc(kind * len);
			if (translated == nullptr) {
				//kafErr_noMemory();
				goto error;
			}
			in = out = 0;
			for (;;) {
				KafUCS4 c;
				/* Fast loop for non-control characters */
				while ((c = KAFUSTR_READ(kind, inStr, in++)) > '\r')
					KAFUSTR_WRITE(kind, translated, out++, c);
				if (c == '\n') {
					KAFUSTR_WRITE(kind, translated, out++, c);
					seennl |= SEEN_LF;
					continue;
				}
				if (c == '\r') {
					if (KAFUSTR_READ(kind, inStr, in) == '\n') {
						in++;
						seennl |= SEEN_CRLF;
					}
					else
						seennl |= SEEN_CR;
					KAFUSTR_WRITE(kind, translated, out++, '\n');
					continue;
				}
				if (in > len)
					break;
				KAFUSTR_WRITE(kind, translated, out++, c);
			}
			KAF_DECREF(output);
			output = kafUStr_fromKindAndData(kind, translated, out);
			kafMem_dataFree(translated);
			if (!output)
				return nullptr;
		}
		self->seennl |= seennl;
	}

	return output;

error:
	KAF_DECREF(output);
	return nullptr;
}

static KafObject* _io_incrementalNewlineDecoderDecodeImpl(NLDecoderObject* _self,
	KafObject* _input, KafIntT _final) { // 521
	return _kafIncrementalNewlineDecoder_decode((KafObject*)_self, _input, _final);
}



static KafObject* _ioIncrementalNewlineDecoder_resetImpl(NLDecoderObject* _self) { // 613
	CHECK_INITIALIZED_DECODER(_self);

	_self->seennl = 0;
	_self->pendingcr = 0;
	if (_self->decoder != KAF_NONE)
		return kafObject_callMethodNoArgs(_self->decoder, &KAF_ID(Reset));
	else
		return KAF_NONE;
}


/* TextIOWrapper */

typedef KafObject* (*EncodeFuncT)(KafObject*, KafObject*); // 655

class TextIO { // 658
public:
	KAFOBJECT_HEAD{};
	KafIntT ok{}; /* initialized? */
	KafIntT detached{};
	KafSizeT chunkSize{};
	KafObject* buffer{};
	KafObject* encoding{};
	KafObject* encoder{};
	KafObject* decoder{};
	KafObject* readnl{};
	KafObject* errors{};
	const char* writenl; /* ASCII-encoded; nullptr stands for \n */
	char lineBuffering;
	char writeThrough;
	char readuniversal;
	char readtranslate;
	char writetranslate;
	char seekable;
	char hasRead1;
	char telling;
	char finalizing;
	EncodeFuncT encodeFunc{};
	char encodingStartOfStream{};
	KafObject* decodedChars{};
	KafSizeT decodedCharsUsed{};
	KafObject* pendingBytes{};
	KafSizeT pendingBytesCount{};
	KafObject* snapshot{};
	double b2cratIO{};

	KafObject* raw{};

	KafObject* weakRefList{};
	KafObject* dict{};

	KafIOState* state{};
};

static void textIOWrapper_setDecodedChars(TextIO*, KafObject*); // 720


static KafObject* utf8_encode(TextIO* self, KafObject* text) { // 789
	return _kafUStr_asUTF8String(text, kafUStr_asUTF8(self->errors));
}


static inline KafIntT is_asciiCompatEncoding(EncodeFuncT _f) { // 802
	return /*_f == (EncodeFuncT)ascii_encode
		or _f == (EncodeFuncT)latin1_encode
		or*/ _f == (EncodeFuncT)utf8_encode;
}

class EncodeFunCentry { // 812
public:
	const char* name{};
	EncodeFuncT encodeFunc{};
};

static const EncodeFunCentry encodefuncs[] = { // 817
	//{"ascii",       (EncodeFuncT)ascii_encode},
	//{"iso8859-1",   (EncodeFuncT)latin1_encode},
	{"utf-8",       (EncodeFuncT)utf8_encode},
	//{"utf-16-be",   (EncodeFuncT)utf16be_encode},
	//{"utf-16-le",   (EncodeFuncT)utf16le_encode},
	//{"utf-16",      (EncodeFuncT)utf16_encode},
	//{"utf-32-be",   (EncodeFuncT)utf32be_encode},
	//{"utf-32-le",   (EncodeFuncT)utf32le_encode},
	//{"utf-32",      (EncodeFuncT)utf32_encode},
	{nullptr, nullptr}
};



static KafIntT validate_newline(const char* newline) { // 830
	if (newline and newline[0] != '\0'
		and !(newline[0] == '\n' && newline[1] == '\0')
		and !(newline[0] == '\r' && newline[1] == '\0')
		and !(newline[0] == '\r' && newline[1] == '\n' && newline[2] == '\0')) {
		//kafErr_format(_kafExcValueError_,
		//	"illegal newline value: %s", newline);
		return -1;
	}
	return 0;
}


static KafIntT set_newline(TextIO* self, const char* newline) { // 844
	KafObject* old = self->readnl;
	if (newline == nullptr) {
		self->readnl = nullptr;
	}
	else {
		self->readnl = kafUStr_fromString(newline);
		if (self->readnl == nullptr) {
			self->readnl = old;
			return -1;
		}
	}
	self->readuniversal = (newline == nullptr or newline[0] == '\0');
	self->readtranslate = (newline == nullptr);
	self->writetranslate = (newline == nullptr or newline[0] != '\0');
	if (!self->readuniversal && self->readnl != nullptr) {
		// validate_newline() accepts only ASCII newlines.
		self->writenl = (const char*)KAFUSTR_1BYTE_DATA(self->readnl);
		if (strcmp(self->writenl, "\n") == 0) {
			self->writenl = nullptr;
		}
	}
	else {
	#ifdef _WINDOWS
		self->writenl = "\r\n";
	#else
		self->writenl = nullptr;
	#endif
	}
	KAF_XDECREF(old);
	return 0;
}


static KafIntT _textIOWrapper_setDecoder(TextIO* _self, KafObject* _codecInfo,
	const char* _errors) { // 880
	KafObject* res{};
	KafIntT r{};

	res = kafObject_callMethodNoArgs(_self->buffer, &KAF_ID(Readable));
	if (res == nullptr)
		return -1;

	r = kafObject_isTrue(res);
	KAF_DECREF(res);
	if (r == -1)
		return -1;

	if (r != 1)
		return 0;

	KAF_CLEAR(_self->decoder);
	//_self->decoder = _kafCodecInfo_getIncrementalDecoder(_codecInfo, _errors);
	//if (_self->decoder == nullptr)
	//	return -1;

	//if (_self->readuniversal) {
	//	KafIOState* state = _self->state;
	//	KafObject* incrementalDecoder = kafObject_callFunctionObjArgs(
	//		(KafObject*)state->kafIncrementalNewlineDecoderType,
	//		_self->decoder, _self->readtranslate ? KAF_TRUE : KAF_FALSE, nullptr);
	//	if (incrementalDecoder == nullptr)
	//		return -1;
	//	KAF_XSETREF(_self->decoder, incrementalDecoder);
	//}

	return 0;
}


static KafObject* _textIOWrapper_decode(KafIOState* state,
	KafObject* decoder, KafObject* bytes, KafIntT eof) { // 917
	KafObject* chars{};

	//if (KAF_IS_TYPE(decoder, state->kafIncrementalNewlineDecoderType))
	decoder = (KafObject*)state->kafIncrementalNewlineDecoderType; //* delete //* kaf //* review //* todo
	chars = _kafIncrementalNewlineDecoder_decode(decoder, bytes, eof);
	//else
	//	chars = kafObject_callMethodObjArgs(decoder, &KAF_ID(Decode), bytes,
	//		eof ? KAF_TRUE : KAF_FALSE, nullptr);

	if (check_decoded(chars) < 0)
		// check_decoded already decreases refcount
		return nullptr;

	return chars;
}

static KafIntT _textIOWrapper_setEncoder(TextIO* self, KafObject* codec_info,
	const char* errors) { // 936
	KafObject* res{};
	KafIntT r{};

	res = kafObject_callMethodNoArgs(self->buffer, &KAF_ID(Writable));
	if (res == nullptr)
		return -1;

	r = kafObject_isTrue(res);
	KAF_DECREF(res);
	if (r == -1)
		return -1;

	if (r != 1)
		return 0;

	KAF_CLEAR(self->encoder);
	self->encodeFunc = nullptr;
	//self->encoder = _kafCodecInfo_getIncrementalEncoder(codec_info, errors);
	//if (self->encoder == nullptr)
	//	return -1;

	/* Get the normalized named of the codec */
	//if (kafObject_getOptionalAttr(codec_info, &KAF_STR(Name), &res) < 0) {
	//	return -1;
	//}
	//if (res != nullptr and KAFUSTR_CHECK(res)) {
	//	const EncodeFunCentry* e = encodefuncs;
	//	while (e->name != nullptr) {
	//		if (_kafUStr_equalToASCIIString(res, e->name)) {
	//			self->encodeFunc = e->encodeFunc;
	//			break;
	//		}
	//		e++;
	//	}
	//}

	//* kaf //* todo
	const EncodeFunCentry* e = encodefuncs;
	while (e->name != nullptr) {
		self->encodeFunc = e->encodeFunc;
		e++;
	}
	//* kaf

	KAF_XDECREF(res);

	return 0;
}

static KafIntT _ioTextIOWrapper___init__Impl(TextIO* _self, KafObject* _buffer,
	const char* _encoding, KafObject* _errors,
	const char* _newLine, KafIntT _lineBuffering,
	KafIntT _writeThrough) { // 1088
	KafObject* raw{}, * codecInfo = nullptr;
	KafObject* res{};
	KafIntT r{};

	_self->ok = 0;
	_self->detached = 0;

	if (_encoding == nullptr) {
		KafInterpreter* interp = _kafInterpreter_get();
		//if (_kafInterpreterState_getConfig(interp)->warnDefaultEncoding) {
		//	//if (kafErr_warnEx(_kafExcEncodingWarning_,
		//		//"'encoding' argument not specified", 1)) {
		//		//return -1;
		//	//}
		//}
	}
	if (_errors == KAF_NONE) {
		_errors = &KAF_ID(strict);
	}
	else if (!KAFUSTR_CHECK(_errors)) {
		//kafErr_format(
			//_kafExcTypeError_,
			//"TextIOWrapper() argument 'errors' must be str or None, not %.50s",
			//KAF_TYPE(errors)->name);
		return -1;
	}
	//else if (io_checkErrors(_errors)) {
	//	return -1;
	//}
	const char* errorsStr = _kafUStr_asUTF8NoNUL(_errors);
	if (errorsStr == nullptr) {
		return -1;
	}
	if (validate_newline(_newLine) < 0) {
		return -1;
	}

	KAF_CLEAR(_self->buffer);
	KAF_CLEAR(_self->encoding);
	KAF_CLEAR(_self->encoder);
	KAF_CLEAR(_self->decoder);
	KAF_CLEAR(_self->readnl);
	KAF_CLEAR(_self->decodedChars);
	KAF_CLEAR(_self->pendingBytes);
	KAF_CLEAR(_self->snapshot);
	KAF_CLEAR(_self->errors);
	KAF_CLEAR(_self->raw);
	_self->decodedCharsUsed = 0;
	_self->pendingBytesCount = 0;
	_self->encodeFunc = nullptr;
	_self->b2cratIO = 0.0;

	if (_encoding == nullptr and _kafRuntime_.preConfig.utf8Mode) {
		_self->encoding = &KAF_STR(utf_8);
	}
	else if (_encoding == nullptr or (strcmp(_encoding, "locale") == 0)) {
		_self->encoding = _kaf_getLocaleEncodingObject();
		if (_self->encoding == nullptr) {
			goto error;
		}
	}

	if (_self->encoding != nullptr) {
		_encoding = kafUStr_asUTF8(_self->encoding);
		if (_encoding == nullptr)
			goto error;
	}
	else if (_encoding != nullptr) {
		_self->encoding = kafUStr_fromString(_encoding);
		if (_self->encoding == nullptr)
			goto error;
	}
	else {
		kafErr_setString(_kafExcOSError_,
			"لم يستطع تحديد ترميز إفتراضي");
		goto error;
	}

	//codecInfo = _kafCodec_lookupTextEncoding(_encoding, "codecs.open()");
	//if (codecInfo == nullptr) {
	//	KAF_CLEAR(_self->encoding);
	//	goto error;
	//}

	_self->errors = KAF_NEWREF(_errors);
	_self->chunkSize = 8192;
	_self->lineBuffering = _lineBuffering;
	_self->writeThrough = _writeThrough;
	if (set_newline(_self, _newLine) < 0) {
		goto error;
	}

	_self->buffer = KAF_NEWREF(_buffer);

	KafIOState* state; state = findIOState_byDef(KAF_TYPE(_self));
	_self->state = state;
	if (_textIOWrapper_setDecoder(_self, codecInfo, errorsStr) != 0)
		goto error;

	if (_textIOWrapper_setEncoder(_self, codecInfo, errorsStr) != 0)
		goto error;

	KAF_CLEAR(codecInfo);

	if (KAF_IS_TYPE(_buffer, state->kafBufferedReaderType) or
		KAF_IS_TYPE(_buffer, state->kafBufferedWriterType) or
		KAF_IS_TYPE(_buffer, state->kafBufferedRandomType)) {
		if (kafObject_getOptionalAttr(_buffer, &KAF_STR(Raw), &raw) < 0)
			goto error;
		if (raw != nullptr) {
			if (KAF_IS_TYPE(raw, state->kafFileIOType))
				_self->raw = raw;
			else
				KAF_DECREF(raw);
		}
	}

	res = kafObject_callMethodNoArgs(_buffer, &KAF_ID(Seekable));
	if (res == nullptr)
		goto error;
	r = kafObject_isTrue(res);
	KAF_DECREF(res);
	if (r < 0)
		goto error;
	_self->seekable = _self->telling = r;

	r = kafObject_hasAttrWithError(_buffer, &KAF_ID(Read1));
	if (r < 0) {
		goto error;
	}
	_self->hasRead1 = r;

	_self->encodingStartOfStream = 0;
	//if (_textIOWrapper_fixEncoderState(_self) < 0) {
	//	goto error;
	//}

	_self->ok = 1;
	return 0;

error:
	KAF_XDECREF(codecInfo);
	return -1;
}







static KafIntT textIOWrapper_traverse(TextIO* self, VisitProc visit, void* arg) { // 1470
	KAF_VISIT(KAF_TYPE(self));
	KAF_VISIT(self->buffer);
	KAF_VISIT(self->encoding);
	KAF_VISIT(self->encoder);
	KAF_VISIT(self->decoder);
	KAF_VISIT(self->readnl);
	KAF_VISIT(self->decodedChars);
	KAF_VISIT(self->pendingBytes);
	KAF_VISIT(self->snapshot);
	KAF_VISIT(self->errors);
	KAF_VISIT(self->raw);

	KAF_VISIT(self->dict);
	return 0;
}

static KafObject* _ioTextIOWrapper_closedGetImpl(TextIO*); // 1489

#define CHECK_CLOSED(self) \
    do { \
        KafIntT r{}; \
        KafObject *_res; \
        if (KAF_IS_TYPE(self, self->state->kafTextIOWrapperType)) { \
            if (self->raw != nullptr) \
                r = _kafFileIO_closed(self->raw); \
            else { \
                _res = _ioTextIOWrapper_closedGetImpl(self); \
                if (_res == nullptr) \
                    return nullptr; \
                r = kafObject_isTrue(_res); \
                KAF_DECREF(_res); \
                if (r < 0) \
                    return nullptr; \
            } \
            if (r > 0) { \
                kafErr_setString(_kafExcValueError_, \
                                "عملية تبادل على ملف مغلق"); \
                return nullptr; \
            } \
        } \
        else if (_kafIOBase_checkClosed((KafObject *)self, KAF_TRUE) == nullptr) \
            return nullptr; \
    } while (0)

// 1519
#define CHECK_INITIALIZED(_self) \
    if (_self->ok <= 0) { \
        kafErr_setString(_kafExcValueError_, \
            "I/O operation on uninitialized object"); \
        return nullptr; \
    }

// 1526
#define CHECK_ATTACHED(_self) \
    CHECK_INITIALIZED(_self); \
    if (self->detached) { \
        kafErr_setString(_kafExcValueError_, \
             "underlying buffer has been detached"); \
        return nullptr; \
    }


static KafIntT _textIOWrapper_writeFlush(TextIO* self) { // 1568
	if (self->pendingBytes == nullptr)
		return 0;

	KafObject* pending = self->pendingBytes;
	KafObject* b{};

	if (KAFBYTES_CHECK(pending)) {
		b = KAF_NEWREF(pending);
	}
	else if (KAFUSTR_CHECK(pending)) {
		b = kafBytes_fromStringAndSize(
			(const char*)KAFUSTR_DATA(pending), KAFUSTR_GET_LENGTH(pending));
		if (b == nullptr) {
			return -1;
		}
	}
	else {
		b = kafBytes_fromStringAndSize(nullptr, self->pendingBytesCount);
		if (b == nullptr) {
			return -1;
		}

		char* buf = kafBytes_asString(b);
		KafSizeT pos = 0;

		for (KafSizeT i = 0; i < KAFLIST_GET_SIZE(pending); i++) {
			KafObject* obj = KAFLIST_GET_ITEM(pending, i);
			char* src{};
			KafSizeT len{};
			if (KAFUSTR_CHECK(obj)) {
				src = (char*)KAFUSTR_DATA(obj);
				len = KAFUSTR_GET_LENGTH(obj);
			}
			else {
				if (kafBytes_asStringAndSize(obj, &src, &len) < 0) {
					KAF_DECREF(b);
					return -1;
				}
			}
			memcpy(buf + pos, src, len);
			pos += len;
		}
	}

	self->pendingBytesCount = 0;
	self->pendingBytes = nullptr;
	KAF_DECREF(pending);

	KafObject* ret{};
	do {
		ret = kafObject_callMethodOneArg(self->buffer, &KAF_STR(Write), b);
	}
	while (ret == nullptr and _kafIO_trapEintr());
	KAF_DECREF(b);
	if (ret == nullptr)
		return -1;
	KAF_DECREF(ret);
	return 0;
}



static KafObject* _ioTextIOWrapper_writeImpl(TextIO* self, KafObject* text) { // 1645
	KafObject* ret{};
	KafObject* b{};
	KafSizeT textlen{};
	KafIntT haslf = 0;
	KafIntT needflush = 0, text_needflush = 0;

	CHECK_ATTACHED(self);
	CHECK_CLOSED(self);

	if (self->encoder == nullptr) {
		//return _unsupported(self->state, "not writable");
	}

	KAF_INCREF(text);

	textlen = KAFUSTR_GET_LENGTH(text);

	if ((self->writetranslate and self->writenl != nullptr) or self->lineBuffering)
		if (kafUStr_findChar(text, '\n', 0, KAFUSTR_GET_LENGTH(text), 1) != -1)
			haslf = 1;

	if (haslf and self->writetranslate and self->writenl != nullptr) {
		KafObject* newtext = _kafObject_callMethod(text, &KAF_STR(Replace),
			"ss", "\n", self->writenl);
		KAF_DECREF(text);
		if (newtext == nullptr)
			return nullptr;
		text = newtext;
	}

	if (self->writeThrough)
		text_needflush = 1;
	if (self->lineBuffering and
		(haslf or
			kafUStr_findChar(text, '\r', 0, KAFUSTR_GET_LENGTH(text), 1) != -1))
		needflush = 1;

	/* XXX What if we were just reading? */
	if (self->encodeFunc != nullptr) {
		if (KAFUSTR_IS_ASCII(text) and
			KAFUSTR_GET_LENGTH(text) <= self->chunkSize and
			is_asciiCompatEncoding(self->encodeFunc)) {
			b = KAF_NEWREF(text);
		}
		else {
			b = (*self->encodeFunc)((KafObject*)self, text);
		}
		self->encodingStartOfStream = 0;
	}
	else {
		b = kafObject_callMethodOneArg(self->encoder, &KAF_ID(Encode), text);
	}

	KAF_DECREF(text);
	if (b == nullptr)
		return nullptr;
	if (b != text and !KAFBYTES_CHECK(b)) {
		kafErr_format(_kafExcTypeError_,
			"encoder should return a bytes object, not '%.200s'",
			KAF_TYPE(b)->name);
		KAF_DECREF(b);
		return nullptr;
	}

	KafSizeT bytes_len{};
	if (b == text) {
		bytes_len = KAFUSTR_GET_LENGTH(b);
	}
	else {
		bytes_len = KAFBYTES_GET_SIZE(b);
	}

	if (bytes_len >= self->chunkSize) {
		while (self->pendingBytes != nullptr) {
			if (_textIOWrapper_writeFlush(self) < 0) {
				KAF_DECREF(b);
				return nullptr;
			}
		}
	}

	if (self->pendingBytes == nullptr) {
		self->pendingBytes = b;
	}
	else if (!KAFLIST_CHECKEXACT(self->pendingBytes)) {
		KafObject* list = kafList_new(2);
		if (list == nullptr) {
			KAF_DECREF(b);
			return nullptr;
		}
		KAFLIST_SET_ITEM(list, 0, self->pendingBytes);
		KAFLIST_SET_ITEM(list, 1, b);
		self->pendingBytes = list;
	}
	else {
		if (kafList_append(self->pendingBytes, b) < 0) {
			KAF_DECREF(b);
			return nullptr;
		}
		KAF_DECREF(b);
	}

	self->pendingBytesCount += bytes_len;
	if (self->pendingBytesCount >= self->chunkSize or needflush or
		text_needflush) {
		if (_textIOWrapper_writeFlush(self) < 0)
			return nullptr;
	}

	if (needflush) {
		if (_kafFile_flush(self->buffer) < 0) {
			return nullptr;
		}
	}

	if (self->snapshot != nullptr) {
		textIOWrapper_setDecodedChars(self, nullptr);
		KAF_CLEAR(self->snapshot);
	}

	if (self->decoder) {
		ret = kafObject_callMethodNoArgs(self->decoder, &KAF_ID(Reset));
		if (ret == nullptr)
			return nullptr;
		KAF_DECREF(ret);
	}

	return kafLong_fromSizeT(textlen);
}




static void textIOWrapper_setDecodedChars(TextIO* _self, KafObject* _chars) { // 1795
	KAF_XSETREF(_self->decodedChars, _chars);
	_self->decodedCharsUsed = 0;
}

static KafObject* textIOWrapper_getDecodedChars(TextIO* _self, KafSizeT _n) { // 1802
	KafObject* chars{};
	KafSizeT avail{};

	if (_self->decodedChars == nullptr)
		return kaf_getConstant(KAF_CONSTANT_EMPTY_STR);

	/* decodedChars is guaranteed to be "ready". */
	avail = (KAFUSTR_GET_LENGTH(_self->decodedChars)
		- _self->decodedCharsUsed);

	if (_n < 0 or _n > avail)
		_n = avail;

	if (_self->decodedCharsUsed > 0 or _n < avail) {
		chars = kafUStr_subString(_self->decodedChars,
			_self->decodedCharsUsed,
			_self->decodedCharsUsed + _n);
		if (chars == nullptr)
			return nullptr;
	}
	else {
		chars = KAF_NEWREF(_self->decodedChars);
	}

	_self->decodedCharsUsed += _n;
	return chars;
}

static KafIntT textIOWrapper_readChunk(TextIO* self, KafSizeT size_hint) { // 1837
	KafObject* decBuffer = nullptr;
	KafObject* decFlags = nullptr;
	KafObject* inputChunk = nullptr;
	KafBuffer inputChunkBuf{};
	KafObject* decodedChars{}, * chunkSize{};
	KafSizeT nbytes{}, nchars{};
	KafIntT eof{};

	//if (self->decoder == nullptr) {
	//	_unsupported(self->state, "not readable");
	//	return -1;
	//}

	if (self->telling) {
		//KafObject* state = kafObject_callMethodNoArgs(self->decoder,
		//	&KAF_ID(GetState));
		//if (state == nullptr)
		//	return -1;
		//if (!KAFTUPLE_CHECK(state)) {
		//	kafErr_setString(_kafExcTypeError_,
		//		"illegal decoder state");
		//	KAF_DECREF(state);
		//	return -1;
		//}
		//if (!kafArg_parseTuple(state,
		//	"OO;illegal decoder state", &decBuffer, &decFlags))
		//{
		//	KAF_DECREF(state);
		//	return -1;
		//}

		//if (!KAFBYTES_CHECK(decBuffer)) {
		//	kafErr_format(_kafExcTypeError_,
		//		"illegal decoder state: the first item should be a "
		//		"bytes object, not '%.200s'",
		//		KAF_TYPE(decBuffer)->name);
		//	KAF_DECREF(state);
		//	return -1;
		//}
		//KAF_INCREF(decBuffer);
		//KAF_INCREF(decFlags);
		//KAF_DECREF(state);
	}

	/* Read a chunk, decode it, and put the result in self._decoded_chars. */
	if (size_hint > 0) {
		size_hint = (KafSizeT)(KAF_MAX(self->b2cratIO, 1.0) * size_hint);
	}
	chunkSize = kafLong_fromSizeT(KAF_MAX(self->chunkSize, size_hint));
	if (chunkSize == nullptr)
		goto fail;

	inputChunk = kafObject_callMethodOneArg(self->buffer,
		(self->hasRead1 ? &KAF_ID(Read1) : &KAF_ID(Read)),
		chunkSize);
	KAF_DECREF(chunkSize);
	if (inputChunk == nullptr)
		goto fail;

	if (kafObject_getBuffer(inputChunk, &inputChunkBuf, 0) != 0) {
		kafErr_format(_kafExcTypeError_,
			"underlying %s() should have returned a bytes-like object, "
			"not '%.200s'", (self->hasRead1 ? "read1" : "read"),
			KAF_TYPE(inputChunk)->name);
		goto fail;
	}

	nbytes = inputChunkBuf.len;
	eof = (nbytes == 0);

	decodedChars = _textIOWrapper_decode(self->state, self->decoder,
		inputChunk, eof);
	kafBuffer_release(&inputChunkBuf);
	if (decodedChars == nullptr)
		goto fail;

	textIOWrapper_setDecodedChars(self, decodedChars);
	nchars = KAFUSTR_GET_LENGTH(decodedChars);
	if (nchars > 0)
		self->b2cratIO = (double)nbytes / nchars;
	else
		self->b2cratIO = 0.0;
	if (nchars > 0)
		eof = 0;

	//if (self->telling) {
	//	KafObject* next_input = decBuffer;
	//	kafBytes_concat(&next_input, inputChunk);
	//	decBuffer = nullptr;
	//	if (next_input == nullptr) {
	//		goto fail;
	//	}
	//	KafObject* snapshot = kaf_buildValue("NN", decFlags, next_input);
	//	if (snapshot == nullptr) {
	//		decFlags = nullptr;
	//		goto fail;
	//	}
	//	KAF_XSETREF(self->snapshot, snapshot);
	//}
	KAF_DECREF(inputChunk);

	return (eof == 0);

fail:
	KAF_XDECREF(decBuffer);
	KAF_XDECREF(decFlags);
	KAF_XDECREF(inputChunk);
	return -1;
}

static KafObject* _ioTextIOWrapper_readImpl(TextIO* self, KafSizeT n) { // 1972
	KafObject* result = nullptr, * chunks = nullptr;

	CHECK_ATTACHED(self);
	CHECK_CLOSED(self);

	if (self->decoder == nullptr) {
		//return _unsupported(self->state, "not readable");
	}

	if (_textIOWrapper_writeFlush(self) < 0)
		return nullptr;

	if (n < 0) {
		/* Read everything */
		KafObject* bytes = kafObject_callMethodNoArgs(self->buffer, &KAF_STR(Read));
		KafObject* decoded;
		if (bytes == nullptr)
			goto fail;

		KafIOState* state = self->state;
		//if (KAF_IS_TYPE(self->decoder, state->kafIncrementalNewlineDecoderType))
		self->decoder = (KafObject*)state->kafIncrementalNewlineDecoderType; //* kaf //* delete
		decoded = _kafIncrementalNewlineDecoder_decode(self->decoder,
			bytes, 1);
		//else
		//	decoded = kafObject_callMethodObjArgs(
		//		self->decoder, &KAF_ID(Decode), bytes, KAF_TRUE, nullptr);
		KAF_DECREF(bytes);
		if (check_decoded(decoded) < 0)
			goto fail;

		result = textIOWrapper_getDecodedChars(self, -1);

		if (result == nullptr) {
			KAF_DECREF(decoded);
			return nullptr;
		}

		kafUStr_appendAndDel(&result, decoded);
		if (result == nullptr)
			goto fail;

		if (self->snapshot != nullptr) {
			textIOWrapper_setDecodedChars(self, nullptr);
			KAF_CLEAR(self->snapshot);
		}
		return result;
	}
	else {
		KafIntT res = 1;
		KafSizeT remaining = n;

		result = textIOWrapper_getDecodedChars(self, n);
		if (result == nullptr)
			goto fail;
		remaining -= KAFUSTR_GET_LENGTH(result);

		while (remaining > 0) {
			res = textIOWrapper_readChunk(self, remaining);
			if (res < 0) {
				if (_kafIO_trapEintr()) {
					continue;
				}
				goto fail;
			}
			if (res == 0)  /* EOF */
				break;
			if (chunks == nullptr) {
				chunks = kafList_new(0);
				if (chunks == nullptr)
					goto fail;
			}
			if (KAFUSTR_GET_LENGTH(result) > 0 and
				kafList_append(chunks, result) < 0)
				goto fail;
			KAF_DECREF(result);
			result = textIOWrapper_getDecodedChars(self, remaining);
			if (result == nullptr)
				goto fail;
			remaining -= KAFUSTR_GET_LENGTH(result);
		}
		if (chunks != nullptr) {
			if (result != nullptr and kafList_append(chunks, result) < 0)
				goto fail;
			KAF_XSETREF(result, kafUStr_join(&KAF_STR(Empty), chunks));
			if (result == nullptr)
				goto fail;
			KAF_CLEAR(chunks);
		}
		return result;
	}
fail:
	KAF_XDECREF(result);
	KAF_XDECREF(chunks);
	return nullptr;
}


static const char* find_controlChar(KafIntT kind,
	const char* s, const char* end, KafUCS4 ch) { // 2080
	if (kind == KafUStrKind_::KafUStr_1Byte_Kind) {
		return (char*)memchr((const void*)s, (char)ch, end - s);
	}
	for (;;) {
		while (KAFUSTR_READ(kind, s, 0) > ch)
			s += kind;
		if (KAFUSTR_READ(kind, s, 0) == ch)
			return s;
		if (s == end)
			return nullptr;
		s += kind;
	}
}

KafSizeT _kafIO_findLineEnding(KafIntT translated,
	KafIntT universal, KafObject* readnl,
	KafIntT kind, const char* start,
	const char* end, KafSizeT* consumed) { // 2098
	KafSizeT len = (end - start) / kind;

	if (translated) {
		const char* pos = find_controlChar(kind, start, end, '\n');
		if (pos != nullptr)
			return (pos - start) / kind + 1;
		else {
			*consumed = len;
			return -1;
		}
	}
	else if (universal) {
		const char* s = start;
		for (;;) {
			KafUCS4 ch;
			while (KAFUSTR_READ(kind, s, 0) > '\r')
				s += kind;
			if (s >= end) {
				*consumed = len;
				return -1;
			}
			ch = KAFUSTR_READ(kind, s, 0);
			s += kind;
			if (ch == '\n')
				return (s - start) / kind;
			if (ch == '\r') {
				if (KAFUSTR_READ(kind, s, 0) == '\n')
					return (s - start) / kind + 1;
				else
					return (s - start) / kind;
			}
		}
	}
	else {
		/* Non-universal mode. */
		KafSizeT readNLLen = KAFUSTR_GET_LENGTH(readnl);
		const KafUCS1* nl = KAFUSTR_1BYTE_DATA(readnl);
		if (readNLLen == 1) {
			const char* pos = find_controlChar(kind, start, end, nl[0]);
			if (pos != nullptr)
				return (pos - start) / kind + 1;
			*consumed = len;
			return -1;
		}
		else {
			const char* s = start;
			const char* e = end - (readNLLen - 1) * kind;
			const char* pos;
			if (e < s)
				e = s;
			while (s < e) {
				KafSizeT i{};
				const char* pos = find_controlChar(kind, s, end, nl[0]);
				if (pos == nullptr or pos >= e)
					break;
				for (i = 1; i < readNLLen; i++) {
					if (KAFUSTR_READ(kind, pos, i) != nl[i])
						break;
				}
				if (i == readNLLen)
					return (pos - start) / kind + readNLLen;
				s = pos + kind;
			}
			pos = find_controlChar(kind, e, end, nl[0]);
			if (pos == nullptr)
				*consumed = len;
			else
				*consumed = (pos - start) / kind;
			return -1;
		}
	}
}


static KafObject* _textIOWrapper_readline(TextIO* self, KafSizeT limit) { // 2184
	KafObject* line = nullptr, * chunks = nullptr, * remaining = nullptr;
	KafSizeT start{}, endpos{}, chunked{}, offset_to_buffer{};
	KafIntT res{};

	CHECK_CLOSED(self);

	if (_textIOWrapper_writeFlush(self) < 0)
		return nullptr;

	chunked = 0;

	while (1) {
		const char* ptr{};
		KafSizeT line_len{};
		KafIntT kind{};
		KafSizeT consumed = 0;

		/* First, get some data if necessary */
		res = 1;
		while (!self->decodedChars or
			!KAFUSTR_GET_LENGTH(self->decodedChars)) {
			res = textIOWrapper_readChunk(self, 0);
			if (res < 0) {
				if (_kafIO_trapEintr()) {
					continue;
				}
				goto error;
			}
			if (res == 0)
				break;
		}
		if (res == 0) {
			/* end of file */
			textIOWrapper_setDecodedChars(self, nullptr);
			KAF_CLEAR(self->snapshot);
			start = endpos = offset_to_buffer = 0;
			break;
		}

		if (remaining == nullptr) {
			line = KAF_NEWREF(self->decodedChars);
			start = self->decodedCharsUsed;
			offset_to_buffer = 0;
		}
		else {
			line = kafUStr_concat(remaining, self->decodedChars);
			start = 0;
			offset_to_buffer = KAFUSTR_GET_LENGTH(remaining);
			KAF_CLEAR(remaining);
			if (line == nullptr)
				goto error;
		}

		ptr = (const char*)KAFUSTR_DATA(line);
		line_len = KAFUSTR_GET_LENGTH(line);
		kind = KAFUSTR_KIND(line);

		endpos = _kafIO_findLineEnding(
			self->readtranslate, self->readuniversal, self->readnl,
			kind,
			ptr + kind * start,
			ptr + kind * line_len,
			&consumed);
		if (endpos >= 0) {
			endpos += start;
			if (limit >= 0 and (endpos - start) + chunked >= limit)
				endpos = start + limit - chunked;
			break;
		}

		/* We can put aside up to `endpos` */
		endpos = consumed + start;
		if (limit >= 0 and (endpos - start) + chunked >= limit) {
			endpos = start + limit - chunked;
			break;
		}

		if (endpos > start) {
			KafObject* s{};
			if (chunks == nullptr) {
				chunks = kafList_new(0);
				if (chunks == nullptr)
					goto error;
			}
			s = kafUStr_subString(line, start, endpos);
			if (s == nullptr)
				goto error;
			if (kafList_append(chunks, s) < 0) {
				KAF_DECREF(s);
				goto error;
			}
			chunked += KAFUSTR_GET_LENGTH(s);
			KAF_DECREF(s);
		}
		if (endpos < line_len) {
			remaining = kafUStr_subString(line, endpos, line_len);
			if (remaining == nullptr)
				goto error;
		}
		KAF_CLEAR(line);
		/* We have consumed the buffer */
		textIOWrapper_setDecodedChars(self, nullptr);
	}

	if (line != nullptr) {
		self->decodedCharsUsed = endpos - offset_to_buffer;
		if (start > 0 or endpos < KAFUSTR_GET_LENGTH(line)) {
			KafObject* s = kafUStr_subString(line, start, endpos);
			KAF_CLEAR(line);
			if (s == nullptr)
				goto error;
			line = s;
		}
	}
	if (remaining != nullptr) {
		if (chunks == nullptr) {
			chunks = kafList_new(0);
			if (chunks == nullptr)
				goto error;
		}
		if (kafList_append(chunks, remaining) < 0)
			goto error;
		KAF_CLEAR(remaining);
	}
	if (chunks != nullptr) {
		if (line != nullptr) {
			if (kafList_append(chunks, line) < 0)
				goto error;
			KAF_DECREF(line);
		}
		line = kafUStr_join(&KAF_STR(Empty), chunks);
		if (line == nullptr)
			goto error;
		KAF_CLEAR(chunks);
	}
	if (line == nullptr) {
		line = &KAF_STR(Empty);
	}

	return line;

error:
	KAF_XDECREF(chunks);
	KAF_XDECREF(remaining);
	KAF_XDECREF(line);
	return nullptr;
}

static KafObject* _ioTextIOWrapper_readlineImpl(TextIO* self, KafSizeT size) { // 2350
	CHECK_ATTACHED(self);
	return _textIOWrapper_readline(self, size);
}

static KafObject* _ioTextIOWrapper_filenoImpl(TextIO* self) { // 3033
	CHECK_ATTACHED(self);
	return kafObject_callMethodNoArgs(self->buffer, &KAF_ID(Fileno));
}

static KafObject* _ioTextIOWrapper_flushImpl(TextIO* self) { // 3098
	CHECK_ATTACHED(self);
	CHECK_CLOSED(self);
	self->telling = self->seekable;
	if (_textIOWrapper_writeFlush(self) < 0)
		return nullptr;
	return kafObject_callMethodNoArgs(self->buffer, &KAF_STR(Flush));
}

static KafObject* _ioTextIOWrapper_closeImpl(TextIO* self) { // 3115
	KafObject* res{};
	KafIntT r{};
	CHECK_ATTACHED(self);

	res = _ioTextIOWrapper_closedGetImpl(self);
	if (res == nullptr)
		return nullptr;
	r = kafObject_isTrue(res);
	KAF_DECREF(res);
	if (r < 0)
		return nullptr;

	if (r > 0) {
		return KAF_NONE; /* stream already closed */
	}
	else {
		KafObject* exc = nullptr;
		if (self->finalizing) {
			res = kafObject_callMethodOneArg(self->buffer, &KAF_ID(_deallocWarn),
				(KafObject*)self);
			if (res) {
				KAF_DECREF(res);
			}
			else {
				kafErr_clear();
			}
		}
		if (_kafFile_flush((KafObject*)self) < 0) {
			exc = kafErr_getRaisedException();
		}

		res = kafObject_callMethodNoArgs(self->buffer, &KAF_STR(Close));
		if (exc != nullptr) {
			_kafErr_chainExceptions1(exc);
			KAF_CLEAR(res);
		}
		return res;
	}
}



static KafObject* _ioTextIOWrapper_closedGetImpl(TextIO* self) { // 3217
	CHECK_ATTACHED(self);
	return kafObject_getAttr(self->buffer, &KAF_ID(Closed));
}

static KafObject* _ioTextIOWrapper_errorsGetImpl(TextIO* _self) {
	CHECK_INITIALIZED(_self);
	return KAF_NEWREF(_self->errors);
}


static KafMethodDef _incrementalNewlineDecoderMethods_[] = {
	//_IO_INCREMENTALNEWLINEDECODER_DECODE_METHODDEF,
	//_IO_INCREMENTALNEWLINEDECODER_GETSTATE_METHODDEF,
	//_IO_INCREMENTALNEWLINEDECODER_SETSTATE_METHODDEF,
	_IO_INCREMENTALNEWLINEDECODER_RESET_METHODDEF,
	{nullptr}
};

static KafTypeSlot _nlDecoderSlots_[] = { // 3314
	//{KAF_TP_DEALLOC, incrementalnewlinedecoder_dealloc},
	{KAF_TP_METHODS, _incrementalNewlineDecoderMethods_},
	//{KAF_TP_GETSET, _incrementalNewlineDecoderGetset_},
	//{KAF_TP_CLEAR, incrementalnewlinedecoder_clear},
	{KAF_TP_INIT, (void*)_ioIncrementalNewlineDecoder___init__},
	{0, nullptr},
};


KafTypeSpec _nlDecoderSpec_ = { // 3325
	.name = "تبادل.فك_ترميز_السطر_المتزايد",
	.basicsize = sizeof(NLDecoderObject),
	.flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC |
			  KAF_TPFLAGS_IMMUTABLETYPE),
	.slots = _nlDecoderSlots_,
};

static KafMethodDef _textIOWrapperMethods_[] = { // 3334
	_IO_TEXTIOWRAPPER_WRITE_METHODDEF
	_IO_TEXTIOWRAPPER_READ_METHODDEF
	_IO_TEXTIOWRAPPER_READLINE_METHODDEF
	_IO_TEXTIOWRAPPER_FLUSH_METHODDEF
	_IO_TEXTIOWRAPPER_CLOSE_METHODDEF

	_IO_TEXTIOWRAPPER_FILENO_METHODDEF

	{nullptr, nullptr}
};


static KafMemberDef _textIOWrapperMembers_[] = { // 3358
	{"Encoding", KAF_T_OBJECT, offsetof(TextIO, encoding), KAF_READONLY},
	{"Buffer", KAF_T_OBJECT, offsetof(TextIO, buffer), KAF_READONLY},
	{"LineBuffering", KAF_T_BOOL, offsetof(TextIO, lineBuffering), KAF_READONLY},
	{"__weakListOffset__", KAF_T_KAFSIZET, offsetof(TextIO, weakRefList), KAF_READONLY},
	{"__dictOffset__", KAF_T_KAFSIZET, offsetof(TextIO, dict), KAF_READONLY},
	{nullptr}
};


static KafGetSetDef _textIOWrapperGetSet_[] = { // 3369
	_IO_TEXTIOWRAPPER_ERRORS_GETSETDEF
	{nullptr}
};



KafTypeSlot _textIOWrapperSlots_[] = { // 3380
	{KAF_TP_TRAVERSE, (void*)textIOWrapper_traverse},
	{KAF_TP_METHODS, _textIOWrapperMethods_},
	{KAF_TP_MEMBERS, _textIOWrapperMembers_},
	{KAF_TP_GETSET, _textIOWrapperGetSet_},
	{KAF_TP_INIT, (void*)_ioTextIOWrapper___init__},
	{0, nullptr},
};


KafTypeSpec _textIOWrapperSpec_ = { // 3394
	.name = "تبادل.غلاف_النص",
	.basicsize = sizeof(TextIO),
	.flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC |
			  KAF_TPFLAGS_IMMUTABLETYPE),
	.slots = _textIOWrapperSlots_,
};
