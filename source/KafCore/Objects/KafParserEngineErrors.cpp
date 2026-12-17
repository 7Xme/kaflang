#include "kaf.h"
#include "ErrorCode.h"

#include "KafCore_Errors.h"
#include "KafTokenState.h"
#include "KafLexer.h"
#include "KafParserEngine.h"





static inline void raise_unclosedParenthesesError(KafParser* p) { // 51
	KafIntT errorLineno = p->tok->parenLineNoStack[p->tok->level - 1];
	KafIntT errorCol = p->tok->parenColStack[p->tok->level - 1];
	_raiseError_knownLocation(p, _kafExcSyntaxError_,
		errorLineno, errorCol, errorLineno, -1,
		"'%c' لم يتم إغلاق القوس",
		p->tok->parenStack[p->tok->level - 1]);
}


KafIntT _kafParserEngine_tokenizerError(KafParser* p) { // 61
	if (kafErr_occurred()) {
		return -1;
	}

	const char* msg = nullptr;
	KafObject* errtype = _kafExcSyntaxError_;
	KafSizeT col_offset = -1;
	p->errorIndicator = 1;
	switch (p->tok->done) {
	case E_TOKEN:
		msg = "invalid token";
		break;
	case E_EOF:
		if (p->tok->level) {
			//raiseUnclosedParentheses_error(p);
		}
		else {
			//RAISE_SYNTAX_ERROR("unexpected EOF while parsing");
		}
		return -1;
	case E_DEDENT:
		//RAISE_INDENTATION_ERROR("unindent does not match any outer indentation level");
		return -1;
	case E_INTR:
		if (!kafErr_occurred()) {
			//kafErr_setNone(_kafExcKeyboardInterrupt_);
		}
		return -1;
	case E_NOMEM:
		//kafErr_noMemory();
		return -1;
	case E_TABSPACE:
		//errtype = _kafExcTabError_;
		msg = "inconsistent use of tabs and spaces in indentation";
		break;
	case E_TOODEEP:
		errtype = _kafExcIndentationError_;
		msg = "تم إضافة مستويات كثيرة من المسافة البادئة";
		break;
	case E_LINECONT: {
		col_offset = p->tok->cur - p->tok->buf - 1;
		msg = "حرف غير متوقع بعد حرف استمرار السطر";
		break;
	}
	case E_COLUMNOVERFLOW:
		kafErr_setString(_kafExcOverflowError_,
			"عمود إزاحة المحلل تجاوز الحد المسموح - سطر المصدر كبير جدًا");
		return -1;
	default:
		msg = "خطأ في المحلل غير معروف";
	}

	_raiseError_knownLocation(p, errtype, p->tok->lineNo,
		col_offset >= 0 ? col_offset : 0,
		p->tok->lineNo, -1, msg);
	return -1;
}



static KafIntT _kafParserEngine_tokenizeFullSourceToCheckForErrors(KafParser* _p) { // 155
	// Tokenize the whole input to see if there are any tokenization
	// errors such as mismatching parentheses. These will get priority
	// over generic syntax errors only if the line number of the error is
	// before the one that we had for the generic error.

	// We don't want to tokenize to the end for interactive input
	if (_p->tok->prompt != nullptr) {
		return 0;
	}

	KafObject* type{}, * value{}, * traceback{};
	kafErr_fetch(&type, &value, &traceback);

	KafPToken* currentToken = _p->knownErrToken != nullptr
		? _p->knownErrToken : _p->tokens[_p->fill - 1];
	KafSizeT currentErrLine = currentToken->lineNo;

	KafIntT ret = 0;
	KafToken new_token{};
	//_kafToken_init(&new_token); ?!

	for (;;) {
		switch (kafTokenizer_get(_p->tok, &new_token)) {
		case ERRORTOKEN:
			if (kafErr_occurred()) {
				ret = -1;
				goto exit;
			}
			if (_p->tok->level != 0) {
				KafIntT errorLineno = _p->tok->parenLineNoStack[_p->tok->level - 1];
				if (currentErrLine > errorLineno) {
					raise_unclosedParenthesesError(_p);
					ret = -1;
					goto exit;
				}
			}
			break;
		case ENDMARKER:
			break;
		default:
			continue;
		}
		break;
	}


exit:
	_kafToken_free(&new_token);
	if (kafErr_occurred() and _p->tok->tokModeStackIndex <= 0) {
		KAF_XDECREF(value);
		KAF_XDECREF(type);
		KAF_XDECREF(traceback);
	}
	else {
		kafErr_restore(type, value, traceback);
	}
	return ret;
}


void* _kafParserEngine_raiseError(KafParser* _p, KafObject* _errtype,
	KafIntT _useMark, const char* _errmsg, ...) { // 219
	if (_p->errorIndicator and kafErr_occurred()) {
		return nullptr;
	}
	if (_p->fill == 0) {
		va_list va;
		va_start(va, _errmsg);
		_kafParserEngine_raiseErrorKnownLocation(_p, _errtype, 0, 0, 0, -1, _errmsg, va);
		va_end(va);
		return nullptr;
	}
	if (_useMark and _p->mark == _p->fill
		and kafParserEngine_fillToken(_p) < 0)
	{
		_p->errorIndicator = 1;
		return nullptr;
	}
	KafPToken* t = _p->knownErrToken != nullptr
		? _p->knownErrToken
		: _p->tokens[_useMark ? _p->mark : _p->fill - 1];
	KafSizeT colOffset;
	KafSizeT endColOffset = -1;
	if (t->colOffset == -1) {
		if (_p->tok->cur == _p->tok->buf) {
			colOffset = 0;
		}
		else {
			const char* start = _p->tok->buf ? _p->tok->lineStart : _p->tok->buf;
			colOffset = KAF_SAFE_DOWNCAST(_p->tok->cur - start, intptr_t, int);
		}
	}
	else {
		colOffset = t->colOffset + 1;
	}

	if (t->endColOffset != -1) {
		endColOffset = t->endColOffset + 1;
	}

	va_list va;
	va_start(va, _errmsg);
	_kafParserEngine_raiseErrorKnownLocation(_p, _errtype, t->lineNo,
		colOffset, t->endLineNo, endColOffset, _errmsg, va);
	va_end(va);

	return nullptr;
}


static KafObject* getErrorLine_fromTokenizerBuffers(KafParser* _p, KafSizeT _lineno) { // 265
	/* If the file descriptor is interactive, the source lines of the current
	 * (multi-line) statement are stored in p->tok->interactive_src_start.
	 * If not, we're parsing from a string, which means that the whole source
	 * is stored in p->tok->str. */
	char* curLine = _p->tok->interactive ? _p->tok->interactiveSrcStart : _p->tok->string;
	if (curLine == nullptr) {
		return kaf_getConstant(KAF_CONSTANT_EMPTY_STR);
	}

	KafSizeT relativeLineno = _p->startingLineNo ? _lineno - _p->startingLineNo + 1 : _lineno;
	const char* bufEnd = _p->tok->interactive ? _p->tok->interactiveSrcEnd : _p->tok->inp;

	if (bufEnd < curLine) {
		bufEnd = curLine + strlen(curLine);
	}

	for (int i = 0; i < relativeLineno - 1; i++) {
		char* new_line = strchr(curLine, '\n');
		if (new_line == nullptr or new_line + 1 > bufEnd) {
			break;
		}
		curLine = new_line + 1;
	}

	char* next_newline;
	if ((next_newline = strchr(curLine, '\n')) == nullptr) { // This is the last line
		next_newline = curLine + strlen(curLine);
	}
	return kafUStr_decodeUTF8(curLine, next_newline - curLine, "replace");
}


void* _kafParserEngine_raiseErrorKnownLocation(KafParser* _p, KafObject* _errtype,
	KafSizeT _lineno, KafSizeT _colOffset,
	KafSizeT _endLineno, KafSizeT _endColOffset,
	const char* _errmsg, va_list _va) { // 308
	// Bail out if we already have an error set.
	if (_p->errorIndicator and kafErr_occurred()) {
		return nullptr;
	}
	KafObject* value = nullptr;
	KafObject* errstr = nullptr;
	KafObject* errorLine = nullptr;
	KafObject* tmp = nullptr;
	_p->errorIndicator = 1;

	if (_endLineno == CURRENT_POS) {
		_endLineno = _p->tok->lineNo;
	}
	if (_endColOffset == CURRENT_POS) {
		_endColOffset = _p->tok->cur - _p->tok->lineStart;
	}

	errstr = kafUStr_fromFormatV(_errmsg, _va);
	if (!errstr) {
		goto error;
	}

	if (_p->tok->interactive and _p->tok->interactiveSrcStart != nullptr) {
		errorLine = getErrorLine_fromTokenizerBuffers(_p, _lineno);
	}
	else if (_p->startRule == KAF_FILE_INPUT) {
		errorLine = _kafErr_programDecodedTextObject(_p->tok->fn,
			(KafIntT)_lineno, _p->tok->encoding);
	}

	if (!errorLine) {
		if (_p->tok->lineNo <= _lineno and _p->tok->inp > _p->tok->buf) {
			KafSizeT size = _p->tok->inp - _p->tok->buf;
			errorLine = kafUStr_decodeUTF8(_p->tok->buf, size, "replace");
		}
		else if (_p->tok->fp == nullptr or _p->tok->fp == stdin) {
			errorLine = getErrorLine_fromTokenizerBuffers(_p, _lineno);
		}
		else {
			errorLine = kaf_getConstant(KAF_CONSTANT_EMPTY_STR);
		}
		if (!errorLine) {
			goto error;
		}
	}

	KafSizeT colNumber;
	colNumber = _colOffset;
	KafSizeT endColNumber;
	endColNumber = _endColOffset;

	colNumber = _kafParserEngine_byteOffsetToCharacterOffset(errorLine, _colOffset);
	if (colNumber < 0) {
		goto error;
	}

	if (_endColOffset > 0) {
		endColNumber = _kafParserEngine_byteOffsetToCharacterOffset(errorLine, _endColOffset);
		if (endColNumber < 0) {
			goto error;
		}
	}

	tmp = kaf_buildValue("(OnnNnn)", _p->tok->fn, _lineno, colNumber, errorLine, _endLineno, endColNumber);
	if (!tmp) {
		goto error;
	}
	value = kafTuple_pack(2, errstr, tmp);
	KAF_DECREF(tmp);
	if (!value) {
		goto error;
	}
	kafErr_setObject(_errtype, value);

	KAF_DECREF(errstr);
	KAF_DECREF(value);
	return nullptr;

error:
	KAF_XDECREF(errstr);
	KAF_XDECREF(errorLine);
	return nullptr;
}



void _kafParserEngine_setSyntaxError(KafParser* _p, KafPToken* _lastToken) { // 405
	// Existing syntax error
	if (kafErr_occurred()) {
		KafIntT is_tok_ok = (_p->tok->done == E_DONE or _p->tok->done == E_OK);
		if (is_tok_ok and kafErr_exceptionMatches(_kafExcSyntaxError_)) {
			_kafParserEngine_tokenizeFullSourceToCheckForErrors(_p);
		}
		// Propagate the existing syntax error.
		return;
	}
	// Initialization error
	if (_p->fill == 0) {
		RAISE_SYNTAX_ERROR("حدث خطأ قبل البدأ بعملية المطابقة");
	}

	if (_lastToken->type == ERRORTOKEN and _p->tok->done == E_EOF) {
		if (_p->tok->level) {
			raise_unclosedParenthesesError(_p);
		}
		else {
			RAISE_SYNTAX_ERROR("نهاية الملف غير صحيحة اثناء عملية المطابقة");
		}
		return;
	}

	if (_lastToken->type == INDENT or _lastToken->type == DEDENT) {
		RAISE_INDENTATION_ERROR(_lastToken->type == INDENT ? "مسافة_طويلة غير صحيحة" : "مسافة_راجعة غير صحيحة");
		return;
	}
	// Unknown error (generic case)

	RAISE_SYNTAX_ERROR_KNOWN_LOCATION(_lastToken, "خطأ في النسق");

	_kafParserEngine_tokenizeFullSourceToCheckForErrors(_p);
}




void kafParserEngineError_stackOverflow(KafParser* _p) { // 448
	_p->errorIndicator = 1;
	//kafErr_setString(_kafExcMemoryError_,
	//	"Parser stack overflowed - Kaf source too complex to parse");
}
