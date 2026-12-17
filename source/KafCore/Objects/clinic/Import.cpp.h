#include "KafCore_ModSupport.h"



// 122
#define _IMP_CREATE_BUILTIN_METHODDEF    \
    {"انشئ_ضمني", (KafCPPFunction)_imp_createBuiltin, METHOD_O},


// 131
#define _IMP_EXTENSION_SUFFIXES_METHODDEF    \
    {"لاحقات_الامتداد", (KafCPPFunction)_imp_extensionSuffixes, METHOD_NOARGS},

static KafObject* _imp_extensionSuffixesImpl(KafObject*);

static KafObject* _imp_extensionSuffixes(KafObject* _module,
	KafObject* KAF_UNUSED(ignored)) { // 137
	return _imp_extensionSuffixesImpl(_module);
}



// 186
#define _IMP_FIND_FROZEN_METHODDEF    \
    {"اوجد_مصرف", KAF_CPPFUNCTION_CAST(_imp_findFrozen), METHOD_FASTCALL|METHOD_KEYWORDS},

static KafObject* _imp_findFrozenImpl(KafObject*, KafObject*, KafIntT);

static KafObject* _imp_findFrozen(KafObject* module, KafObject* const* args,
	KafSizeT nargs, KafObject* kwnames) { // 192
	KafObject* returnValue = nullptr;

#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)
#define NUM_KEYWORDS 1
	static struct {
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD{};
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
			.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
			.item = { &KAF_ID(WithData), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

#else  // !KAF_BUILD_CORE
#  define KWTUPLE nullptr
#endif  // !KAF_BUILD_CORE

	static const char * const _keywords[] = {"", "WithData", nullptr};
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "اوجد_مصرف",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[2]{};
	KafSizeT noptargs = nargs + (kwnames ? KAFTUPLE_GET_SIZE(kwnames) : 0) - 1;
	KafObject* name{};
	KafIntT withdata = 0;

	args = _KAFARG_UNPACKKEYWORDS(args, nargs, nullptr, kwnames, &_parser,
		/*minpos*/ 1, /*maxpos*/ 1, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!args) {
		goto exit;
	}
	if (!KAFUSTR_CHECK(args[0])) {
		//_kafArg_badArgument("اوجد_مصرف", "argument 1", "str", args[0]);
		goto exit;
	}
	name = args[0];
	if (!noptargs) {
		goto skip_optional_kwonly;
	}
	withdata = kafObject_isTrue(args[1]);
	if (withdata < 0) {
		goto exit;
	}
skip_optional_kwonly:
	returnValue = _imp_findFrozenImpl(module, name, withdata);

exit:
	return returnValue;
}



// 256
#define _IMP_GET_FROZEN_OBJECT_METHODDEF    \
    {"اجلب_كائن_مصرف", KAF_CPPFUNCTION_CAST(_imp_getFrozenObject), METHOD_FASTCALL},

static KafObject* _imp_getFrozenObjectImpl(KafObject*, KafObject*, KafObject*);

static KafObject* _imp_getFrozenObject(KafObject* _module,
	KafObject* const* _args, KafSizeT _nargs) { // 263
	KafObject* returnValue = nullptr;
	KafObject* name{};
	KafObject* dataobj = KAF_NONE;

	if (!_KAFARG_CHECKPOSITIONAL("اجلب_كائن_مصرف", _nargs, 1, 2)) {
		goto exit;
	}
	if (!KAFUSTR_CHECK(_args[0])) {
		//_kafArg_badArgument("اجلب_كائن_مصرف", "argument 1", "نص", _args[0]);
		goto exit;
	}
	name = _args[0];
	if (_nargs < 2) {
		goto skip_optional;
	}
	dataobj = _args[1];
skip_optional:
	returnValue = _imp_getFrozenObjectImpl(_module, name, dataobj);

exit:
	return returnValue;
}








// 324
#define _IMP_IS_BUILTIN_METHODDEF    \
    {"هل_ضمني", (KafCPPFunction)_imp_isBuiltin, METHOD_O},

static KafObject* _imp_isBuiltinImpl(KafObject*, KafObject*);

static KafObject* _imp_isBuiltin(KafObject* _module, KafObject* _arg) { // 330
	KafObject* returnValue = nullptr;
	KafObject* name{};

	if (!KAFUSTR_CHECK(_arg)) {
		//_kafArg_badArgument("is_builtin", "argument", "str", _arg);
		goto exit;
	}
	name = _arg;
	returnValue = _imp_isBuiltinImpl(_module, name);

exit:
	return returnValue;
}

// 353
#define _IMP_IS_FROZEN_METHODDEF    \
    {"هل_مصرف", (KafCPPFunction)_imp_isFrozen, METHOD_O},

static KafObject* _imp_isFrozenImpl(KafObject*, KafObject*);

static KafObject* _imp_isFrozen(KafObject* _module,
	KafObject* _arg) { // 359
	KafObject* returnValue = nullptr;
	KafObject* name{};

	if (!KAFUSTR_CHECK(_arg)) {
		//_kafArg_badArgument("is_frozen", "argument", "str", _arg);
		goto exit;
	}
	name = _arg;
	returnValue = _imp_isFrozenImpl(_module, name);

exit:
	return returnValue;
}



#if defined(HAVE_DYNAMIC_LOADING) // 456


#define _IMP_CREATE_DYNAMIC_METHODDEF    \
    {"انشئ_حيوي", KAF_CPPFUNCTION_CAST(_imp_createDynamic), METHOD_FASTCALL},

static KafObject* _imp_createDynamicImpl(KafObject*, KafObject*, KafObject*);

static KafObject* _imp_createDynamic(KafObject* _module,
	KafObject* const* _args, KafSizeT _nargs) { // 470
	KafObject* returnValue{};
	KafObject* spec{};
	KafObject* file{};

	if (!_KAFARG_CHECKPOSITIONAL("انشئ_حيوي", _nargs, 1, 2)) {
		goto exit;
	}
	spec = _args[0];
	if (_nargs < 2) {
		goto skip_optional;
	}
	file = _args[1];
skip_optional:
	returnValue = _imp_createDynamicImpl(_module, spec, file);

exit:
	return returnValue;
}

#endif /* defined(HAVE_DYNAMIC_LOADING) */



// 502
#define _IMP_EXEC_DYNAMIC_METHODDEF    \
    {"نفذ_حيوي", (KafCPPFunction)_imp_execDynamic, METHOD_O},

static KafIntT _imp_execDynamicImpl(KafObject*, KafObject*);

static KafObject* _imp_execDynamic(KafObject* _module, KafObject* _mod) { // 508
	KafObject* returnValue{};
	KafIntT _returnValue{};

	_returnValue = _imp_execDynamicImpl(_module, _mod);
	if ((_returnValue == -1) and kafErr_occurred()) {
		goto exit;
	}
	returnValue = kafLong_fromLong((long)_returnValue);

exit:
	return returnValue;
}


// 530
#define _IMP_EXEC_BUILTIN_METHODDEF    \
    {"نفذ_ضمني", (KafCPPFunction)_imp_execBuiltin, METHOD_O},

static KafIntT _imp_execBuiltinImpl(KafObject*, KafObject*);

static KafObject* _imp_execBuiltin(KafObject* _module, KafObject* _mod) { // 538
	KafObject* returnValue{};
	KafIntT _returnValue{};

	_returnValue = _imp_execBuiltinImpl(_module, _mod);
	if ((_returnValue == -1) and kafErr_occurred()) {
		goto exit;
	}
	returnValue = kafLong_fromLong((long)_returnValue);

exit:
	return returnValue;
}


//* kaf //* delete //* todo
#define _IMP_PRINT   \
    {"طبع", (KafCPPFunction)_imp_print, METHOD_O},

static KafObject* _imp_printImpl(KafObject*, KafObject*);

static KafObject* _imp_print(KafObject* _module, KafObject* _arg) { //* kaf //* delete //* todo
	KafObject* returnValue = nullptr;
	KafObject* name{};

	if (!KAFUSTR_CHECK(_arg)) {
		//_kafArg_badArgument("is_builtin", "argument", "str", _arg);
		goto exit;
	}
	name = _arg;
	returnValue = _imp_printImpl(_module, name);

exit:
	return returnValue;
}
