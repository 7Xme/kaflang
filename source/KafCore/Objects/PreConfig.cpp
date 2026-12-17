#include "kaf.h"

#include "KafCore_FileUtils.h"
#include "KafCore_GetOption.h"
#include "KafCore_InitConfig.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_Runtime.h"



// 20
const char* _kafFileSystemDefaultEncoding_ = nullptr;
KafIntT _kafHasFileSystemDefaultEncoding_ = 0;
const char* _kafFileSystemDefaultEncodeErrors_ = nullptr;
KafIntT _kafHasFileSystemDefaultEncodeErrors_ = 0;

void _kaf_clearFileSystemEncoding(void) {
	KAF_COMP_DIAG_PUSH
		KAF_COMP_DIAG_IGNORE_DEPR_DECLS
		if (!_kafHasFileSystemDefaultEncoding_ and _kafFileSystemDefaultEncoding_) {
			kafMem_dataFree((char*)_kafFileSystemDefaultEncoding_);
			_kafFileSystemDefaultEncoding_ = nullptr;
		}
	if (!_kafHasFileSystemDefaultEncodeErrors_ and _kafFileSystemDefaultEncodeErrors_) {
		kafMem_dataFree((char*)_kafFileSystemDefaultEncodeErrors_);
		_kafFileSystemDefaultEncodeErrors_ = nullptr;
	}
	KAF_COMP_DIAG_POP
}

KafIntT _kaf_setFileSystemEncoding(const char* _encoding,
	const char* _errors) { // 46
	char* encoding2 = kafMem_strDup(_encoding);
	if (encoding2 == nullptr) {
		return -1;
	}

	char* errors2 = kafMem_strDup(_errors);
	if (errors2 == nullptr) {
		kafMem_dataFree(encoding2);
		return -1;
	}

	_kaf_clearFileSystemEncoding();

	KAF_COMP_DIAG_PUSH
		KAF_COMP_DIAG_IGNORE_DEPR_DECLS
		_kafFileSystemDefaultEncoding_ = encoding2;
	_kafHasFileSystemDefaultEncoding_ = 0;

	_kafFileSystemDefaultEncodeErrors_ = errors2;
	_kafHasFileSystemDefaultEncodeErrors_ = 0;
	KAF_COMP_DIAG_POP
		return 0;
}




KafStatus _kafArgv_asWStrList(const KafArgv* _args, KafWStringList* _list) { // 78


	KafWStringList wArgv = KAFWIDESTRINGLIST_INIT;
	if (_args->useBytesArgv) {
		wArgv.items = (wchar_t**)kafMem_dataAlloc(_args->argc * sizeof(wchar_t*));
		if (wArgv.items == nullptr) {
			return KAFSTATUS_NO_MEMORY();
		}

		for (KafIntT i = 0; i < _args->argc; i++) {
			KafUSizeT len{};
			wchar_t* arg = kaf_decodeLocale(_args->bytesArgv[i], &len);
			if (arg == nullptr) {
				_kafWStringList_clear(&wArgv);
				DECODE_LOCALE_ERR("command line arguments", len);
			}
			wArgv.items[i] = arg;
			wArgv.length++;
		}

		_kafWStringList_clear(_list);
		*_list = wArgv;
	}
	else {
		wArgv.length = _args->argc;
		wArgv.items = (wchar_t**)_args->wcharArgv;
		if (_kafWStringList_copy(_list, &wArgv)) {
			return KAFSTATUS_NO_MEMORY();
		}
	}

	return KAFSTATUS_OK();
}


/* ---------------------------------- KafPreCmdline ---------------------------------- */

void _kafPreCMDLine_clear(KafPreCmdline* _cmdline) { // 116
	_kafWStringList_clear(&_cmdline->argv);
	_kafWStringList_clear(&_cmdline->xoptions);
}

KafStatus _kafPreCMDLine_setArgv(KafPreCmdline* _cmdline, const KafArgv* _args) { // 124
	return _kafArgv_asWStrList(_args, &_cmdline->argv);
}

static void preCMDLine_getPreConfig(KafPreCmdline* _cmdline, const KafPreConfig* _config) { // 131
#define COPY_ATTR(_attr) \
    if (_config->_attr != -1) { \
        _cmdline->_attr = _config->_attr; \
    }

	COPY_ATTR(isolated);
	COPY_ATTR(useEnvironment);
	COPY_ATTR(devMode);

#undef COPY_ATTR
}

static void preCMDLine_setPreConfig(const KafPreCmdline* _cmdline,
	KafPreConfig* _config) { // 147
#define COPY_ATTR(_attr) \
    _config->_attr = _cmdline->_attr

	COPY_ATTR(isolated);
	COPY_ATTR(useEnvironment);
	COPY_ATTR(devMode);

#undef COPY_ATTR
}

KafStatus _kafPreCMDLine_setConfig(const KafPreCmdline* _cmdline, KafConfig* _config) { // 154
#define COPY_ATTR(_attr) \
    _config->_attr = _cmdline->_attr

	KafStatus status = _kafWStringList_extend(&_config->xoptions, &_cmdline->xoptions);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	COPY_ATTR(isolated);
	COPY_ATTR(useEnvironment);
	COPY_ATTR(devMode);
	COPY_ATTR(warnDefaultEncoding);
	return KAFSTATUS_OK();

#undef COPY_ATTR
}



/* Parse the command line arguments */
static KafStatus preCmdline_parseCmdline(KafPreCmdline* _cmdline) { // 182
	const KafWStringList* argv = &_cmdline->argv;

	_kafOS_resetGetOpt();
	_kafOSOptErr_ = 0;
	do {
		KafIntT longindex = -1;
		KafIntT c = _kafOS_getOpt(argv->length, argv->items, &longindex);

		if (c == EOF || c == 'c' || c == 'm') {
			break;
		}

		switch (c) {
		case 'E':
			_cmdline->useEnvironment = 0;
			break;

		case 'I':
			_cmdline->isolated = 1;
			break;

		case 'X':
		{
			KafStatus status = kafWStringList_append(&_cmdline->xoptions,
				_kafOSOptArg_);
			if (KAFSTATUS_EXCEPTION(status)) {
				return status;
			}
			break;
		}

		default:
			break;
		}
	}
	while (1);

	return KAFSTATUS_OK();
}




KafStatus _kafPreCMDLine_read(KafPreCmdline* _cmdline,
	const KafPreConfig* _preConfig) { // 230
	preCMDLine_getPreConfig(_cmdline, _preConfig);

	if (_preConfig->parseArgv) {
		KafStatus status = preCmdline_parseCmdline(_cmdline);
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}

	/* isolated, useEnvironment */
	if (_cmdline->isolated < 0) {
		_cmdline->isolated = 0;
	}
	if (_cmdline->isolated > 0) {
		_cmdline->useEnvironment = 0;
	}
	if (_cmdline->useEnvironment < 0) {
		_cmdline->useEnvironment = 0;
	}

	/* devMode */
	if ((_cmdline->devMode < 0)
		and (_kaf_getXOption(&_cmdline->xoptions, L"dev")
			or _kaf_getEnv(_cmdline->useEnvironment, "KAFDEVMODE"))) {
		_cmdline->devMode = 1;
	}
	if (_cmdline->devMode < 0) {
		_cmdline->devMode = 0;
	}

	// warnDefaultEncoding
	if (_kaf_getXOption(&_cmdline->xoptions, L"warnDefaultEncoding")
		or _kaf_getEnv(_cmdline->useEnvironment, "KAFWARNDEFAULTENCODING")) {
		_cmdline->warnDefaultEncoding = 1;
	}

	return KAFSTATUS_OK();
}

/* ---------------------------------- KafPreConfig ---------------------------------- */


void _kafPreConfig_initCompatConfig(KafPreConfig* _config) { // 280
	memset(_config, 0, sizeof(*_config));

	_config->configInit = (KafIntT)KafConfig_Init_COMPAT;
	_config->parseArgv = 0;
	_config->isolated = -1;
	_config->useEnvironment = -1;
	_config->configureLocale = 1;

	_config->utf8Mode = 0;
	_config->coerceCLocale = 0;
	_config->coerceCLocaleWarn = 0;

	_config->devMode = -1;
#ifdef _WINDOWS
	_config->legacyWindowsFSEncoding = -1;
#endif
}


void kafPreConfig_initKafConfig(KafPreConfig* _config) { // 311
	_kafPreConfig_initCompatConfig(_config);

	_config->configInit = (KafIntT)KafConfig_Init_KAF;
	_config->isolated = 0;
	_config->parseArgv = 1;
	_config->useEnvironment = 1;
	_config->coerceCLocale = -1;
	_config->coerceCLocaleWarn = -1;
	_config->utf8Mode = -1;
#ifdef _WINDOWS
	_config->legacyWindowsFSEncoding = 0;
#endif
}



static void preconfig_copy(KafPreConfig* config, const KafPreConfig* config2) { // 379
#define COPY_ATTR(ATTR) config->ATTR = config2->ATTR

	COPY_ATTR(configInit);
	COPY_ATTR(parseArgv);
	COPY_ATTR(isolated);
	COPY_ATTR(useEnvironment);
	COPY_ATTR(configureLocale);
	COPY_ATTR(devMode);
	COPY_ATTR(coerceCLocale);
	COPY_ATTR(coerceCLocaleWarn);
	COPY_ATTR(utf8Mode);
	//COPY_ATTR(allocator);
#ifdef _WINDOWS
	COPY_ATTR(legacyWindowsFSEncoding);
#endif

#undef COPY_ATTR
}


void kafPreConfig_initIsolatedConfig(KafPreConfig* config) { // 332
	_kafPreConfig_initCompatConfig(config);

	config->configInit = (KafIntT)ConfigInitEnum_::KafConfig_Init_ISOLATED;
	config->configureLocale = 0;
	config->isolated = 1;
	config->useEnvironment = 0;
	config->utf8Mode = 0;
	config->devMode = 0;
#ifdef _WINDOWS
	config->legacyWindowsFSEncoding = 0;
#endif
}


KafStatus _kafPreConfig_initFromPreConfig(KafPreConfig* _config,
	const KafPreConfig* _config2) { // 349
	kafPreConfig_initKafConfig(_config);
	preconfig_copy(_config, _config2);
	return KAFSTATUS_OK();
}

void _kafPreConfig_initFromConfig(KafPreConfig* _preConfig,
	const KafConfig* _config) { // 359
	ConfigInitEnum_ config_init = (ConfigInitEnum_)_config->configInit;
	switch (config_init) {
	case ConfigInitEnum_::KafConfig_Init_KAF:
		kafPreConfig_initKafConfig(_preConfig);
		break;
	case ConfigInitEnum_::KafConfig_Init_ISOLATED:
		kafPreConfig_initIsolatedConfig(_preConfig);
		break;
	case ConfigInitEnum_::KafConfig_Init_COMPAT:
	default:
		_kafPreConfig_initCompatConfig(_preConfig);
	}

	_kafPreConfig_getConfig(_preConfig, _config);
}

void _kafPreConfig_getConfig(KafPreConfig* _preConfig,
	const KafConfig* _config) { // 448
#define COPY_ATTR(_attr) \
    if (_config->_attr != -1) { \
        _preConfig->_attr = _config->_attr; \
    }

	COPY_ATTR(parseArgv);
	COPY_ATTR(isolated);
	COPY_ATTR(useEnvironment);
	COPY_ATTR(devMode);

#undef COPY_ATTR
}


static void preconfig_getGlobalVars(KafPreConfig* _config) { // 465
	if (_config->configInit != ConfigInitEnum_::KafConfig_Init_COMPAT) {
		/* Kaf and Isolated configuration ignore global variables */
		return;
	}

#define COPY_FLAG(_attr, _value) \
    if (_config->_attr < 0) { \
        _config->_attr = _value; \
    }
#define COPY_NOT_FLAG(_attr, _value) \
    if (_config->_attr < 0) { \
        _config->_attr = !(_value); \
    }

	KAF_COMP_DIAG_PUSH;
	KAF_COMP_DIAG_IGNORE_DEPR_DECLS;
	COPY_FLAG(isolated, _kafIsolatedFlag_);
	COPY_NOT_FLAG(useEnvironment, _kafIgnoreEnvironmentFlag_);
	if (_kafUTF8Mode_ > 0) {
		_config->utf8Mode = _kafUTF8Mode_;
	}
#ifdef _WINDOWS
	COPY_FLAG(legacyWindowsFSEncoding, _kafLegacyWindowsFSEncodingFlag_);
#endif
	KAF_COMP_DIAG_POP

	#undef COPY_FLAG
	#undef COPY_NOT_FLAG
}

static void preConfig_setGlobalVars(const KafPreConfig* _config) { // 499
#define COPY_FLAG(_attr, _var) \
    if (_config->_attr >= 0) { \
        _var = _config->_attr; \
    }
#define COPY_NOT_FLAG(_attr, _var) \
    if (_config->_attr >= 0) { \
        _var = !_config->_attr; \
    }

	KAF_COMP_DIAG_PUSH;
	KAF_COMP_DIAG_IGNORE_DEPR_DECLS;
	COPY_FLAG(isolated, _kafIsolatedFlag_);
	COPY_NOT_FLAG(useEnvironment, _kafIgnoreEnvironmentFlag_);
#ifdef _WINDOWS
	COPY_FLAG(legacyWindowsFSEncoding, _kafLegacyWindowsFSEncodingFlag_);
#endif
	COPY_FLAG(utf8Mode, _kafUTF8Mode_);
	KAF_COMP_DIAG_POP

	#undef COPY_FLAG
	#undef COPY_NOT_FLAG
}

const char* _kaf_getEnv(KafIntT _useEnvironment, const char* _name) { // 526
	if (!_useEnvironment) {
		return nullptr;
	}

	const char* var = getenv(_name);
	if (var and var[0] != '\0') {
		return var;
	}
	else {
		return nullptr;
	}
}


KafIntT _kaf_strToInt(const char* _str, KafIntT* _result) { // 545
	const char* endptr = _str;
	errno = 0;
	long value = strtol(_str, (char**)&endptr, 10);
	if (*endptr != '\0' or errno == ERANGE) {
		return -1;
	}
	if (value < INT_MIN or value > INT_MAX) {
		return -1;
	}

	*_result = (KafIntT)value;
	return 0;
}


void _kaf_getEnvFlag(KafIntT _useEnvironment, KafIntT* _flag, const char* _name) { // 563
	const char* var = _kaf_getEnv(_useEnvironment, _name);
	if (!var) {
		return;
	}
	KafIntT value{};
	if (_kaf_strToInt(var, &value) < 0 or value < 0) {
		value = 1;
	}
	if (*_flag < value) {
		*_flag = value;
	}
}


const wchar_t* _kaf_getXOption(const KafWStringList* _xoptions, const wchar_t* _name) { // 581
	for (KafSizeT i = 0; i < _xoptions->length; i++) {
		const wchar_t* option = _xoptions->items[i];
		KafUSizeT len{};
		const wchar_t* sep = wcschr(option, L'=');
		if (sep != nullptr) {
			len = (sep - option);
		}
		else {
			len = wcslen(option);
		}
		if (wcsncmp(option, _name, len) == 0 and _name[len] == L'\0') {
			return option;
		}
	}
	return nullptr;
}


static KafStatus preConfig_initUTF8Mode(KafPreConfig* _config, const KafPreCmdline* _cmdline) { // 602
#ifdef _WINDOWS
	if (_config->legacyWindowsFSEncoding) {
		_config->utf8Mode = 0;
	}
#endif

	if (_config->utf8Mode >= 0) {
		return KAFSTATUS_OK();
	}

	const wchar_t* xopt;
	xopt = _kaf_getXOption(&_cmdline->xoptions, L"utf8");
	if (xopt) {
		const wchar_t* sep = wcschr(xopt, L'=');
		if (sep) {
			xopt = sep + 1;
			if (wcscmp(xopt, L"1") == 0) {
				_config->utf8Mode = 1;
			}
			else if (wcscmp(xopt, L"0") == 0) {
				_config->utf8Mode = 0;
			}
			else {
				return KAFSTATUS_ERR("invalid -X utf8 option value");
			}
		}
		else {
			_config->utf8Mode = 1;
		}
		return KAFSTATUS_OK();
	}

	const char* opt = _kaf_getEnv(_config->useEnvironment, "KAFUTF8");
	if (opt) {
		if (strcmp(opt, "1") == 0) {
			_config->utf8Mode = 1;
		}
		else if (strcmp(opt, "0") == 0) {
			_config->utf8Mode = 0;
		}
		else {
			return KAFSTATUS_ERR("invalid KAFUTF8 environment "
				"variable value");
		}
		return KAFSTATUS_OK();
	}


#ifndef _WINDOWS
	if (_config->utf8Mode < 0) {
		const char* ctypeLoc = setlocale(LC_CTYPE, nullptr);
		if (ctypeLoc != nullptr
			and (strcmp(ctypeLoc, "C") == 0
				or strcmp(ctypeLoc, "POSIX") == 0)) {
			_config->utf8Mode = 1;
		}
	}
#endif

	if (_config->utf8Mode < 0) {
		_config->utf8Mode = 0;
	}
	return KAFSTATUS_OK();
}


static void preConfig_initCoerceCLocale(KafPreConfig* _config) { // 673
	if (!_config->configureLocale) {
		_config->coerceCLocale = 0;
		_config->coerceCLocaleWarn = 0;
		return;
	}

	const char* env = _kaf_getEnv(_config->useEnvironment, "KAFCOERCECLOCALE");
	if (env) {
		if (strcmp(env, "0") == 0) {
			if (_config->coerceCLocale < 0) {
				_config->coerceCLocale = 0;
			}
		}
		else if (strcmp(env, "warn") == 0) {
			if (_config->coerceCLocaleWarn < 0) {
				_config->coerceCLocaleWarn = 1;
			}
		}
		else {
			if (_config->coerceCLocale < 0) {
				_config->coerceCLocale = 1;
			}
		}
	}

	if (_config->coerceCLocale < 0 or _config->coerceCLocale == 1) {
		if (_kaf_legacyLocaleDetected(0)) {
			_config->coerceCLocale = 2;
		}
		else {
			_config->coerceCLocale = 0;
		}
	}

	if (_config->coerceCLocaleWarn < 0) {
		_config->coerceCLocaleWarn = 0;
	}
}


static KafStatus preConfig_read(KafPreConfig* config, KafPreCmdline* cmdline) { // 745
	KafStatus status{};

	status = _kafPreCMDLine_read(cmdline, config);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	preCMDLine_setPreConfig(cmdline, config);

	/* legacyWindowsFSEncoding, coerceCLocale, utf8Mode */
#ifdef _WINDOWS
	_kaf_getEnvFlag(config->useEnvironment,
		&config->legacyWindowsFSEncoding,
		"KAFLEGACYWINDOWSFSENCODING");
#endif

	preConfig_initCoerceCLocale(config);

	status = preConfig_initUTF8Mode(config, cmdline);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	/* allocator */
	//status = preConfig_initAllocator(config);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	return status;
	//}

	return KAFSTATUS_OK();
}




KafStatus _kafPreConfig_read(KafPreConfig* _config, const KafArgv* _args) { // 797
	KafStatus status{};

	status = _kafRuntime_initialize();
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	preconfig_getGlobalVars(_config);

	/* Copy LC_CTYPE locale, since it's modified later */
	const char* loc = setlocale(LC_CTYPE, nullptr);
	if (loc == nullptr) {
		return KAFSTATUS_ERR("failed to LC_CTYPE locale");
	}
	char* initCtypeLocale = kafMem_strDup(loc);
	if (initCtypeLocale == nullptr) {
		return KAFSTATUS_NO_MEMORY();
	}

	/* Save the config to be able to restore it if encodings change */
	KafPreConfig saveConfig{};

	status = _kafPreConfig_initFromPreConfig(&saveConfig, _config);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	/* Set LC_CTYPE to the user preferred locale */
	if (_config->configureLocale) {
		_kaf_setLocaleFromEnv(LC_CTYPE);
	}

	KafPreConfig saveRuntimeConfig{};
	preconfig_copy(&saveRuntimeConfig, &_kafRuntime_.preConfig);

	KafPreCmdline cmdline = KAFPRECMDLINE_INIT;
	KafIntT localeCoerced = 0;
	KafIntT loops = 0;

	while (1) {
		KafIntT utf8Mode = _config->utf8Mode;

		/* Watchdog to prevent an infinite loop */
		loops++;
		if (loops == 3) {
			status = KAFSTATUS_ERR("Encoding changed twice while "
				"reading the configuration");
			goto done;
		}

		preconfig_copy(&_kafRuntime_.preConfig, _config);

		if (_args) {
			// Set command line arguments at each iteration. If they are bytes
			// strings, they are decoded from the new encoding.
			status = _kafPreCMDLine_setArgv(&cmdline, _args);
			if (KAFSTATUS_EXCEPTION(status)) {
				goto done;
			}
		}

		status = preConfig_read(_config, &cmdline);
		if (KAFSTATUS_EXCEPTION(status)) {
			goto done;
		}

		/* The legacy C locale assumes ASCII as the default text encoding, which
		 * causes problems not only for the Kaf runtime, but also other
		 * components like GNU readline.
		 *
		 * Accordingly, when the CLI detects it, it attempts to coerce it to a
		 * more capable UTF-8 based alternative.
		 */
		int encoding_changed = 0;
		if (_config->coerceCLocale and !localeCoerced) {
			localeCoerced = 1;
			_kaf_coerceLegacyLocale(0);
			encoding_changed = 1;
		}

		if (utf8Mode == -1) {
			if (_config->utf8Mode == 1) {
				/* UTF-8 Mode enabled */
				encoding_changed = 1;
			}
		}
		else {
			if (_config->utf8Mode != utf8Mode) {
				encoding_changed = 1;
			}
		}

		if (!encoding_changed) {
			break;
		}

		/* Reset the configuration before reading again the configuration,
		   just keep UTF-8 Mode and coerce C locale value. */
		KafIntT newUtf8Mode = _config->utf8Mode;
		KafIntT newCoerceCLocale = _config->coerceCLocale;
		preconfig_copy(_config, &saveConfig);
		_config->utf8Mode = newUtf8Mode;
		_config->coerceCLocale = newCoerceCLocale;

		/* The encoding changed: read again the configuration
		   with the new encoding */
	}
	status = KAFSTATUS_OK();

done:
	// Revert side effects
	setlocale(LC_CTYPE, initCtypeLocale);
	kafMem_dataFree(initCtypeLocale);
	preconfig_copy(&_kafRuntime_.preConfig, &saveRuntimeConfig);
	_kafPreCMDLine_clear(&cmdline);
	return status;
}




KafStatus _kafPreConfig_write(const KafPreConfig* _srcConfig) { // 937
	KafPreConfig config{};

	KafStatus status = _kafPreConfig_initFromPreConfig(&config, _srcConfig);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	if (_kafRuntime_.coreInitialized) {
		return KAFSTATUS_OK();
	}

	//KafMemAllocatorName name = (KafMemAllocatorName)config.allocator;
	//if (name != KafMem_Allocator_NotSet) {
	//	if (_kafMem_setupAllocators(name) < 0) {
	//		return KAFSTATUS_ERR("Unknown KAFMALLOC allocator");
	//	}
	//}

	preConfig_setGlobalVars(&config);

	if (config.configureLocale) {
		if (config.coerceCLocale) {
			if (!_kaf_coerceLegacyLocale(config.coerceCLocaleWarn)) {
				config.coerceCLocale = 0;
			}
		}

		/* Set LC_CTYPE to the user preferred locale */
		_kaf_setLocaleFromEnv(LC_CTYPE);
	}

	/* Write the new pre-configuration into _kafRuntime_ */
	preconfig_copy(&_kafRuntime_.preConfig, &config);

	return KAFSTATUS_OK();
}
