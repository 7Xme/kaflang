#include "kaf.h"

#include "KafCore_Audit.h"
#include "KafCore_Call.h"
#include "KafCore_Exceptions.h"
#include "KafCore_FileUtils.h"
#include "KafCore_FloatObject.h"
#include "KafCore_FreeList.h"
#include "KafCore_Import.h"
#include "KafCore_PathConfig.h"
#include "KafCore_Errors.h"
#include "KafCore_InitConfig.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_Memory.h"
#include "KafCore_State.h"
#include "KafCore_Runtime.h"
#include "KafCore_RuntimeInit.h"
#include "KafCore_SysModule.h"



#ifdef HAVE_SIGNAL_H
#  include <signal.h>             // SIG_IGN
#endif


#define PUTS(_fd, _str) (void)_kaf_writeNoRaise(_fd, _str, (KafIntT)strlen(_str))


static KafStatus init_setBuiltinsOpen(void); // 72
static KafStatus init_sysStreams(KafThread* _thread); // 73




KafRuntime _kafRuntime_ = KAF_RUNTIMESTATE_INIT(_kafRuntime_); // 103

static KafIntT runtimeInitialized = 0; // 110

KafStatus _kafRuntime_initialize() { // 112
	if (runtimeInitialized) return KAFSTATUS_OK();

	runtimeInitialized = 1;

	return _kafRuntimeState_init(&_kafRuntime_);
}


void _kafRuntime_finalize(void) { // 129
	_kafRuntimeState_fini(&_kafRuntime_);
	runtimeInitialized = 0;
}

KafIntT _kaf_legacyLocaleDetected(KafIntT _warn) { // 185
#ifndef _WINDOWS
	if (!_warn) {
		const char* localeOverride = getenv("LC_ALL");
		if (localeOverride != nullptr and *localeOverride != '\0') {
			return 0;
		}
	}

	const char* ctypeLoc = setlocale(LC_CTYPE, nullptr);
	return ctypeLoc != nullptr and strcmp(ctypeLoc, "C") == 0;
#else
	/* Windows uses code pages instead of locales, so no locale is legacy */
	return 0;
#endif
}


class LocaleCoercionTarget { // 228
public:
	const char* localeName{};
};

static LocaleCoercionTarget _TargetLocales_[] = { // 232
	{"C.UTF-8"},
	{"C.utf8"},
	{"UTF-8"},
	{nullptr}
};

KafIntT _kaf_isLocaleCoercionTarget(const char* _ctypeLoc) { // 240
	const LocaleCoercionTarget* target = nullptr;
	for (target = _TargetLocales_; target->localeName; target++) {
		if (strcmp(_ctypeLoc, target->localeName) == 0) {
			return 1;
		}
	}
	return 0;
}

// 253
#ifdef KAF_COERCE_C_LOCALE
static const char _cLocaleCoercionWarning_[] =
"Kaf detected LC_CTYPE=C: LC_CTYPE coerced to %.20s (set another locale "
"or KAFCOERCECLOCALE=0 to disable this locale coercion behavior).\n";

static KafIntT _coerce_defaultLocaleSettings(KafIntT _warn, const LocaleCoercionTarget* _target) {
	const char* newloc = _target->localeName;

	/* Reset locale back to currently configured defaults */
	_kaf_setLocaleFromEnv(LC_ALL);

	/* Set the relevant locale environment variable */
	if (setenv("LC_CTYPE", newloc, 1)) {
		fprintf(stderr,
			"Error setting LC_CTYPE, skipping C locale coercion\n");
		return 0;
	}
	if (_warn) {
		fprintf(stderr, _cLocaleCoercionWarning_, newloc);
	}

	/* Reconfigure with the overridden environment variables */
	_kaf_setLocaleFromEnv(LC_ALL);
	return 1;
}
#endif

KafIntT _kaf_coerceLegacyLocale(KafIntT _warn) { // 282
	KafIntT coerced = 0;
#ifdef KAF_COERCE_C_LOCALE
	char* oldloc = nullptr;

	oldloc = kafMem_strDup(setlocale(LC_CTYPE, nullptr));
	if (oldloc == nullptr) {
		return coerced;
	}

	const char* localeOverride = getenv("LC_ALL");
	if (localeOverride == nullptr or *localeOverride == '\0') {
		/* LC_ALL is also not set (or is set to an empty string) */
		const LocaleCoercionTarget* target = nullptr;
		for (target = _TargetLocales_; target->localeName; target++) {
			const char* newLocale = setlocale(LC_CTYPE,
				target->localeName);
			if (newLocale != nullptr) {
			#if !defined(KAF_FORCE_UTF8_LOCALE) and defined(HAVE_LANGINFO_H) and defined(CODESET)
				char* codeset = nl_langinfo(CODESET);
				if (!codeset or *codeset == '\0') {
					/* CODESET is not set or empty, so skip coercion */
					newLocale = nullptr;
					_kaf_setLocaleFromEnv(LC_CTYPE);
					continue;
				}
			#endif
				/* Successfully configured locale, so make it the default */
				coerced = _coerce_defaultLocaleSettings(_warn, target);
				goto done;
			}
		}
	}
	/* No C locale warning here, as Py_Initialize will emit one later */

	setlocale(LC_CTYPE, oldloc);

done:
	kafMem_dataFree(oldloc);
#endif
	return coerced;
}

char* _kaf_setLocaleFromEnv(KafIntT category) {  // 332

	char* res;
#ifdef __ANDROID__
	const char* locale;
	const char** pvar;
#ifdef KAF_COERCE_C_LOCALE
	const char* coerce_c_locale;
#endif
	const char* utf8_locale = "C.UTF-8";
	const char* env_var_set[] = {
		"LC_ALL",
		"LC_CTYPE",
		"LANG",
		nullptr,
	};

	for (pvar = env_var_set; *pvar; pvar++) {
		locale = getenv(*pvar);
		if (locale != nullptr and *locale != '\0') {
			if (strcmp(locale, utf8_locale) == 0 or
				strcmp(locale, "en_US.UTF-8") == 0) {
				return setlocale(category, utf8_locale);
			}
			return setlocale(category, "C");
		}
	}

#ifdef KAF_COERCE_C_LOCALE
	coerce_c_locale = getenv("KAFCOERCECLOCALE");
	if (coerce_c_locale == nullptr or strcmp(coerce_c_locale, "0") != 0) {
		if (setenv("LC_CTYPE", utf8_locale, 1)) {
			fprintf(stderr, "Warning: failed setting the LC_CTYPE "
				"environment variable to %s\n", utf8_locale);
		}
	}
#endif
	res = setlocale(category, utf8_locale);
#else
	res = setlocale(category, "");
#endif

	return res;
}


static KafIntT interpreter_updateConfig(KafThread* tstate,
	KafIntT _onlyUpdatePathConfig) { // 391
	const KafConfig* config = &tstate->interpreter->config;

	if (!_onlyUpdatePathConfig) {
		KafStatus status = kafConfig_write(config, tstate->interpreter->runtime);
		if (KAFSTATUS_EXCEPTION(status)) {
			//_kafErr_setFromKafStatus(status);
			return -1;
		}
	}

	if (kaf_isMainInterpreter(tstate->interpreter)) {
		KafStatus status = _kafPathConfig_updateGlobal(config);
		if (KAFSTATUS_EXCEPTION(status)) {
			//_kafErr_setFromkafStatus(status);
			return -1;
		}
	}

	tstate->interpreter->longState.maxStrDigits = config->intMaxStrDigits;

	// Update the sys module for the new configuration
	if (_kafSys_updateConfig(tstate) < 0) {
		return -1;
	}
	return 0;
}


static KafStatus kafCore_initRuntime(KafRuntime* _runtime, const KafConfig* _config) { // 507

	if (_runtime->initialized) {
		return KAFSTATUS_ERR("main interpreter already initialized");
	}

	KafStatus status = kafConfig_write(_config, _runtime);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	status = _kafImport_init();
	if (KAFSTATUS_EXCEPTION(status)) return status;

	status = kafInterpreter_enable(_runtime);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	return KAFSTATUS_OK();
}

static KafStatus initInterpreter_settings(KafInterpreter* _interp,
	const KafInterpreterConfig* _config) { // 551

	if (_config->useMainKafMem) {
		_interp->featureFlags |= KAF_RTFLAGS_USE_KAFMEM;
	}
	else if (!_config->checkMultiInterpExtensions) {
		return KAFSTATUS_ERR("per-interpreter kafmem does not support "
			"single-phase init extension modules");
	}
	if (!kaf_isMainInterpreter(_interp) and
		!_config->checkMultiInterpExtensions) {
		return KAFSTATUS_ERR("The free-threaded build does not support "
			"single-phase init extension modules in "
			"subinterpreters");
	}

	if (_config->allowFork) {
		_interp->featureFlags |= KAF_RTFLAGS_FORK;
	}
	if (_config->allowExec) {
		_interp->featureFlags |= KAF_RTFLAGS_EXEC;
	}
	// Note that fork+exec is always allowed.

	if (_config->allowThreads) {
		_interp->featureFlags |= KAF_RTFLAGS_THREADS;
	}
	if (_config->allowDaemonThreads) {
		_interp->featureFlags |= KAF_RTFLAGS_DAEMON_THREADS;
	}

	if (_config->checkMultiInterpExtensions) {
		_interp->featureFlags |= KAF_RTFLAGS_MULTI_INTERP_EXTENSIONS;
	}

	switch (_config->gil) {
	case KAF_INTERPRETERCONFIG_DEFAULT_GIL: break;
	case KAF_INTERPRETERCONFIG_SHARED_GIL: break;
	case KAF_INTERPRETERCONFIG_OWN_GIL: break;
	default:
		return KAFSTATUS_ERR("invalid interpreter config 'gil' value");
	}

	return KAFSTATUS_OK();
}

static void initInterpreter_createGIL(KafThread* tstate, int gil) { // 607
	kafEval_finiGIL(tstate->interpreter);

	KafIntT ownGIL = (gil == KAF_INTERPRETERCONFIG_OWN_GIL);

	kafEval_initGIL(tstate, ownGIL);
}

static KafStatus kafCore_createInterpreter(KafRuntime* _runtime,
	const KafConfig* _config, KafThread** _threadP) { // 637

	KafStatus status{};
	KafInterpreter* interpreter{};

	status = _kafInterpreterState_new(nullptr, &interpreter);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	interpreter->ready = 1;

	status = _kafConfig_copy(&interpreter->config, _config);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	status = kafGILState_init(interpreter);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	KafInterpreterConfig config = KAF_INTERPRETERCONFIG_LEGACY_INIT;
	config.gil = KAF_INTERPRETERCONFIG_OWN_GIL;
	config.checkMultiInterpExtensions = 0;
	status = initInterpreter_settings(interpreter, &config);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	//status = _kafObject_initState(interpreter);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	return status;
	//}

	if (kafInterpreterMem_init(interpreter) < 1) {
		return KAFSTATUS_NO_MEMORY();
	}

	KafThread* thread = _kafThreadState_new(interpreter);

	if (thread == nullptr) {
		return KAFSTATUS_ERR("can't make first thread");
	}

	_runtime->mainThread = thread;
	kafThread_bind(thread);

	initInterpreter_createGIL(thread, config.gil);

	*_threadP = thread;
	return KAFSTATUS_OK();
}


static KafStatus kafCore_initGlobalObjects(KafInterpreter* _interp) { // 696
	KafStatus status{};

	//kafFloat_initState(_interp);

	status = kafUStr_initGlobalObjects(_interp);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	//kafUStr_initState(_interp);

	if (kaf_isMainInterpreter(_interp)) {
		_kaf_getConstantInit();
	}

	return KAFSTATUS_OK();
}


static KafStatus kafCore_initTypes(KafInterpreter* _interp) { // 718
	KafStatus status{};

	status = kafTypes_initTypes(_interp);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	//status = kafLong_initTypes(_interp);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	return status;
	//}

	//status = kafUstr_InitTypes(_interp);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	return status;
	//}

	//status = kafFloat_initTypes(_interp);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	return status;
	//}

	if (_kafExc_initTypes(_interp) < 0) {
		return KAFSTATUS_ERR("failed to initialize an exception type");
	}

	//status = kafExc_initGlobalObjects(_interp);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	return status;
	//}

	//status = kafExc_initState(_interp);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	return status;
	//}

	//status = kafErr_initTypes(_interp);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	return status;
	//}

	//status = kafContext_init(_interp);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	return status;
	//}

	//status = kafXI_initTypes(_interp);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	return status;
	//}

	return KAFSTATUS_OK();
}


static KafStatus kafCore_builtinsInit(KafThread* _thread) { // 785

	KafObject* modules{};
	KafObject* builtinsDict{};

	KafInterpreter* interp = _thread->interpreter;

	KafObject* biMod = kafBuiltin_init(interp);
	if (biMod == nullptr) goto error;

	modules = _kafImport_getModules(interp);
	if (_kafImport_fixupBuiltin(_thread, biMod, "الضمنيات", modules) < 0) {
		goto error;
	}

	builtinsDict = kafModule_getDict(biMod);
	if (builtinsDict == nullptr) goto error;
	interp->builtins = KAF_NEWREF(builtinsDict);



	if (_kafBuiltins_addExceptions(biMod) < 0) {
		return KAFSTATUS_ERR("فشل في إضافة الأخطاء إلى فهرس الضمنيات");
	}

	interp->builtinsCopy = kafDict_copy(interp->builtins);
	if (interp->builtinsCopy == nullptr) {
		goto error;
	}
	KAF_DECREF(biMod);

	if (_kafImport_initDefaultImportFunc(interp) < 0) {
		goto error;
	}

	return KAFSTATUS_OK();

error:
	KAF_XDECREF(biMod);
	return KAFSTATUS_ERR("can't initialize builtins module");
}

static KafStatus kafCore_interpreterInit(KafThread* _thread) { // 843

	KafInterpreter* interpreter = _thread->interpreter;
	KafStatus status = KAFSTATUS_OK();
	const KafConfig* config{};
	KafObject* sysMod = nullptr;

	status = kafCore_initGlobalObjects(interpreter);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	status = kafCode_init(interpreter);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	status = _kafDtoa_init(interpreter);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	//status = kafGC_init(interpreter);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	status = kafCore_initTypes(interpreter);
	if (KAFSTATUS_EXCEPTION(status)) goto done;

	//status = kafAtExit_init(interpreter);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	status = kafSys_create(_thread, &sysMod);
	if (KAFSTATUS_EXCEPTION(status)) goto done;

	status = kafCore_builtinsInit(_thread);
	if (KAFSTATUS_EXCEPTION(status)) goto done;

	config = _kafInterpreterState_getConfig(interpreter);

	status = _kafImport_initCore(_thread, sysMod, config->installImportLib);
	if (KAFSTATUS_EXCEPTION(status)) goto done;

done:
	KAF_XDECREF(sysMod);
	return status;

}

static KafStatus kafInit_config(KafRuntime* _runtime,
	KafThread** _threadP, const KafConfig* _config) { // 917

	KafStatus status{};

	status = kafCore_initRuntime(_runtime, _config);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	KafThread* thread_{};
	status = kafCore_createInterpreter(_runtime, _config, &thread_);
	if (KAFSTATUS_EXCEPTION(status)) return status;
	*_threadP = thread_;

	status = kafCore_interpreterInit(thread_);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	_runtime->coreInitialized = 1;
	return KAFSTATUS_OK();
}

KafStatus _kaf_preInitializeFromKafArgv(const KafPreConfig* _srcConfig,
	const KafArgv* _args) { // 945

	KafStatus status{};

	if (_srcConfig == nullptr) {
		return KAFSTATUS_ERR("متغير التهيئة التمهيدية فارغ");
	}

	status = _kafRuntime_initialize();
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}
	KafRuntime* runtime = &_kafRuntime_;

	if (runtime->preinitialized) {
		return KAFSTATUS_OK();
	}

	/* Note: preinitialized remains 1 on error, it is only set to 0
	   at exit on success. */
	runtime->preinitializing = 1;

	KafPreConfig config{};

	status = _kafPreConfig_initFromPreConfig(&config, _srcConfig);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	status = _kafPreConfig_read(&config, _args);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	status = _kafPreConfig_write(&config);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	runtime->preinitializing = 0;
	runtime->preinitialized = 1;
	return KAFSTATUS_OK();
}

KafStatus kaf_preInitialize(const KafPreConfig* _srcConfig) { // 1008
	return _kaf_preInitializeFromKafArgv(_srcConfig, nullptr);
}

KafStatus _kaf_preInitializeFromConfig(const KafConfig* _config,
	const KafArgv* _args) { // 1016

	KafStatus status = _kafRuntime_initialize();
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}
	KafRuntime* runtime = &_kafRuntime_;

	if (runtime->preinitialized) {
		/* Already initialized: do nothing */
		return KAFSTATUS_OK();
	}

	KafPreConfig preconfig{};

	_kafPreConfig_initFromConfig(&preconfig, _config);

	if (!_config->parseArgv) {
		return kaf_preInitialize(&preconfig);
	}
	else if (_args == nullptr) {
		KafArgv config_args = {
			.argc = _config->argv.length,
			.useBytesArgv = 0,
			.wcharArgv = _config->argv.items };
		return _kaf_preInitializeFromKafArgv(&preconfig, &config_args);
	}
	else {
		return _kaf_preInitializeFromKafArgv(&preconfig, _args);
	}
}

static KafStatus kafInit_core(KafRuntime* _runtime,
	const KafConfig* _srcConfig, KafThread** _threadPtr) { // 1069

	KafStatus status{};

	status = _kaf_preInitializeFromConfig(_srcConfig, nullptr);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	KafConfig config{};
	kafConfig_initKafConfig(&config);

	status = _kafConfig_copy(&config, _srcConfig);
	if (KAFSTATUS_EXCEPTION(status)) goto done;

	status = _kafConfig_read(&config, 0); //* here
	if (KAFSTATUS_EXCEPTION(status)) goto done;

	if (!_runtime->coreInitialized) {
		status = kafInit_config(_runtime, _threadPtr, &config);
	}
	else {
		//status = kafInit_coreReconfig(_runtime, _threadPtr, &config);
	}
	if (KAFSTATUS_EXCEPTION(status)) goto done;

done:
	kafConfig_clear(&config);
	return status;
}

static KafStatus initInterpreter_main(KafThread* _thread) { // 1156

	KafStatus status{};
	KafIntT isMainInterpreter = kaf_isMainInterpreter(_thread->interpreter);
	KafInterpreter* interpreter = _thread->interpreter;
	const KafConfig* config = _kafInterpreterState_getConfig(interpreter);

	if (!config->installImportLib) {
		if (isMainInterpreter) {
			interpreter->runtime->initialized = 1;
		}
		return KAFSTATUS_OK();
	}

	status = _kafConfig_initImportConfig(&interpreter->config);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	if (interpreter_updateConfig(_thread, 1) < 0) {
		return KAFSTATUS_ERR("failed to update the Kaf config");
	}

	status = _kafImport_initExternal(_thread);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	status = _kafUnicode_initEncodings(_thread);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	if (isMainInterpreter) {
		if (_kafSignal_init(config->installSignalHandlers) < 0) {
			//return KAFSTATUS_ERR("can't initialize signals");
		}

		//if (config->tracemalloc) {
		//	if (kafTraceMalloc_start(config->tracemalloc) < 0) {
		//		return KAFSTATUS_ERR("can't start tracemalloc");
		//	}
		//}
	}

	status = init_sysStreams(_thread);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	status = init_setBuiltinsOpen();
	if (KAFSTATUS_EXCEPTION(status)) return status;

	//status = add_mainmodule(interpreter);
	//if (KAFSTATUS_EXCEPTION(status)) return status;

	// need work

	return KAFSTATUS_OK();

}

static KafStatus kafInit_main(KafThread* _thread) { // 1363

	KafInterpreter* interpreter = _thread->interpreter;
	if (!interpreter->runtime->coreInitialized) {
		return KAFSTATUS_ERR("runtime core not initialized");
	}

	if (interpreter->runtime->initialized) {
		//return kafInit_mainReconfigure(_thread);
	}

	KafStatus status = initInterpreter_main(_thread);
	if (KAFSTATUS_EXCEPTION(status)) return status;

	return KAFSTATUS_OK();
}

KafStatus kaf_initFromConfig(const KafConfig* _config) { // 1383

	if (_config == nullptr) {
		return KAFSTATUS_ERR("متغير التهيئة فارغ");
	}

	KafStatus status{};

	status = _kafRuntime_initialize();
	if (KAFSTATUS_EXCEPTION(status)) return status;

	KafRuntime* runtime = &_kafRuntime_;
	KafThread* thread = nullptr;

	status = kafInit_core(runtime, _config, &thread); //* here
	if (KAFSTATUS_EXCEPTION(status)) return status;

	_config = _kafInterpreterState_getConfig(thread->interpreter);

	if (_config->initMain) {
		status = kafInit_main(thread);
		if (KAFSTATUS_EXCEPTION(status)) return status;
	}

	return KAFSTATUS_OK();
}









void kaf_finalize(void) { // 2213
	//(void)_kaf_finalize(&_kafRuntime_);
}






static KafObject* create_stdio(const KafConfig* config, KafObject* io,
	KafIntT fd, KafIntT write_mode, const char* name,
	const wchar_t* encoding, const wchar_t* errors) { // 2568
	KafObject* buf = nullptr, * stream = nullptr, * text = nullptr, * raw = nullptr, * res;
	const char* mode{};
	const char* newline{};
	KafObject* line_buffering{}, * write_through{};
	KafIntT buffering{}, isatty{};
	const KafIntT bufferedStdio = config->bufferedStdio;

	if (!_kaf_isValidFD(fd)) {
		return KAF_NONE;
	}

	if (!bufferedStdio and write_mode)
		buffering = 0;
	else
		buffering = -1;
	if (write_mode)
		mode = "wb";
	else
		mode = "rb";
	buf = _kafObject_callMethod(io, &KAF_STR(Open), "isiOOOO",
		fd, mode, buffering,
		KAF_NONE, KAF_NONE, /* encoding, errors */
		KAF_NONE, KAF_FALSE); /* newline, closefd */
	if (buf == nullptr)
		goto error;

	if (buffering) {
		raw = kafObject_getAttr(buf, &KAF_STR(Raw));
		if (raw == nullptr)
			goto error;
	}
	else {
		raw = KAF_NEWREF(buf);
	}

#ifdef HAVE_WINDOWS_CONSOLE_IO
	/* Windows console IO is always UTF-8 encoded */
	KafTypeObject* winconsoleio_type;
	winconsoleio_type = (KafTypeObject*)_kafImport_getModuleAttr(
		&KAF_STR(_io), &KAF_STR(_windowsConsoleIO));
	if (winconsoleio_type == nullptr) {
		goto error;
	}
	KafIntT is_subclass;
	is_subclass = kafObject_typeCheck(raw, winconsoleio_type);
	KAF_DECREF(winconsoleio_type);
	if (is_subclass) {
		encoding = L"utf-8";
	}
#endif

	text = kafUStr_fromString(name);
	if (text == nullptr or kafObject_setAttr(raw, &KAF_STR(Name), text) < 0)
		goto error;
	res = kafObject_callMethodNoArgs(raw, &KAF_STR(IsAtty));
	if (res == nullptr)
		goto error;
	isatty = kafObject_isTrue(res);
	KAF_DECREF(res);
	if (isatty == -1)
		goto error;
	if (!bufferedStdio)
		write_through = KAF_TRUE;
	else
		write_through = KAF_FALSE;
	if (bufferedStdio and (isatty or fd == fileno(stderr)))
		line_buffering = KAF_TRUE;
	else
		line_buffering = KAF_FALSE;

	KAF_CLEAR(raw);
	KAF_CLEAR(text);

#ifdef _WINDOWS
	newline = nullptr;
#else
	newline = "\n";
#endif

	KafObject* encoding_str;
	encoding_str = kafUStr_fromWideChar(encoding, -1);
	if (encoding_str == nullptr) {
		KAF_CLEAR(buf);
		goto error;
	}

	KafObject* errors_str;
	errors_str = kafUStr_fromWideChar(errors, -1);
	if (errors_str == nullptr) {
		KAF_CLEAR(buf);
		KAF_CLEAR(encoding_str);
		goto error;
	}

	stream = _kafObject_callMethod(io, &KAF_STR(TextIOWrapper), "OOOsOO", buf,
		encoding_str, errors_str, newline, line_buffering, write_through);
	KAF_CLEAR(buf);
	KAF_CLEAR(encoding_str);
	KAF_CLEAR(errors_str);
	if (stream == nullptr)
		goto error;

	if (write_mode)
		mode = "w";
	else
		mode = "r";
	text = kafUStr_fromString(mode);
	if (!text or kafObject_setAttr(stream, &KAF_STR(Mode), text) < 0)
		goto error;
	KAF_CLEAR(text);
	return stream;

error:
	KAF_XDECREF(buf);
	KAF_XDECREF(stream);
	KAF_XDECREF(text);
	KAF_XDECREF(raw);

	if (kafErr_exceptionMatches(_kafExcOSError_) and !_kaf_isValidFD(fd)) {
		kafErr_clear();
		return KAF_NONE;
	}
	return nullptr;
}




static KafStatus init_setBuiltinsOpen(void) { // 2709
	KafObject* wrapper{};
	KafObject* bimod = nullptr;
	KafStatus res = KAFSTATUS_OK();

	if (!(bimod = kafImport_importModule("الضمنيات"))) {
		goto error;
	}

	if (!(wrapper = _kafImport_getModuleAttrString("التبادل", "افتح"))) {
		goto error;
	}

	/* Set builtins.open */
	if (kafObject_setAttrString(bimod, "افتح", wrapper) == -1) {
		KAF_DECREF(wrapper);
		goto error;
	}
	KAF_DECREF(wrapper);
	goto done;

error:
	res = KAFSTATUS_ERR("لم يستطع تهيئة التبادل.افتح");

done:
	KAF_XDECREF(bimod);
	return res;
}



static KafStatus init_sysStreams(KafThread* _thread) { // 2772
	KafObject* iomod = nullptr;
	KafObject* std = nullptr;
	KafIntT fd{};
	KafObject* encodingAttr{};
	KafStatus res = KAFSTATUS_OK();
	const KafConfig* config = _kafInterpreterState_getConfig(_thread->interpreter);

#ifndef _WINDOWS
	class KafStatStruct sb;
	if (_kafFStat_noraise(fileno(stdin), &sb) == 0 and
		S_ISDIR(sb.st_mode)) {
		return KAFSTATUS_ERR("<stdin> عبارة عن مسار, لا يمكن الإستمرار");
	}
#endif

	if (!(iomod = kafImport_importModule("التبادل"))) {
		goto error;
	}

	/* Set sys.stdin */
	fd = fileno(stdin);
	std = create_stdio(config, iomod, fd, 0, "<stdin>",
		config->stdioEncoding,
		config->stdioErrors);
	if (std == nullptr)
		goto error;
	kafSys_setObject("__stdin__", std);
	_kafSys_setAttr(&KAF_ID(Stdin), std);
	KAF_DECREF(std);

	/* Set النظام.مخرجات */
	fd = fileno(stdout);
	std = create_stdio(config, iomod, fd, 1, "<stdout>",
		config->stdioEncoding,
		config->stdioErrors);
	if (std == nullptr)
		goto error;
	kafSys_setObject("__مخرجات__", std);
	_kafSys_setAttr(&KAF_STR(Stdout), std);
	KAF_DECREF(std);

	/* Set sys.stderr, replaces the preliminary stderr */
	fd = fileno(stderr);
	std = create_stdio(config, iomod, fd, 1, "<stderr>",
		config->stdioEncoding,
		L"backslashreplace");
	if (std == nullptr)
		goto error;

	encodingAttr = kafObject_getAttrString(std, "Encoding");
	if (encodingAttr != nullptr) {
		const char* stdEncoding = kafUStr_asUTF8(encodingAttr);
		if (stdEncoding != nullptr) {
			KafObject* codec_info = _kafCodec_lookup(stdEncoding);
			KAF_XDECREF(codec_info);
		}
		KAF_DECREF(encodingAttr);
	}
	_kafErr_clear(_thread);  /* Not a fatal error if codec isn't available */

	if (kafSys_setObject("__stderr__", std) < 0) {
		KAF_DECREF(std);
		goto error;
	}
	if (_kafSys_setAttr(&KAF_ID(Stderr), std) < 0) {
		KAF_DECREF(std);
		goto error;
	}
	KAF_DECREF(std);

	goto done;

error:
	 res = KAFSTATUS_ERR("can't initialize sys standard streams");

done:
	KAF_XDECREF(iomod);
	return res;
}


/* Print fatal error message and abort */
#ifdef _WINDOWS
static void fatalOutput_debug(const char* _msg) { // 2959
	WCHAR buffer[256 / sizeof(WCHAR)];
	size_t buflen = KAF_ARRAY_LENGTH(buffer) - 1;
	size_t msglen;

	OutputDebugStringW(L"Fatal Kaf error: ");

	msglen = strlen(_msg);
	while (msglen) {
		size_t i;

		if (buflen > msglen) {
			buflen = msglen;
		}

		for (i = 0; i < buflen; ++i) {
			buffer[i] = _msg[i];
		}
		buffer[i] = L'\0';
		OutputDebugStringW(buffer);

		_msg += buflen;
		msglen -= buflen;
	}
	OutputDebugStringW(L"\n");
}
#endif

static inline void KAF_NO_RETURN fatalError_exit(KafIntT _status) { // 3023
	if (_status < 0) {
	#if defined(_WINDOWS) and defined(_DEBUG)
		DebugBreak();
	#endif
		abort();
	}
	else {
		exit(_status);
	}
}

static void KAF_NO_RETURN fatal_error(KafIntT _fd, KafIntT _header,
	const char* _prefix, const char* _msg, KafIntT _status) { // 3167
	static KafIntT reEntrant = 0;

	if (reEntrant) {
		fatalError_exit(_status);
	}
	reEntrant = 1;

	if (_header) {
		PUTS(_fd, "Fatal Kaf error: ");
		if (_prefix) {
			PUTS(_fd, _prefix);
			PUTS(_fd, ": ");
		}
		if (_msg) {
			PUTS(_fd, _msg);
		}
		else {
			PUTS(_fd, "<message not set>");
		}
		PUTS(_fd, "\n");
	}

	//KafRuntime* runtime = &_kafRuntime_;
	//fatalError_dumpRuntime(_fd, runtime);

	//KafThread* tstate = _kafThread_get();
	//KafInterpreter* interp = nullptr;
	//KafThread* tssThread = kafGILState_getThisThreadState();
	//if (tstate != nullptr) {
	//	interp = tstate->interpreter;
	//}
	//else if (tssThread != nullptr) {
	//	interp = tssThread->interpreter;
	//}
	//int has_tstate_and_gil = (tssThread != nullptr && tssThread == tstate);

	//if (has_tstate_and_gil) {
	//	if (!_kafFatalError_printExc(tssThread)) {
	//		_kafFatalError_dumpTracebacks(_fd, interp, tssThread);
	//	}
	//}
	//else {
	//	_kafFatalError_dumpTracebacks(_fd, interp, tssThread);
	//}

	//_kaf_dumpExtensionModules(_fd, interp);

	//_kafFaultHandler_Fini();

	//if (has_tstate_and_gil) {
	//	flush_std_files();
	//}

#ifdef _WINDOWS
	fatalOutput_debug(_msg);
#endif /* _WINDOWS */

	fatalError_exit(_status);
}

#undef KAF_FATALERROR


void KAF_NO_RETURN kaf_fatalError(const char* _msg) { // 3252
	fatal_error(fileno(stderr), 1, nullptr, _msg, -1);
}


void KAF_NO_RETURN _kaf_fatalErrorFormat(const char* func,
	const char* format, ...) { // 3295
	static int reentrant = 0;
	if (reentrant) {
		fatalError_exit(-1);
	}
	reentrant = 1;

	FILE* stream = stderr;
	const int fd = fileno(stream);
	PUTS(fd, "Fatal Kaf error: ");
	if (func) {
		PUTS(fd, func);
		PUTS(fd, ": ");
	}

	va_list vargs;
	va_start(vargs, format);
	vfprintf(stream, format, vargs);
	va_end(vargs);

	fputs("\n", stream);
	fflush(stream);

	fatal_error(fd, 0, nullptr, nullptr, -1);
}


void KAF_NO_RETURN kaf_exitStatusException(KafStatus _status) { // 3306
	if (KAFSTATUS_IS_EXIT(_status)) {
		exit(_status.exitcode);
	}
	else if (KAFSTATUS_IS_ERROR(_status)) {
		fatal_error(fileno(stderr), 1, _status.func, _status.errMsg, 1);
	}
	else {
		kaf_fatalError("kaf_exitStatusException() يجب أن لا يتم إستدعاء هذه الدالة في حال انتهى التنفيذ بنجاح");
	}
}


void KAF_NO_RETURN kaf_exit(KafIntT _sts) { // 3383
	KafThread* thread = _kafThread_get();
	if (thread != nullptr and _kafThread_isRunningMain(thread)) {
		_kafInterpreter_setNotRunningMain(thread->interpreter);
	}
	//if (_kaf_finalize(&_kafRuntime_) < 0) {
	//	_sts = 120;
	//}

	exit(_sts);
}



KafOSSigHandlerT kafOS_setSig(KafIntT sig, KafOSSigHandlerT handler) { // 3475
#ifdef HAVE_SIGACTION
	sigaction context, ocontext;
	context.sa_handler = handler;
	sigemptyset(&context.sa_mask);
	context.sa_flags = SA_ONSTACK;
	if (sigaction(sig, &context, &ocontext) == -1)
		return SIG_ERR;
	return ocontext.sa_handler;
#else
	KafOSSigHandlerT oldhandler{};
	oldhandler = signal(sig, handler);
#ifdef HAVE_SIGINTERRUPT
	siginterrupt(sig, 1);
#endif
	return oldhandler;
#endif
}
