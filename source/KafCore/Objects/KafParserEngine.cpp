#include "kaf.h"

#include "KafCore_AST.h"
#include "KafCore_State.h"
#include "ErrorCode.h"

#include "KafLexer.h"
#include "Tokenizer.h"
#include "KafParserEngine.h"
#include "KafCore_Memory.h"


//* kaf
/*
	هذا التعريف يستخدم فقط لعد الاحرف والارقام للاسماء
*/
#define IS_IDENTIFIER_CHAR(_c) ((_c >= 161 and _c <= 191)	\
								or (_c >= 128 and _c <= 138) /* الاحرف العربية - الثمانية الثانية منها */	\
								or (_c >= '0' and _c <= '9') \
								or (_c == '_')	\
								or (_c == 216 or _c == 217))

#define IS_2BYTE_IDENTIFIER(_c) (_c == 216 or _c == 217)


KafSizeT _kafParserEngine_byteOffsetToCharacterOffsetRaw(const char* _str,
	KafSizeT _colOffset) { // 47
	KafSizeT len = (KafSizeT)strlen(_str);
	if (_colOffset > len + 1) {
		_colOffset = len + 1;
	}
	KafObject* text = kafUStr_decodeUTF8(_str, _colOffset, "replace");
	if (!text) {
		return -1;
	}
	KafSizeT size = KAFUSTR_GET_LENGTH(text);
	KAF_DECREF(text);
	return size;
}

KafSizeT _kafParserEngine_byteOffsetToCharacterOffset(KafObject* _line,
	KafSizeT _colOffset) { // 64
	const char* str = kafUStr_asUTF8(_line);
	if (!str) {
		return -1;
	}
	return _kafParserEngine_byteOffsetToCharacterOffsetRaw(str, _colOffset);
}

KafIntT kafParserEngine_insertMemo(KafParser* _p,
	KafIntT _mark, KafIntT _type, void* _node) { // 76
	Memo* m = (Memo*)kafASTMem_malloc(_p->astMem, sizeof(Memo));
	if (m == nullptr) return -1;
	m->type = _type;
	m->node = _node;
	m->mark = _p->mark;
	m->next = _p->tokens[_mark]->memo;
	_p->tokens[_mark]->memo = m;
	return 0;
}

KafIntT kafParserEngine_updateMemo(KafParser* _p,
	KafIntT _mark, KafIntT _type, void* _node) { // 93
	for (Memo* m = _p->tokens[_mark]->memo; m != nullptr; m = m->next) {
		if (m->type == _type) {
			m->node = _node;
			m->mark = _p->mark;
			return 0;
		}
	}
	return kafParserEngine_insertMemo(_p, _mark, _type, _node);
}


static KafIntT str_lettersCount(const char* _str) { //* kaf
	KafIntT len = 0;
	KafIntT ch = 0;

	while (IS_IDENTIFIER_CHAR((unsigned char)_str[len])) {
		if (IS_2BYTE_IDENTIFIER((unsigned char)_str[len])) {
			len++;
		}
		ch++;
		len++;
	}
	return ch;
}

static KafIntT get_keywordOrName(KafParser* _p, KafToken* _token) { // 158
	KafIntT bytesCount = _token->endColOffset - _token->colOffset;
	KafIntT lettersCount = str_lettersCount(_token->start); //* kaf

	if (lettersCount >= _p->nKeywordList
		or _p->keywords[lettersCount] == nullptr
		or _p->keywords[lettersCount]->type == -1) return NAME;

	for (KeywordToken* k = _p->keywords[lettersCount]; k != nullptr and k->type != -1; k++) {
		if (strncmp(k->str, _token->start, bytesCount) == 0) {
			return k->type;
		}
	}

	return NAME;
}


static KafIntT initialize_token(KafParser* _p,
	KafPToken* _pToken, KafToken* _token, KafIntT _tokType) { // 177
	_pToken->type = (_tokType == NAME) ? get_keywordOrName(_p, _token) : _tokType;
	_pToken->bytes = kafBytes_fromStringAndSize(_token->start, _token->end - _token->start);

	if (_pToken->bytes == nullptr) {
		return -1;
	}
	if (kafASTMem_listAddKafObj(_p->astMem, _pToken->bytes) < 0) {
		KAF_DECREF(_pToken->bytes);
		return -1;
	}

	_pToken->data = nullptr;
	if (_token->data != nullptr) {
		if (kafASTMem_listAddKafObj(_p->astMem, _token->data) < 0) {
			KAF_DECREF(_pToken->data);
			return -1;
		}
	}

	_pToken->level = _token->level;
	_pToken->lineNo = _token->lineNo;
	_pToken->colOffset = _p->tok->lineNo == _p->startingLineNo ? _p->startingColOffset + _token->colOffset : _token->colOffset;

	_pToken->endLineNo = _token->endLineNo;
	_pToken->endColOffset = _p->tok->lineNo == _p->startingLineNo ? _p->startingColOffset + _token->endColOffset : _token->endColOffset;

	_p->fill += 1;

	if (_tokType == ERRORTOKEN and _p->tok->done == E_DECODE) {
		//return kafParserEngine_raiseDecodeError(_p);
		return -1; // temp
	}

	return (_tokType == ERRORTOKEN ? _kafParserEngine_tokenizerError(_p) : 0);
}

static KafIntT resize_tokensArr(KafParser* _p) { // 218 
	KafIntT newSize = _p->size * 2;
	KafPToken** newTokens = (KafPToken**)kafMem_dataRealloc(_p->tokens, (KafUSizeT)newSize * sizeof(KafPToken*));
	if (newTokens == nullptr) {
		//kafErr_noMemory();
		return -1;
	}
	_p->tokens = newTokens;

	for (KafIntT i = _p->size; i < newSize; i++) {
		_p->tokens[i] = (KafPToken*)kafMem_dataAlloc(sizeof(KafPToken));
		if (_p->tokens[i] == nullptr) {
			_p->size = i; // Needed, in order to cleanup correctly after parser fails
			//kafErr_noMemory();
			return -1;
		}
	}

	_p->size = newSize;
	return 0;
}

KafIntT kafParserEngine_fillToken(KafParser* _p) { // 240 
	KafToken newToken{};
	KafPToken* pT{};

	KafIntT type = kafTokenizer_get(_p->tok, &newToken);

	//while (type == TYPEIGNORE) {
	//	KafSizeT len = newToken.endColOffset - newToken.colOffset;
	//	char* tag = (char*)kafMem_dataAlloc(len + 1);
	//	strncpy(tag, newToken.start, (KafUSizeT)len);
	//	tag[len] = L'0';
	//	if (!growableComment_arrayAdd(&_p->typeIgnoreComments, _p->tok->lineNo, tag)) {
	//		//kafErr_noMemory();
	//		goto error;
	//	}
	//	type = kafTokenizer_get(_p->tok, &newToken);
	//}

	if (_p->startRule == KAF_SINGLE_INPUT and type == ENDMARKER and _p->parsingStarted) {
		type = NEWLINE;
		_p->parsingStarted = 0;
		if (_p->tok->indent and !(_p->flags & KAFPARSE_DONT_IMPLY_DEDENT)) {
			_p->tok->pendInd = -_p->tok->indent;
			_p->tok->indent = 0;
		}
	}
	else {
		_p->parsingStarted = 1;
	}

	if ((_p->fill == _p->size) and (resize_tokensArr(_p)) != 0) {
		goto error;
	}

	pT = _p->tokens[_p->fill];
	return initialize_token(_p, pT, &newToken, type);

error:
	_kafToken_free(&newToken);
	return -1;
}

KafIntT kafParserEngine_isMemorized(KafParser* _p, KafIntT _type, void* _pres) { // 345
	if (_p->mark == _p->fill) {
		if (kafParserEngine_fillToken(_p) < 0) {
			_p->errorIndicator = 1;
			return -1;
		}
	}

	KafPToken* t_ = _p->tokens[_p->mark];

	for (Memo* m_ = t_->memo; m_ != nullptr; m_ = m_->next) {
		if (m_->type == _type) {
			_p->mark = m_->mark;
			*(void**)_pres = m_->node;
			return 1;
		}
	}
	return 0;
}

KafIntT kafParserEngine_lookaheadWithString(KafIntT _positive, ExprTy (_func)(KafParser *,
	const char*), KafParser* _p, const char* _arg) { // 388
	KafIntT mark = _p->mark;
	void *res = _func(_p, _arg);
	_p->mark = mark;
	return (res != nullptr) == _positive;
}

KafIntT kafParserEngine_lookaheadWithInt(KafIntT _positive,
	KafPToken* (_func)(KafParser*, KafIntT), KafParser* _p, KafIntT _arg) { // 397
	KafIntT mark_ = _p->mark;
	void* res = _func(_p, _arg);
	_p->mark = mark_;
	return (res != nullptr) == _positive;
}

KafIntT kafParserEngine_lookahead(KafIntT _positive,
	void* (_func)(KafParser*), KafParser* _p) { // 406
	KafIntT mark_ = _p->mark;
	void* res = _func(_p);
	_p->mark = mark_;
	return (res != nullptr) == _positive;
}

KafPToken* kafParserEngine_expectToken(KafParser* _p, KafIntT _type) { // 415
	/*
		إذا وصل المؤشر mark
		الى مؤشر الملء fill
		هذا يعني أنه لم يعد هنالك رموز المأخوذة tokens
		قابلة للإستخدام وبالتالي يجب جلب رمز جديد
		-------------------------------------------
		الفرق بين المؤشر الحالي ومؤشر الملء يدل على عدد الرموز المأخوذة tokens
	*/
	if (_p->mark == _p->fill) {
		if (kafParserEngine_fillToken(_p) < 0) {
			_p->errorIndicator = 1;
			return nullptr;
		}
	}
	KafPToken* t = _p->tokens[_p->mark];
	if (t->type != _type) {
		return nullptr;
	}
	_p->mark += 1;
	return t;
}

KafPToken* kafParserEngine_expectTokenForced(KafParser* _p,
	KafIntT _type, const char* _expected) { // 445 

	if (_p->errorIndicator == 1) return nullptr;
	if (_p->mark == _p->fill) {
		if (kafParserEngine_fillToken(_p) < 0) {
			_p->errorIndicator = 1;
			return nullptr;
		}
	}

	KafPToken* t_ = _p->tokens[_p->mark];
	if (t_->type != _type) {
		RAISE_SYNTAX_ERROR_KNOWN_LOCATION(t_, "متوقع '%s'", _expected);
		return nullptr;
	}
	_p->mark += 1;
	return t_;
}


ExprTy kafParserEngine_expectSoftKeyword(KafParser* _p,
	const char* _keyword) { // 467
	if (_p->mark == _p->fill) {
		if (kafParserEngine_fillToken(_p) < 0) {
			_p->errorIndicator = 1;
			return nullptr;
		}
	}
	KafPToken* t = _p->tokens[_p->mark];
	if (t->type != NAME) {
		return nullptr;
	}
	const char *s = kafBytes_asString(t->bytes);
	if (!s) {
		_p->errorIndicator = 1;
		return nullptr;
	}
	if (strcmp(s, _keyword) != 0) {
		return nullptr;
	}
	return kafParserEngine_nameToken(_p);
}


KafPToken* kafParserEngine_getLastNonWhitespaceToken(KafParser* _p) { // 491
	KafPToken* token = nullptr;
	for (KafIntT i = _p->mark - 1; i >= 0; i--) {
		token = _p->tokens[i];
		if (token->type != ENDMARKER and (token->type < NEWLINE or token->type > DEDENT)) {
			break;
		}
	}

	return token;
}

KafObject* kafParserEngine_newIdentifier(KafParser* _p, const char* _s) { // 505
	KafInterpreter* interp{};
	KafObject* id = kafUStr_decodeUTF8(_s, (KafSizeT)strlen(_s), nullptr);
	if (!id) {
		goto error;
	}
	if (!KAFUSTR_IS_ASCII(id)) {
		//if (!init_normalization(_p))
		//{
		//	KAF_DECREF(id);
		//	goto error;
		//}
		//KafObject* form = kafUStr_internFromString("NFKC");
		//if (form == nullptr) {
		//	KAF_DECREF(id);
		//	goto error;
		//}
		//KafObject* args[2] = { form, id };
		//KafObject* id2 = kafObject_vectorCall(_p->normalize, args, 2, nullptr);
		//KAF_DECREF(id);
		//KAF_DECREF(form);
		//if (!id2) {
		//	goto error;
		//}

		//if (!KAFUSTR_CHECK(id2))
		//{
		//	kafErr_format(_kafExcTypeError_,
		//		"unicodedata.normalize() must return a string, not "
		//		"%.200s",
		//		kafType_name(KAF_TYPE(id2)));
		//	KAF_DECREF(id2);
		//	goto error;
		//}
		//id = id2;
	}
	interp = _kafInterpreter_get();
	_kafUStr_internImmortal(interp, &id);
	if (kafASTMem_listAddKafObj(_p->astMem, id) < 0) {
		KAF_DECREF(id);
		goto error;
	}
	return id;
error:
	_p->errorIndicator = 1;
	return nullptr;
}

static ExprTy kafParserEngine_nameFromToken(KafParser* _p, KafPToken* _t) { // 562
	if (_t == nullptr) return nullptr;

	const char* s = kafBytes_asString(_t->bytes);

	if (!s) {
		_p->errorIndicator = 1;
		return nullptr;
	}
	KafObject* id = kafParserEngine_newIdentifier(_p, s);

	return kafAST_name(id, ExprContext_::Load, _t->lineNo, _t->colOffset, _t->endLineNo, _t->endColOffset, _p->astMem);
}

ExprTy kafParserEngine_nameToken(KafParser* _p) { // 582
	KafPToken* tok = kafParserEngine_expectToken(_p, NAME);
	return kafParserEngine_nameFromToken(_p, tok);
}

void* kafParserEngine_stringToken(KafParser* _p) { // 589
	return kafParserEngine_expectToken(_p, STRING);
}

static KafObject* parseNumber_raw(const char* _s) { // 611
	const char* end{};
	long x_{};
	double dx{};
	//KafComplex compl{};
	KafIntT imFlag{};

	errno = 0;
	end = _s + strlen(_s) - 1;
	imFlag = *end == L'j' or *end == L'J';
	if (_s[0] == L'0') {
		x_ = (long)kafOS_strToULong(_s, (char**)&end, 0);
		if (x_ < 0 and errno == 0) {
			return kafLong_fromString(_s, (char**)0, 0);
		}
	}
	else {
		x_ = kafOS_strToLong(_s, (char**)&end, 0);
	}
	if (*end == L'\0') {
		if (errno != 0) {
			return kafLong_fromString(_s, (char**)0, 0);
		}
		return kafLong_fromLong(x_);
	}

	//if (imFlag) {
	//	compl.real = 0.;
	//	compl.imag = kafOS_stringToDouble(_s, (char**)&end, nullptr);
	//	if (compl.imag == -1.0 and kafErr_occurred()) {
	//		return nullptr;
	//	}
	//	return kafComplex_fromCComplex(compl);
	//}
	dx = kafOS_stringToDouble(_s, nullptr, nullptr);
	if (dx == -1.0 and kafErr_occurred()) {
		return nullptr;
	}
	return kafFloat_fromDouble(dx);
}

static KafObject* parse_number(const char* _s) { // 655
	char* dup{};
	char* end{};
	KafObject* res{};

	if (strchr(_s, L'_') == nullptr) {
		return parseNumber_raw(_s);
	}

	dup = (char*)kafMem_dataAlloc(strlen(_s) + 1);
	if (dup == nullptr) {
		//return kafErr_noMemory();
		return nullptr; // temp
	}
	end = dup;
	for (; *_s; _s++) {
		if (*_s != L'_') {
			*end++ = *_s;
		}
	}
	*end = L'\0';
	res = parseNumber_raw(dup);
	kafMem_dataFree(dup);
	return res;
}

ExprTy kafParserEngine_numberToken(KafParser* _p) { // 684
	KafPToken* tok = kafParserEngine_expectToken(_p, NUMBER);
	if (tok == nullptr) return nullptr;

	const char* rawNum = kafBytes_asString(tok->bytes);
	if (rawNum == nullptr) {
		_p->errorIndicator = 1;
		return nullptr;
	}

	if (_p->featureVersion < 6 and strchr(rawNum, L'_') != nullptr) {
		_p->errorIndicator = 1;
		return (ExprTy)RAISE_SYNTAX_ERROR("فقط الشحطة السفلية '_' مسموحة في الأرقام");
	}

	KafObject* num = parse_number(rawNum);
	if (num == nullptr) {
		_p->errorIndicator = 1;
		KafThread* tstate = _kafThread_get();
		if (tstate->currentException != nullptr and
			KAF_TYPE(tstate->currentException) == (KafTypeObject*)_kafExcValueError_) {
			KafObject* exc = kafErr_getRaisedException();
			_raiseError_knownLocation(
				_p, _kafExcSyntaxError_,
				tok->lineNo, -1 /* colOffset */,
				tok->endLineNo, -1 /* endColOffset */,
				"%S - ضع في اعتبارك استخدام النظام السداسي عشري للأعداد الصحيحة الضخمة "
				"لتجنب حدود التحويل العشري.",
				exc);
			KAF_DECREF(exc);
		}
		return nullptr;
	}


	if (kafASTMem_listAddKafObj(_p->astMem, num) < 0) {
		KAF_DECREF(num);
		_p->errorIndicator = 1;
		return nullptr;
	}

	return kafAST_constant(num, nullptr, tok->lineNo, tok->colOffset, tok->endLineNo, tok->endColOffset, _p->astMem); // type should be NUMBER not nullptr!
}


static KafIntT compute_parserFlags(KafCompilerFlags* _flags) { // 769
	KafIntT parserFlags = 0;
	if (!_flags) {
		return 0;
	}
	if (_flags->flags & KAFCF_DONT_IMPLY_DEDENT) {
		parserFlags |= KAFPARSE_DONT_IMPLY_DEDENT;
	}
	if (_flags->flags & KAFCF_IGNORE_COOKIE) {
		parserFlags |= KAFPARSE_IGNORE_COOKIE;
	}
	if (_flags->flags & CO_FUTURE_BARRY_AS_BDFL) {
		parserFlags |= KAFPARSE_BARRY_AS_BDFL;
	}
	if (_flags->flags & KAFCF_TYPE_COMMENTS) {
		parserFlags |= KAFPARSE_TYPE_COMMENTS;
	}
	if (_flags->flags & KAFCF_ALLOW_INCOMPLETE_INPUT) {
		parserFlags |= KAFPARSE_ALLOW_INCOMPLETE_INPUT;
	}
	return parserFlags;
}


KafParser* kafParserEngine_parserNew(TokenState* _tokState,
	KafIntT _startRule, KafIntT _flags, KafIntT _featureVersion,
	KafIntT* _error, KafASTMem* _astMem) { // 796

	KafParser* p_ = (KafParser*)kafMem_dataAlloc(sizeof(KafParser));
	if (p_ == nullptr) {
		//return (KafParser*)kafErr_noMemory();
		return nullptr;
	}
	//_tokState->typeComments = (_flags & KAFPARSE_TYPE_COMMENTS) > 0;

	p_->tok = _tokState;
	p_->keywords = nullptr;
	p_->nKeywordList = -1;
	p_->softKeyword = nullptr;
	p_->tokens = (KafPToken**)kafMem_dataAlloc(sizeof(KafPToken*));
	if (!p_->tokens) {
		kafMem_dataFree(p_);
		//return (KafParser*)kafErr_noMemory();
		return nullptr; // temp
	}
	p_->tokens[0] = (KafPToken*)kafMem_dataAlloc(sizeof(KafPToken));
	if (!p_->tokens[0]) {
		kafMem_dataFree(p_->tokens);
		kafMem_dataFree(p_);
		//return (KafParser*)kafErr_noMemory();
		return nullptr; // temp
	}
	//if (!growableComment_arrayInit(&p_->typeIgnoreComments, 10)) {
	//	kafMem_dataFree(p_->tokens[0]);
	//	kafMem_dataFree(p_->tokens);
	//	kafMem_dataFree(p_);
	//	return (KafParser*)kafErr_noMemory();
	//}

	p_->mark = 0;
	p_->fill = 0;
	p_->size = 1;

	p_->errorCode = _error;
	p_->astMem = _astMem;
	p_->startRule = _startRule;
	p_->parsingStarted = 0;
	p_->normalize = nullptr;
	p_->errorIndicator = 0;
	p_->startingLineNo = 0;
	p_->startingColOffset = 0;
	p_->flags = _flags;
	p_->featureVersion = _featureVersion;
	p_->knownErrToken = nullptr;
	p_->level = 0;
	p_->callInvalidRules = 0;

	return p_;
}

void kafParserEngine_parserFree(KafParser* _p) { // 852
	KAF_XDECREF(_p->normalize);
	for (int i = 0; i < _p->size; i++) {
		kafMem_dataFree(_p->tokens[i]);
	}
	kafMem_dataFree(_p->tokens);
	//growableComment_arrayDeallocate(&_p->typeIgnoreComments);
	kafMem_dataFree(_p);
}

static void resetParserState_forErrorPass(KafParser* _p) { // 864
	for (KafIntT i = 0; i < _p->fill; i++) {
		_p->tokens[i]->memo = nullptr;
	}
	_p->mark = 0;
	_p->callInvalidRules = 1;
	// Don't try to get extra tokens in interactive mode when trying to
	// raise specialized errors in the second pass.
	_p->tok->interactiveUnderflow = InteractiveUnderflow_::IUnderflow_Stop;
}

void* kafParserEngine_runParser(KafParser* _p) { // 883

	void* res = kafParserEngine_parse(_p);
	if (res == nullptr) {
		//if ((_p->flags & KAFPARSE_ALLOW_INCOMPLETE_INPUT) and is_endOfSource(_p)) {
		//	kafErr_clear();
		//	return _kafParserEngine_raiseError(_p, KAFEXC_INCOMPLETEINPUTERROR, 0, "incomplete input");
		//}
		if (kafErr_occurred() and !kafErr_exceptionMatches(_kafExcSyntaxError_)) {
			return nullptr;
		}
		KafPToken* lastToken = _p->tokens[_p->fill - 1];
		resetParserState_forErrorPass(_p);
		kafParserEngine_parse(_p);

		_kafParserEngine_setSyntaxError(_p, lastToken);
		return nullptr;
	}

	//if (_p->startRule == KAF_SINGLE_INPUT and bad_singleStatement(_p)) {
	//	_p->tok->done = E_BADSINGLE;
	//	return RAISE_SYNTAX_ERROR("multiple statements found while compiling a single statement");
	//}

	return res;
}

ModuleTy kafParser_astFromFile(FILE* _fp, KafIntT _startRule,
	KafObject* _fn, const char* _enc, const char* _ps1, const char* _ps2,
	KafCompilerFlags* _flags, KafIntT* _error, KafObject** _interactiveSrc,
	KafASTMem* _astMem) { // 928 // _kafPegen_run_parser_from_file_pointer() 

	TokenState* tokState = kafTokenizerInfo_fromFile(_fp, _enc, _ps1, _ps2);
	if (tokState == nullptr) {
		if (kafErr_occurred()) {
			//kafParserEngine_raiseTokenizerInitError(_fn);
			return nullptr;
		}
		return nullptr;
	}
	if (!tokState->fp or _ps1 != nullptr or _ps2 != nullptr
		or kafUStr_compareWithASCIIString(_fn, "<stdin>") == 0) {
		tokState->interactive = 1;
	}

	tokState->fn = KAF_NEWREF(_fn);

	ModuleTy result{};
	KafIntT parserFlags = compute_parserFlags(_flags);
	KafParser* p_ = kafParserEngine_parserNew(tokState, _startRule,
		parserFlags, KAF_MINOR_VERSION, _error, _astMem);
	if (p_ == nullptr) goto error;

	result = (ModuleTy)kafParserEngine_runParser(p_);
	kafParserEngine_parserFree(p_);

	if (tokState->interactive and tokState->interactiveSrcStart and result and _interactiveSrc != nullptr) {
		*_interactiveSrc = kafUStr_fromString(tokState->interactiveSrcStart);
		if (!_interactiveSrc or kafASTMem_listAddKafObj(_astMem, *_interactiveSrc) < 0) {
			KAF_XDECREF(_interactiveSrc);
			result = nullptr;
			goto error;
		}
	}
error:
	kafTokenizer_free(tokState);
	return result;
}





ModuleTy _kafParserEngine_runParserFromString(const char* _str, KafIntT _startRule,
	KafObject* _filenameOb, KafCompilerFlags* _flags, KafASTMem* _astMem) { // 976
	KafIntT execInput = _startRule == KAF_FILE_INPUT;

	TokenState* tok{};
	if (_flags != nullptr and _flags->flags & KAFCF_IGNORE_COOKIE) {
		tok = _kafTokenizer_fromUTF8(_str, execInput, 0);
	}
	else {
		tok = _kafTokenizer_fromString(_str, execInput, 0);
	}
	if (tok == nullptr) {
		if (kafErr_occurred()) {
			//_kafParserEngine_raiseTokenizerInitError(_filenameOb);
		}
		return nullptr;
	}
	// This transfers the ownership to the tokenizer
	tok->fn = KAF_NEWREF(_filenameOb);

	// We need to clear up from here on
	ModuleTy result = nullptr;

	KafIntT parserFlags = compute_parserFlags(_flags);
	KafIntT feature_version = _flags and (_flags->flags & KAFCF_ONLY_AST) ?
		_flags->featureVersion : KAF_MINOR_VERSION;
	KafParser* p = kafParserEngine_parserNew(tok, _startRule, parserFlags, feature_version,
		nullptr, _astMem);
	if (p == nullptr) {
		goto error;
	}

	result = (ModuleTy)kafParserEngine_runParser(p);
	kafParserEngine_parserFree(p);

error:
	kafTokenizer_free(tok);
	return result;
}
