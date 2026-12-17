

#include "KafCore_ModSupport.h"






// 130
#define _IO_OPEN_METHODDEF    \
    {"افتح", KAF_CPPFUNCTION_CAST(_io_open), METHOD_FASTCALL|METHOD_KEYWORDS}

static KafObject* _io_openImpl(KafObject*, KafObject*, const char*, KafIntT,
	const char*, const char*, const char*, KafIntT, KafObject*); // 133

static KafObject* _io_open(KafObject* module, KafObject* const* args,
	KafSizeT nargs, KafObject* kwnames) { // 138
	KafObject* returnValue{};

#define NUM_KEYWORDS 8
	static struct {
		KafGCHead _thisNotUsed;
		KAFOBJECT_VAR_HEAD;
		KafObject* item[NUM_KEYWORDS];
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_ID(File), &KAF_ID(Mode), &KAF_ID(Buffering), &KAF_ID(Encoding), &KAF_ID(Errors), &KAF_ID(Newline), &KAF_ID(CloseFD), &KAF_ID(Opener), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

	static const char* const _keywords[] = { "file", "mode", "buffering", "encoding", "errors", "newline", "closefd", "opener", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "افتح",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[8]{};
	KafSizeT noptargs = nargs + (kwnames ? KAFTUPLE_GET_SIZE(kwnames) : 0) - 1;
	KafObject* file{};
	const char* mode = "r";
	KafIntT buffering = -1;
	const char* encoding{};
	const char* errors{};
	const char* newline{};
	KafIntT closefd = 1;
	KafObject* opener = KAF_NONE;

	args = _KAFARG_UNPACKKEYWORDS(args, nargs, nullptr, kwnames, &_parser,
		/*minpos*/ 1, /*maxpos*/ 8, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!args) {
		goto exit;
	}
	file = args[0];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	if (args[1]) {
		if (!KAFUSTR_CHECK(args[1])) {
			//_kafArg_badArgument("open", "argument 'mode'", "str", args[1]);
			goto exit;
		}
		KafSizeT modeLength{};
		mode = kafUStr_asUTF8AndSize(args[1], &modeLength);
		if (mode == nullptr) {
			goto exit;
		}
		if (strlen(mode) != (KafUSizeT)modeLength) {
			kafErr_setString(_kafExcValueError_, "embedded null character");
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (args[2]) {
		buffering = kafLong_asInt(args[2]);
		if (buffering == -1 and kafErr_occurred()) {
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (args[3]) {
		if (args[3] == KAF_NONE) {
			encoding = nullptr;
		}
		else if (KAFUSTR_CHECK(args[3])) {
			KafSizeT encodingLength{};
			encoding = kafUStr_asUTF8AndSize(args[3], &encodingLength);
			if (encoding == nullptr) {
				goto exit;
			}
			if (strlen(encoding) != (size_t)encodingLength) {
				kafErr_setString(_kafExcValueError_, "embedded null character");
				goto exit;
			}
		}
		else {
			//_kafArg_badArgument("open", "argument 'encoding'", "str or None", args[3]);
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (args[4]) {
		if (args[4] == KAF_NONE) {
			errors = nullptr;
		}
		else if (KAFUSTR_CHECK(args[4])) {
			KafSizeT errorsLength{};
			errors = kafUStr_asUTF8AndSize(args[4], &errorsLength);
			if (errors == nullptr) {
				goto exit;
			}
			if (strlen(errors) != (KafUSizeT)errorsLength) {
				kafErr_setString(_kafExcValueError_, "embedded null character");
				goto exit;
			}
		}
		else {
			//_kafArg_badArgument("open", "argument 'errors'", "str or None", args[4]);
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (args[5]) {
		if (args[5] == KAF_NONE) {
			newline = nullptr;
		}
		else if (KAFUSTR_CHECK(args[5])) {
			KafSizeT newlineLength{};
			newline = kafUStr_asUTF8AndSize(args[5], &newlineLength);
			if (newline == nullptr) {
				goto exit;
			}
			if (strlen(newline) != (KafUSizeT)newlineLength) {
				kafErr_setString(_kafExcValueError_, "embedded null character");
				goto exit;
			}
		}
		else {
			//_kafArg_badArgument("open", "argument 'newline'", "str or None", args[5]);
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (args[6]) {
		closefd = kafObject_isTrue(args[6]);
		if (closefd < 0) {
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	opener = args[7];
skip_optional_pos:
	returnValue = _io_openImpl(module, file, mode, buffering, encoding, errors, newline, closefd, opener);

exit:
	return returnValue;
}




// 356
#define _IO_OPEN_CODE_METHODDEF    \
    {"افتح_الشيفرة", KAF_CPPFUNCTION_CAST(_io_openCode), METHOD_FASTCALL|METHOD_KEYWORDS},

static KafObject* _io_openCodeImpl(KafObject*, KafObject*);

static KafObject* _io_openCode(KafObject* _module, KafObject* const* _args,
	KafSizeT _nargs, KafObject* _kwnames) { // 362
	KafObject* returnValue{};
#  define KWTUPLE nullptr

	static const char* const _keywords[] = { "مسار", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "افتح_الشيفرة",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[1]{};
	KafObject* path{};

	_args = _KAFARG_UNPACKKEYWORDS(_args, _nargs, nullptr, _kwnames, &_parser,
		/*minpos*/ 1, /*maxpos*/ 1, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!_args) {
		goto exit;
	}
	if (!KAFUSTR_CHECK(_args[0])) {
		//_kafArg_badArgument("افتح_الشيفرة", "المعامل 'مسار'", "نص", _args[0]);
		goto exit;
	}
	path = _args[0];
	returnValue = _io_openCodeImpl(_module, path);

exit:
	return returnValue;
}
