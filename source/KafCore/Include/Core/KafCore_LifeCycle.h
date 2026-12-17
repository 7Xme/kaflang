#pragma once

#include "KafCore_Runtime.h"




extern KafIntT _kaf_setFileSystemEncoding(const char*, const char*); // 17

extern KafStatus _kafUnicode_initEncodings(KafThread*); // 21

extern KafIntT _kaf_isLocaleCoercionTarget(const char*); // 26

extern KafObject* kafBuiltin_init(KafInterpreter*); // 32
extern KafStatus kafSys_create(KafThread*, KafObject**); // 33


extern KafIntT _kafSys_updateConfig(KafThread*); // 38


extern KafIntT _kafBuiltins_addExceptions(KafObject*); // 40

extern KafIntT _kafSignal_init(KafIntT _installSignalHandlers); // 48

extern KafStatus kafGILState_init(KafInterpreter*); // 63

extern KafStatus _kaf_preInitializeFromKafArgv(const KafPreConfig*, const class KafArgv*); // 69

extern KafStatus _kaf_preInitializeFromConfig(const KafConfig*, const KafArgv*); // 72

extern KafIntT _kaf_handleSystemExit(KafIntT*); // 78

extern void _kafErr_print(KafThread*); // 82

KAFAPI_FUNC(KafIntT) _kafOS_uRandomNonBlock(void*, KafSizeT); // 105

extern KafIntT _kaf_coerceLegacyLocale(KafIntT); // 108
extern KafIntT _kaf_legacyLocaleDetected(KafIntT);

KAFAPI_FUNC(char*) _kaf_setLocaleFromEnv(KafIntT); // 112

KafIntT _kafRun_simpleStringFlagsWithName(const char*, const char*, KafCompilerFlags*); // 115
