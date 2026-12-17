#pragma once


/* ------------------------------------------ KafStatus ------------------------------------------ */

#ifdef _MSC_VER
   /* Visual Studio 2015 doesn't implement C99 __func__ in C */
#define KAFSTATUS_GET_FUNC() __FUNCTION__
#else
#define KAFSTATUS_GET_FUNC() __func__
#endif

#define KAFSTATUS_OK() \
    {.type = KafStatus::KafStatus_Type_OK}
#define KAFSTATUS_ERR(_errMsg) \
    { \
        .type = KafStatus::KafStatus_Type_ERROR, \
        .func = KAFSTATUS_GET_FUNC(), \
        .errMsg = (_errMsg)		\
	}
#define KAFSTATUS_NO_MEMORY_ERRMSG "فشل الحجز في الذاكرة"
#define KAFSTATUS_NO_MEMORY() KAFSTATUS_ERR(KAFSTATUS_NO_MEMORY_ERRMSG)
#define KAFSTATUS_IS_EXIT(_err) \
    (_err.type == KafStatus::KafStatus_Type_EXIT)
#define KAFSTATUS_EXCEPTION(_err) \
    (_err.type != KafStatus::KafStatus_Type_OK)
#define KAFSTATUS_IS_ERROR(_err) \
    (_err.type == KafStatus::KafStatus_Type_ERROR)
#define KAFSTATUS_EXIT(_exitcode) \
    { .type = KafStatus::KafStatus_Type_EXIT, \
        .exitcode = (_exitcode) }


/* ---------------------------------------- KafWStringList --------------------------------------- */

#define KAFWIDESTRINGLIST_INIT {.length = 0, .items = nullptr}

extern void _kafWStringList_clear(KafWStringList*); // 59
extern KafIntT _kafWStringList_copy(KafWStringList*, const KafWStringList*); // 60

extern KafStatus _kafWStringList_extend(KafWStringList*, const KafWStringList*); // 62
extern KafObject* _kafWStringList_asList(const KafWStringList*); // 64

/* ------------------------------------------- KafArgv ------------------------------------------- */

class KafArgv { // 69
public:
	KafSizeT argc{};
	KafIntT useBytesArgv{};
	char* const* bytesArgv{};
	wchar_t* const* wcharArgv{};
};

KafStatus _kafArgv_asWStrList(const KafArgv*, KafWStringList*); // 76




/* -------------------------------------- Helper functions ------------------------------------- */

extern const wchar_t* _kaf_getXOption(const KafWStringList*, const wchar_t*); // 85

extern const char* _kaf_getEnv(KafIntT, const char*); // 88


/* --------------------------------------- KafPreCmdline -------------------------------------- */

class KafPreCmdline { // 102
public:
	KafWStringList argv{};
	KafWStringList xoptions{};
	KafIntT isolated{};
	KafIntT useEnvironment{};
	KafIntT devMode{};
	KafIntT warnDefaultEncoding{};
};

#define KAFPRECMDLINE_INIT \
    {	.isolated = -1, \
		.useEnvironment = -1, \
        .devMode = -1 }

extern void _kafPreCMDLine_clear(KafPreCmdline*); // 118
extern KafStatus _kafPreCMDLine_setArgv(KafPreCmdline*, const KafArgv*); // 119
extern KafStatus _kafPreCMDLine_setConfig(const KafPreCmdline*, KafConfig*); // 121
extern KafStatus _kafPreCMDLine_read(KafPreCmdline*, const KafPreConfig*); // 124

/* --------------------------------------- KafPreConfig --------------------------------------- */

extern void _kafPreConfig_initFromConfig(KafPreConfig*, const KafConfig*); // 133
extern KafStatus _kafPreConfig_initFromPreConfig(KafPreConfig*, const KafPreConfig*); // 136

extern void _kafPreConfig_getConfig(KafPreConfig*, const KafConfig*); // 140
extern KafStatus _kafPreConfig_read(KafPreConfig*, const KafArgv*); // 142

extern KafStatus _kafPreConfig_write(const KafPreConfig*); // 144

/* ---------------------------------------- KafConfig ----------------------------------------- */

enum ConfigInitEnum_ { // 149
	KafConfig_Init_COMPAT = 1,
	KafConfig_Init_KAF = 2,
	KafConfig_Init_ISOLATED = 3,
};

enum KafConfigGIL_ { // 156
	KafConfig_GIL_Default = -1,
	KafConfig_GIL_Disable = 0,
	KafConfig_GIL_Enable = 1,
};

extern KafStatus _kafConfig_copy(KafConfig*, const KafConfig*); // 171

extern KafStatus _kafConfig_initPathConfig(KafConfig*, KafIntT); // 174

extern KafStatus _kafConfig_initImportConfig(KafConfig*); // 177
extern KafStatus _kafConfig_read(KafConfig*, KafIntT); // 178
extern KafStatus kafConfig_write(const KafConfig*, class KafRuntime*); // 179


KAFAPI_FUNC(KafObject*) _kafConfig_asDict(const KafConfig*); // 192
KAFAPI_FUNC(KafIntT) _kafConfig_fromDict(KafConfig*, KafObject*); // 193
KAFAPI_FUNC(KafObject*) _kafGet_getPathCodeObject(void); // 194
