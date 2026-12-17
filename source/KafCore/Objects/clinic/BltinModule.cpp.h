


#include "KafCore_ModSupport.h"






#define BUILTIN___IMPORT___METHODDEF    \
    {"__استورد__", KAF_CPPFUNCTION_CAST(builtin___import__), METHOD_FASTCALL | METHOD_KEYWORDS}

static KafObject* builtin___import__Impl(KafObject*, KafObject*, KafObject*,
	KafObject*, KafObject*, KafIntT); // 35


static KafObject* builtin___import__(KafObject* _module, KafObject* const* _args,
	KafSizeT _nargs, KafObject* _kwNames) { // 39
	KafObject* returnValue = nullptr;

#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)
#define NUM_KEYWORDS 5
	static class {
	public:
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD{};
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_STR(Name), &KAF_STR(Globals), &KAF_STR(Locals), &KAF_STR(FromList), &KAF_STR(Level), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

#else 
#  define KWTUPLE nullptr
#endif 

	static const char* const _keywords[] = { "اسم", "اسماء_عامة", "اسماء_محلية", "من_مصفوفة", "مستوى", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "__استورد__",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[5];
	KafSizeT noptargs = _nargs + (_kwNames ? KAFTUPLE_GET_SIZE(_kwNames) : 0) - 1;
	KafObject* name;
	KafObject* globals = nullptr;
	KafObject* locals = nullptr;
	KafObject* fromlist = nullptr;
	KafIntT level = 0;

	_args = _KAFARG_UNPACKKEYWORDS(_args, _nargs, nullptr, _kwNames, &_parser,
		/*minpos*/ 1, /*maxpos*/ 5, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!_args) {
		goto exit;
	}
	name = _args[0];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	if (_args[1]) {
		globals = _args[1];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (_args[2]) {
		locals = _args[2];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (_args[3]) {
		fromlist = _args[3];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	level = kafLong_asInt(_args[4]);
	if (level == -1 and kafErr_occurred()) {
		goto exit;
	}
skip_optional_pos:
	returnValue = builtin___import__Impl(_module, name, globals, locals, fromlist, level);

exit:
	return returnValue;
}



#define BUILTIN_ALL_METHODDEF    \
    {"تحقق_الكل", (KafCPPFunction)builtin_all, METHOD_O} // 131

#define BUILTIN_ANY_METHODDEF    \
    {"تحقق_اي", (KafCPPFunction)builtin_any, METHOD_O} // 141



// 168 //* kaf
#define BUILTIN_BIN_METHODDEF    \
    {"ثنائي", KAF_CPPFUNCTION_CAST(builtin_bin), METHOD_FASTCALL}

static KafObject* builtin_binImpl(KafObject*, KafObject*, KafIntT);

KafObject* builtin_bin(KafObject* _module, KafObject* const* _args,
	KafSizeT _nargs) { //* kaf
	KafObject* returnValue{};
	KafObject* obj{};
	KafIntT isAscii = 0;

	if (!_KAFARG_CHECKPOSITIONAL("ثنائي", _nargs, 1, 2)) {
		goto exit;
	}
	obj = _args[0];
	if (_args[1]) {
		isAscii = kafNumber_asSizeT(_args[1], _kafExcValueError_);
		if (isAscii < 0) {
			goto exit;
		}
	}
	returnValue = builtin_binImpl(_module, obj, isAscii);

exit:
	return returnValue;
}

// 809 //* kaf
#define BUILTIN_OCT_METHODDEF    \
    {"ثماني", KAF_CPPFUNCTION_CAST(builtin_oct), METHOD_FASTCALL}

static KafObject* builtin_octImpl(KafObject*, KafObject*, KafIntT);

KafObject* builtin_oct(KafObject* _module, KafObject* const* _args,
	KafSizeT _nargs) { //* kaf
	KafObject* returnValue{};
	KafObject* obj{};
	KafIntT isAscii = 0;

	if (!_KAFARG_CHECKPOSITIONAL("ثماني", _nargs, 1, 2)) {
		goto exit;
	}
	obj = _args[0];
	if (_args[1]) {
		isAscii = kafNumber_asSizeT(_args[1], _kafExcValueError_);
		if (isAscii < 0) {
			goto exit;
		}
	}
	returnValue = builtin_octImpl(_module, obj, isAscii);

exit:
	return returnValue;
}

// 719 //* kaf
#define BUILTIN_HEX_METHODDEF    \
    {"ست_عشري", KAF_CPPFUNCTION_CAST(builtin_hex), METHOD_FASTCALL}

static KafObject* builtin_hexImpl(KafObject*, KafObject*, KafIntT);

KafObject* builtin_hex(KafObject* _module, KafObject* const* _args,
	KafSizeT _nargs) { //* kaf
	KafObject* returnValue{};
	KafObject* obj{};
	KafIntT isAscii = 0;

	if (!_KAFARG_CHECKPOSITIONAL("ست_عشري", _nargs, 1, 2)) {
		goto exit;
	}
	obj = _args[0];
	if (_args[1]) {
		isAscii = kafNumber_asSizeT(_args[1], _kafExcValueError_);
		if (isAscii < 0) {
			goto exit;
		}
	}
	returnValue = builtin_hexImpl(_module, obj, isAscii);

exit:
	return returnValue;
}



#define BUILTIN_CHR_METHODDEF    \
    {"حرف", (KafCPPFunction)builtin_chr, METHOD_O} // 234



// 255
#define BUILTIN_COMPILE_METHODDEF    \
    {"ترجم", KAF_CPPFUNCTION_CAST(builtin_compile), METHOD_FASTCALL|METHOD_KEYWORDS}

static KafObject* builtin_compileImpl(KafObject*, KafObject*, KafObject*,
	const char*, KafIntT, KafIntT, KafIntT, KafIntT);

static KafObject* builtin_compile(KafObject* _module, KafObject* const* _args,
	KafSizeT _nargs, KafObject* _kwnames) { // 263
	KafObject* returnValue{};

#define KWTUPLE nullptr

	static const char* const _keywords[] = { "مصدر", "الملف", "الوضع", "الأعلام", "لا_ترث", "محسن", "نسخة_الميزات", nullptr };
	static KafArgParser parser = {
		.keywords = _keywords,
		.fname = "ترجم",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[7]{};
	KafSizeT noptargs = _nargs + (_kwnames ? KAFTUPLE_GET_SIZE(_kwnames) : 0) - 3;
	KafObject* source{};
	KafObject* filename{};
	const char* mode{};
	KafIntT flags = 0;
	KafIntT dontInherit = 0;
	KafIntT optimize = -1;
	KafIntT featureVersion = -1;

	_args = _KAFARG_UNPACKKEYWORDS(_args, _nargs, nullptr, _kwnames, &parser,
		/*minpos*/ 3, /*maxpos*/ 6, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!_args) {
		goto exit;
	}
	source = _args[0];
	if (!kafUStr_fsDecoder(_args[1], &filename)) {
		goto exit;
	}
	if (!KAFUSTR_CHECK(_args[2])) {
		//_kafArg_badArgument("ترجم", "المعامل 'الوضع'", "نص", _args[2]);
		goto exit;
	}
	KafSizeT modeLength;
	mode = kafUStr_asUTF8AndSize(_args[2], &modeLength);
	if (mode == nullptr) {
		goto exit;
	}
	if (strlen(mode) != (size_t)modeLength) {
		kafErr_setString(_kafExcValueError_, "يوجد حرف فارغ");
		goto exit;
	}
	if (!noptargs) {
		goto skip_optional_pos;
	}
	if (_args[3]) {
		flags = kafLong_asInt(_args[3]);
		if (flags == -1 and kafErr_occurred()) {
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (_args[4]) {
		dontInherit = kafObject_isTrue(_args[4]);
		if (dontInherit < 0) {
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (_args[5]) {
		optimize = kafLong_asInt(_args[5]);
		if (optimize == -1 and kafErr_occurred()) {
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
skip_optional_pos:
	if (!noptargs) {
		goto skip_optional_kwonly;
	}
	featureVersion = kafLong_asInt(_args[6]);
	if (featureVersion == -1 and kafErr_occurred()) {
		goto exit;
	}
skip_optional_kwonly:
	returnValue = builtin_compileImpl(_module, source, filename, mode, flags, dontInherit, optimize, featureVersion);

exit:
	return returnValue;
}









#define BUILTIN_EXEC_METHODDEF    \
    {"نفذ", KAF_CPPFUNCTION_CAST(builtin_exec), METHOD_FASTCALL|METHOD_KEYWORDS}

static KafObject* builtin_execImpl(KafObject*, KafObject*,
	KafObject*, KafObject*, KafObject*);

static KafObject* builtin_exec(KafObject* module,
	KafObject* const* args, KafSizeT nargs, KafObject* kwnames) { // 497
	KafObject* returnValue = nullptr;

#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)
#define NUM_KEYWORDS 3
	static struct {
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD{};
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
			.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
			.item = { &KAF_STR(Globals), &KAF_STR(Locals), &KAF_ID(Closure), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

#else
#  define KWTUPLE nullptr
#endif

	static const char* const _keywords[] = { "", "اسماء_عامة", "اسماء_محلية", "Closure", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "نفذ",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[4];
	KafSizeT noptargs = nargs + (kwnames ? KAFTUPLE_GET_SIZE(kwnames) : 0) - 1;
	KafObject* source;
	KafObject* globals = KAF_NONE;
	KafObject* locals = KAF_NONE;
	KafObject* closure = nullptr;

	args = _KAFARG_UNPACKKEYWORDS(args, nargs, nullptr, kwnames, &_parser,
		/*minpos*/ 1, /*maxpos*/ 3, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!args) {
		goto exit;
	}
	source = args[0];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	if (args[1]) {
		globals = args[1];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (args[2]) {
		locals = args[2];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
skip_optional_pos:
	if (!noptargs) {
		goto skip_optional_kwonly;
	}
	closure = args[3];
skip_optional_kwonly:
	returnValue = builtin_execImpl(module, source, globals, locals, closure);

exit:
	return returnValue;
}







#define BUILTIN_GLOBALS_METHODDEF    \
    {"اسماء_عامة", (KafCPPFunction)builtin_globals, METHOD_NOARGS} // 575

static KafObject* builtin_globalsImpl(KafObject*);

static KafObject* builtin_globals(KafObject* _module, KafObject* KAF_UNUSED(_ignored)) { // 581
	return builtin_globalsImpl(_module);
}



// 595
#define BUILTIN_HASATTR_METHODDEF    \
    {"يملك_صفة", KAF_CPPFUNCTION_CAST(builtin_hasAttr), METHOD_FASTCALL}

static KafObject* builtin_hasAttrImpl(KafObject*, KafObject*, KafObject*);

static KafObject* builtin_hasAttr(KafObject* _module,
	KafObject* const* _args, KafSizeT _nargs) {
	KafObject* returnValue{};
	KafObject* obj{};
	KafObject* name{};

	if (!_KAFARG_CHECKPOSITIONAL("يملك_صفة", _nargs, 2, 2)) {
		goto exit;
	}
	obj = _args[0];
	name = _args[1];
	returnValue = builtin_hasAttrImpl(_module, obj, name);

exit:
	return returnValue;
}



// 639
#define BUILTIN_SETATTR_METHODDEF    \
    {"اضف_صفة", KAF_CPPFUNCTION_CAST(builtin_setAttr), METHOD_FASTCALL}

static KafObject* builtin_setAttrImpl(KafObject*, KafObject*, KafObject*, KafObject*);

static KafObject* builtin_setAttr(KafObject* _module,
	KafObject* const* _args, KafSizeT _nargs) { // 646
	KafObject* returnValue{};
	KafObject* obj{};
	KafObject* name{};
	KafObject* value{};

	if (!_KAFARG_CHECKPOSITIONAL("اضف_صفة", _nargs, 3, 3)) {
		goto exit;
	}
	obj = _args[0];
	name = _args[1];
	value = _args[2];
	returnValue = builtin_setAttrImpl(_module, obj, name, value);

exit:
	return returnValue;
}




#define BUILTIN_DELATTR_METHODDEF    \
    {"احذف_صفة", KAF_CPPFUNCTION_CAST(builtin_delAttr), METHOD_FASTCALL} // 674

static KafObject* builtin_delAttrImpl(KafObject*, KafObject*, KafObject*);

static KafObject* builtin_delAttr(KafObject* _module,
	KafObject* const* _args, KafSizeT _nargs) { // 680
	KafObject* returnValue{};
	KafObject* obj{};
	KafObject* name{};

	if (!_KAFARG_CHECKPOSITIONAL("احذف_صفة", _nargs, 2, 2)) {
		goto exit;
	}
	obj = _args[0];
	name = _args[1];
	returnValue = builtin_delAttrImpl(_module, obj, name);

exit:
	return returnValue;
}


#define BUILTIN_LOCALS_METHODDEF    \
    {"اسماء_محلية", (KafCPPFunction)builtin_locals, METHOD_NOARGS} // 788

static KafObject* builtin_localsImpl(KafObject*);

static KafObject* builtin_locals(KafObject* _module, KafObject* KAF_UNUSED(_ignored)) { // 795
	return builtin_localsImpl(_module);
}



#define BUILTIN_LEN_METHODDEF {"طول", (KafCPPFunction)builtin_len, METHOD_O} // 771




#define BUILTIN_ORD_METHODDEF    \
    {"رمز", (KafCPPFunction)builtin_ord, METHOD_O} // 818




#define BUILTIN_PRINT_METHODDEF {"اطبع", KAF_CPPFUNCTION_CAST(builtin_print), METHOD_FASTCALL | METHOD_KEYWORDS} // 900



static KafObject* builtin_printImpl(KafObject*, KafObject* const*,
	KafSizeT, KafObject*, KafObject*, KafObject*, KafIntT); // 904

static KafObject* builtin_print(KafObject* _module, KafObject* const* _args,
	KafSizeT _nargs, KafObject* _kwnames) { // 907

	KafObject* returnValue = nullptr;
#define NUM_KEYWORDS 4
	static class {
	public:
		KafGCHead thisNotUsed{};
		KAFOBJECT_VAR_HEAD;
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_STR(Sep), &KAF_STR(End), &KAF_ID(File), &KAF_STR(Flush), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)


	static const char* const keywords[] = { "الفاصل", "النهاية", "File", "مباشر", nullptr };
	static KafArgParser _parser = {
		.keywords = keywords,
		.fname = "اطبع",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[4]{};
	KafObject* const* fastargs{};
	KafSizeT noptargs = 0 + (_kwnames ? KAFTUPLE_GET_SIZE(_kwnames) : 0) - 0;
	KafObject* const* __clinicArgs{};
	KafSizeT argsLength{};
	KafObject* sep = KAF_NONE;
	KafObject* end = KAF_NONE;
	KafObject* file = KAF_NONE;
	KafIntT flush = 0;

	fastargs = _KAFARG_UNPACKKEYWORDS(_args, _nargs, nullptr, _kwnames, &_parser,
		/*minpos*/ 0, /*maxpos*/ 0, /*minkw*/ 0, /*varpos*/ 1, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	if (!noptargs) {
		goto skip_optional_kwonly;
	}
	if (fastargs[0]) {
		sep = fastargs[0];
		if (!--noptargs) {
			goto skip_optional_kwonly;
		}
	}
	if (fastargs[1]) {
		end = fastargs[1];
		if (!--noptargs) {
			goto skip_optional_kwonly;
		}
	}
	if (fastargs[2]) {
		file = fastargs[2];
		if (!--noptargs) {
			goto skip_optional_kwonly;
		}
	}
	flush = kafObject_isTrue(fastargs[3]);
	if (flush < 0) {
		goto exit;
	}
skip_optional_kwonly:
	__clinicArgs = _args;
	argsLength = _nargs;
	returnValue = builtin_printImpl(_module, __clinicArgs, argsLength, sep, end, file, flush);

exit:
	return returnValue;
}






// 994
#define BUILTIN_INPUT_METHODDEF    \
    {"ادخل", KAF_CPPFUNCTION_CAST(builtin_input), METHOD_FASTCALL /*, builtin_input__doc__*/}

static KafObject* builtin_inputImpl(KafObject*, KafObject*); // 997

static KafObject* builtin_input(KafObject* _module,
	KafObject* const* _args, KafSizeT _nargs) { // 1000
	KafObject* return_value = nullptr;
	KafObject* prompt = nullptr;

	if (!_KAFARG_CHECKPOSITIONAL("ادخل", _nargs, 0, 1)) {
		goto exit;
	}
	if (_nargs < 1) {
		goto skip_optional;
	}
	prompt = _args[0];
skip_optional:
	return_value = builtin_inputImpl(_module, prompt);

exit:
	return return_value;
}


#define BUILTIN_ROUND_METHODDEF    \
    {"قرب", KAF_CPPFUNCTION_CAST(builtin_round), METHOD_FASTCALL|METHOD_KEYWORDS}

static KafObject* builtin_roundImpl(KafObject*, KafObject*, KafObject*);

static KafObject* builtin_round(KafObject* module,
	KafObject* const* args, KafSizeT nargs, KafObject* kwnames) { // 1055

	KafObject* returnValue{};

#  define KWTUPLE nullptr

	static const char* const _keywords[] = { "رقم", "عدد_الارقام", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "قرب",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[2]{};
	KafSizeT noptargs = nargs + (kwnames ? KAFTUPLE_GET_SIZE(kwnames) : 0) - 1;
	KafObject* number{};
	KafObject* ndigits = KAF_NONE;

	args = _KAFARG_UNPACKKEYWORDS(args, nargs, nullptr, kwnames, &_parser,
		/*minpos*/ 1, /*maxpos*/ 2, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!args) {
		goto exit;
	}
	number = args[0];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	ndigits = args[1];
skip_optional_pos:
	returnValue = builtin_roundImpl(module, number, ndigits);

exit:
	return returnValue;
}



// 1106
#define BUILTIN_SUM_METHODDEF    \
    {"اجمع", KAF_CPPFUNCTION_CAST(builtin_sum), METHOD_FASTCALL|METHOD_KEYWORDS}

static KafObject* builtin_sumImpl(KafObject*, KafObject*, KafObject*);

static KafObject* builtin_sum(KafObject* _module, KafObject *const* _args,
	KafSizeT _nargs, KafObject* _kwNames) { // 1112
	KafObject* return_value = nullptr;

#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)
#define NUM_KEYWORDS 1
	static struct {
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD{};
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
			.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
			.item = { &KAF_ID(Start), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

#else 
#  define KWTUPLE nullptr
#endif

	static const char * const _keywords[] = {"", "Start", nullptr};
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "اجمع",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[2]{};
	KafSizeT noptargs = _nargs + (_kwNames ? KAFTUPLE_GET_SIZE(_kwNames) : 0) - 1;
	KafObject* iterable{};
	KafObject* start{};

	_args = _KAFARG_UNPACKKEYWORDS(_args, _nargs, nullptr, _kwNames, &_parser,
		/*minpos*/ 1, /*maxpos*/ 2, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!_args) {
		goto exit;
	}
	iterable = _args[0];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	start = _args[1];
skip_optional_pos:
	return_value = builtin_sumImpl(_module, iterable, start);

exit:
	return return_value;
}



#define BUILTIN_ISINSTANCE_METHODDEF    \
    {"هل_نوع", KAF_CPPFUNCTION_CAST(builtin_isInstance), METHOD_FASTCALL}

static KafObject * builtin_isInstanceImpl(KafObject*, KafObject*, KafObject*);

static KafObject * builtin_isInstance(KafObject *module, KafObject *const *args,
	KafSizeT nargs) { // 1172
	KafObject *returnValue{};
	KafObject *obj{};
	KafObject *classOrTuple{};

	if (!_KAFARG_CHECKPOSITIONAL("هل_نوع", nargs, 2, 2)) {
		goto exit;
	}
	obj = args[0];
	classOrTuple = args[1];
	returnValue = builtin_isInstanceImpl(module, obj, classOrTuple);

exit:
	return returnValue;
}
