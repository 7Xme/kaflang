#pragma once



/* ----------------------------------- KafStatus ------------------------------------ */

// هذا الصنف يستخدم في مرحلة تهيئة اللغة
// حيث يحدد حالة المرحلة
class KafStatus {
public:
	enum {
		KafStatus_Type_OK = 0,
		KafStatus_Type_ERROR = 1,
		KafStatus_Type_EXIT = 2
	} type{};
	const char* func{};
	const char* errMsg{};
	KafIntT exitcode{};
};

KAFAPI_FUNC(KafStatus) kafStatus_ok(void);
KAFAPI_FUNC(KafStatus) kafStatus_error(const char*);
KAFAPI_FUNC(KafStatus) kafStatus_noMemory(void);
KAFAPI_FUNC(KafStatus) kafStatus_exit(KafIntT);

KAFAPI_FUNC(KafIntT) kafStatus_exception(KafStatus);

/* --------------------------------- KafWStringList --------------------------------- */
class KafWStringList { // 31
public:
	KafSizeT length{};
	wchar_t** items{};
};

// لماذا يوجد append و insert وتقومان بنفس الوظيفة ??
KAFAPI_FUNC(KafStatus) kafWStringList_append(KafWStringList*, const wchar_t*); // 38
KAFAPI_FUNC(KafStatus) kafWStringList_insert(KafWStringList*, KafSizeT, const wchar_t*);


/* ---------------------------------- KafPreConfig ---------------------------------- */

class KafPreConfig {
public:
	KafIntT configInit{};
	KafIntT parseArgv{};
	KafIntT isolated{};
	KafIntT useEnvironment{};
	KafIntT configureLocale{};
	KafIntT coerceCLocale{};
	KafIntT coerceCLocaleWarn{};

#ifdef _WINDOWS
	KafIntT legacyWindowsFSEncoding{};
#endif

	KafIntT utf8Mode{};
	KafIntT devMode{};
};

KAFAPI_FUNC(void) kafPreConfig_initKafConfig(KafPreConfig*);



/* ----------------------------------- KafConfig ------------------------------------ */
class KafConfig { // 134
public:
	KafIntT configInit{};

	KafIntT isolated{};
	KafIntT useEnvironment{};
	KafIntT devMode{};
	KafIntT installSignalHandlers{};
	KafIntT useHashSeed{};
	unsigned long hashSeed{};
	KafIntT faultHandler{};
	KafIntT tracemalloc{};
	KafIntT perfProfiling{};
	KafIntT importTime{};
	KafIntT codeDebugRanges{};
	KafIntT showRefCount{};
	KafIntT dumpRefs{};
	wchar_t* dumpRefsFile{};
	KafIntT mallocStats{};
	wchar_t* fileSystemEncoding{};
	wchar_t* fileSystemErrors{};
	wchar_t* kafCachePrefix{};
	KafIntT parseArgv{};
	KafWStringList origArgv{};
	KafWStringList argv{};
	KafWStringList xoptions{};
	KafWStringList warnoptions{};
	KafIntT siteImport{};
	KafIntT bytesWarning{};
	KafIntT warnDefaultEncoding{};
	KafIntT inspect{};
	KafIntT interactive{};
	KafIntT optimizationLevel{};
	KafIntT parserDebug{};
	KafIntT writeBytecode{};
	KafIntT verbose{};
	KafIntT quiet{};
	KafIntT userSiteDirectory{};
	KafIntT configureCStdio{};
	KafIntT bufferedStdio{};
	wchar_t* stdioEncoding{};
	wchar_t* stdioErrors{};
#ifdef _WINDOWS
	KafIntT legacyWindowsStdio{};
#endif
	wchar_t* checkHashKafCSMode{};
	KafIntT useFrozenModules{};
	KafIntT safePath{};
	KafIntT intMaxStrDigits{};

	KafIntT cpuCount{};

	KafIntT tlbcEnabled{}; // thread-local bytecode

	/* ------- path config inputs ------- */
	KafIntT pathConfigWarnings{};
	wchar_t* programName{};
	wchar_t* kafPathEnv{};
	wchar_t* home{};
	wchar_t* platLibDir{};

	/* ------- path config outputs ------- */
	KafIntT moduleSearchPathsSet{};
	KafWStringList moduleSearchPaths{};
	wchar_t* stdLibDir{};
	wchar_t* executable{};
	wchar_t* baseExecutable{};
	wchar_t* prefix{};
	wchar_t* basePrefix{};
	wchar_t* execPrefix{};
	wchar_t* baseExecPrefix{};



	KafIntT skipFirstLine{};
	wchar_t* runCommand{};
	wchar_t* runModule{};
	wchar_t* runFilename{};

	wchar_t* sysPath0{};

	KafIntT installImportLib{};

	KafIntT initMain{};

	KafIntT isKafBuild{};

#ifdef KAF_STATS
	KafIntT kafStats{};
#endif
};


KAFAPI_FUNC(void) kafConfig_initKafConfig(KafConfig*); // 239
KAFAPI_FUNC(void) kafConfig_initIsolatedConfig(KafConfig*); // 240
KAFAPI_FUNC(void) kafConfig_clear(KafConfig*); // 241
KAFAPI_FUNC(KafStatus) kafConfig_setString(KafConfig*, wchar_t**, const wchar_t*);


KAFAPI_FUNC(KafStatus) kafConfig_setBytesArgv(KafConfig*, KafSizeT, char* const*); // 251
KAFAPI_FUNC(KafStatus) kafConfig_setArgv(KafConfig*, KafSizeT, wchar_t* const*); // 255
