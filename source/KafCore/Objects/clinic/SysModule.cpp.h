















// 81
#define SYS_EXCEPTHOOK_METHODDEF    \
    {"خطاف_الخلل", KAF_CPPFUNCTION_CAST(sys_excepthook), METHOD_FASTCALL}

static KafObject* sys_excepthookImpl(KafObject* module, KafObject* exctype,
	KafObject* value, KafObject* traceback);

static KafObject* sys_excepthook(KafObject* module, KafObject* const* args, KafSizeT nargs) { // 88
	KafObject* return_value = nullptr;
	KafObject* exctype;
	KafObject* value;
	KafObject* traceback;

	if (!_KAFARG_CHECKPOSITIONAL("خطاف_الخلل", nargs, 3, 3)) {
		goto exit;
	}
	exctype = args[0];
	value = args[1];
	traceback = args[2];
	return_value = sys_excepthookImpl(module, exctype, value, traceback);

exit:
	return return_value;
}








// 229
#define SYS_EXIT_METHODDEF    \
    {"اخرج", KAF_CPPFUNCTION_CAST(sys_exit), METHOD_FASTCALL}

static KafObject* sys_exitImpl(KafObject*, KafObject*);

static KafObject* sys_exit(KafObject* _module,
	KafObject* const* _args, KafSizeT _nargs) { // 235
	KafObject* returnValue{};
	KafObject* status = KAF_NONE;

	if (!_KAFARG_CHECKPOSITIONAL("اخرج", _nargs, 0, 1)) {
		goto exit;
	}
	if (_nargs < 1) {
		goto skip_optional;
	}
	status = _args[0];
skip_optional:
	returnValue = sys_exitImpl(_module, status);

exit:
	return returnValue;
}
