
#include "KafCore_Abstract.h"
#include "KafCore_CriticalSection.h"
#include "KafCore_ModSupport.h"







// 271
#if defined(_IO__TEXTIOBASE_ERRORS_GETSETDEF)
#  undef _IO__TEXTIOBASE_ERRORS_GETSETDEF
#  define _IO__TEXTIOBASE_ERRORS_GETSETDEF {"Errors", (Getter)_io_TextIOBase_errorsGet, (Setter)_io_TextIOBase_errorsSet},
#else
#  define _IO__TEXTIOBASE_ERRORS_GETSETDEF {"Errors", (Getter)_io_TextIOBase_errorsGet, nullptr},
#endif

static KafObject* _io_TextIOBase_errorsGetImpl(KafObject*);

static KafObject* _io_TextIOBase_errorsGet(KafObject* self,
	void* KAF_UNUSED(context)) { // 281
	return _io_TextIOBase_errorsGetImpl(self);
}



// 300
static KafIntT _ioIncrementalNewlineDecoder___init__Impl(NLDecoderObject*,
	KafObject*, KafIntT, KafObject*);

static KafIntT _ioIncrementalNewlineDecoder___init__(KafObject* self,
	KafObject* args, KafObject* kwargs) { // 305
	KafIntT return_value = -1;
#define NUM_KEYWORDS 3
	static struct {
		KafGCHead _thisNotUsed{};
		KAFOBJECT_VAR_HEAD{};
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_ID(Decoder), &KAF_ID(Translate), &KAF_ID(Errors), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

	static const char* const _keywords[] = { "decoder", "translate", "errors", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "IncrementalNewlineDecoder",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[3];
	KafObject* const* fastargs;
	KafSizeT nargs = KAFTUPLE_GET_SIZE(args);
	KafSizeT noptargs = nargs + (kwargs ? KAFDICT_GET_SIZE(kwargs) : 0) - 2;
	KafObject* decoder{};
	KafIntT translate{};
	KafObject* errors = nullptr;

	fastargs = _KAFARG_UNPACKKEYWORDS(KAFTUPLE_CAST(args)->item, nargs, kwargs, nullptr, &_parser,
		/*minpos*/ 2, /*maxpos*/ 3, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	decoder = fastargs[0];
	translate = kafObject_isTrue(fastargs[1]);
	if (translate < 0) {
		goto exit;
	}
	if (!noptargs) {
		goto skip_optional_pos;
	}
	errors = fastargs[2];
skip_optional_pos:
	return_value = _ioIncrementalNewlineDecoder___init__Impl((NLDecoderObject*)self, decoder, translate, errors);

exit:
	return return_value;
}



// 457
#define _IO_INCREMENTALNEWLINEDECODER_RESET_METHODDEF    \
    {"Reset", (KafCPPFunction)_ioIncrementalNewlineDecoder_reset, METHOD_NOARGS}

static KafObject* _ioIncrementalNewlineDecoder_resetImpl(NLDecoderObject*);

static KafObject* _ioIncrementalNewlineDecoder_reset(NLDecoderObject* self,
	KafObject *KAF_UNUSED(ignored)) { // 463
	return _ioIncrementalNewlineDecoder_resetImpl(self);
}





static KafIntT _ioTextIOWrapper___init__Impl(TextIO*, KafObject*,
	const char*, KafObject*, const char*, KafIntT, KafIntT); // 503

static KafIntT _ioTextIOWrapper___init__(KafObject* self,
	KafObject* args, KafObject* kwargs) { // 509
	KafIntT return_value = -1;
#define NUM_KEYWORDS 6
	static struct {
		KafGCHead thisNotUsed;
		KAFOBJECT_VAR_HEAD;
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_ID(Buffer), &KAF_ID(Encoding), &KAF_ID(Errors), &KAF_ID(Newline), &KAF_ID(LineBuffering), &KAF_ID(WriteThrough), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)


	static const char* const _keywords[] = { "Buffer", "Encoding", "Errors", "Newline", "LineBuffering", "write_through", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "غلاف_النص",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[6];
	KafObject* const* fastargs;
	KafSizeT nargs = KAFTUPLE_GET_SIZE(args);
	KafSizeT noptargs = nargs + (kwargs ? KAFDICT_GET_SIZE(kwargs) : 0) - 1;
	KafObject* buffer;
	const char* encoding = nullptr;
	KafObject* errors = KAF_NONE;
	const char* newline = nullptr;
	KafIntT line_buffering = 0;
	KafIntT write_through = 0;

	fastargs = _KAFARG_UNPACKKEYWORDS(KAFTUPLE_CAST(args)->item, nargs, kwargs, nullptr, &_parser,
		/*minpos*/ 1, /*maxpos*/ 6, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	buffer = fastargs[0];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	if (fastargs[1]) {
		if (fastargs[1] == KAF_NONE) {
			encoding = nullptr;
		}
		else if (KAFUSTR_CHECK(fastargs[1])) {
			KafSizeT encoding_length{};
			encoding = kafUStr_asUTF8AndSize(fastargs[1], &encoding_length);
			if (encoding == nullptr) {
				goto exit;
			}
			if (strlen(encoding) != (size_t)encoding_length) {
				kafErr_setString(_kafExcValueError_, "embedded null character");
				goto exit;
			}
		}
		else {
			//_kafArg_badArgument("غلاف_النص", "argument 'encoding'", "str or None", fastargs[1]);
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (fastargs[2]) {
		errors = fastargs[2];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (fastargs[3]) {
		if (fastargs[3] == KAF_NONE) {
			newline = nullptr;
		}
		else if (KAFUSTR_CHECK(fastargs[3])) {
			KafSizeT newline_length{};
			newline = kafUStr_asUTF8AndSize(fastargs[3], &newline_length);
			if (newline == nullptr) {
				goto exit;
			}
			if (strlen(newline) != (size_t)newline_length) {
				kafErr_setString(_kafExcValueError_, "embedded null character");
				goto exit;
			}
		}
		else {
			//_kafArg_badArgument("غلاف_النص", "argument 'newline'", "str or None", fastargs[3]);
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (fastargs[4]) {
		line_buffering = kafObject_isTrue(fastargs[4]);
		if (line_buffering < 0) {
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	write_through = kafObject_isTrue(fastargs[5]);
	if (write_through < 0) {
		goto exit;
	}
skip_optional_pos:
	return_value = _ioTextIOWrapper___init__Impl((TextIO*)self, buffer, encoding, errors, newline, line_buffering, write_through);

exit:
	return return_value;
}







#define _IO_TEXTIOWRAPPER_WRITE_METHODDEF    \
    {"اكتب", (KafCPPFunction)_ioTextIOWrapper_write, METHOD_O},

static KafObject* _ioTextIOWrapper_writeImpl(TextIO* self, KafObject* text);

static KafObject* _ioTextIOWrapper_write(TextIO* self, KafObject* arg) { // 759
	KafObject* returnValue = nullptr;
	KafObject* text{};

	if (!KAFUSTR_CHECK(arg)) {
		//_kafArg_badArgument("write", "argument", "str", arg);
		goto exit;
	}
	text = arg;
	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _ioTextIOWrapper_writeImpl(self, text);
	KAF_END_CRITICAL_SECTION();

exit:
	return returnValue;
}

// 783
#define _IO_TEXTIOWRAPPER_READ_METHODDEF    \
    {"اقرا", KAF_CPPFUNCTION_CAST(_ioTextIOWrapper_read), METHOD_FASTCALL},

static KafObject* _ioTextIOWrapper_readImpl(TextIO*, KafSizeT);

static KafObject* _ioTextIOWrapper_read(TextIO* self,
	KafObject* const* args, KafSizeT nargs) { // 789
	KafObject* returnValue = nullptr;
	KafSizeT n = -1;

	if (!_KAFARG_CHECKPOSITIONAL("اقرا", nargs, 0, 1)) {
		goto exit;
	}
	if (nargs < 1) {
		goto skip_optional;
	}
	if (!_kafConvertOptional_toSizeT(args[0], &n)) {
		goto exit;
	}
skip_optional:
	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _ioTextIOWrapper_readImpl(self, n);
	KAF_END_CRITICAL_SECTION();

exit:
	return returnValue;
}



// 818
#define _IO_TEXTIOWRAPPER_READLINE_METHODDEF    \
    {"اقرا_سطر", KAF_CPPFUNCTION_CAST(_ioTextIOWrapper_readline), METHOD_FASTCALL},

static KafObject* _ioTextIOWrapper_readlineImpl(TextIO*, KafSizeT);

static KafObject* _ioTextIOWrapper_readline(TextIO* self, KafObject* const* args, KafSizeT nargs) { // 824
	KafObject* returnValue = nullptr;
	KafSizeT size = -1;

	if (!_KAFARG_CHECKPOSITIONAL("اقرا_سطر", nargs, 0, 1)) {
		goto exit;
	}
	if (nargs < 1) {
		goto skip_optional;
	}
	{
		KafSizeT ival = -1;
		KafObject* iobj = kafNumber_index(args[0]);
		if (iobj != nullptr) {
			ival = kafLong_asSizeT(iobj);
			KAF_DECREF(iobj);
		}
		if (ival == -1 and kafErr_occurred()) {
			goto exit;
		}
		size = ival;
	}
skip_optional:
	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _ioTextIOWrapper_readlineImpl(self, size);
	KAF_END_CRITICAL_SECTION();

exit:
	return returnValue;
}

// 978
#define _IO_TEXTIOWRAPPER_FILENO_METHODDEF    \
    {"Fileno", (KafCPPFunction)_ioTextIOWrapper_fileno, METHOD_NOARGS},

static KafObject* _ioTextIOWrapper_filenoImpl(TextIO*);

static KafObject* _ioTextIOWrapper_fileno(TextIO* self,
	KafObject* KAF_UNUSED(ignored)) { // 984
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _ioTextIOWrapper_filenoImpl(self);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}

// 1093
#define _IO_TEXTIOWRAPPER_FLUSH_METHODDEF    \
    {"مباشر", (KafCPPFunction)_ioTextIOWrapper_flush, METHOD_NOARGS},

static KafObject* _ioTextIOWrapper_flushImpl(TextIO*);

static KafObject* _ioTextIOWrapper_flush(TextIO* self,
	KafObject* KAF_UNUSED(ignored)) { // 1099
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _ioTextIOWrapper_flushImpl(self);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}


// 1116
#define _IO_TEXTIOWRAPPER_CLOSE_METHODDEF    \
    {"اغلق", (KafCPPFunction)_ioTextIOWrapper_close, METHOD_NOARGS},

static KafObject* _ioTextIOWrapper_closeImpl(TextIO*);

static KafObject* _ioTextIOWrapper_close(TextIO* self,
	KafObject* KAF_UNUSED(ignored)) { // 1122
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _ioTextIOWrapper_closeImpl(self);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}




// 1220
#if defined(_IO_TEXTIOWRAPPER_ERRORS_GETSETDEF)
#  undef _IO_TEXTIOWRAPPER_ERRORS_GETSETDEF
#  define _IO_TEXTIOWRAPPER_ERRORS_GETSETDEF {"Errors", (Getter)_ioTextIOWrapper_errorsGet, (Setter)_ioTextIOWrapper_errorsSet},
#else
#  define _IO_TEXTIOWRAPPER_ERRORS_GETSETDEF {"Errors", (Getter)_ioTextIOWrapper_errorsGet, nullptr},
#endif

static KafObject* _ioTextIOWrapper_errorsGetImpl(TextIO*);

static KafObject* _ioTextIOWrapper_errorsGet(TextIO* self, void* KAF_UNUSED(context)) { // 1230
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _ioTextIOWrapper_errorsGetImpl(self);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}
