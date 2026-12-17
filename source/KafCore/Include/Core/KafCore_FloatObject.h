#pragma once












extern KafIntT kafFloat_initTypes(KafInterpreter*); // 16


enum KafFloatFormatType { // 22
	Kaf_Float_Format_Unknown,
	Kaf_Float_Format_IEEE_Big_Endian,
	Kaf_Float_Format_IEEE_Little_Endian,
};

class KafFloatRuntimeState { // 28
public:
	KafFloatFormatType floatFormat{};
	KafFloatFormatType doubleFormat{};
};


KAFAPI_FUNC(void) _kafFloat_exactDealloc(KafObject*); // 36


extern KafIntT _kafFloat_formatAdvancedWriter(KafUStrWriter*, KafObject*,
	KafObject*, KafSizeT, KafSizeT); // 44


extern KafObject* _kafString_toNumberWithUnderscores(const char*, KafSizeT,
	const char*, KafObject*, void*,
	KafObject* (*_innerFunc)(const char*, KafSizeT, void*)); // 51
