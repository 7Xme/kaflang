#pragma once

#include "KafCore_AST.h"
#include "KafCore_GlobalString.h"
#include "KafCore_Memory.h"






class KafParserRuntimeState { // 21
public:
	KafMutex mutex{};
	Expr dummyName{};
};


// 49
#define PARSER_RUNTIME_STATE_INIT \
    { \
		.mutex = {0},							\
        .dummyName = {							\
            .type = ExprK_::NameK,				\
			.V = {								\
				.name = {						\
					.name = &KAF_STR(Empty),	\
					.ctx = ExprContext_::Load,	\
				},								\
			},									\
            .lineNo = 1,						\
            .colOffset = 0,						\
            .endLineNo = 1,						\
            .endColOffset = 0,					\
        }, \
    }


extern ModuleTy _kafParser_astFromString(const char*, KafObject*,
	KafIntT, KafCompilerFlags*, KafASTMem*); // 63

extern ModuleTy kafParser_astFromFile(FILE*, KafIntT, KafObject*, const char*, const char*, const char*,
	KafCompilerFlags*, KafIntT*, KafObject**, KafASTMem*); // 70
