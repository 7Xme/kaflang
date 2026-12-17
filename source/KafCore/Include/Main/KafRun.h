#pragma once







KAFAPI_FUNC(void) kafErr_print(void); // 12
KAFAPI_FUNC(void) kafErr_printEx(KafIntT);
KAFAPI_FUNC(void) kafErr_display(KafObject*, KafObject*, KafObject*); // 14


KAFAPI_FUNC(void) kafErr_displayException(KafObject* exc); // 17


















/* ----------------------------------------------------------------------------------------------------------------------- */




KAFAPI_FUNC(KafObject*) kafRun_stringFlags(const char*, KafIntT,
	KafObject*, KafObject*, KafCompilerFlags*); // 30


KAFAPI_FUNC(KafObject*) kaf_compileStringExFlags(const char*, const char*, KafIntT,
	KafCompilerFlags*, KafIntT); // 43
KAFAPI_FUNC(KafObject*) kaf_compileStringObject(const char*, KafObject*, KafIntT,
	KafCompilerFlags*, KafIntT); // 49



#define KAFRUN_STRING(_str, _s, _g, _l) kafRun_stringFlags((_str), (_s), (_g), (_l), nullptr) // 76

KAFAPI_FUNC(char*) kafOS_readline(FILE*, FILE*, const char*); // 95
KAFAPI_DATA(char*) (*_kafOSReadlineFunctionPointer_)(FILE*, FILE*, const char*); // 96
