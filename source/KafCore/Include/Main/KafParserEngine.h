#pragma once

#include "kaf.h"

#include "KafCore_AST.h"
#include "KafCore_Token.h"
#include "KafCore_Array.h"


// 12
#define KAFPARSE_DONT_IMPLY_DEDENT 0x0002

#define KAFPARSE_IGNORE_COOKIE 0x0010
#define KAFPARSE_BARRY_AS_BDFL 0x0020
#define KAFPARSE_TYPE_COMMENTS 0x0040
#define KAFPARSE_ALLOW_INCOMPLETE_INPUT 0x0100


#define CURRENT_POS (-5) // 25


class Memo { // 27
public:
	int type{};
	void* node{};
	KafIntT mark{};
	Memo* next{};
};

// Token
class KafPToken {  // 34
public:
	KafIntT type{};
	KafObject* bytes{};
	KafIntT level{};
	KafIntT lineNo{}, colOffset{}, endLineNo{}, endColOffset{};
	Memo* memo{};
	KafObject* data{};
};

class KeywordToken { // 43
public:
	const char* str{};
	KafIntT type{};
};

class KafParser { // 58
public:
	class TokenState* tok{};
	KafPToken** tokens{};
	KafIntT mark{};
	KafIntT fill{}, size{};
	KafASTMem* astMem{};
	KeywordToken** keywords{};
	char** softKeyword{};
	KafIntT nKeywordList{};
	KafIntT startRule{};
	KafIntT* errorCode{};
	KafIntT parsingStarted{};
	KafObject* normalize{};
	KafIntT startingLineNo{};
	KafIntT startingColOffset{};
	KafIntT errorIndicator{};
	KafIntT flags{};
	KafIntT featureVersion{};
	KafPToken* knownErrToken{};
	KafIntT level{};
	KafIntT callInvalidRules{};
	//KafIntT debug{};
};

class CompExprPair { // 83
public:
	CmpOp_ cmpOp{};
	ExprTy expr{};
};

class KeyValuePair { // 88
public:
	ExprTy key{};
	ExprTy val{};
};

class NameDefaultPair { // 98
public:
	ArgTy arg{};
	ExprTy value{};
};

class SlashWithDefault { // 103
public:
	ASDLArgSeq* plainNames{};
	ASDLSeq* namesWithDefaults{};
};

class StarEtc { // 108
public:
	ArgTy varArg{};
	ASDLSeq* kwOnlyArgs{};
	ArgTy kwArg{};
};


class AugOperator { // 114
public:
	Operator_ type{};
};

class KeywordOrStar { // 115
public:
	void* element{};
	KafIntT isKeyword{};
};

class ResultTokenWithMetadata { // 120
public:
	void* result{};
	KafObject* metadata{};
};








KafIntT kafParserEngine_insertMemo(KafParser*, KafIntT, KafIntT, void*); // 131
KafIntT kafParserEngine_updateMemo(KafParser*, KafIntT, KafIntT, void*); // 132
KafIntT kafParserEngine_isMemorized(KafParser*, KafIntT, void*);

KafIntT kafParserEngine_lookaheadWithInt(KafIntT, KafPToken* (_func)(KafParser*, KafIntT), KafParser*, KafIntT); // 136
KafIntT kafParserEngine_lookaheadWithString(KafIntT, ExprTy (_func)(KafParser *,
	const char*), KafParser*, const char*); // 137
KafIntT kafParserEngine_lookahead(KafIntT, void* (_func)(KafParser*), KafParser*); // 138

KafPToken* kafParserEngine_expectToken(KafParser*, KafIntT); // 140
KafPToken* kafParserEngine_expectTokenForced(KafParser*, KafIntT, const char*); // 142
ExprTy kafParserEngine_expectSoftKeyword(KafParser*, const char*); // 143
KafPToken* kafParserEngine_getLastNonWhitespaceToken(KafParser*); // 146
ExprTy kafParserEngine_nameToken(KafParser*); // 148
ExprTy kafParserEngine_numberToken(KafParser*); // 149
void* kafParserEngine_stringToken(KafParser*); // 150

KafSizeT _kafParserEngine_byteOffsetToCharacterOffset(KafObject*, KafSizeT); // 152

KafIntT kafParserEngine_fillToken(KafParser*); // 147


enum TargetsType_ { // 156
	Star_Targets,
	Del_Targets,
	For_Targets
};


KafIntT _kafParserEngine_tokenizerError(KafParser*); // 164
void* _kafParserEngine_raiseError(KafParser*, KafObject*, KafIntT, const char*, ...); // 165
void* _kafParserEngine_raiseErrorKnownLocation(KafParser*, KafObject*, KafSizeT,
	KafSizeT, KafSizeT, KafSizeT, const char*, va_list); // 166

void _kafParserEngine_setSyntaxError(KafParser*, KafPToken*); // 170
void kafParserEngineError_stackOverflow(KafParser*); // 171


KAF_LOCAL_INLINE(void*) _raiseError_knownLocation(KafParser* _p, KafObject* _errtype,
	KafSizeT _lineno, KafSizeT _colOffset,
	KafSizeT _endLineno, KafSizeT _endColOffset,
	const char* _errmsg, ...) { // 173
	va_list va;
	va_start(va, _errmsg);
	KafSizeT _col_offset = (_colOffset == CURRENT_POS ? CURRENT_POS : _colOffset + 1);
	KafSizeT _end_col_offset = (_endColOffset == CURRENT_POS ? CURRENT_POS : _endColOffset + 1);
	_kafParserEngine_raiseErrorKnownLocation(_p, _errtype, _lineno, _col_offset, _endLineno, _end_col_offset, _errmsg, va);
	va_end(va);
	return nullptr;
}


#define RAISE_SYNTAX_ERROR(msg, ...) _kafParserEngine_raiseError(_p, _kafExcSyntaxError_, 0, msg, ##__VA_ARGS__) // 186
#define RAISE_INDENTATION_ERROR(msg, ...) _kafParserEngine_raiseError(_p, _kafExcIndentationError_, 0, msg, ##__VA_ARGS__) // 188

#define RAISE_SYNTAX_ERROR_KNOWN_LOCATION(a, msg, ...) \
    _raiseError_knownLocation(_p, _kafExcSyntaxError_, (a)->lineNo, (a)->colOffset, (a)->endLineNo, (a)->endColOffset, msg, ##__VA_ARGS__)
#define RAISE_SYNTAX_ERROR_INVALID_TARGET(_type, _e) _raiseSyntaxError_invalidTarget(_p, _type, _e) // 196




KAF_LOCAL_INLINE(void*) _checkCall_nullAllowed(KafParser* p, void* result) { // 210
	if (result == nullptr and kafErr_occurred()) {
		p->errorIndicator = 1;
	}
	return result;
}

#define CHECK_NULL_ALLOWED(_type, _result) ((_type) _checkCall_nullAllowed(_p, _result)) // 220

ExprTy _kafParserEngine_getInvalidTarget(ExprTy, TargetsType_); // 222
const char* _kafParserEngine_getExprName(ExprTy); // 223
KAF_LOCAL_INLINE(void*) _raiseSyntaxError_invalidTarget(KafParser* _p,
	TargetsType_ _type, ExprTy _e) { // 224
	ExprTy invalid_target = CHECK_NULL_ALLOWED(ExprTy, _kafParserEngine_getInvalidTarget(_e, _type));
	if (invalid_target != nullptr) {
		const char* msg;
		if (_type == TargetsType_::Star_Targets or _type == TargetsType_::For_Targets) {
			msg = "لا يمكن الإسناد لـ %s";
		}
		else {
			msg = "لا يمكن حذف %s";
		}
		return RAISE_SYNTAX_ERROR_KNOWN_LOCATION(
			invalid_target, msg,
			_kafParserEngine_getExprName(invalid_target)
		);
		return RAISE_SYNTAX_ERROR_KNOWN_LOCATION(invalid_target, "خطأ في النسق");
	}
	return nullptr;
}



void* kafParserEngine_dummyName(KafParser*, ...); // 248

#define EXTRA_EXPR(_head, _tail) (_head)->lineNo, (_head)->colOffset, (_tail)->endLineNo, (_tail)->endColOffset, _p->astMem // 254

#define EXTRA startLineNo, startColOffset, endLineNo, endColOffset, _p->astMem // 255
KafObject* kafParserEngine_newTypeComment(KafParser*, const char*); // 256












ArgTy kafParserEngine_addTypeCommentToArg(KafParser*, ArgTy, KafPToken*); // 295
KafObject* kafParserEngine_newIdentifier(KafParser*, const char*); // 296
ASDLSeq* kafParserEngine_singletonSeq(KafParser*, void*); // 297
ASDLSeq* kafParserEngine_seqInsertInFront(KafParser*, void*, ASDLSeq*); // 298
ASDLSeq* kafParserEngine_seqFlatten(KafParser*, ASDLSeq*); // 300
ExprTy kafParserEngine_joinNamesWithDot(KafParser*, ExprTy, ExprTy); // 301
KafIntT kafParserEngine_seqCountDots(ASDLSeq*); // 302
AliasTy kafParserEngine_aliasForStar(KafParser*, KafIntT, KafIntT, KafIntT, KafIntT, KafASTMem*); // 303
ASDLIdentifierSeq* kafParserEngine_mapNamesToIds(KafParser*, ASDLExprSeq*); // 304
CompExprPair* kafParserEngine_compExprPair(KafParser*, CmpOp_, ExprTy); // 305
ASDLIntSeq* kafParserEngine_getCmpOps(KafParser*, ASDLSeq*); // 306
ASDLExprSeq* kafParserEngine_getExprs(KafParser*, ASDLSeq*); // 307
ExprTy kafParserEngine_setExprContext(KafParser*, ExprTy, ExprContext_); // 308
KeyValuePair* kafParserEngine_keyValuePair(KafParser*, ExprTy, ExprTy); // 309
ASDLExprSeq* kafParserEngine_getKeys(KafParser*, ASDLSeq*); // 310
ASDLExprSeq* kafParserEngine_getValues(KafParser*, ASDLSeq*); // 311
NameDefaultPair* kafParserEngine_nameDefaultPair(KafParser*, Arg*, ExprTy, KafPToken*); // 315
SlashWithDefault* kafParserEngine_slashWithDefault(KafParser*, ASDLArgSeq*, ASDLSeq*);
StarEtc* kafParserEngine_starEtc(KafParser*, ArgTy, ASDLSeq*, ArgTy); // 317
ArgumentsTy kafParserEngine_makeArguments(KafParser*, ASDLArgSeq*, SlashWithDefault*, ASDLArgSeq*, ASDLSeq*, StarEtc*); // 318
ArgumentsTy kafParserEngine_emptyArguments(KafParser*); // 320
ExprTy kafParserEngine_formattedValue(KafParser*, ExprTy, KafPToken*,
	ResultTokenWithMetadata*, ResultTokenWithMetadata*, KafPToken*, KafIntT,
	KafIntT, KafIntT, KafIntT, KafASTMem*); // 321
AugOperator* kafParserEngine_augOperator(KafParser*, Operator_); // 323
StmtTy kafParserEngine_functionDefDecorators(KafParser*, ASDLExprSeq*, StmtTy); // 324
StmtTy kafParserEngine_classDefDecorators(KafParser*, ASDLExprSeq*, StmtTy); // 325
KeywordOrStar* kafParserEngine_keywordOrStarred(KafParser*, void*, KafIntT); // 326
ASDLExprSeq* kafParserEngine_seqExtractStarExprs(KafParser*, ASDLSeq*); // 327
ASDLKeywordSeq* kafParserEngine_seqDeleteStarExprs(KafParser*, ASDLSeq*); // 328
ExprTy kafParserEngine_collectCallSeqs(KafParser*, ASDLExprSeq*, ASDLSeq*, KafIntT, KafIntT, KafIntT, KafIntT, KafASTMem*); // 329
ExprTy kafParserEngine_constantFromToken(KafParser*, KafPToken*); // 332
ExprTy kafParserEngine_decodeConstantFromToken(KafParser*, KafPToken*); // 333
ExprTy kafParserEngine_constantFromString(KafParser*, KafPToken*); // 334
ExprTy kafParserEngine_concatenateStrings(KafParser*, ASDLExprSeq*, KafIntT, KafIntT, KafIntT, KafIntT, KafASTMem*); // 335
ASDLSeq* kafParserEngine_joinSequences(KafParser*, ASDLSeq*, ASDLSeq*); // 339
ResultTokenWithMetadata* kafParserEngine_checkFStringConversion(KafParser*, KafPToken*, ExprTy); // 342
ResultTokenWithMetadata* kafParserEngine_setupFullFormatSpec(KafParser*, KafPToken*,
	ASDLExprSeq*, KafIntT, KafIntT, KafIntT, KafIntT, KafASTMem*); // 343

ModuleTy kafParserEngine_makeModule(KafParser* p, ASDLStmtSeq* a); // 345

KafParser* kafParserEngine_parserNew(TokenState*, KafIntT,
	KafIntT, KafIntT, KafIntT*, KafASTMem*); // 352
void kafParserEngine_parserFree(KafParser*); // 353
//void kafParserEngine_parserFree(KafParser*);
//Module* kafParser_astFromFile(FILE*, KafObject*, int, KafASTMem*);

//void* kafParserEngine_runParser(KafParser*);

ModuleTy _kafParserEngine_runParserFromString(const char*, KafIntT, KafObject*,
	KafCompilerFlags*, KafASTMem*); // 358

ExprTy kafParserEngine_joinedStr(KafParser*, KafPToken*, ASDLExprSeq*, KafPToken*); // 362

void* kafParserEngine_parse(KafParser*); // 365
