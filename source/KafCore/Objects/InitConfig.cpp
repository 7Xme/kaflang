#include "kaf.h"

#include "KafCore_GetOption.h"
#include "KafCore_InitConfig.h"
#include "KafCore_Interpreter.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_Memory.h"
#include "KafCore_Long.h"
#include "KafCore_State.h"
#include "KafCore_Runtime.h"

#include "OSDefs.h"

#include <locale.h>
#include <stdlib.h>
#ifdef _WINDOWS
#include <fcntl.h>
#else
#include <unistd.h>
#endif


#include "ConfigCommon.h"

/* --------------------------------------------- KafConfig setters --------------------------------------------- */

typedef KafObject* (*ConfigSysFlagSetter) (KafIntT);

static KafObject* config_sysFlagLong(KafIntT _value) {
	return kafLong_fromLong(_value);
}

static KafObject* config_sysFlagNot(KafIntT _value) { // 39
	_value = not _value;
	return config_sysFlagLong(_value);
}



/* ---------------------------------------------- KafConfig spec ---------------------------------------------- */

enum KafConfigMemberType_ { // 49
	Kaf_Config_Member_INT = 0,
	Kaf_Config_Member_UINT = 1,
	Kaf_Config_Member_ULONG = 2,
	Kaf_Config_Member_BOOL = 3,
	Kaf_Config_Member_WSTR = 10,
	Kaf_Config_Member_WSTR_OPT = 11,
	Kaf_Config_Member_WSTR_LIST = 12,
};

enum KafConfigMemberVisibility { // 60
	Kaf_Config_Member_INIT_ONLY = 0,
	Kaf_Config_Member_READ_ONLY = 1,
	Kaf_Config_Member_PUBLIC = 2,
};

class KafConfigSysSpec { // 71
public:
	const char* attr{};
	KafIntT flagIndex{};
	ConfigSysFlagSetter flagSetter{};
};

class KafConfigSpec { // 43
public:
	const char* name{};
	KafUSizeT offset{};
	KafConfigMemberType_ type{};
	KafConfigMemberVisibility visibility{};
	KafConfigSysSpec sys{};
};

// 85
#define SPEC(_name, _member, _type, _visibility, _sys) \
    {#_name, offsetof(KafConfig, _member), \
     Kaf_Config_Member_##_type, Kaf_Config_Member_##_visibility, _sys}

#define SYS_ATTR(name) {name, -1, nullptr}
#define SYS_FLAG_SETTER(index, setter) {nullptr, index, setter}
#define SYS_FLAG(index) SYS_FLAG_SETTER(index, nullptr)
#define NO_SYS SYS_ATTR(nullptr)

static const KafConfigSpec _kafConfigSpec_[] = { // 95 //* todo //* important

	// --- Public options -----------
	SPEC(argv, argv, WSTR_LIST, PUBLIC, SYS_ATTR("مدخلات_التشغيل")),
	SPEC(سابقة_اساسية_تنفيذي, baseExecPrefix, WSTR_OPT, PUBLIC, SYS_ATTR("baseExecPrefix")),
	SPEC(تنفيذي_اساسي, baseExecutable, WSTR_OPT, PUBLIC, SYS_ATTR("baseExecutable")),
	SPEC(سابقة_اساسية, basePrefix, WSTR_OPT, PUBLIC, SYS_ATTR("basePrefix")),
	SPEC(bytesWarning, bytesWarning, UINT, PUBLIC, SYS_FLAG(9)),
	SPEC(سابقة_التنفيذي, execPrefix, WSTR_OPT, PUBLIC, SYS_ATTR("execPrefix")),
	SPEC(تنفيذي, executable, WSTR_OPT, PUBLIC, SYS_ATTR("executable")),
	SPEC(inspect, inspect, BOOL, PUBLIC, SYS_FLAG(1)),
	SPEC(intMaxStrDigits, intMaxStrDigits, UINT, PUBLIC, NO_SYS),
	SPEC(interactive, interactive, BOOL, PUBLIC, SYS_FLAG(2)),
	SPEC(مسارات_البحث_الوحدة, moduleSearchPaths, WSTR_LIST, PUBLIC, SYS_ATTR("path")),
	SPEC(optimizationLevel, optimizationLevel, UINT, PUBLIC, SYS_FLAG(3)),
	SPEC(parserDebug, parserDebug, BOOL, PUBLIC, SYS_FLAG(0)),
	SPEC(مجلد_مكتبة_المنصة, platLibDir, WSTR, PUBLIC, SYS_ATTR("platLibDir")),
	SPEC(السابقة, prefix, WSTR_OPT, PUBLIC, SYS_ATTR("prefix")),
	SPEC(kafCachePrefix, kafCachePrefix, WSTR_OPT, PUBLIC, SYS_ATTR("kafCachePrefix")),
	SPEC(quiet, quiet, BOOL, PUBLIC, SYS_FLAG(10)),
	SPEC(مجلد_المكتبة_القياسية, stdLibDir, WSTR_OPT, PUBLIC, SYS_ATTR("stdLibDir")),
	SPEC(استخدم_البيئة, useEnvironment, BOOL, PUBLIC, SYS_FLAG_SETTER(7, config_sysFlagNot)),
	SPEC(verbose, verbose, UINT, PUBLIC, SYS_FLAG(8)),
	SPEC(warnoptions, warnoptions, WSTR_LIST, PUBLIC, SYS_ATTR("warnoptions")),
	SPEC(writeBytecode, writeBytecode, BOOL, PUBLIC, SYS_FLAG_SETTER(4, config_sysFlagNot)),
	SPEC(xoptions, xoptions, WSTR_LIST, PUBLIC, SYS_ATTR("xoptions")),

	// --- Read-only options -----------

#ifdef KAF_STATS
	SPEC(_kafstats, BOOL, READ_ONLY, NO_SYS),
#endif
	SPEC(bufferedStdio, bufferedStdio, BOOL, READ_ONLY, NO_SYS),
	SPEC(checkHashKafCSMode, checkHashKafCSMode, WSTR, READ_ONLY, NO_SYS),
	SPEC(codeDebugRanges, codeDebugRanges, BOOL, READ_ONLY, NO_SYS),
	SPEC(configureCStdio, configureCStdio, BOOL, READ_ONLY, NO_SYS),
	SPEC(cpuCount, cpuCount, INT, READ_ONLY, NO_SYS),
	SPEC(devMode, devMode, BOOL, READ_ONLY, NO_SYS),  // sys.flags.devMode
	SPEC(dumpRefs, dumpRefs, BOOL, READ_ONLY, NO_SYS),
	SPEC(dumpRefsFile, dumpRefsFile, WSTR_OPT, READ_ONLY, NO_SYS),

	SPEC(tlbcEnabled, tlbcEnabled, INT, READ_ONLY, NO_SYS), // thread-local bytecode

	SPEC(faultHandler, faultHandler, BOOL, READ_ONLY, NO_SYS),
	SPEC(fileSystemEncoding, fileSystemEncoding, WSTR, READ_ONLY, NO_SYS),
	SPEC(fileSystemErrors, fileSystemErrors, WSTR, READ_ONLY, NO_SYS),
	SPEC(hashSeed, hashSeed, ULONG, READ_ONLY, NO_SYS),
	SPEC(الرئيسية, home, WSTR_OPT, READ_ONLY, NO_SYS),
	SPEC(importTime, importTime, BOOL, READ_ONLY, NO_SYS),
	SPEC(installSignalHandlers, installSignalHandlers, BOOL, READ_ONLY, NO_SYS),
	SPEC(isolated, isolated, BOOL, READ_ONLY, NO_SYS),  // sys.flags.isolated
#ifdef _WINDOWS
	SPEC(legacyWindowsStdio, legacyWindowsStdio, BOOL, READ_ONLY, NO_SYS),
#endif
	SPEC(mallocStats, mallocStats, BOOL, READ_ONLY, NO_SYS),
	SPEC(الوسيطات_الرئيسية, origArgv, WSTR_LIST, READ_ONLY, SYS_ATTR("origArgv")),
	SPEC(parseArgv, parseArgv, BOOL, READ_ONLY, NO_SYS),
	SPEC(pathConfigWarnings, pathConfigWarnings, BOOL, READ_ONLY, NO_SYS),
	SPEC(perfProfiling, perfProfiling, UINT, READ_ONLY, NO_SYS),
	SPEC(اسم_البرنامج, programName, WSTR, READ_ONLY, NO_SYS),
	SPEC(runCommand, runCommand, WSTR_OPT, READ_ONLY, NO_SYS),
	SPEC(runFilename, runFilename, WSTR_OPT, READ_ONLY, NO_SYS),
	SPEC(runModule, runModule, WSTR_OPT, READ_ONLY, NO_SYS),

	SPEC(safePath, safePath, BOOL, READ_ONLY, NO_SYS),
	SPEC(showRefCount, showRefCount, BOOL, READ_ONLY, NO_SYS),
	SPEC(siteImport, siteImport, BOOL, READ_ONLY, NO_SYS),
	SPEC(skipFirstLine, skipFirstLine, BOOL, READ_ONLY, NO_SYS),
	SPEC(stdioEncoding, stdioEncoding, WSTR, READ_ONLY, NO_SYS),
	SPEC(stdioErrors, stdioErrors, WSTR, READ_ONLY, NO_SYS),
	SPEC(tracemalloc, tracemalloc, UINT, READ_ONLY, NO_SYS),
	SPEC(useFrozenModules, useFrozenModules, BOOL, READ_ONLY, NO_SYS),
	SPEC(useHashSeed, useHashSeed, BOOL, READ_ONLY, NO_SYS),
	SPEC(userSiteDirectory, userSiteDirectory, BOOL, READ_ONLY, NO_SYS),
	SPEC(warnDefaultEncoding, warnDefaultEncoding, BOOL, READ_ONLY, NO_SYS),

	// --- Init-only options -----------

	SPEC(configInit, configInit, UINT, INIT_ONLY, NO_SYS),
	SPEC(initMain, initMain, BOOL, INIT_ONLY, NO_SYS),
	SPEC(installImportLib, installImportLib, BOOL, INIT_ONLY, NO_SYS),
	SPEC(هل_كاف_بناء, isKafBuild, BOOL, INIT_ONLY, NO_SYS),
	SPEC(ضبط_مسارات_البحث_الوحدة, moduleSearchPathsSet, BOOL, INIT_ONLY, NO_SYS),
	SPEC(kafPathEnv, kafPathEnv, WSTR_OPT, INIT_ONLY, NO_SYS),
	SPEC(sysPath0, sysPath0, WSTR_OPT, INIT_ONLY, NO_SYS),

	// Array terminator
	{nullptr, 0, (KafConfigMemberType_)0, (KafConfigMemberVisibility)0, NO_SYS},
};

#undef SPEC
#define SPEC(_member, _type, _visibility) \
    {#_member, offsetof(KafPreConfig, _member), KafConfig_Member_##_type, \
     Kaf_Config_Member_##_visibility, NO_SYS}


#undef SPEC
#undef SYS_ATTR
#undef SYS_FLAG_SETTER
#undef SYS_FLAG
#undef NO_SYS


// Forward declarations
static KafObject*
config_get(const KafConfig*, const KafConfigSpec*, KafIntT); // 225


/* --------------------------------------- Command line options --------------------------------------- */
// 140
static const char usageLine[] =
"طريقة_الاستخدام: %ls [خيار] ... [-ص نص | -ك مكتبة | ملف | - ] [وسيط] ...\n";

static const char usageHelp[] = "\
-ص : يتم تمرير البرنامج ك نص\n\
-ك : تشغيل مكتبة\n\
ملف : تشغيل البرنامج من ملف\n\
- : يتم تشغيل البرنامج من الطرفية\n\
وسيط ...: وسيطات يتم تمريرها الى النظام.مدخلات_التشغيل[1:]\n\
-م : طباعة رسالة المساعدة (--مساعدة)\n\
-ن : طباعة نسخة كاف الحالية (--نسخة)\n\
";

/* --- Global configuration variables ----------------------------- */

/* UTF-8 mode: if equals to 1, use the UTF-8 encoding, and change
   stdin and stdout error handler to "surrogateescape". */
KafIntT _kafUTF8Mode_ = 0;
KafIntT _kafDebugFlag_ = 0;
KafIntT _kafVerboseFlag_ = 0;
KafIntT _kafQuietFlag_ = 0;
KafIntT _kafInteractiveFlag_ = 0;
KafIntT _kafInspectFlag_ = 0;
KafIntT _kafOptimizeFlag_ = 0;
KafIntT _kafNoSiteFlag_ = 0;
KafIntT _kafBytesWarningFlag_ = 0;
KafIntT _kafFrozenFlag_ = 0;
KafIntT _kafIgnoreEnvironmentFlag_ = 0;
KafIntT _kafDontWriteBytecodeFlag_ = 0;
KafIntT _kafNoUserSiteDirectory_ = 0;
KafIntT _kafUnbufferedStdioFlag_ = 0;
KafIntT _kafHashRandomizationFlag_ = 0;
KafIntT _kafIsolatedFlag_ = 0;
#ifdef _WINDOWS
KafIntT _kafLegacyWindowsFSEncodingFlag_ = 0;
KafIntT _kafLegacyWindowsStdioFlag_ = 0;
#endif

/* -------------------------- KafConfig command line parser -------------------------- */

static void config_usage(KafIntT _error, const wchar_t* program) { // 2488
	FILE* f = _error ? stderr : stdout;

	fprintf(f, usageLine, program);

	if (_error) {
		fprintf(f, "لمزيد من المعلومات قم بكتابة `kaf -م'.\n");
	}
	else {
		fputs(usageHelp, f);
	}
}

static void config_envVarsUsage(void) { // 2500
	//printf(_usageEnvVars_, (wint_t)DELIM, (wint_t)DELIM, KAFHOMEHELP); //* todo
}

static void config_xoptionsUsage(void) { // 2505
	//puts(_usageXoptions_); //* todo
}

static void config_completeUsage(const wchar_t* _program) { // 2510
	config_usage(0, _program);
	putchar('\n');
	config_envVarsUsage();
	putchar('\n');
	config_xoptionsUsage();
}




/* ----------------------------------- KafStatus ----------------------------------- */

KafStatus kafStatus_ok(void) { // 533
	return KAFSTATUS_OK();
}

KafStatus kafStatus_error(const char* _errMsg) { // 536
	return {
		.type = KafStatus::KafStatus_Type_ERROR,
		.errMsg = _errMsg
	};
}

KafStatus kafStatus_noMemory(void) { // 543
	return kafStatus_error("لم يتمكن من الحجز في الذاكرة");
}

KafStatus kafStatus_exit(KafIntT _exitcode) { // 546
	return KAFSTATUS_EXIT(_exitcode);
}

KafIntT kafStatus_exception(KafStatus _status) { // 556
	return KAFSTATUS_EXCEPTION(_status);
}




void _kafWStringList_clear(KafWStringList* _list) { // 608
	for (KafSizeT i = 0; i < _list->length; i++) {
		kafMem_dataFree(_list->items[i]);
	}

	kafMem_dataFree(_list->items);
	_list->length = 0;
	_list->items = nullptr;
}

KafIntT _kafWStringList_copy(KafWStringList* _list, const KafWStringList* _list2) { // 529

	if (_list2->length == 0) {
		_kafWStringList_clear(_list);
		return 0;
	}

	KafWStringList copy = KAFWIDESTRINGLIST_INIT;

	KafUSizeT size = _list2->length * sizeof(_list2->items[0]);
	copy.items = (wchar_t**)kafMem_dataAlloc(size);
	if (copy.items == nullptr) {
		return -1;
	}

	for (KafSizeT i = 0; i < _list2->length; i++) {
		wchar_t* item = kafMem_wcsDup(_list2->items[i]);
		if (item == nullptr) {
			_kafWStringList_clear(&copy);
			return -1;
		}
		copy.items[i] = item;
		copy.length = i + 1;
	}

	_kafWStringList_clear(_list);
	*_list = copy;
	return 0;
}


KafStatus kafWStringList_insert(KafWStringList* _list,
	KafSizeT _index, const wchar_t* _item) { // 564
	KafSizeT len = _list->length;
	if (len == KAF_SIZET_MAX) {
		/* length+1 would overflow */
		return KAFSTATUS_NO_MEMORY();
	}
	if (_index < 0) {
		return KAFSTATUS_ERR("KafWStringList_Insert index must be >= 0");
	}
	if (_index > len) {
		_index = len;
	}

	wchar_t* item2 = kafMem_wcsDup(_item);
	if (item2 == nullptr) {
		return KAFSTATUS_NO_MEMORY();
	}

	KafUSizeT size = (len + 1) * sizeof(_list->items[0]);
	wchar_t** items2 = (wchar_t**)kafMem_dataRealloc(_list->items, size);
	if (items2 == nullptr) {
		kafMem_dataFree(item2);
		return KAFSTATUS_NO_MEMORY();
	}

	if (_index < len) {
		memmove(&items2[_index + 1],
			&items2[_index],
			(len - _index) * sizeof(items2[0]));
	}

	items2[_index] = item2;
	_list->items = items2;
	_list->length++;
	return KAFSTATUS_OK();
}

KafStatus kafWStringList_append(KafWStringList* _list, const wchar_t* _item) { // 605
	return kafWStringList_insert(_list, _list->length, _item);
}

KafStatus _kafWStringList_extend(KafWStringList* _list, const KafWStringList* _list2) { // 689
	for (KafSizeT i = 0; i < _list2->length; i++) {
		KafStatus status = kafWStringList_append(_list, _list2->items[i]);
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}
	return KAFSTATUS_OK();
}

static KafIntT kaf_setArgcArgv(KafSizeT _argc, wchar_t* const* _argv) { // 673
	const KafWStringList argv_list = { .length = _argc, .items = (wchar_t**)_argv };
	KafIntT res{};

	// XXX _kafRuntime_.origArgv only gets cleared by kaf_main(),
	// so it currently leaks for embedders.
	res = _kafWStringList_copy(&_kafRuntime_.origArgv, &argv_list);

	return res;
}


KafObject* _kafWStringList_asList(const KafWStringList* _list) { // 729
	KafObject* kafList = kafList_new(_list->length);
	if (kafList == nullptr) {
		return nullptr;
	}

	for (KafSizeT i = 0; i < _list->length; i++) {
		KafObject* item = kafUStr_fromWideChar(_list->items[i], -1);
		if (item == nullptr) {
			KAF_DECREF(kafList);
			return nullptr;
		}
		KAFLIST_SET_ITEM(kafList, i, item);
	}
	return kafList;
}

static KafObject* _kafWStringList_asTuple(const KafWStringList* _list) { // 751
	KafObject* tuple = kafTuple_new(_list->length);
	if (tuple == nullptr) {
		return nullptr;
	}

	for (KafSizeT i = 0; i < _list->length; i++) {
		KafObject* item = kafUStr_fromWideChar(_list->items[i], -1);
		if (item == nullptr) {
			KAF_DECREF(tuple);
			return nullptr;
		}
		KAFTUPLE_SET_ITEM(tuple, i, item);
	}
	return tuple;
}


/* ---------------------------------------- KafConfig ---------------------------------------- */

#define MAX_HASH_SEED 4294967295UL


void kafConfig_clear(KafConfig* _config) { // 773
#define CLEAR(_attr) \
    do { \
        kafMem_dataFree(_attr); \
        _attr = nullptr; \
    } while (0)

	CLEAR(_config->kafCachePrefix);
	CLEAR(_config->kafPathEnv);
	CLEAR(_config->home);
	CLEAR(_config->programName);

	_kafWStringList_clear(&_config->argv);
	_kafWStringList_clear(&_config->warnoptions);
	_kafWStringList_clear(&_config->xoptions);
	_kafWStringList_clear(&_config->moduleSearchPaths);
	_config->moduleSearchPathsSet = 0;
	CLEAR(_config->stdLibDir);

	CLEAR(_config->executable);
	CLEAR(_config->baseExecutable);
	CLEAR(_config->prefix);
	CLEAR(_config->basePrefix);
	CLEAR(_config->execPrefix);
	CLEAR(_config->baseExecPrefix);
	CLEAR(_config->platLibDir);
	CLEAR(_config->sysPath0);

	CLEAR(_config->fileSystemEncoding);
	CLEAR(_config->fileSystemErrors);
	CLEAR(_config->stdioEncoding);
	CLEAR(_config->stdioErrors);
	CLEAR(_config->runCommand);
	CLEAR(_config->runModule);
	CLEAR(_config->runFilename);
	CLEAR(_config->checkHashKafCSMode);
#ifdef KAF_DEBUG
	CLEAR(_config->runPreSite);
#endif

	_kafWStringList_clear(&_config->origArgv);
#undef CLEAR
}


void _kafConfig_initCompatConfig(KafConfig* _config) { // 934
	memset(_config, 0, sizeof(*_config));

	_config->configInit = (KafIntT)ConfigInitEnum_::KafConfig_Init_COMPAT;
	_config->isolated = -1;
	_config->useEnvironment = -1;
	_config->devMode = -1;
	_config->installSignalHandlers = 1;
	_config->useHashSeed = -1;
	_config->faultHandler = -1;
	_config->tracemalloc = -1;
	_config->perfProfiling = -1;
	_config->moduleSearchPathsSet = 0;
	_config->parseArgv = 0;
	_config->siteImport = -1;
	_config->bytesWarning = -1;
	_config->warnDefaultEncoding = 0;
	_config->inspect = -1;
	_config->interactive = -1;
	_config->optimizationLevel = -1;
	_config->parserDebug = -1;
	_config->writeBytecode = -1;
	_config->verbose = -1;
	_config->quiet = -1;
	_config->userSiteDirectory = -1;
	_config->configureCStdio = 0;
	_config->bufferedStdio = -1;
	_config->installImportLib = 1;
	_config->checkHashKafCSMode = NULL;
	_config->pathConfigWarnings = -1;
	_config->initMain = 1;
#ifdef _WINDOWS
	_config->legacyWindowsStdio = -1;
#endif
#ifdef KAF_DEBUG
	config->useFrozenModules = 0;
#else
	_config->useFrozenModules = 1;
#endif
	_config->safePath = 0;
	_config->intMaxStrDigits = -1;
	_config->isKafBuild = 0;
	_config->codeDebugRanges = 1;
	_config->cpuCount = -1;

	_config->tlbcEnabled = 1;
}


static void config_initDefaults(KafConfig* _config) { // 986
	_kafConfig_initCompatConfig(_config);

	_config->isolated = 0;
	_config->useEnvironment = 1;
	_config->siteImport = 1;
	_config->bytesWarning = 0;
	_config->inspect = 0;
	_config->interactive = 0;
	_config->optimizationLevel = 0;
	_config->parserDebug = 0;
	_config->writeBytecode = 1;
	_config->verbose = 0;
	_config->quiet = 0;
	_config->userSiteDirectory = 1;
	_config->bufferedStdio = 1;
	_config->pathConfigWarnings = 1;
#ifdef _WINDOWS
	_config->legacyWindowsStdio = 0;
#endif
}


void kafConfig_initKafConfig(KafConfig* config) { // 1011
	config_initDefaults(config);

	config->configInit = (KafIntT)ConfigInitEnum_::KafConfig_Init_KAF;
	config->configureCStdio = 1;
	config->parseArgv = 1;
}

void kafConfig_initIsolatedConfig(KafConfig* _config) { // 1022
	config_initDefaults(_config);

	_config->configInit = (KafIntT)ConfigInitEnum_::KafConfig_Init_ISOLATED;
	_config->isolated = 1;
	_config->useEnvironment = 0;
	_config->userSiteDirectory = 0;
	_config->devMode = 0;
	_config->installSignalHandlers = 0;
	_config->useHashSeed = 0;
	_config->tracemalloc = 0;
	_config->perfProfiling = 0;
	_config->intMaxStrDigits = KAF_LONG_DEFAULT_MAX_STR_DIGITS;
	_config->safePath = 1;
	_config->pathConfigWarnings = 0;
#ifdef _WINDOWS
	_config->legacyWindowsStdio = 0;
#endif
}

/* duplicate the string */
KafStatus kafConfig_setString(KafConfig* _config,
	wchar_t** _configStr, const wchar_t* _str) { // 933

	KafStatus status = _kaf_preInitializeFromConfig(_config, nullptr);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	wchar_t* str2{};
	if (_str != nullptr) {
		str2 = kafMem_wcsDup(_str);
		if (str2 == nullptr) {
			return KAFSTATUS_NO_MEMORY();
		}
	}
	else {
		str2 = nullptr;
	}

	kafMem_dataFree(*_configStr);
	*_configStr = str2;
	return KAFSTATUS_OK();
}


static KafStatus config_setBytesString(KafConfig* _config, wchar_t** _configStr,
	const char* _str, const char* _decodeErrMsg) { // 1042
	KafStatus status = _kaf_preInitializeFromConfig(_config, nullptr);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	wchar_t* str2{};
	if (_str != nullptr) {
		KafUSizeT len{};
		str2 = kaf_decodeLocale(_str, &len);
		if (str2 == nullptr) {
			if (len == (KafUSizeT)-2) {
				return KAFSTATUS_ERR(_decodeErrMsg);
			}
			else {
				return  KAFSTATUS_NO_MEMORY();
			}
		}
	}
	else {
		str2 = nullptr;
	}
	kafMem_dataFree(*_configStr);
	*_configStr = str2;
	return KAFSTATUS_OK();
}


#define CONFIG_SET_BYTES_STR(config, config_str, str, NAME) \
    config_setBytesString(config, config_str, str, "cannot decode " NAME)


static inline void* config_getSpecMember(const KafConfig* _config,
	const KafConfigSpec* _spec) { // 1117
	return (char*)_config + _spec->offset;
}


KafStatus _kafConfig_copy(KafConfig* _config, const KafConfig* _config2) { // 1097
	kafConfig_clear(_config);

	KafStatus status{};
	const KafConfigSpec* spec = _kafConfigSpec_;
	for (; spec->name != nullptr; spec++) {
		void* member = config_getSpecMember(_config, spec);
		const void* member2 = config_getSpecMember((KafConfig*)_config2, spec);
		switch (spec->type) {
		case Kaf_Config_Member_INT:
		case Kaf_Config_Member_UINT:
		case Kaf_Config_Member_BOOL:
		{
			*(int*)member = *(int*)member2;
			break;
		}
		case Kaf_Config_Member_ULONG:
		{
			*(unsigned long*)member = *(unsigned long*)member2;
			break;
		}
		case Kaf_Config_Member_WSTR:
		case Kaf_Config_Member_WSTR_OPT:
		{
			const wchar_t* str = *(const wchar_t**)member2;
			status = kafConfig_setString(_config, (wchar_t**)member, str);
			if (KAFSTATUS_EXCEPTION(status)) return status;
			break;
		}
		case Kaf_Config_Member_WSTR_LIST:
		{
			if (_kafWStringList_copy((KafWStringList*)member,
				(const KafWStringList*)member2) < 0) {
				return KAFSTATUS_NO_MEMORY();
			}
			break;
		}
		default:
			KAF_UNREACHABLE();
		}
	}
	return KAFSTATUS_OK();
}


KafObject* _kafConfig_asDict(const KafConfig* _config) { // 1179
	KafObject* dict = kafDict_new();
	if (dict == nullptr) {
		return nullptr;
	}

	const KafConfigSpec* spec = _kafConfigSpec_;
	for (; spec->name != nullptr; spec++) {
		KafObject* obj = config_get(_config, spec, 0);
		if (obj == nullptr) {
			KAF_DECREF(dict);
			return nullptr;
		}

		KafIntT res = kafDict_setItemString(dict, spec->name, obj);
		KAF_DECREF(obj);
		if (res < 0) {
			KAF_DECREF(dict);
			return nullptr;
		}
	}
	return dict;
}


static void config_dictInvalidValue(const char* _name) { // 1206
	kafErr_format(_kafExcValueError_, "invalid config value: %s", _name);
}

static KafIntT config_dictGetInt(KafObject* _dict,
	const char* _name, KafIntT* _result) { // 1213
	KafObject* item = config_dictGet(_dict, _name);
	if (item == nullptr) {
		return -1;
	}
	KafIntT value = kafLong_asInt(item);
	KAF_DECREF(item);
	if (value == -1 and kafErr_occurred()) {
		if (kafErr_exceptionMatches(_kafExcTypeError_)) {
			config_dictInvalidType(_name);
		}
		else if (kafErr_exceptionMatches(_kafExcOverflowError_)) {
			config_dictInvalidValue(_name);
		}
		return -1;
	}
	*_result = value;
	return 0;
}


static KafIntT config_dictGetULong(KafObject* dict,
	const char* name, unsigned long* result) { // 1236
	KafObject* item = config_dictGet(dict, name);
	if (item == nullptr) {
		return -1;
	}
	unsigned long value = kafLong_asUnsignedLong(item);
	KAF_DECREF(item);
	if (value == (unsigned long)-1 and kafErr_occurred()) {
		if (kafErr_exceptionMatches(_kafExcTypeError_)) {
			config_dictInvalidType(name);
		}
		else if (kafErr_exceptionMatches(_kafExcOverflowError_)) {
			config_dictInvalidValue(name);
		}
		return -1;
	}
	*result = value;
	return 0;
}

static KafIntT config_dictGetWStr(KafObject* _dict, const char* _name,
	KafConfig* _config, wchar_t** _result) { // 1259
	KafObject* item = config_dictGet(_dict, _name);
	if (item == nullptr) {
		return -1;
	}

	KafStatus status{};
	if (item == KAF_NONE) {
		status = kafConfig_setString(_config, _result, nullptr);
	}
	else if (!KAFUSTR_CHECK(item)) {
		config_dictInvalidType(_name);
		goto error;
	}
	else {
		wchar_t* wstr = kafUStr_asWideCharString(item, nullptr);
		if (wstr == nullptr) {
			goto error;
		}
		status = kafConfig_setString(_config, _result, wstr);
		kafMem_dataFree(wstr);
	}
	if (KAFSTATUS_EXCEPTION(status)) {
		//kafErr_noMemory();
		goto error;
	}
	KAF_DECREF(item);
	return 0;

error:
	KAF_DECREF(item);
	return -1;
}

static KafIntT config_dictGetWStrList(KafObject* _dict, const char* _name,
	KafConfig* _config, KafWStringList* _result) { // 1297
	KafObject* list = config_dictGet(_dict, _name);
	if (list == nullptr) {
		return -1;
	}

	KafIntT isList = KAFLIST_CHECKEXACT(list);
	if (!isList and !KAFTUPLE_CHECKEXACT(list)) {
		KAF_DECREF(list);
		config_dictInvalidType(_name);
		return -1;
	}

	KafWStringList wstrlist = KAFWIDESTRINGLIST_INIT;
	KafSizeT len = isList ? KAFLIST_GET_SIZE(list) : KAFTUPLE_GET_SIZE(list);
	for (KafSizeT i = 0; i < len; i++) {
		KafObject* item = isList ? KAFLIST_GET_ITEM(list, i) : KAFTUPLE_GET_ITEM(list, i);

		if (item == KAF_NONE) {
			config_dictInvalidValue(_name);
			goto error;
		}
		else if (!KAFUSTR_CHECK(item)) {
			config_dictInvalidType(_name);
			goto error;
		}
		wchar_t* wstr = kafUStr_asWideCharString(item, nullptr);
		if (wstr == nullptr) {
			goto error;
		}
		KafStatus status = kafWStringList_append(&wstrlist, wstr);
		kafMem_dataFree(wstr);
		if (KAFSTATUS_EXCEPTION(status)) {
			//kafErr_noMemory();
			goto error;
		}
	}

	if (_kafWStringList_copy(_result, &wstrlist) < 0) {
		//kafErr_noMemory();
		goto error;
	}
	_kafWStringList_clear(&wstrlist);
	KAF_DECREF(list);
	return 0;

error:
	_kafWStringList_clear(&wstrlist);
	KAF_DECREF(list);
	return -1;
}

KafIntT _kafConfig_fromDict(KafConfig* _config, KafObject* _dict) { // 1413
	if (!KAFDICT_CHECK(_dict)) {
		kafErr_setString(_kafExcTypeError_, "dict expected");
		return -1;
	}

	const KafConfigSpec* spec = _kafConfigSpec_;
	for (; spec->name != nullptr; spec++) {
		char* member = (char*)_config + spec->offset;
		switch (spec->type) {
		case KafConfigMemberType_::Kaf_Config_Member_INT:
		case KafConfigMemberType_::Kaf_Config_Member_UINT:
		case KafConfigMemberType_::Kaf_Config_Member_BOOL:
		{
			KafIntT value{};
			if (config_dictGetInt(_dict, spec->name, &value) < 0) {
				return -1;
			}
			if (spec->type == KafConfigMemberType_::Kaf_Config_Member_BOOL
				or spec->type == KafConfigMemberType_::Kaf_Config_Member_UINT) {
				if (value < 0) {
					config_dictInvalidValue(spec->name);
					return -1;
				}
			}
			*(KafIntT*)member = value;
			break;
		}
		case KafConfigMemberType_::Kaf_Config_Member_ULONG:
		{
			if (config_dictGetULong(_dict, spec->name,
				(unsigned long*)member) < 0) {
				return -1;
			}
			break;
		}
		case KafConfigMemberType_::Kaf_Config_Member_WSTR:
		{
			wchar_t** wstr = (wchar_t**)member;
			if (config_dictGetWStr(_dict, spec->name, _config, wstr) < 0) {
				return -1;
			}
			if (*wstr == nullptr) {
				config_dictInvalidValue(spec->name);
				return -1;
			}
			break;
		}
		case KafConfigMemberType_::Kaf_Config_Member_WSTR_OPT:
		{
			wchar_t** wstr = (wchar_t**)member;
			if (config_dictGetWStr(_dict, spec->name, _config, wstr) < 0) {
				return -1;
			}
			break;
		}
		case KafConfigMemberType_::Kaf_Config_Member_WSTR_LIST:
		{
			if (strcmp(spec->name, "xoptions") == 0) {
				//if (config_dictGetXoptions(_dict, spec->name, _config,
				//	(KafWStringList*)member) < 0) {
				//	return -1;
				//}
			}
			else {
				if (config_dictGetWStrList(_dict, spec->name, _config,
					(KafWStringList*)member) < 0) {
					return -1;
				}
			}
			break;
		}
		default:
			KAF_UNREACHABLE();
		}
	}

	if (!(_config->configInit == ConfigInitEnum_::KafConfig_Init_COMPAT
		or _config->configInit == ConfigInitEnum_::KafConfig_Init_KAF
		or _config->configInit == ConfigInitEnum_::KafConfig_Init_ISOLATED)) {
		config_dictInvalidValue("_config_init");
		return -1;
	}

	if (_config->hashSeed > MAX_HASH_SEED) {
		config_dictInvalidValue("hash_seed");
		return -1;
	}
	return 0;
}


static const char* config_getEnv(const KafConfig* _config, const char* _name) { // 1465
	return _kaf_getEnv(_config->useEnvironment, _name);
}


static KafStatus config_getEnvDup(KafConfig* _config,
	wchar_t** _dest, const wchar_t* _wname, const char* _name,
	const char* _decodeErrMsg) { // 1474

	if (!_config->useEnvironment) {
		*_dest = nullptr;
		return KAFSTATUS_OK();
	}

#ifdef _WINDOWS
	const wchar_t* var = _wgetenv(_wname);
	if (!var or var[0] == '\0') {
		*_dest = nullptr;
		return KAFSTATUS_OK();
	}

	return kafConfig_setString(_config, _dest, var);
#else
	const char* var = getenv(_name);
	if (!var or var[0] == '\0') {
		*_dest = nullptr;
		return KAFSTATUS_OK();
	}

	return config_setBytesString(_config, _dest, var, _decodeErrMsg);
#endif
}


#define CONFIG_GET_ENV_DUP(_config, _dest, _wname, _name) \
    config_getEnvDup(_config, _dest, _wname, _name, "cannot decode " _name)


static void config_getGlobalVars(KafConfig* _config) { // 1511
	KAF_COMP_DIAG_PUSH;
	KAF_COMP_DIAG_IGNORE_DEPR_DECLS;
	if (_config->configInit != KafConfig_Init_COMPAT) {
		return;
	}

#define COPY_FLAG(_attr, _value) \
        if (_config->_attr == -1) { \
            _config->_attr = _value; \
        }
#define COPY_NOT_FLAG(_attr, _value) \
        if (_config->_attr == -1) { \
            _config->_attr = !(_value); \
        }

	COPY_FLAG(isolated, _kafIsolatedFlag_);
	COPY_NOT_FLAG(useEnvironment, _kafIgnoreEnvironmentFlag_);
	COPY_FLAG(bytesWarning, _kafBytesWarningFlag_);
	COPY_FLAG(inspect, _kafInspectFlag_);
	COPY_FLAG(interactive, _kafInteractiveFlag_);
	COPY_FLAG(optimizationLevel, _kafOptimizeFlag_);
	COPY_FLAG(parserDebug, _kafDebugFlag_);
	COPY_FLAG(verbose, _kafVerboseFlag_);
	COPY_FLAG(quiet, _kafQuietFlag_);
#ifdef _WINDOWS
	COPY_FLAG(legacyWindowsStdio, _kafLegacyWindowsStdioFlag_);
#endif
	COPY_NOT_FLAG(pathConfigWarnings, _kafFrozenFlag_);

	COPY_NOT_FLAG(bufferedStdio, _kafUnbufferedStdioFlag_);
	COPY_NOT_FLAG(siteImport, _kafNoSiteFlag_);
	COPY_NOT_FLAG(writeBytecode, _kafDontWriteBytecodeFlag_);
	COPY_NOT_FLAG(userSiteDirectory, _kafNoUserSiteDirectory_);

#undef COPY_FLAG
#undef COPY_NOT_FLAG
	KAF_COMP_DIAG_POP
}

static void config_setGlobalVars(const KafConfig* _config) { // 1555
	KAF_COMP_DIAG_PUSH;
	KAF_COMP_DIAG_IGNORE_DEPR_DECLS;
#define COPY_FLAG(_attr, _var) \
        if (_config->_attr != -1) { \
            _var = _config->_attr; \
        }
#define COPY_NOT_FLAG(_attr, _var) \
        if (_config->_attr != -1) { \
            _var = !_config->_attr; \
        }

	COPY_FLAG(isolated, _kafIsolatedFlag_);
	COPY_NOT_FLAG(useEnvironment, _kafIgnoreEnvironmentFlag_);
	COPY_FLAG(bytesWarning, _kafBytesWarningFlag_);
	COPY_FLAG(inspect, _kafInspectFlag_);
	COPY_FLAG(interactive, _kafInteractiveFlag_);
	COPY_FLAG(optimizationLevel, _kafOptimizeFlag_);
	COPY_FLAG(parserDebug, _kafDebugFlag_);
	COPY_FLAG(verbose, _kafVerboseFlag_);
	COPY_FLAG(quiet, _kafQuietFlag_);
#ifdef _WINDOWS
	COPY_FLAG(legacyWindowsStdio, _kafLegacyWindowsStdioFlag_);
#endif
	COPY_NOT_FLAG(pathConfigWarnings, _kafFrozenFlag_);

	COPY_NOT_FLAG(bufferedStdio, _kafUnbufferedStdioFlag_);
	COPY_NOT_FLAG(siteImport, _kafNoSiteFlag_);
	COPY_NOT_FLAG(writeBytecode, _kafDontWriteBytecodeFlag_);
	COPY_NOT_FLAG(userSiteDirectory, _kafNoUserSiteDirectory_);

	/* Random or non-zero hash seed */
	_kafHashRandomizationFlag_ = (_config->useHashSeed == 0 or
		_config->hashSeed != 0);

#undef COPY_FLAG
#undef COPY_NOT_FLAG
	KAF_COMP_DIAG_POP
}

static const wchar_t* config_getXOption(const KafConfig* _config,
	const wchar_t* _name) { // 1597
	return _kaf_getXOption(&_config->xoptions, _name);
}

static const wchar_t* config_getXOptionValue(const KafConfig* _config,
	const wchar_t* _name) { // 1602
	const wchar_t* xoption = config_getXOption(_config, _name);
	if (xoption == nullptr) {
		return nullptr;
	}
	const wchar_t* sep = wcschr(xoption, L'=');
	return sep ? sep + 1 : L"";
}


//static KafStatus config_initTlbc(KafConfig* config) { // 1875 // thread-local bytecode
//	const char *env = config_getEnv(config, "KAF_TLBC");
//	if (env) {
//		KafIntT enabled{};
//		if (_kaf_strToInt(env, &enabled) < 0 or (enabled < 0) or (enabled > 1)) {
//			return KAFSTATUS_ERR(
//				"KAF_TLBC=N: N is missing or invalid");
//		}
//		config->tlbcEnabled = enabled;
//	}
//
//	const wchar_t *xoption = config_getXOption(config, L"tlbc");
//	if (xoption) {
//		int enabled;
//		const wchar_t *sep = wcschr(xoption, L'=');
//		if (!sep or (config_wstrToInt(sep + 1, &enabled) < 0) || (enabled < 0) || (enabled > 1)) {
//			return KAFSTATUS_ERR(
//				"-X tlbc=n: n is missing or invalid");
//		}
//		config->tlbcEnabled = enabled;
//	}
//	return KAFSTATUS_OK();
//}


static KafStatus config_initIntMaxStrDigits(KafConfig* _config) { // 1944
	KafIntT maxdigits{};

	//* todo


	if (_config->intMaxStrDigits < 0) {
		_config->intMaxStrDigits = KAF_LONG_DEFAULT_MAX_STR_DIGITS;
	}
	return KAFSTATUS_OK();
}

static KafStatus config_readComplexOptions(KafConfig* _config) { // 2049

	KafStatus status{};

	if (_config->intMaxStrDigits < 0) {
		status = config_initIntMaxStrDigits(_config);
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}

	//status = config_initTlbc(_config);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	return status;
	//}

	return KAFSTATUS_OK();
}

static const wchar_t* config_getStdioErrors(const KafPreConfig* _preConfig) { // 2056
	if (_preConfig->utf8Mode) {
		/* UTF-8 Mode uses UTF-8/surrogateescape */
		return L"surrogateescape";
	}

#ifndef _WINDOWS
	const char* loc = setlocale(LC_CTYPE, nullptr);
	if (loc != nullptr) {
		/* surrogateescape is the default in the legacy C and POSIX locales */
		if (strcmp(loc, "C") == 0 or strcmp(loc, "POSIX") == 0) {
			return L"surrogateescape";
		}

	#ifdef KAF_COERCE_C_LOCALE
		/* surrogateescape is the default in locale coercion target locales */
		if (_kaf_isLocaleCoercionTarget(loc)) {
			return L"surrogateescape";
		}
	#endif
	}

	return L"strict";
#else
	/* On Windows, always use surrogateescape by default */
	return L"surrogateescape";
#endif
}

static KafStatus config_getLocaleEncoding(KafConfig* _config,
	const KafPreConfig* _preConfig, wchar_t** _localeEncoding) { // 2088
	wchar_t* encoding{};
	if (_preConfig->utf8Mode) {
		encoding = kafMem_wcsDup(L"utf-8");
	}
	else {
		encoding = _kaf_getLocaleEncoding();
	}
	if (encoding == nullptr) {
		return KAFSTATUS_NO_MEMORY();
	}
	KafStatus status = kafConfig_setString(_config, _localeEncoding, encoding);
	kafMem_dataFree(encoding);
	return status;
}

static KafStatus config_initStdioEncoding(KafConfig* _config,
	const KafPreConfig* _preConfig) { // 2107
	KafStatus status{};

	// Exit if encoding and errors are defined
	if (_config->stdioEncoding != nullptr and _config->stdioErrors != nullptr) {
		return KAFSTATUS_OK();
	}

	/* KAFIOENCODING environment variable */
	const char* opt = config_getEnv(_config, "KAFIOENCODING");
	if (opt) {
		char* kafIOEncoding = kafMem_strDup(opt);
		if (kafIOEncoding == nullptr) {
			return KAFSTATUS_NO_MEMORY();
		}

		char* errors = strchr(kafIOEncoding, ':');
		if (errors) {
			*errors = '\0';
			errors++;
			if (!errors[0]) {
				errors = nullptr;
			}
		}

		/* Does KAFIOENCODING contain an encoding? */
		if (kafIOEncoding[0]) {
			if (_config->stdioEncoding == nullptr) {
				status = CONFIG_SET_BYTES_STR(_config, &_config->stdioEncoding,
					kafIOEncoding,
					"KAFIOENCODING environment variable");
				if (KAFSTATUS_EXCEPTION(status)) {
					kafMem_dataFree(kafIOEncoding);
					return status;
				}
			}

			/* If the encoding is set but not the error handler,
			   use "strict" error handler by default.
			   KAFIOENCODING=latin1 behaves as
			   KAFIOENCODING=latin1:strict. */
			if (!errors) {
				errors = (char*)"strict";
			}
		}

		if (_config->stdioErrors == nullptr and errors != nullptr) {
			status = CONFIG_SET_BYTES_STR(_config, &_config->stdioErrors,
				errors,
				"KAFIOENCODING environment variable");
			if (KAFSTATUS_EXCEPTION(status)) {
				kafMem_dataFree(kafIOEncoding);
				return status;
			}
		}

		kafMem_dataFree(kafIOEncoding);
	}

	/* Choose the default error handler based on the current locale. */
	if (_config->stdioEncoding == nullptr) {
		status = config_getLocaleEncoding(_config, _preConfig,
			&_config->stdioEncoding);
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}
	if (_config->stdioErrors == nullptr) {
		const wchar_t* errors = config_getStdioErrors(_preConfig);

		status = kafConfig_setString(_config, &_config->stdioErrors, errors);
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}

	return KAFSTATUS_OK();
}

static KafStatus config_getFSEncoding(KafConfig* _config,
	const KafPreConfig* _preConfig, wchar_t** _fsEncoding) { // 2191
#ifdef KAF_FORCE_UTF8_FS_ENCODING
	return kafConfig_setString(_config, _fsEncoding, L"utf-8");
#elif defined(_WINDOWS)
	const wchar_t* encoding;
	if (_preConfig->legacyWindowsFSEncoding) {
		// Legacy Windows filesystem encoding: mbcs/replace
		encoding = L"mbcs";
	}
	else {
		// Windows defaults to utf-8/surrogatepass
		encoding = L"utf-8";
	}
	return kafConfig_setString(_config, _fsEncoding, encoding);
#else  // !_WINDOWS
	if (_preConfig->utf8Mode) {
		return kafConfig_setString(_config, _fsEncoding, L"utf-8");
	}

	//if (_kaf_getForceASCII()) {
	//	return kafConfig_setString(_config, _fsEncoding, L"ascii");
	//}

	return config_getLocaleEncoding(_config, _preConfig, _fsEncoding);
#endif  // !_WINDOWS
}

static KafStatus config_initFSEncoding(KafConfig* _config,
	const KafPreConfig* _preConfig) { // 2221
	KafStatus status{};

	if (_config->fileSystemEncoding == nullptr) {
		status = config_getFSEncoding(_config, _preConfig,
			&_config->fileSystemEncoding);
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}

	if (_config->fileSystemErrors == nullptr) {
		const wchar_t* errors;
	#ifdef _WINDOWS
		if (_preConfig->legacyWindowsFSEncoding) {
			errors = L"replace";
		}
		else {
			errors = L"surrogatepass";
		}
	#else
		errors = L"surrogateescape";
	#endif
		status = kafConfig_setString(_config, &_config->fileSystemErrors, errors);
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}
	return KAFSTATUS_OK();
}

static KafStatus config_initImport(KafConfig* _config, KafIntT _computePathConfig) { // 2321
	KafStatus status{};

	status = _kafConfig_initPathConfig(_config, _computePathConfig); //* here
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	const char* env = config_getEnv(_config, "KAF_FROZEN_MODULES");
	if (env == nullptr) {
	}
	else if (strcmp(env, "on") == 0) {
		_config->useFrozenModules = 1;
	}
	else if (strcmp(env, "off") == 0) {
		_config->useFrozenModules = 0;
	}
	else {
		return KAFSTATUS_ERR("bad value for KAF_FROZEN_MODULES "
			"(expected \"on\" or \"off\")");
	}

	const wchar_t* value = config_getXOptionValue(_config, L"frozen_modules");
	if (value == nullptr) {
	}
	else if (wcscmp(value, L"on") == 0) {
		_config->useFrozenModules = 1;
	}
	else if (wcscmp(value, L"off") == 0) {
		_config->useFrozenModules = 0;
	}
	else if (wcslen(value) == 0) {
		_config->useFrozenModules = 1;
	}
	else {
		return KAFSTATUS_ERR("bad value for option -X frozen_modules "
			"(expected \"on\" or \"off\")");
	}

	return KAFSTATUS_OK();
}

KafStatus _kafConfig_initImportConfig(KafConfig* _config) { // 2367
	return config_initImport(_config, 1);
}


static KafStatus config_read(KafConfig* _config, KafIntT _computepathConfig) { // 2306
	KafStatus status{};
	const KafPreConfig* preconfig = &_kafRuntime_.preConfig;

	//if (_config->useEnvironment) {
	//	status = config_readEnvVars(_config);
	//	if (KAFSTATUS_EXCEPTION(status)) return status;
	//}


	status = config_readComplexOptions(_config);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	if (_config->installImportLib) {
		status = config_initImport(_config, _computepathConfig); //* here
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}

	/* default values */
	if (_config->devMode) {
		if (_config->faultHandler < 0) {
			_config->faultHandler = 1;
		}
	}
	if (_config->faultHandler < 0) {
		_config->faultHandler = 0;
	}
	if (_config->tracemalloc < 0) {
		_config->tracemalloc = 1;
	}
	if (_config->perfProfiling < 0) {
		_config->perfProfiling = 0;
	}
	if (_config->useHashSeed < 0) {
		_config->useHashSeed = 0;
		_config->hashSeed = 0;
	}

	if (_config->fileSystemEncoding == nullptr or _config->fileSystemErrors == nullptr) {
		status = config_initFSEncoding(_config, preconfig);
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}

	status = config_initStdioEncoding(_config, preconfig);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	if (_config->argv.length < 1) {
		/* Ensure at least one (empty) argument is seen */
		status = kafWStringList_append(&_config->argv, L"");
		if (KAFSTATUS_EXCEPTION(status)) return status;
	}

	if (_config->checkHashKafCSMode == nullptr) {
		status = kafConfig_setString(_config, &_config->checkHashKafCSMode,
			L"عادي");
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}

	if (_config->configureCStdio < 0) {
		_config->configureCStdio = 1;
	}

	// Only parse arguments once.
	if (_config->parseArgv == 1) {
		_config->parseArgv = 2;
	}

	return KAFSTATUS_OK();
}

static void config_initStdio(const KafConfig* _config) { // 2327

#if defined(_WINDOWS) or defined(__CYGWIN__)
	/* don't translate newlines (\r\n <=> \n) */
	_setmode(fileno(stdin), O_BINARY);
	_setmode(fileno(stdout), O_BINARY);
	_setmode(fileno(stderr), O_BINARY);
#endif

	if (!_config->bufferedStdio) {
	#ifdef HAVE_SETVBUF
		setvbuf(stdin, (char*)nullptr, _IONBF, BUFSIZ);
		setvbuf(stdout, (char*)nullptr, _IONBF, BUFSIZ);
		setvbuf(stderr, (char*)nullptr, _IONBF, BUFSIZ);
	#else /* !HAVE_SETVBUF */
		setbuf(stdin, (char*)nullptr);
		setbuf(stdout, (char*)nullptr);
		setbuf(stderr, (char*)nullptr);
	#endif /* !HAVE_SETVBUF */
	}
	else if (_config->interactive) {
	#ifdef _WINDOWS
		/* Doesn't have to have line-buffered -- use unbuffered */
		setvbuf(stdout, (char*)nullptr, _IONBF, BUFSIZ);
	#else /* !_WINDOWS */
	#ifdef HAVE_SETVBUF
		setvbuf(stdin, (char*)nullptr, _IOLBF, BUFSIZ);
		setvbuf(stdout, (char*)nullptr, _IOLBF, BUFSIZ);
	#endif /* HAVE_SETVBUF */
	#endif /* !_WINDOWS */
		/* Leave stderr alone - it should be unbuffered. */
	}
}

KafStatus kafConfig_write(const KafConfig* _config, KafRuntime* _runtime) { // 2458
	config_setGlobalVars(_config);

	if (_config->configureCStdio) {
		config_initStdio(_config);
	}

	/* Write the new pre-configuration into _kafRuntime_ */
	KafPreConfig* preconfig = &_runtime->preConfig;
	preconfig->isolated = _config->isolated;
	preconfig->useEnvironment = _config->useEnvironment;
	preconfig->devMode = _config->devMode;

	if (kaf_setArgcArgv(_config->origArgv.length,
		_config->origArgv.items) < 0) {
		return KAFSTATUS_NO_MEMORY();
	}

	return KAFSTATUS_OK();
}




static KafStatus config_parseCMDLine(KafConfig* _config,
	KafWStringList* _warnOptions, KafSizeT* _index) { // 2521

	KafStatus status{};
	const KafWStringList* argv = &_config->argv;
	KafIntT printVer{ 0 };
	const wchar_t* program = _config->programName;
	if (!program and argv->length >= 1) {
		program = argv->items[0];
	}

	_kafOS_resetGetOpt();
	do {
		KafIntT longIndex = -1;
		KafIntT c = _kafOS_getOpt(argv->length, argv->items, &longIndex);

		if (c == EOF) break;

		// تشغيل نص ك برنامج من موجه الأوامر
		// kaf -ص "برنامج_هنا"
		if (c == L'ص') {
			if (_config->runCommand == nullptr) {
				KafUSizeT len = wcslen(_kafOSOptArg_) + 1 + 1;
				wchar_t* command = (wchar_t*)kafMem_dataAlloc(len * sizeof(wchar_t));
				if (command == nullptr) {
					return KAFSTATUS_NO_MEMORY();
				}
				memcpy(command, _kafOSOptArg_, (len - 2) * sizeof(wchar_t));
				command[len - 2] = '\n';
				command[len - 1] = 0;
				_config->runCommand = command;
			}
			break;
		}

		// تشغيل مكتبة ك برنامج من موجه الأوامر
		// kaf -ك "اسم_المكتبة"
		if (c == L'ك') {
			if (_config->runModule == nullptr) {
				_config->runModule = kafMem_wcsDup(_kafOSOptArg_);
				if (_config->runModule == nullptr) {
					return KAFSTATUS_NO_MEMORY();
				}
			}
			break;
		}

		if (c == 0) {
			if (wcscmp(_kafOSOptArg_, L"دائما") == 0
				or wcscmp(_kafOSOptArg_, L"ابدا") == 0
				or wcscmp(_kafOSOptArg_, L"عادي") == 0) {
				status = kafConfig_setString(_config, &_config->checkHashKafCSMode,
					_kafOSOptArg_);
				if (KAFSTATUS_EXCEPTION(status)) {
					return status;
				}
			}
			else {
				fprintf(stderr, "--checkHashKafCSMode يجب ان يكون واحد من "
					"'عادي', 'دائما', او 'ابدا'\n");
				config_usage(1, program);
				return KAFSTATUS_EXIT(2);
			}
			break;

		}
		else if (c == 1) {
			// help-all
			config_completeUsage(program);
			return KAFSTATUS_EXIT(0);

		}
		else if (c == 2) {
			// help-env
			config_envVarsUsage();
			return KAFSTATUS_EXIT(0);

		}
		else if (c == 3) {
			// help-xoptions
			config_xoptionsUsage();
			return KAFSTATUS_EXIT(0);
		}
		//else if (c == L'ب') {
		//	_config->bytesWarning++;
		//	break;
		//}
		//else if (c == L'خ') {
		//	_config->parserDebug++;
		//	break;
		//}
		//else if (c == L'ت') {
		//	_config->inspect++;
		//	_config->interactive++;
		//	break;
		//}
		//else if (c == L'E' or c == L'I' or c == L'X') {
		//	break;
		//}
		else if (c == L'س') {
			_config->skipFirstLine = 1;
			break;
		}
		else if (c == L'م') {
			config_usage(0, program);
			return KAFSTATUS_EXIT(0);
		}
		else if (c == L'ن') {
			printVer++;
			break;
		}
		else {
			// فشلت عملية تحليل سطر الاوامر
			config_usage(1, program);
			return KAFSTATUS_EXIT(1);
		}

	}
	while (true);



	if (printVer) {
		printf("kaf %s\n", kaf_getVersion());
		return KAFSTATUS_EXIT(0);
	}

	if (_config->runModule == nullptr and _config->runCommand == nullptr
		and _kafOSOptInd_ < argv->length and wcscmp(argv->items[_kafOSOptInd_], L"-") != 0
		and _config->runFilename == nullptr) {
		_config->runFilename = (wchar_t*)kafMem_wcsDup(argv->items[_kafOSOptInd_]);
		if (_config->runFilename == nullptr) {
			return KAFSTATUS_NO_MEMORY();
		}
	}

	if (_config->runCommand != nullptr or
		_config->runModule != nullptr) {
		_kafOSOptInd_--;
	}

	*_index = _kafOSOptInd_;

	return KAFSTATUS_OK();
}

#ifdef _WINDOWS
#  define WCSTOK wcstok_s
#else
#  define WCSTOK wcstok
#endif

static KafStatus config_initEnvWarnOptions(KafConfig* _config,
	KafWStringList* _warnOptions) { // 2732

	KafStatus status{};

	wchar_t* env = nullptr;
	status = CONFIG_GET_ENV_DUP(_config, &env,
		L"KAFWARNINGS", "KAFWARNINGS");
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	/* env var is not set or is empty */
	if (env == nullptr) {
		return KAFSTATUS_OK();
	}


	wchar_t* warning, * context = nullptr;
	for (warning = WCSTOK(env, L",", &context);
		warning != nullptr;
		warning = WCSTOK(nullptr, L",", &context)) {
		status = kafWStringList_append(_warnOptions, warning);
		if (KAFSTATUS_EXCEPTION(status)) {
			kafMem_dataFree(env);
			return status;
		}
	}
	kafMem_dataFree(env);
	return KAFSTATUS_OK();
}


static KafStatus config_updateArgv(KafConfig* _config, KafSizeT _index) { // 2803
	const KafWStringList* cmdlineArgv = &_config->argv;
	KafWStringList configArgv = KAFWIDESTRINGLIST_INIT;
	if (cmdlineArgv->length <= _index) {
		KafStatus status = kafWStringList_append(&configArgv, L"");
		if (KAFSTATUS_EXCEPTION(status)) {
			return status;
		}
	}
	else {
		KafWStringList slice{};
		slice.length = cmdlineArgv->length - _index;
		slice.items = &cmdlineArgv->items[_index];
		if (_kafWStringList_copy(&configArgv, &slice) < 0) {
			return KAFSTATUS_NO_MEMORY();
		}
	}

	wchar_t* arg1{};
	if (_config->runCommand != nullptr) {
		arg1 = (wchar_t*)L"-ص";
	}
	else if (_config->runModule != nullptr) {
		arg1 = (wchar_t*)L"-ك";
	}

	if (arg1 != nullptr) {
		arg1 = kafMem_wcsDup(arg1);
		if (arg1 == nullptr) {
			_kafWStringList_clear(&configArgv);
			return KAFSTATUS_NO_MEMORY();
		}

		kafMem_dataFree(configArgv.items[0]);
		configArgv.items[0] = arg1;
	}

	_kafWStringList_clear(&_config->argv);
	_config->argv = configArgv;
	return KAFSTATUS_OK();
}

static KafStatus core_readPreCMDLine(KafConfig* _config, KafPreCmdline* _preCmdline) { // 2930
	KafStatus status{};

	if (_config->parseArgv == 1) {
		if (_kafWStringList_copy(&_preCmdline->argv, &_config->argv) < 0) {
			return KAFSTATUS_NO_MEMORY();
		}
	}

	KafPreConfig preconfig{};

	status = _kafPreConfig_initFromPreConfig(&preconfig, &_kafRuntime_.preConfig);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	_kafPreConfig_getConfig(&preconfig, _config);

	status = _kafPreCMDLine_read(_preCmdline, &preconfig);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	status = _kafPreCMDLine_setConfig(_preCmdline, _config);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}
	return KAFSTATUS_OK();
}

static KafIntT kaf_extension(wchar_t* _filename) { //* kaf
	const wchar_t* dotSuffix = wcsrchr(_filename, L'.');
	if (!dotSuffix) { return 0; }

	return wcscmp(dotSuffix, L".lkaf") == 0 or wcscmp(dotSuffix, L".كاف") == 0;
}

static KafStatus config_runFileNameAbsPath(KafConfig* _config) { // 2963

	wchar_t* filename = _config->runFilename;
	if (!filename) {
		return KAFSTATUS_OK();
	}

	// يتم التحقق من لاحقة الملف والتي يجب ان تكون .lkaf او .كاف
	if (!kaf_extension(filename)) {
		printf("%s \n\n", "تأكد من لاحقة الملف \n يجب ان ينتهي اسم الملف بـ .lkaf او .كاف");
		return KAFSTATUS_EXIT(0);
	}

#ifndef _WINDOWS
	if (_kaf_isAbs(filename)) {
		/* path is already absolute */
		return KAFSTATUS_OK();
	}
#endif

	wchar_t* absFilename{};
	if (_kaf_absPath(filename, &absFilename) < 0) {
		/* failed to get the absolute path of the command line filename:
		   ignore the error, keep the relative path */
		return KAFSTATUS_OK();
	}
	if (absFilename == nullptr) {
		return KAFSTATUS_NO_MEMORY();
	}

	kafMem_dataFree(_config->runFilename);
	_config->runFilename = absFilename;
	return KAFSTATUS_OK();
}


static KafStatus config_readCMDLine(KafConfig* _config) { // 2992

	KafStatus status{};
	KafWStringList cmdlineWarnOptions = KAFWIDESTRINGLIST_INIT;
	KafWStringList envWarnOptions = KAFWIDESTRINGLIST_INIT;
	KafWStringList sysWarnOptions = KAFWIDESTRINGLIST_INIT;

	if (_config->parseArgv < 0) {
		_config->parseArgv = 1;
	}

	if (_config->parseArgv == 1) {

		KafSizeT index{};

		// تقوم هذه الدالة بتحليل سطر الطرفية
		status = config_parseCMDLine(_config, &cmdlineWarnOptions, &index);
		if (KAFSTATUS_EXCEPTION(status)) return status;

		// تقوم هذه الدالة بجلب المسار الخاص بتنفيذ الملف فقط
		status = config_runFileNameAbsPath(_config);
		if (KAFSTATUS_EXCEPTION(status)) return status;

		// تقوم هذه الدالة بتحديث المعطيات الممررة عبر الطرفية
		status = config_updateArgv(_config, index);
		if (KAFSTATUS_EXCEPTION(status)) return status;

	}
	else {
		// تقوم هذه الدالة بجلب المسار الخاص بتنفيذ الملف فقط
		status = config_runFileNameAbsPath(_config);
		if (KAFSTATUS_EXCEPTION(status)) return status;
	}


	if (_config->useEnvironment) {
		status = config_initEnvWarnOptions(_config, &envWarnOptions);
		if (KAFSTATUS_EXCEPTION(status)) {
			goto done;
		}
	}

	//status = _kafSys_readPreinitWarnOptions(&sysWarnOptions);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	goto done;
	//}

	//status = config_initWarnOptions(_config, &cmdlineWarnOptions,
	//	&envWarnOptions, &sysWarnOptions);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	goto done;
	//}

	status = KAFSTATUS_OK();

done:
	_kafWStringList_clear(&cmdlineWarnOptions);
	_kafWStringList_clear(&envWarnOptions);
	_kafWStringList_clear(&sysWarnOptions);
	return status;
}


KafStatus _kafConfig_read(KafConfig* _config, KafIntT _computePathConfig) { // 3047

	KafStatus status{};

	status = _kaf_preInitializeFromConfig(_config, nullptr);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	config_getGlobalVars(_config);

	if (_config->origArgv.length == 0 and !(_config->argv.length == 1
		and wcscmp(_config->argv.items[0], L"") == 0)) {
		if (_kafWStringList_copy(&_config->origArgv, &_config->argv) < 0) {
			return KAFSTATUS_NO_MEMORY();
		}
	}

	KafPreCmdline precmdline = KAFPRECMDLINE_INIT;
	status = core_readPreCMDLine(_config, &precmdline);
	if (KAFSTATUS_EXCEPTION(status)) {
		goto done;
	}

	if (_config->isolated) {
		_config->safePath = 1;
		_config->useEnvironment = 0;
		_config->userSiteDirectory = 0;
	}

	status = config_readCMDLine(_config);
	if (KAFSTATUS_EXCEPTION(status)) {
		goto done;
	}

	//status = _kafSys_readPreinitXOptions(_config);
	//if (KAFSTATUS_EXCEPTION(status)) {
	//	goto done;
	//}

	status = config_read(_config, _computePathConfig);
	if (KAFSTATUS_EXCEPTION(status)) {
		goto done;
	}

	status = KAFSTATUS_OK();

done:
	_kafPreCMDLine_clear(&precmdline);
	return status;
}



KafStatus _kafConfig_setKafArgv(KafConfig* _config, const KafArgv* _args) { // 3144
	KafStatus status = _kaf_preInitializeFromConfig(_config, _args);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	return _kafArgv_asWStrList(_args, &_config->argv);
}

KafStatus kafConfig_setBytesArgv(KafConfig* _config,
	KafSizeT _argc, char* const* _argv) { // 3158
	KafArgv args = {
		.argc = _argc,
		.useBytesArgv = 1,
		.bytesArgv = _argv,
		.wcharArgv = nullptr };
	return _kafConfig_setKafArgv(_config, &args);
}

KafStatus kafConfig_setArgv(KafConfig* _config,
	KafSizeT _argc, wchar_t* const* _argv) { // 3170
	KafArgv args = {
		.argc = _argc,
		.useBytesArgv = 0,
		.bytesArgv = nullptr,
		.wcharArgv = _argv };
	return _kafConfig_setKafArgv(_config, &args);
}






static KafObject* config_getSys(const char* _name) { // 4029
	KafObject* value = kafSys_getObject(_name);
	if (value == nullptr) {
		kafErr_format(_kafExcRuntimeError_, "النظام.%s مفقود", _name);
		return nullptr;
	}
	return KAF_NEWREF(value);
}

static KafIntT config_getSysWriteBytecode(const KafConfig* _config, KafIntT* _value) { // 4041
	KafObject* attr = config_getSys("dont_write_bytecode");
	if (attr == nullptr) {
		return -1;
	}

	KafIntT isTrue = kafObject_isTrue(attr);
	KAF_DECREF(attr);
	if (isTrue < 0) {
		return -1;
	}
	*_value = (!isTrue);
	return 0;
}


static KafObject* config_get(const KafConfig* _config,
	const KafConfigSpec* _spec, KafIntT _useSys) { // 4059
	if (_useSys) {
		if (_spec->sys.attr != nullptr) {
			return config_getSys(_spec->sys.attr);
		}

		if (strcmp(_spec->name, "writeBytecode") == 0) {
			KafIntT value;
			if (config_getSysWriteBytecode(_config, &value) < 0) {
				return nullptr;
			}
			return kafBool_fromLong(value);
		}

		if (strcmp(_spec->name, "intMaxStrDigits") == 0) {
			KafInterpreter* interp = _kafInterpreter_get();
			return kafLong_fromLong(interp->longState.maxStrDigits);
		}
	}

	void* member = config_getSpecMember(_config, _spec);
	switch (_spec->type) {
	case KafConfigMemberType_::Kaf_Config_Member_INT:
	case KafConfigMemberType_::Kaf_Config_Member_UINT:
	{
		KafIntT value = *(KafIntT*)member;
		return kafLong_fromLong(value);
	}

	case KafConfigMemberType_::Kaf_Config_Member_BOOL:
	{
		KafIntT value = *(KafIntT*)member;
		return kafBool_fromLong(value != 0);
	}

	case KafConfigMemberType_::Kaf_Config_Member_ULONG:
	{
		unsigned long value = *(unsigned long*)member;
		return kafLong_fromUnsignedLong(value);
	}

	case KafConfigMemberType_::Kaf_Config_Member_WSTR:
	case KafConfigMemberType_::Kaf_Config_Member_WSTR_OPT:
	{
		wchar_t* wstr = *(wchar_t**)member;
		if (wstr != nullptr) {
			return kafUStr_fromWideChar(wstr, -1);
		}
		else {
			return KAF_NEWREF(KAF_NONE);
		}
	}

	case KafConfigMemberType_::Kaf_Config_Member_WSTR_LIST:
	{
		//if (strcmp(_spec->name, "xoptions") == 0) {
		//	return _kafConfig_createXOptionsDict(_config);
		//}
		//else {
		const KafWStringList* list = (const KafWStringList*)member;
		return _kafWStringList_asTuple(list);
		//}
	}

	default:
		KAF_UNREACHABLE();
	}
}
