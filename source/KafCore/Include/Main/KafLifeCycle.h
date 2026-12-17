#pragma once



KAFAPI_FUNC(void) kaf_finalize(void); // 14



KAFAPI_FUNC(void) KAF_NO_RETURN kaf_exit(KafIntT); // 30


KAFAPI_FUNC(const char*) kaf_getVersion(); // 52
KAFAPI_FUNC(const char*) kaf_getPlatform(void); // 53


typedef void (*KafOSSigHandlerT)(int); // 59
KAFAPI_FUNC(KafOSSigHandlerT) kafOS_setSig(KafIntT, KafOSSigHandlerT); // 61




/* ----------------------------------------------------------------------------- */

KAFAPI_FUNC(KafStatus) kaf_initFromConfig(const KafConfig*); // 25

KAFAPI_FUNC(KafIntT) kaf_runMain(); // 31

KAFAPI_FUNC(void) KAF_NO_RETURN kaf_exitStatusException(KafStatus);

// 40
#define KAF_INTERPRETERCONFIG_DEFAULT_GIL (0)
#define KAF_INTERPRETERCONFIG_SHARED_GIL (1)
#define KAF_INTERPRETERCONFIG_OWN_GIL (2)

class KafInterpreterConfig { // 44
public:
	KafIntT useMainKafMem{};
	KafIntT allowFork{};
	KafIntT allowExec{};
	KafIntT allowThreads{};
	KafIntT allowDaemonThreads{};
	KafIntT checkMultiInterpExtensions{};
	KafIntT gil{};
};

// 55
#define KAF_INTERPRETERCONFIG_INIT \
    { \
        .useMainKafMem = 0, \
        .allowFork = 0, \
        .allowExec = 0, \
        .allowThreads = 1, \
        .allowDaemonThreads = 0, \
        .checkMultiInterpExtensions = 1, \
        .gil = KAF_INTERPRETERCONFIG_OWN_GIL, \
    }

// 69
#  define KAFINTERPRETERCONFIG_LEGACY_CHECK_MULTI_INTERP_EXTENSIONS 1

// 75
#define KAF_INTERPRETERCONFIG_LEGACY_INIT \
    { \
        .useMainKafMem = 1, \
        .allowFork = 1, \
        .allowExec = 1, \
        .allowThreads = 1, \
        .allowDaemonThreads = 1, \
        .checkMultiInterpExtensions = KAFINTERPRETERCONFIG_LEGACY_CHECK_MULTI_INTERP_EXTENSIONS, \
        .gil = KAF_INTERPRETERCONFIG_SHARED_GIL, \
    }
