#pragma once









extern KafStatus _kafPathConfig_readGlobal(KafConfig*); // 14
extern KafStatus _kafPathConfig_updateGlobal(const KafConfig* _config); // 15
extern const wchar_t* _kafPathConfig_getGlobalModuleSearchPath(void); // 16

extern KafIntT _kafPathConfig_computeSysPath0(const KafWStringList*, KafObject**); // 18
