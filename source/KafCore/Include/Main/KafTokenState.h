#pragma once

#include "KafObject.h"

// 6
#define MAXINDENT 100
#define MAXLEVEL 200
#define MAXFSTRING_LEVEL 150

#define INSIDE_FSTRING(_tok) (_tok->tokModeStackIndex > 0)
#define INSIDE_FSTRING_EXPR(_tok) (_tok->curlyBracExprStartDepth >= 0)


enum DecodingState_ { // 13
	State_Init,
	State_Seek_Coding,
	State_Normal
};

enum InteractiveUnderflow_ { // 19
	IUnderflow_Normal,
	IUnderflow_Stop,
};



 // token
class KafToken { // 27
public:
	KafIntT level{};
	KafIntT lineNo{}, colOffset{}, endLineNo{}, endColOffset{};
	const char* start{}, * end{};
	KafObject* data{};
};

enum TokenizerModeType_ { // 34
	Token_RegularMode,
	Token_FStringMode,
};

#define MAX_EXPR_NESTING 3 // 39

class TokenizerMode { // 41
public:
	TokenizerModeType_ type{};

	KafIntT curlyBracDepth{};
	KafIntT curlyBracExprStartDepth{};

	char fStringQuote{};
	KafIntT fStringQuoteSize{};
	KafIntT fStringRaw{};

	const char* fStringStart{};
	const char* fStringMultiLineStart{};
	KafIntT fStringLineStart{};

	KafSizeT fStringStartOffset{};
	KafSizeT fStringMultiLineStartOffset{};

	KafSizeT lastExprSize{};
	KafSizeT lastExprEnd{};
	char* lastExprBuff{};
	KafIntT fStringDebug;
	KafIntT inFormatSpec;
};

class TokenState { // 65
public:
	char* buf{}, * cur{}, * inp{};
	KafIntT interactive{};
	char* interactiveSrcStart{};
	char* interactiveSrcEnd{};
	const char* start{}, * end{};
	KafIntT done{};
	FILE* fp{};
	KafIntT tabSize{};
	KafIntT indent{};
	KafIntT indStack[MAXINDENT]{};
	KafIntT atBeginOfLine{ 1 };
	KafIntT pendInd{};
	const char* prompt{}, * nextPrompt{};
	KafIntT lineNo{};
	KafIntT firstLineNo{};
	KafIntT startingColOffset{};
	KafIntT colOffset{};
	KafIntT level{};
	char parenStack[MAXLEVEL]{};
	KafIntT parenLineNoStack[MAXLEVEL]{};
	KafIntT parenColStack[MAXLEVEL]{};
	KafObject* fn{};

	KafIntT alterIndStack[MAXINDENT]{};

	DecodingState_ decodingState{};
	KafIntT decodingErred{};
	char* encoding{};
	KafIntT contLine{};
	const char* lineStart{};
	const char* multiLineStart{};
	KafObject* decodingReadline{};
	KafObject* decodingBuffer{};
	KafObject* readline{};
	const char* enc{};
	char* string{};
	char* input{};

	KafIntT comment{};

	InteractiveUnderflow_ interactiveUnderflow{};
	KafIntT (*underflow)(TokenState*);

	TokenizerMode tokModeStack[MAXFSTRING_LEVEL]{};
	KafIntT tokModeStackIndex{};
	KafIntT tokExtraTokens{};
	KafIntT commentNewline{};
	KafIntT implicitNewline{};
};



KafIntT kafLexer_setupToken(TokenState*, KafToken*, KafIntT, const char*, const char*); // 134

TokenState* kafTokenizer_tokNew(); // 136
void kafTokenizer_free(TokenState*); // 137
void _kafToken_free(KafToken*); // 138
