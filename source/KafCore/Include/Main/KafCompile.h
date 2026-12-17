#pragma once



#define KAF_SINGLE_INPUT 256
#define KAF_FILE_INPUT 257
#define KAF_EVAL_INPUT 258
#define KAF_FUNC_TYPE_INPUT 345




/* ------------------------------------------------------------------------------------------ */

 // 6
#define KAFCF_MASK (CO_FUTURE_DIVISION | CO_FUTURE_ABSOLUTE_IMPORT | \
                   CO_FUTURE_WITH_STATEMENT | CO_FUTURE_PRINT_FUNCTION | \
                   CO_FUTURE_UNICODE_LITERALS | CO_FUTURE_BARRY_AS_BDFL | \
                   CO_FUTURE_GENERATOR_STOP | CO_FUTURE_ANNOTATIONS)
#define KAFCF_MASK_OBSOLETE (CO_NESTED)

#define KAFCF_SOURCE_IS_UTF8  0x0100
#define KAFCF_DONT_IMPLY_DEDENT 0x0200
#define KAFCF_ONLY_AST 0x0400
#define KAFCF_IGNORE_COOKIE 0x0800
#define KAFCF_TYPE_COMMENTS 0x1000
#define KAFCF_ALLOW_TOP_LEVEL_AWAIT 0x2000
#define KAFCF_ALLOW_INCOMPLETE_INPUT 0x4000
#define KAFCF_OPTIMIZED_AST (0x8000 | KAFCF_ONLY_AST)
#define KAFCF_COMPILE_MASK (KAFCF_ONLY_AST | KAFCF_ALLOW_TOP_LEVEL_AWAIT | \
                           KAFCF_TYPE_COMMENTS | KAFCF_DONT_IMPLY_DEDENT | \
                           KAFCF_ALLOW_INCOMPLETE_INPUT | KAFCF_OPTIMIZED_AST)



class KafCompilerFlags { // 27
public:
	KafIntT flags{};  /* bitmask of CO_xxx flags relevant to future */
	KafIntT featureVersion{};  /* minor Kaf version */
};

// 32
#define KAFCOMPILERFLAGS_INIT {.flags = 0, .featureVersion = KAF_MINOR_VERSION}


// 37
#define FUTURE_NESTED_SCOPES "nested_scopes"
#define FUTURE_GENERATORS "generators"
#define FUTURE_DIVISION "division"
#define FUTURE_ABSOLUTE_IMPORT "absolute_import"
#define FUTURE_WITH_STATEMENT "with_statement"
#define FUTURE_PRINT_FUNCTION "print_function"
#define FUTURE_UNICODE_LITERALS "unicode_literals"
#define FUTURE_BARRY_AS_BDFL "barry_as_FLUFL"
#define FUTURE_GENERATOR_STOP "generator_stop"
#define FUTURE_ANNOTATIONS "annotations"

#define KAF_INVALID_STACK_EFFECT INT_MAX // 48

KAFAPI_FUNC(KafIntT) kafCompile_opcodeStackEffect(KafIntT, KafIntT); // 49
