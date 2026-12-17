#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_InitConfig.h"
#include "KafCore_Interpreter.h"
#include "KafCore_Long.h"
#include "KafCore_PathConfig.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_State.h"
#include "KafCore_Run.h"


// 26
#define COPYRIGHT \
    "Type \"help\", \"copyright\", \"credits\" or \"license\" " \
    "for more information."

/* ----------------------------------- تهيئة اللغة ----------------------------------- */
static KafStatus kafMain_init(KafArgv* _args) {

	KafStatus status{};

	status = _kafRuntime_initialize();
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	// يجب تهيئة ذاكرة كاف العامة قبل البدأ بالبرنامج
	//	لأنه سيتم أستخدامها خلال كامل البرنامج
	if (kaf_mainMemoryInit() < 1) {
		return KAFSTATUS_NO_MEMORY();
	}

	KafPreConfig preconfig{};
	kafPreConfig_initKafConfig(&preconfig);

	status = _kaf_preInitializeFromKafArgv(&preconfig, _args);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	KafConfig config{};
	kafConfig_initKafConfig(&config);

	if (_args->useBytesArgv) {
		status = kafConfig_setBytesArgv(&config, _args->argc, _args->bytesArgv);
	}
	else {
		status = kafConfig_setArgv(&config, _args->argc, _args->wcharArgv);
	}
	if (KAFSTATUS_EXCEPTION(status)) {
		goto done;
	}

	status = kaf_initFromConfig(&config); //* here
	if (KAFSTATUS_EXCEPTION(status)) {
		goto done;
	}

	status = KAFSTATUS_OK();

done:
	kafConfig_clear(&config);
	return status;
}


/* ----------------------------------- تشغيل اللغة ----------------------------------- */

static KafIntT stdin_isInteractive(const KafConfig* config) { // 90
	return (isatty(fileno(stdin)) or config->interactive);
}


/* Display the current Kaf exception and return an exitcode */
static KafIntT kafMain_errPrint(KafIntT* _exitcodeP) { // 98
	KafIntT exitcode{};
	if (_kaf_handleSystemExit(&exitcode)) {
		*_exitcodeP = exitcode;
		return 1;
	}

	kafErr_print();
	return 0;
}

static KafIntT kafMain_exitErrPrint(void) { // 112
	KafIntT exitcode = 1;
	kafMain_errPrint(&exitcode);
	return exitcode;
}

static KafIntT kafMain_runFileObj(KafObject* _pn, KafObject* _fn, KafIntT _skipFirstLine) { // 365
	FILE* fp_ = _kaf_fOpenObj(_fn, "rb");

	if (fp_ == nullptr) {
		kafErr_clear();
		//kafSys_formatStderr("%S: can't open file %R: [Errno %d] %s\n",
		//	_pn, _fn, errno, strerror(errno));
		printf("%s: لا يمكن فتح الملف %s: [Errno %d] %s\n",
			(const char*)KAFUSTR_DATA(_pn), (const char*)KAFUSTR_DATA(_fn), errno, "لا يوجد ملف او مسار بهذا الاسم");
		return 2;
	}

	if (_skipFirstLine) {
		KafIntT ch{};
		while ((ch = getc(fp_)) != EOF) {
			if (ch == '\n') {
				(void)ungetc(ch, fp_);
				break;
			}
		}
	}

	KafCompilerFlags cf = KAFCOMPILERFLAGS_INIT;
	KafIntT run = kafRun_fileObject(fp_, _fn, 1, &cf);
	return (run != 0);
}

static KafIntT kafMain_runCommand(wchar_t* _command) { // 231
	KafObject* unicode{}, * bytes{};
	KafIntT ret{};
	KafCompilerFlags cf{};

	unicode = kafUStr_fromWideChar(_command, -1);
	if (unicode == nullptr) {
		goto error;
	}

	//if (kafSys_audit("kaf.run_command", "O", unicode) < 0) {
	//	return kafMain_exitErrPrint();
	//}

	bytes = kafUStr_asUTF8String(unicode);
	KAF_DECREF(unicode);
	if (bytes == nullptr) {
		goto error;
	}

	cf = KAFCOMPILERFLAGS_INIT;
	cf.flags |= KAFCF_IGNORE_COOKIE;
	ret = _kafRun_simpleStringFlagsWithName(kafBytes_asString(bytes), "<نص>", &cf);
	KAF_DECREF(bytes);
	return (ret != 0);

error:
	//kafSys_writeStderr("غير قادر على فك ترميز الأمر من سطر الأوامر:\n");
	//return kafMain_exitErrPrint();
	return -1; //* delete
}

static KafIntT kafMain_runFile(const KafConfig* _config) { // 414
	KafObject* fileName = kafUStr_fromWideChar(_config->runFilename, -1);
	if (fileName == nullptr) {
		//kafErr_print();
		return -1;
	}
	KafObject* programName = kafUStr_fromWideChar(_config->programName, -1);
	if (programName == nullptr) {
		KAF_DECREF(fileName);
		//kafErr_print();
		return -1;
	}

	KafIntT res_ = kafMain_runFileObj(programName, fileName, _config->skipFirstLine);

	KAF_DECREF(fileName);
	KAF_DECREF(programName);
	return res_;
}




static KafIntT kafMain_sysPathAddPath0(KafInterpreter* interp, KafObject* path0) { // 156
	KafObject* sysPath{};
	KafObject* sysdict = interp->sysDict;
	if (sysdict != nullptr) {
		sysPath = kafDict_getItemWithError(sysdict, &KAF_STR(Path));
		if (sysPath == nullptr and kafErr_occurred()) {
			return -1;
		}
	}
	else {
		sysPath = nullptr;
	}
	if (sysPath == nullptr) {
		//kafErr_setString(_kafExc_runtimeError_, "unable to get sys.path");
		return -1;
	}

	if (kafList_insert(sysPath, 0, path0)) {
		return -1;
	}
	return 0;
}

static void kafMain_header(const KafConfig* _config) { // 183
	//if (_config->quiet) {
	//	return;
	//}

	//if (!_config->verbose and (config_runCode(_config) or !stdin_isInteractive(_config))) {
	//	return;
	//}

	//fprintf(stderr, "Kaf %s on %s\n", kaf_getVersion(), kaf_getPlatform());
	//if (_config->siteImport) {
	//	fprintf(stderr, "%s\n", COPYRIGHT);
	//}
}


static KafIntT kafMain_runStartup(KafConfig* _config, KafIntT* _exitcode) { // 436
	KafIntT ret{};
	KafCompilerFlags cf{}; //* kaf
	FILE* fp{}; //* kaf

	if (!_config->useEnvironment) {
		return 0;
	}
	KafObject* startup = nullptr;
	//#ifdef _WINDOWS
	//	const wchar_t* env = _wgetenv(L"KAFSTARTUP");
	//	if (env == nullptr or env[0] == L'\0') {
	//		return 0;
	//	}
	//	startup = kafUStr_fromWideChar(env, wcslen(env));
	//	if (startup == nullptr) {
	//		goto error;
	//	}
	//#else
	//	const char* env = _kaf_getEnv(_config->useEnvironment, "KAFSTARTUP");
	//	if (env == nullptr) {
	//		return 0;
	//	}
	//	startup = kafUStr_decodeFSDefault(env);
	//	if (startup == nullptr) {
	//		goto error;
	//	}
	//#endif
		//if (kafSys_audit("kaf.run_startup", "O", startup) < 0) {
		//	goto error;
		//}

	fp = _kaf_fOpenObj(startup, "r");
	if (fp == nullptr) {
		KafIntT save_errno = errno;
		kafErr_clear();
		//kafSys_writeStderr("Could not open KAFSTARTUP\n");

		errno = save_errno;
		kafErr_setFromErrnoWithFilenameObjects(_kafExcOSError_, startup, nullptr);
		goto error;
	}

	cf = KAFCOMPILERFLAGS_INIT;
	(void)kafRun_simpleFileObject(fp, startup, 0, &cf);
	kafErr_clear();
	fclose(fp);
	ret = 0;

done:
	KAF_XDECREF(startup);
	return ret;

error:
	ret = kafMain_errPrint(_exitcode);
	goto done;
}

static void kafMain_setInspect(KafConfig* _config, KafIntT _inspect) {
	_config->inspect = _inspect;
	KAF_COMP_DIAG_PUSH
		KAF_COMP_DIAG_IGNORE_DEPR_DECLS
		_kafInspectFlag_ = _inspect;
	KAF_COMP_DIAG_POP
}

static KafIntT kafMain_runStdin(KafConfig* _config) { // 542
	if (stdin_isInteractive(_config)) {
		// do exit on SystemExit
		kafMain_setInspect(_config, 0);

		KafIntT exitcode{};
		if (kafMain_runStartup(_config, &exitcode)) {
			return exitcode;
		}

		//if (kafMain_runInteractiveHook(&exitcode)) {
		//	return exitcode;
		//}
	}

	/* call pending calls like signal handlers (SIGINT) */
	//if (kaf_makePendingCalls() == -1) {
	//	return kafMain_exitErrPrint();
	//}

	////if (kafSys_audit("kaf.run_stdin", nullptr) < 0) {
	////	return kafMain_exitErrPrint();
	////}

	//if (!isatty(fileno(stdin))
	//	or _kaf_getEnv(_config->useEnvironment, "KAF_BASIC_REPL")) {
	//	KafCompilerFlags cf = KAFCOMPILERFLAGS_INIT;
	//	KafIntT run = kafRun_anyFileExFlags(stdin, "<stdin>", 0, &cf);
	//	return (run != 0);
	//}
	//KafIntT run = kafMain_runModule(L"_kafRepl", 0);
	//return (run != 0);

	return 2; //* kaf //* delete
}


static void kafMain_runKaf(KafIntT* _exitcode) { // 614
	KafObject* mainImporterPath = nullptr;
	KafInterpreter* interp = _kafInterpreter_get();
	KafConfig* config = (KafConfig*)_kafInterpreterState_getConfig(interp);

	KafObject* path0{}; //* kaf

	if (KAFSTATUS_EXCEPTION(_kafPathConfig_updateGlobal(config))) {
		goto error;
	}

	//if (config->runFilename != nullptr) {
	//	if (kafMain_getImporter(config->runFilename, &mainImporterPath,
	//		_exitcode)) {
	//		return;
	//	}
	//}

	//kafMain_importReadline(config);

	path0 = nullptr;
	if (mainImporterPath != nullptr) {
		path0 = KAF_NEWREF(mainImporterPath);
	}
	else if (!config->safePath) {
		KafIntT res = _kafPathConfig_computeSysPath0(&config->argv, &path0);
		if (res < 0) {
			goto error;
		}
		else if (res == 0) {
			KAF_CLEAR(path0);
		}
	}
	if (path0 != nullptr) {
		wchar_t* wstr = kafUStr_asWideCharString(path0, nullptr);
		if (wstr == nullptr) {
			KAF_DECREF(path0);
			goto error;
		}
		config->sysPath0 = kafMem_wcsDup(wstr);
		kafMem_dataFree(wstr);
		if (config->sysPath0 == nullptr) {
			KAF_DECREF(path0);
			goto error;
		}
		KafIntT res = kafMain_sysPathAddPath0(interp, path0);
		KAF_DECREF(path0);
		if (res < 0) {
			goto error;
		}
	}

	kafMain_header(config);

	_kafInterpreter_setRunningMain(interp);

	if (config->runCommand) {
		*_exitcode = kafMain_runCommand(config->runCommand);
	}
	else if (config->runModule) {
		//*_exitcode = kafMain_runModule(config->runModule, 1);
	}
	else if (mainImporterPath != nullptr) {
		//*_exitcode = kafMain_runModule(L"__الرئيسية__", 0);
	}
	else if (config->runFilename != nullptr) {
		*_exitcode = kafMain_runFile(config);
	}
	else {
		*_exitcode = kafMain_runStdin(config);
	}

	//kafMain_repl(config, _exitcode);
	goto done;

error:
	*_exitcode = kafMain_exitErrPrint();

done:
	_kafInterpreter_setNotRunningMain(interp);
	KAF_XDECREF(mainImporterPath);
}


KafIntT kaf_runMain() { // 770
	KafIntT exitcode = 0;

	kafMain_runKaf(&exitcode);

	//if (kaf_finalizeEx() < 0) {
	//	exitcode = 120;
	//}

	//kafMain_free();

	//if (_kafRuntime_.signals.unhandledKeyboardInterrupt) {
	//	exitcode = exit_sigint();
	//}

	return exitcode;
}

/* ----------------------------------- بداية اللغة ----------------------------------- */

static void kafMain_free(void) {
	//_kafImport_fini2();
	//_kafPathConfig_clearGlobal();
	_kafWStringList_clear(&_kafRuntime_.origArgv);
	_kafRuntime_finalize();
}

static void KAF_NO_RETURN kafMain_exitError(KafStatus _status) {
	if (KAFSTATUS_IS_EXIT(_status)) {
		kafMain_free();
	}
	kaf_exitStatusException(_status);
}

static KafIntT kafMain_main(KafArgv* _args) {
	// هذه الدالة مسوؤلة عن تهيئة اللغة للبدأ بالتنفيذ
	KafStatus status = kafMain_init(_args);
	if (KAFSTATUS_IS_EXIT(status)) {
		kafMain_free();
		return status.exitcode;
	}
	else if (KAFSTATUS_EXCEPTION(status)) {
		kafMain_exitError(status);
	}

	// هذه الدالة مسؤلة عن تشغيل البرنامج
	return kaf_runMain();
}

static int kaf_mainWchar(int _argc, wchar_t** _argv) {
	KafArgv args_ = {
		.argc = (KafIntT)_argc,
		.useBytesArgv = 0,
		.bytesArgv = nullptr,
		.wcharArgv = _argv
	};
	return (int)kafMain_main(&args_);
}

static int kaf_mainBytes(int _argc, char** _argv) {
	KafArgv args_ = {
		.argc = (KafIntT)_argc,
		.useBytesArgv = 1,
		.bytesArgv = _argv,
		.wcharArgv = nullptr
	};
	return (int)kafMain_main(&args_);
}

#ifdef _WINDOWS
int wmain(int _argc, wchar_t** _argv) {
	return kaf_mainWchar(_argc, _argv);
}
#else
int main(int _argc, char** _argv) {
	return kaf_mainBytes(_argc, _argv);
}
#endif
