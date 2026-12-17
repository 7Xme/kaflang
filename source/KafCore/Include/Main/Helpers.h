#pragma once

#include "kaf.h"

#include "KafTokenState.h"

// 8
#define LINE_ADVANCE() _tokState->lineNo++; _tokState->colOffset = 0;

KafIntT kafTokenizer_syntaxError(TokenState*, const char*, ...); // 12

KafIntT _kafTokenizer_indentError(TokenState*); // 14

char* _kafTokenizer_errorRet(TokenState*); // 17

char* _kafTokenizer_newString(const char*, KafSizeT, TokenState*); // 19
char* _kafTokenizer_translateNewlines(const char*, KafIntT, KafIntT, class TokenState*); // 20
KafObject* _kafTokenizer_translateIntoUTF8(const char*, const char*); // 21

KafIntT _kafTokenizer_checkBom(KafIntT get_char(TokenState*),
	void unget_char(KafIntT, TokenState*),
	KafIntT set_readline(TokenState*, const char*), TokenState*); // 23


KafIntT _kafTokenizer_checkCodingSpec(const char*, KafSizeT, TokenState*,
	KafIntT set_readline(TokenState*, const char*)); // 27
