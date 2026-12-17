#include "KafCore_Abstract.h"
#include "KafCore_ModSupport.h"  





// 147
#define UNICODE_COUNT_METHODDEF    \
    {"كم", KAF_CPPFUNCTION_CAST(uStr_count), METHOD_FASTCALL},

static KafSizeT uStr_countImpl(KafObject*, KafObject*, KafSizeT, KafSizeT);

static KafObject* uStr_count(KafObject* str, KafObject*const* args, KafSizeT nargs) { // 154
	KafObject* returnValue{};
	KafObject* substr{};
	KafSizeT start = 0;
	KafSizeT end = KAF_SIZET_MAX;
	KafSizeT returnValue_;

	if (!_KAFARG_CHECKPOSITIONAL("كم", nargs, 1, 3)) {
		goto exit;
	}
	if (!KAFUSTR_CHECK(args[0])) {
		//_kafArg_badArgument("كم", "argument 1", "str", args[0]);
		goto exit;
	}
	substr = args[0];
	if (nargs < 2) {
		goto skip_optional;
	}
	if (!_kafEval_sliceIndex(args[1], &start)) {
		goto exit;
	}
	if (nargs < 3) {
		goto skip_optional;
	}
	if (!_kafEval_sliceIndex(args[2], &end)) {
		goto exit;
	}
skip_optional:
	returnValue_ = uStr_countImpl(str, substr, start, end);
	if ((returnValue_ == -1) and kafErr_occurred()) {
		goto exit;
	}
	returnValue = kafLong_fromSizeT(returnValue_);

exit:
	return returnValue;
}





// 368
#define UNICODE_FIND_METHODDEF    \
    {"اوجد", KAF_CPPFUNCTION_CAST(uStr_find), METHOD_FASTCALL},

static KafSizeT uStr_findImpl(KafObject*, KafObject*, KafSizeT, KafSizeT);

static KafObject* uStr_find(KafObject* str,
	KafObject *const* args, KafSizeT nargs) {
	KafObject* returnValue{};
	KafObject* substr{};
	KafSizeT start = 0;
	KafSizeT end = KAF_SIZET_MAX;
	KafSizeT returnValue_{};

	if (!_kafArg_checkPositional("اوجد", nargs, 1, 3)) {
		goto exit;
	}
	if (!KAFUSTR_CHECK(args[0])) {
		//_kafArg_badArgument("find", "argument 1", "str", args[0]);
		goto exit;
	}
	substr = args[0];
	if (nargs < 2) {
		goto skip_optional;
	}
	if (!_kafEval_sliceIndex(args[1], &start)) {
		goto exit;
	}
	if (nargs < 3) {
		goto skip_optional;
	}
	if (!_kafEval_sliceIndex(args[2], &end)) {
		goto exit;
	}
skip_optional:
	returnValue_ = uStr_findImpl(str, substr, start, end);
	if ((returnValue_ == -1) and kafErr_occurred()) {
		goto exit;
	}
	returnValue = kafLong_fromSizeT(returnValue_);

exit:
	return returnValue;
}




// 482
#define UNICODE_ISASCII_METHODDEF    \
    {"هل_ترميز_بدائي", (KafCPPFunction)uStr_isascii, METHOD_NOARGS},

static KafObject* uStr_isasciiImpl(KafObject*);

static KafObject* uStr_isascii(KafObject* self,
	KafObject* KAF_UNUSED(ignored)) {
	return uStr_isasciiImpl(self);
}





// 608
#define UNICODE_ISALNUM_METHODDEF    \
    {"هل_حرف_عدد", (KafCPPFunction)uStr_isalnum, METHOD_NOARGS},

static KafObject* uStr_isalnumImpl(KafObject*);

static KafObject* uStr_isalnum(KafObject* self,
	KafObject* KAF_UNUSED(ignored)) { // 614
	return uStr_isalnumImpl(self);
}




// 734
#define UNICODE_JOIN_METHODDEF {"اربط", (KafCPPFunction)uStr_join, METHOD_O},


// 794
#define UNICODE_LOWER_METHODDEF    \
    {"حرف_صغير", (KafCPPFunction)uStr_lower, METHOD_NOARGS},

static KafObject* uStr_lowerImpl(KafObject*);

static KafObject* uStr_lower(KafObject* _self,
	KafObject* KAF_UNUSED(ignored)) {
	return uStr_lowerImpl(_self);
}


// 814
#define UNICODE_STRIP_METHODDEF    \
    {"جرد", KAF_CPPFUNCTION_CAST(uStr_strip), METHOD_FASTCALL},

static KafObject* uStr_stripImpl(KafObject*, KafObject*);

static KafObject* uStr_strip(KafObject* _self,
	KafObject* const* _args, KafSizeT _nargs) { // 820
	KafObject* returnValue{};
	KafObject* chars = KAF_NONE;

	if (!_KAFARG_CHECKPOSITIONAL("جرد", _nargs, 0, 1)) {
		goto exit;
	}
	if (_nargs < 1) {
		goto skip_optional;
	}
	chars = _args[0];
skip_optional:
	returnValue = uStr_stripImpl(_self, chars);

exit:
	return returnValue;
}

// 848
#define UNICODE_LSTRIP_METHODDEF    \
    {"جرد_يسار", KAF_CPPFUNCTION_CAST(uStr_lStrip), METHOD_FASTCALL},

static KafObject* uStr_lStripImpl(KafObject*, KafObject*);

static KafObject* uStr_lStrip(KafObject* _self,
	KafObject* const* _args, KafSizeT _nargs) { // 854
	KafObject* returnValue{};
	KafObject* chars = KAF_NONE;

	if (!_KAFARG_CHECKPOSITIONAL("جرد_يسار", _nargs, 0, 1)) {
		goto exit;
	}
	if (_nargs < 1) {
		goto skip_optional;
	}
	chars = _args[0];
skip_optional:
	returnValue = uStr_lStripImpl(_self, chars);

exit:
	return returnValue;
}

// 882
#define UNICODE_RSTRIP_METHODDEF    \
    {"جرد_يمين", KAF_CPPFUNCTION_CAST(uStr_rStrip), METHOD_FASTCALL},

static KafObject* uStr_rStripImpl(KafObject*, KafObject*);

static KafObject* uStr_rStrip(KafObject* _self,
	KafObject* const* _args, KafSizeT _nargs) { // 888
	KafObject* returnValue{};
	KafObject* chars = KAF_NONE;

	if (!_KAFARG_CHECKPOSITIONAL("جرد_يمين", _nargs, 0, 1)) {
		goto exit;
	}
	if (_nargs < 1) {
		goto skip_optional;
	}
	chars = _args[0];
skip_optional:
	returnValue = uStr_rStripImpl(_self, chars);

exit:
	return returnValue;
}




// 919
#define UNICODE_REPLACE_METHODDEF    \
    {"استبدل", KAF_CPPFUNCTION_CAST(unicode_replace), METHOD_FASTCALL|METHOD_KEYWORDS},

static KafObject* unicode_replaceImpl(KafObject*, KafObject*, KafObject*, KafSizeT);

static KafObject* unicode_replace(KafObject* self, KafObject* const* args,
	KafSizeT nargs, KafObject* kwnames) { // 926
	KafObject* return_value = nullptr;
#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)

#define NUM_KEYWORDS 1
	static struct {
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD;
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_ID(Count), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

#else 
#  define KWTUPLE nullptr
#endif

	static const char* const _keywords[] = { "", "", "التكرار", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "استبدل",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[3]{};
	KafSizeT noptargs = nargs + (kwnames ? KAFTUPLE_GET_SIZE(kwnames) : 0) - 2;
	KafObject* old{};
	KafObject* new_{};
	KafSizeT count = -1;

	args = _KAFARG_UNPACKKEYWORDS(args, nargs, nullptr, kwnames, &_parser,
		/*minpos*/ 2, /*maxpos*/ 3, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!args) {
		goto exit;
	}
	if (!KAFUSTR_CHECK(args[0])) {
		//_kafArg_badArgument("replace", "argument 1", "str", args[0]);
		goto exit;
	}
	old = args[0];
	if (!KAFUSTR_CHECK(args[1])) {
		//_kafArg_badArgument("replace", "argument 2", "str", args[1]);
		goto exit;
	}
	new_ = args[1];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	{
		KafSizeT ival = -1;
		KafObject* iobj = _kafNumber_index(args[2]);
		if (iobj != nullptr) {
			ival = kafLong_asSizeT(iobj);
			KAF_DECREF(iobj);
		}
		if (ival == -1 and kafErr_occurred()) {
			goto exit;
		}
		count = ival;
	}
skip_optional_pos:
	return_value = unicode_replaceImpl(self, old, new_, count);

exit:
	return return_value;
}




// 1009
#define UNICODE_REMOVEPREFIX_METHODDEF    \
    {"ازل_سابقة", (KafCPPFunction)uStr_removePrefix, METHOD_O},

static KafObject* uStr_removePrefixImpl(KafObject*, KafObject*);

static KafObject* uStr_removePrefix(KafObject* _self, KafObject* _arg) {
    KafObject* returnValue{};
    KafObject* prefix{};

    if (!KAFUSTR_CHECK(_arg)) {
        // _kafArg_badArgument("ازل_سابقة", "وسيط", "نص", _arg);
        goto exit;
    }
    prefix = _arg;
    returnValue = uStr_removePrefixImpl(_self, prefix);

exit:
    return returnValue;
}

// 1042
#define UNICODE_REMOVESUFFIX_METHODDEF    \
    {"ازل_لاحقة", (KafCPPFunction)uStr_removeSuffix, METHOD_O},

static KafObject* uStr_removeSuffixImpl(KafObject*, KafObject*);

static KafObject* uStr_removeSuffix(KafObject* _self,
	KafObject* _arg) { // 1048
    KafObject* returnValue{};
    KafObject* suffix{};

    if (!KAFUSTR_CHECK(_arg)) {
        // _kafArg_badArgument("ازل_لاحقة", "وسيط", "نص", _arg);
        goto exit;
    }
    suffix = _arg;
    returnValue = uStr_removeSuffixImpl(_self, suffix);

exit:
    return returnValue;
}





// 1245
#define UNICODE_SPLIT_METHODDEF    \
    {"افصل", KAF_CPPFUNCTION_CAST(uStr_split), METHOD_FASTCALL|METHOD_KEYWORDS},

static KafObject* uStr_splitImpl(KafObject*, KafObject*, KafSizeT);

static KafObject* uStr_split(KafObject* _self, KafObject* const* _args,
	KafSizeT _nargs, KafObject* _kwnames) { // 1251
	KafObject* returnValue = nullptr;

#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)
#define NUM_KEYWORDS 2
	static struct {
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD{};
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_STR(Sep), &KAF_STR(MaxSplit), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

#else 
#  define KWTUPLE nullptr
#endif

	static const char* const _keywords[] = { "الفاصل", "التكرار", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "افصل",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[2];
	KafSizeT noptargs = _nargs + (_kwnames ? KAFTUPLE_GET_SIZE(_kwnames) : 0) - 0;
	KafObject* sep = KAF_NONE;
	KafSizeT maxsplit = -1;

	_args = _KAFARG_UNPACKKEYWORDS(_args, _nargs, nullptr, _kwnames, &_parser,
		/*minpos*/ 0, /*maxpos*/ 2, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!_args) {
		goto exit;
	}
	if (!noptargs) {
		goto skip_optional_pos;
	}
	if (_args[0]) {
		sep = _args[0];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	{
		KafSizeT ival = -1;
		KafObject* iobj = _kafNumber_index(_args[1]);
		if (iobj != NULL) {
			ival = kafLong_asSizeT(iobj);
			KAF_DECREF(iobj);
		}
		if (ival == -1 and kafErr_occurred()) {
			goto exit;
		}
		maxsplit = ival;
	}
skip_optional_pos:
	returnValue = uStr_splitImpl(_self, sep, maxsplit);

exit:
	return returnValue;
}




// 1330
#define UNICODE_PARTITION_METHODDEF    \
    {"اقسم", (KafCPPFunction)uStr_partition, METHOD_O},

#define UNICODE_RPARTITION_METHODDEF    \
    {"اقسم_ع", (KafCPPFunction)uStr_rpartition, METHOD_O},


// 1367
#define UNICODE_RSPLIT_METHODDEF    \
    {"افصل_ع", KAF_CPPFUNCTION_CAST(uStr_rsplit), METHOD_FASTCALL|METHOD_KEYWORDS},

static KafObject* uStr_rsplitImpl(KafObject*, KafObject*, KafSizeT);

static KafObject* uStr_rsplit(KafObject* self, KafObject *const* args,
	KafSizeT nargs, KafObject* kwnames) { // 1373
	KafObject* returnValue = nullptr;

#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)
#define NUM_KEYWORDS 2
	static struct {
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD{};
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
			.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
			.item = { &KAF_STR(Sep), &KAF_STR(MaxSplit), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)
#else 
#  define KWTUPLE nullptr
#endif

	static const char * const _keywords[] = {"الفاصل", "التكرار", nullptr};
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "افصل_ع",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject *argsbuf[2];
	KafSizeT noptargs = nargs + (kwnames ? KAFTUPLE_GET_SIZE(kwnames) : 0) - 0;
	KafObject* sep = KAF_NONE;
	KafSizeT maxsplit = -1;

	args = _KAFARG_UNPACKKEYWORDS(args, nargs, nullptr, kwnames, &_parser,
		/*minpos*/ 0, /*maxpos*/ 2, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!args) {
		goto exit;
	}
	if (!noptargs) {
		goto skip_optional_pos;
	}
	if (args[0]) {
		sep = args[0];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	{
		KafSizeT ival = -1;
		KafObject* iobj = _kafNumber_index(args[1]);
		if (iobj != nullptr) {
			ival = kafLong_asSizeT(iobj);
			KAF_DECREF(iobj);
		}
		if (ival == -1 and kafErr_occurred()) {
			goto exit;
		}
		maxsplit = ival;
	}
skip_optional_pos:
	returnValue = uStr_rsplitImpl(self, sep, maxsplit);

exit:
	return returnValue;
}







// 1670
#define UNICODE_STARTSWITH_METHODDEF    \
    {"يبدا_ب", KAF_CPPFUNCTION_CAST(uStr_startsWith), METHOD_FASTCALL},

static KafObject* uStr_startsWithImpl(KafObject*, KafObject*, KafSizeT, KafSizeT);

static KafObject* uStr_startsWith(KafObject* _self,
	KafObject* const* _args, KafSizeT _nargs) { // 1677
	KafObject* returnValue{};
	KafObject* subobj{};
	KafSizeT start = 0;
	KafSizeT end = KAF_SIZET_MAX;

	if (!_KAFARG_CHECKPOSITIONAL("يبدا_ب", _nargs, 1, 3)) {
		goto exit;
	}
	subobj = _args[0];
	if (_nargs < 2) {
		goto skip_optional;
	}
	if (!_kafEval_sliceIndex(_args[1], &start)) {
		goto exit;
	}
	if (_nargs < 3) {
		goto skip_optional;
	}
	if (!_kafEval_sliceIndex(_args[2], &end)) {
		goto exit;
	}
skip_optional:
	returnValue = uStr_startsWithImpl(_self, subobj, start, end);

exit:
	return returnValue;
}

// 1721
#define UNICODE_ENDSWITH_METHODDEF    \
    {"ينتهي_ب", KAF_CPPFUNCTION_CAST(uStr_endsWith), METHOD_FASTCALL},

static KafObject* uStr_endsWithImpl(KafObject*, KafObject*, KafSizeT, KafSizeT);

static KafObject* uStr_endsWith(KafObject* self,
	KafObject* const* args, KafSizeT nargs) { // 1728
	KafObject* returnValue{};
	KafObject* subobj{};
	KafSizeT start = 0;
	KafSizeT end = KAF_SIZET_MAX;

	if (!_KAFARG_CHECKPOSITIONAL("ينتهي_ب", nargs, 1, 3)) {
		goto exit;
	}
	subobj = args[0];
	if (nargs < 2) {
		goto skip_optional;
	}
	if (!_kafEval_sliceIndex(args[1], &start)) {
		goto exit;
	}
	if (nargs < 3) {
		goto skip_optional;
	}
	if (!_kafEval_sliceIndex(args[2], &end)) {
		goto exit;
	}
skip_optional:
	returnValue = uStr_endsWithImpl(self, subobj, start, end);

exit:
	return returnValue;
}




// 1759
#define UNICODE___FORMAT___METHODDEF    \
    {"__تنسيق__", (KafCPPFunction)uStr___format__, METHOD_O},

static KafObject* uStr___format__Impl(KafObject*, KafObject*);

static KafObject* uStr___format__(KafObject* _self, KafObject* _arg) { // 1765
	KafObject* returnValue{};
	KafObject* formatSpec{};

	if (!KAFUSTR_CHECK(_arg)) {
		//_kafArg_badArgument("__تنسيق__", "وسيط", "نص", _arg);
		goto exit;
	}
	formatSpec = _arg;
	returnValue = uStr___format__Impl(_self, formatSpec);

exit:
	return returnValue;
}












// 1806
static KafObject* uStr_newImpl(KafTypeObject*, KafObject*, const char*, const char*);

static KafObject* uStr_new(KafTypeObject* type, KafObject* args, KafObject* kwargs) { // 1810
	KafObject* returnValue = nullptr;

#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)
#define NUM_KEYWORDS 3
	static struct {
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD{};
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_STR(Object), &KAF_ID(Encoding), &KAF_ID(Errors), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

#else 
#  define KWTUPLE nullptr
#endif

	static const char* const _keywords[] = { "كائن", "Encoding", "Errors", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "نص",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[3]{};
	KafObject* const* fastargs{};
	KafSizeT nargs = KAFTUPLE_GET_SIZE(args);
	KafSizeT noptargs = nargs + (kwargs ? KAFDICT_GET_SIZE(kwargs) : 0) - 0;
	KafObject* x = nullptr;
	const char* encoding = nullptr;
	const char* errors = nullptr;

	fastargs = _KAFARG_UNPACKKEYWORDS(KAFTUPLE_CAST(args)->item, nargs, kwargs, nullptr, &_parser,
		/*minpos*/ 0, /*maxpos*/ 3, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	if (!noptargs) {
		goto skip_optional_pos;
	}
	if (fastargs[0]) {
		x = fastargs[0];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (fastargs[1]) {
		if (!KAFUSTR_CHECK(fastargs[1])) {
			//_kafArg_badArgument("نص", "وسيط 'ترميز'", "نص", fastargs[1]);
			goto exit;
		}
		KafSizeT encodingLength{};
		encoding = kafUStr_asUTF8AndSize(fastargs[1], &encodingLength);
		if (encoding == nullptr) {
			goto exit;
		}
		if (strlen(encoding) != (size_t)encodingLength) {
			kafErr_setString(_kafExcValueError_, "يحتوي حرف فارغ");
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (!KAFUSTR_CHECK(fastargs[2])) {
		//_kafArg_badArgument("نص", "وسيط 'اخطاء'", "نص", fastargs[2]);
		goto exit;
	}
	KafSizeT errorsLength;
	errors = kafUStr_asUTF8AndSize(fastargs[2], &errorsLength);
	if (errors == nullptr) {
		goto exit;
	}
	if (strlen(errors) != (size_t)errorsLength) {
		kafErr_setString(_kafExcValueError_, "يحتوي حرف فارغ");
		goto exit;
	}
skip_optional_pos:
	returnValue = uStr_newImpl(type, x, encoding, errors);

exit:
	return returnValue;
}
