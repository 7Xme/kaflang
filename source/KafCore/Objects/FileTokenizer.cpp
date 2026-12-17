#include "kaf.h"

//#include "KafCore_Call.h"
#include "KafCore_Import.h"
#include "KafCore_FileUtils.h"
#include "KafCore_Memory.h"
#include "ErrorCode.h"

#include "Helpers.h"
#include "KafTokenState.h"
#include "KafLexer.h"
#include "Buffer.h"


static KafIntT tok_readlineRaw(TokenState* _tokState) { // 55
	do {
		if (!_kafLexerTok_reserveBuf(_tokState, BUFSIZ)) {
			return 0;
		}
		KafIntT nChars = (KafIntT)(_tokState->end - _tokState->inp);
		KafUSizeT lineSize{};

		char* line = _kafUniversal_newLineFGetsWithSize(_tokState->inp, nChars, _tokState->fp, nullptr, &lineSize);
		if (line == nullptr) {
			return 1;
		}
		//if (_tokState->interactive and
		//	tok_concatenateInteractiveNewLine(_tokState, line) == -1) {
		//	return 0;
		//}
		_tokState->inp += lineSize;
		if (_tokState->inp == _tokState->buf) {
			return 0;
		}

	} while (_tokState->inp[-1] != '\n');

	return 1;
}



static KafIntT tok_underflowInteractive(TokenState* _tok) { // 190
	if (_tok->interactiveUnderflow == InteractiveUnderflow_::IUnderflow_Stop) {
		_tok->done = E_INTERACT_STOP;
		return 1;
	}

	/*
	.
	.
	.
	*/

	return 1;
}




static KafIntT tok_underflowFile(TokenState* _tokState) { // 282
	if (_tokState->start == nullptr and !INSIDE_FSTRING(_tokState)) {
		_tokState->cur = _tokState->inp = _tokState->buf;
	}

	if (_tokState->decodingState == DecodingState_::State_Init) {
		/* We have not yet determined the encoding.
		   If an encoding is found, use the file-pointer
		   reader functions from now on. */
		//if (!kafTokenizer_checkBOM(fp_getc, fp_ungetc, fp_setreadl, _tokState)) {
		//	kafTokenizer_errorRet(_tokState);
		//	return 0;
		//}
	}
	if (_tokState->decodingReadline != nullptr) {
		//if (!tok_readlineRecode(_tokState)) {
		//	return 0;
		//}
	}
	else {
		if (!tok_readlineRaw(_tokState)) {
			return 0;
		}
	}

	if (_tokState->inp == _tokState->cur) {
		_tokState->done = E_EOF;
		return 0;
	}
	_tokState->implicitNewline = 0;
	if (_tokState->inp[-1] != '\n') {
		*_tokState->inp++ = '\n';
		*_tokState->inp = '\0';
		_tokState->implicitNewline = 1;
	}

	//if (_tokState->tokModeStackIndex and !kafLexer_updateFStringExpr(_tokState, 0)) {
	//	return 0;
	//}

	LINE_ADVANCE();
	if (_tokState->decodingState != DecodingState_::State_Normal) {
		if (_tokState->lineNo > 2) {
			_tokState->decodingState = DecodingState_::State_Normal;
		}
		//else if (!kafTokenizer_checkCodingSpec(_tokState->cur,
		//	strlen(_tokState->cur), _tokState, fp_setreadl))
		//{
		//	return 0;
		//}
	}
	/* The default encoding is UTF-8, so make sure we don't have any
	   non-UTF-8 sequences in it. */
	//if (!_tokState->encoding and !kafTokenizer_ensureUTF8(_tokState->cur, _tokState)) {
	//	kafTokenizer_errorRet(_tokState);
	//	return 0;
	//}
	return _tokState->done == E_OK;
}

TokenState* kafTokenizerInfo_fromFile(FILE* _fp, const char* _enc,
	const char* _ps1, const char* _ps2) { // 349
	TokenState* tokState = kafTokenizer_tokNew();
	if (tokState == nullptr) return nullptr;

	tokState->buf = (char*)kafMem_dataAlloc(BUFSIZ);
	if (tokState->buf == nullptr) {
		kafTokenizer_free(tokState);
		return nullptr;
	}
	tokState->cur = tokState->inp = tokState->buf;
	tokState->end = tokState->buf + BUFSIZ;
	tokState->fp = _fp;
	tokState->prompt = _ps1;
	tokState->nextPrompt = _ps2;
	if (_ps1 or _ps2) {
		tokState->underflow = &tok_underflowInteractive;
	}
	else {
		tokState->underflow = &tok_underflowFile;
	}
	if (_enc != nullptr) {
		/* Must copy encoding declaration since it
		   gets copied into the parse tree. */
		tokState->encoding = _kafTokenizer_newString(_enc, strlen(_enc), tokState);
		if (!tokState->encoding) {
			kafTokenizer_free(tokState);
			return nullptr;
		}
		tokState->decodingState = DecodingState_::State_Normal;
	}
	return tokState;
}







// 383
#if defined(__wasi__) or (defined(__EMSCRIPTEN__) and (__EMSCRIPTEN_major__ >= 3))
typedef union {
	void* cookie{};
	int fd{};
} borrowed{};

static ssize_t
borrow_read(void* cookie, char* buf, size_t size)
{
	borrowed b = { .cookie = cookie };
	return read(b.fd, (void*)buf, size);
}

static FILE*
fdopen_borrow(int fd) {
	// supports only reading. seek fails. close and write are no-ops.
	cookie_io_functions_t io_cb = { borrow_read, NULL, NULL, NULL };
	borrowed b = { .fd = fd };
	return fopencookie(b.cookie, "r", io_cb);
}
#else
static FILE*
fdopen_borrow(int fd) {
	fd = _kaf_dup(fd);
	if (fd < 0) {
		return nullptr;
	}
	return fdopen(fd, "r");
}
#endif


char* _kafTokenizer_findEncodingFilename(KafIntT _fd, KafObject* _filename) { // 425
	TokenState* tok{};
	FILE* fp{};
	char* encoding = nullptr;

	fp = fdopen_borrow(_fd);
	if (fp == nullptr) {
		return nullptr;
	}
	tok = kafTokenizerInfo_fromFile(fp, nullptr, nullptr, nullptr);
	if (tok == nullptr) {
		fclose(fp);
		return nullptr;
	}
	if (_filename != nullptr) {
		tok->fn = KAF_NEWREF(_filename);
	}
	else {
		tok->fn = kafUStr_fromString("<نص>");
		if (tok->fn == nullptr) {
			fclose(fp);
			kafTokenizer_free(tok);
			return encoding;
		}
	}
	KafToken token{};
	//tok->reportWarnings = 0;
	while (tok->lineNo < 2 and tok->done == E_OK) {
		//kafToken_init(&token); ?!
		kafTokenizer_get(tok, &token);
		_kafToken_free(&token);
	}
	fclose(fp);
	if (tok->encoding) {
		encoding = (char*)kafMem_dataAlloc(strlen(tok->encoding) + 1);
		if (encoding) {
			strcpy(encoding, tok->encoding);
		}
	}
	kafTokenizer_free(tok);
	return encoding;
}
