#include "kaf.h"


#include "KafParserEngine.h"
#include "StringParser.h"
#include "KafCore_State.h"


void* kafParserEngine_dummyName(KafParser* p, ...) { // 8
	return &_kafRuntime_.parser.dummyName;
}

ASDLSeq* kafParserEngine_singletonSeq(KafParser* _p, void* _a) { // 15
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(1, _p->astMem);
	if (!seq) return nullptr;
	ASDL_SEQ_SETUNTYPED(seq, 0, _a);
	return seq;
}

ASDLSeq* kafParserEngine_seqInsertInFront(KafParser* _p,
	void* _a, ASDLSeq* _seq) { // 28

	if (!_seq) {
		return kafParserEngine_singletonSeq(_p, _a);
	}

	ASDLSeq* newSeq = (ASDLSeq*)kafNew_genericSeq(ASDL_SEQ_LEN(_seq) + 1, _p->astMem);
	if (!newSeq) return nullptr;

	ASDL_SEQ_SETUNTYPED(newSeq, 0, _a);
	for (KafUSizeT i = 1, l = ASDL_SEQ_LEN(newSeq); i < l; i++) {
		ASDL_SEQ_SETUNTYPED(newSeq, i, ASDL_SEQ_GETUNTYPED(_seq, i - 1));
	}

	return newSeq;
}

static KafSizeT getFlattenedSeq_size(ASDLSeq* _seqs) { // 69
	KafSizeT size = 0;
	for (KafSizeT i = 0, l = ASDL_SEQ_LEN(_seqs); i < l; i++) {
		ASDLSeq* innerSeq = (ASDLSeq*)ASDL_SEQ_GETUNTYPED(_seqs, i);
		size += ASDL_SEQ_LEN(innerSeq);
	}
	return size;
}

ASDLSeq* kafParserEngine_seqFlatten(KafParser* _p, ASDLSeq* _seqs) { // 81
	KafSizeT flatSeqSize = getFlattenedSeq_size(_seqs);

	ASDLSeq* flattenedSeq = (ASDLSeq*)kafNew_genericSeq(flatSeqSize, _p->astMem);
	if (!flattenedSeq) return nullptr;

	KafIntT flatSeqIndex = 0;
	for (KafSizeT i = 0, l = ASDL_SEQ_LEN(_seqs); i < l; i++) {
		ASDLSeq* innerSeq = (ASDLSeq*)ASDL_SEQ_GETUNTYPED(_seqs, i);
		for (KafSizeT j = 0, li = ASDL_SEQ_LEN(innerSeq); j < li; j++) {
			ASDL_SEQ_SETUNTYPED(flattenedSeq, flatSeqIndex++, ASDL_SEQ_GETUNTYPED(innerSeq, j));
		}
	}

	return flattenedSeq;
}

// Creates a new name like first_name.second_name
ExprTy kafParserEngine_joinNamesWithDot(KafParser* _p,
	ExprTy _firstName, ExprTy _secondName) { // 118
	KafObject* str_ = kafUStr_fromFormat("%U.%U", _firstName->V.name.name, _secondName->V.name.name);
	if (!str_) return nullptr;

	KafInterpreter* interp = _kafInterpreter_get();
	_kafUStr_internImmortal(interp, &str_);
	if (kafASTMem_listAddKafObj(_p->astMem, str_) < 0) {
		KAF_DECREF(str_);
		return nullptr;
	}

	return kafAST_name(str_, ExprContext_::Load, EXTRA_EXPR(_firstName, _secondName));
}

KafIntT kafParserEngine_seqCountDots(ASDLSeq* _seq) { // 138
	KafIntT numberOfDots = 0;
	for (KafSizeT i = 0, l = ASDL_SEQ_LEN(_seq); i < l; i++) {
		KafPToken* currentExpr = (KafPToken*)ASDL_SEQ_GETUNTYPED(_seq, i);
		switch (currentExpr->type) {
		case ELLIPSIS:
			numberOfDots += 3;
			break;
		case DOT:
			numberOfDots += 1;
			break;
		default:
			KAF_UNREACHABLE();
		}
	}

	return numberOfDots;
}

AliasTy kafParserEngine_aliasForStar(KafParser* _p,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 160

	KafObject* str_ = kafUStr_internFromString("*");
	if (!str_) return nullptr;

	if (kafASTMem_listAddKafObj(_p->astMem, str_) < 0) {
		KAF_DECREF(str_);
		return nullptr;
	}
	return kafAST_alias(str_, nullptr, _lineNo, _colOffset, _endLineNo, _endColOffset, _astMem);
}

ASDLIdentifierSeq* kafParserEngine_mapNamesToIds(KafParser* _p,
	ASDLExprSeq* _seq) { // 175

	KafUSizeT len_ = ASDL_SEQ_LEN(_seq);
	ASDLIdentifierSeq* newSeq = kafNew_identifierSeq(len_, _p->astMem);
	if (!newSeq) return nullptr;

	for (KafUSizeT i = 0; i < len_; i++) {
		ExprTy a_ = ASDL_SEQ_GET(_seq, i);
		ASDL_SEQ_SET(newSeq, i, a_->V.name.name);
	}

	return newSeq;
}

CompExprPair* kafParserEngine_compExprPair(KafParser* _p, CmpOp_ _cmpOp, ExprTy _expr) { // 193

	CompExprPair* a_ = (CompExprPair*)kafASTMem_malloc(_p->astMem, sizeof(CompExprPair));
	if (!a_) return nullptr;

	a_->cmpOp = _cmpOp;
	a_->expr = _expr;

	return a_;
}

ASDLIntSeq* kafParserEngine_getCmpOps(KafParser* _p, ASDLSeq* _seq) { // 206
	KafSizeT len_ = ASDL_SEQ_LEN(_seq);

	ASDLIntSeq* newSeq = kafNew_intSeq(len_, _p->astMem);
	if (!newSeq) return nullptr;

	for (KafSizeT i = 0; i < len_; i++) {
		CompExprPair* pair = (CompExprPair*)ASDL_SEQ_GETUNTYPED(_seq, i);
		ASDL_SEQ_SET(newSeq, i, pair->cmpOp);
	}

	return newSeq;
}

ASDLExprSeq* kafParserEngine_getExprs(KafParser* _p, ASDLSeq* _seq) { // 223
	KafSizeT len_ = ASDL_SEQ_LEN(_seq);

	ASDLExprSeq* newSeq = kafNew_exprSeq(len_, _p->astMem);
	if (!newSeq) return nullptr;

	for (KafSizeT i = 0; i < len_; i++) {
		CompExprPair* pair_ = (CompExprPair*)ASDL_SEQ_GETUNTYPED(_seq, i);
		ASDL_SEQ_SET(newSeq, i, pair_->expr);
	}

	return newSeq;
}

static ASDLExprSeq* setContext_seq(KafParser* _p, ASDLExprSeq* _seq, ExprContext_ _ctx) { // 241
	KafSizeT len = ASDL_SEQ_LEN(_seq);
	if (len == 0) return nullptr;

	ASDLExprSeq* newSeq = kafNew_exprSeq(len, _p->astMem);
	if (!newSeq) return nullptr;

	for (KafSizeT i = 0; i < len; i++) {
		ExprTy e = ASDL_SEQ_GET(_seq, i);
		ASDL_SEQ_SET(newSeq, i, kafParserEngine_setExprContext(_p, e, _ctx));
	}
	return newSeq;
}

static ExprTy setContext_name(KafParser* _p, ExprTy _expr, ExprContext_ _ctx) { // 260
	return kafAST_name(_expr->V.name.name, _ctx, EXTRA_EXPR(_expr, _expr));
}

static ExprTy setContext_tuple(KafParser* _p, ExprTy _expr, ExprContext_ _ctx) { // 266
	return kafAST_tuple(setContext_seq(_p, _expr->V.tuple.elts, _ctx), _ctx, EXTRA_EXPR(_expr, _expr));
}

static ExprTy setContext_list(KafParser* _p, ExprTy _expr, ExprContext_ _ctx) {
	return kafAST_list(setContext_seq(_p, _expr->V.list.elts, _ctx), _ctx, EXTRA_EXPR(_expr, _expr));
}

static ExprTy setContext_subScript(KafParser* _p, ExprTy _expr, ExprContext_ _ctx) { // 284
	return kafAST_subScript(_expr->V.subScript.val, _expr->V.subScript.slice, _ctx, EXTRA_EXPR(_expr, _expr));
}

static ExprTy setContext_attribute(KafParser* _p, ExprTy _expr, ExprContext_ _ctx) {
	return kafAST_attribute(_expr->V.attribute.val, _expr->V.attribute.attr, _ctx, EXTRA_EXPR(_expr, _expr));
}

static ExprTy setContext_star(KafParser* _p, ExprTy _expr, ExprContext_ _ctx) { // 298
	return kafAST_star(kafParserEngine_setExprContext(_p, _expr->V.star.val, _ctx), _ctx, EXTRA_EXPR(_expr, _expr));
}

ExprTy kafParserEngine_setExprContext(KafParser* _p, ExprTy _expr, ExprContext_ _ctx) { // 306
	ExprTy new_{};
	switch (_expr->type) {
		case NameK:
			new_ = setContext_name(_p, _expr, _ctx);
			break;
		case TupleK:
			new_ = setContext_tuple(_p, _expr, _ctx);
			break;
		case ListK:
			new_ = setContext_list(_p, _expr, _ctx);
			break;
		case SubScriptK:
			new_ = setContext_subScript(_p, _expr, _ctx);
			break;
		case AttributeK:
			new_ = setContext_attribute(_p, _expr, _ctx);
			break;
		case StarK:
			new_ = setContext_star(_p, _expr, _ctx);
			break;
		default:
			new_ = _expr;
	}

	return new_;
}

KeyValuePair* kafParserEngine_keyValuePair(KafParser* _p, ExprTy _key, ExprTy _val) { // 338

	KeyValuePair* a_ = (KeyValuePair*)kafASTMem_malloc(_p->astMem, sizeof(KeyValuePair));
	if (!a_) return nullptr;

	a_->key = _key;
	a_->val = _val;

	return a_;
}

ASDLExprSeq* kafParserEngine_getKeys(KafParser* _p, ASDLSeq* _seq) { // 351

	KafUSizeT len = ASDL_SEQ_LEN(_seq);
	ASDLExprSeq* newSeq = kafNew_exprSeq(len, _p->astMem);
	if (!newSeq) return nullptr;

	for (KafUSizeT i = 0; i < len; i++) {
		KeyValuePair* pair_ = (KeyValuePair*)ASDL_SEQ_GETUNTYPED(_seq, i);
		ASDL_SEQ_SET(newSeq, i, pair_->key);
	}

	return newSeq;
}

ASDLExprSeq* kafParserEngine_getValues(KafParser* _p, ASDLSeq* _seq) { // 367

	KafUSizeT len_ = ASDL_SEQ_LEN(_seq);
	ASDLExprSeq* newSeq = kafNew_exprSeq(len_, _p->astMem);
	if (!newSeq) return nullptr;

	for (KafUSizeT i = 0; i < len_; i++) {
		KeyValuePair* pair_ = (KeyValuePair*)ASDL_SEQ_GETUNTYPED(_seq, i);
		ASDL_SEQ_SET(newSeq, i, pair_->val);
	}

	return newSeq;
}

NameDefaultPair* kafParserEngine_nameDefaultPair(KafParser* _p,
	ArgTy _arg, ExprTy _value, KafPToken* _tc) { // 428

	NameDefaultPair* a_ = (NameDefaultPair*)kafASTMem_malloc(_p->astMem, sizeof(NameDefaultPair));
	if (!a_) return nullptr;

	a_->arg = kafParserEngine_addTypeCommentToArg(_p, _arg, _tc);
	a_->value = _value;

	return a_;
}

SlashWithDefault* kafParserEngine_slashWithDefault(KafParser* _p,
	ASDLArgSeq* _plainNames, ASDLSeq* _namesWithDefaults) { // 441
	SlashWithDefault *a = (SlashWithDefault*)kafASTMem_malloc(_p->astMem, sizeof(SlashWithDefault));
	if (!a) {
		return nullptr;
	}
	a->plainNames = _plainNames;
	a->namesWithDefaults = _namesWithDefaults;
	return a;
}

StarEtc* kafParserEngine_starEtc(KafParser* _p, ArgTy _varArg,
	ASDLSeq* _kwOnlyArgs, ArgTy _kwArg) { // 454
	StarEtc* a_ = (StarEtc*)kafASTMem_malloc(_p->astMem, sizeof(StarEtc));
	if (!a_) return nullptr;

	a_->varArg = _varArg;
	a_->kwOnlyArgs = _kwOnlyArgs;
	a_->kwArg = _kwArg;

	return a_;
}

ASDLSeq* kafParserEngine_joinSequences(KafParser* _p, ASDLSeq* _a, ASDLSeq* _b) { // 467
	KafSizeT firstLen = ASDL_SEQ_LEN(_a);
	KafSizeT secondLen = ASDL_SEQ_LEN(_b);
	ASDLSeq* newSeq = (ASDLSeq*)kafNew_genericSeq(firstLen + secondLen, _p->astMem);
	if (!newSeq) return nullptr;

	KafIntT k_ = 0;
	for (KafSizeT i = 0; i < firstLen; i++) {
		ASDL_SEQ_SETUNTYPED(newSeq, k_++, ASDL_SEQ_GETUNTYPED(_a, i));
	}
	for (KafSizeT i = 0; i < secondLen; i++) {
		ASDL_SEQ_SETUNTYPED(newSeq, k_++, ASDL_SEQ_GETUNTYPED(_b, i));
	}

	return newSeq;
}

static ASDLArgSeq* get_names(KafParser* _p, ASDLSeq* _namesWithDefaults) { // 488
	KafSizeT len_ = ASDL_SEQ_LEN(_namesWithDefaults);
	ASDLArgSeq* seq_ = kafNew_argSeq(len_, _p->astMem);
	if (!seq_) return nullptr;

	for (KafSizeT i = 0; i < len_; i++) {
		NameDefaultPair* pair = (NameDefaultPair*)ASDL_SEQ_GETUNTYPED(_namesWithDefaults, i);
		ASDL_SEQ_SET(seq_, i, pair->arg);
	}
	return seq_;
}

static ASDLExprSeq* get_defaults(KafParser* _p, ASDLSeq* _namesWithDefaults) { // 503

	KafSizeT len_ = ASDL_SEQ_LEN(_namesWithDefaults);
	ASDLExprSeq* seq_ = kafNew_exprSeq(len_, _p->astMem);
	if (!seq_) return nullptr;

	for (KafSizeT i = 0; i < len_; i++) {
		NameDefaultPair* pair_ = (NameDefaultPair*)ASDL_SEQ_GETUNTYPED(_namesWithDefaults, i);
		ASDL_SEQ_SET(seq_, i, pair_->value);
	}

	return seq_;
}

static KafIntT make_posOnlyArgs(KafParser* _p, ASDLArgSeq* _slashWithoutDefault,
	SlashWithDefault* _slashWithDefault, ASDLArgSeq** _posOnlyArgs) { // 518

	if (_slashWithoutDefault != nullptr) {
		*_posOnlyArgs = _slashWithoutDefault;
	}
	else if (_slashWithDefault != nullptr) {
		ASDLArgSeq* slashWithDefaultNames =
			get_names(_p, _slashWithDefault->namesWithDefaults);
		if (!slashWithDefaultNames) {
			return -1;
		}
		*_posOnlyArgs = (ASDLArgSeq*)kafParserEngine_joinSequences(_p,
			(ASDLSeq*)_slashWithDefault->plainNames,
			(ASDLSeq*)slashWithDefaultNames);
	}
	else
	{
		*_posOnlyArgs = kafNew_argSeq(0, _p->astMem);
	}

	return *_posOnlyArgs == nullptr ? -1 : 0;
}

static KafIntT make_posArgs(KafParser* _p, ASDLArgSeq* _plainNames,
	ASDLSeq* _namesWithDefault, ASDLArgSeq** _posArgs) { // 543

	if (_namesWithDefault != nullptr) {
		if (_plainNames != nullptr) {
			ASDLArgSeq* namesWithDefaultNames = get_names(_p, _namesWithDefault);
			if (!namesWithDefaultNames) return -1;
			*_posArgs = (ASDLArgSeq*)kafParserEngine_joinSequences(_p, (ASDLSeq*)_plainNames, (ASDLSeq*)namesWithDefaultNames);

		}
		else {
			*_posArgs = get_names(_p, _namesWithDefault);
		}
	}
	else {
		if (_plainNames != nullptr) {
			*_posArgs = _plainNames;
		}
		else {
			*_posArgs = kafNew_argSeq(0, _p->astMem);
		}
	}
	return *_posArgs == nullptr ? -1 : 0;
}

static KafIntT make_posDefaults(KafParser* _p, SlashWithDefault* _slashWithDefault,
	ASDLSeq* _namesWithDefault, ASDLExprSeq** _posDefaults) {

	if (_slashWithDefault != nullptr and _namesWithDefault != nullptr) {
		ASDLExprSeq* slashWithDefaultValues = get_defaults(_p, _slashWithDefault->namesWithDefaults);
		if (!slashWithDefaultValues) return -1;

		ASDLExprSeq* namesWithDefaultValues = get_defaults(_p, _namesWithDefault);
		if (!namesWithDefaultValues) return -1;

		*_posDefaults = (ASDLExprSeq*)kafParserEngine_joinSequences(_p,
			(ASDLSeq*)slashWithDefaultValues, (ASDLSeq*)namesWithDefaultValues);
	}
	else if (_slashWithDefault == nullptr and _namesWithDefault != nullptr) {
		*_posDefaults = get_defaults(_p, _namesWithDefault);
	}
	else if (_slashWithDefault != nullptr and _namesWithDefault == nullptr) {
		*_posDefaults = get_defaults(_p, _slashWithDefault->namesWithDefaults);
	}
	else {
		*_posDefaults = kafNew_exprSeq(0, _p->astMem);
	}
	return *_posDefaults == nullptr ? -1 : 0;
}

static KafIntT make_kwArgs(KafParser* _p, StarEtc* _starEtc,
	ASDLArgSeq** _kwOnlyArgs, ASDLExprSeq** _kwDefaults) { // 608
	if (_starEtc != nullptr and _starEtc->kwOnlyArgs != nullptr) {
		*_kwOnlyArgs = get_names(_p, _starEtc->kwOnlyArgs);
	}
	else {
		*_kwOnlyArgs = kafNew_argSeq(0, _p->astMem);
	}

	if (*_kwOnlyArgs == nullptr) return -1;

	if (_starEtc != nullptr and _starEtc->kwOnlyArgs != nullptr) {
		*_kwDefaults = get_defaults(_p, _starEtc->kwOnlyArgs);
	}
	else {
		*_kwDefaults = kafNew_exprSeq(0, _p->astMem);
	}

	if (*_kwDefaults == nullptr) return -1;

	return 0;
}

// Constructs an arguments_ty object out of all the parsed constructs in the parameters rule
ArgumentsTy kafParserEngine_makeArguments(KafParser* _p,
	ASDLArgSeq* _slashWithoutDefault, SlashWithDefault* _slashWithDefault,
	ASDLArgSeq* _plainNames, ASDLSeq* _namesWithDefault, StarEtc* _starEtc) { // 638

	ASDLArgSeq* posOnlyArgs{};
	if (make_posOnlyArgs(_p, _slashWithoutDefault, _slashWithDefault, &posOnlyArgs) == -1) return nullptr;

	ASDLArgSeq* posArgs{};
	if (make_posArgs(_p, _plainNames, _namesWithDefault, &posArgs) == -1) return nullptr;

	ASDLExprSeq* posDefaults{};
	if (make_posDefaults(_p, _slashWithDefault, _namesWithDefault, &posDefaults) == -1) return nullptr;

	ArgTy varArg{};
	if (_starEtc != nullptr and _starEtc->varArg != nullptr) {
		varArg = _starEtc->varArg;
	}

	ASDLArgSeq* kwOnlyArgs{};
	ASDLExprSeq* kwDefaults{};
	if (make_kwArgs(_p, _starEtc, &kwOnlyArgs, &kwDefaults) == -1) {
		return nullptr;
	}

	ArgTy kwArg{};
	if (_starEtc != nullptr and _starEtc->kwArg != nullptr) {
		kwArg = _starEtc->kwArg;
	}

	return kafAST_arguments(posOnlyArgs, posArgs, varArg, kwOnlyArgs, kwDefaults, kwArg, posDefaults, _p->astMem);
}

ArgumentsTy kafParserEngine_emptyArguments(KafParser* _p) { // 681

	ASDLArgSeq* posOnlyArgs = kafNew_argSeq(0, _p->astMem);
	if (!posOnlyArgs) return nullptr;

	ASDLArgSeq* posArgs = kafNew_argSeq(0, _p->astMem);
	if (!posArgs) return nullptr;

	ASDLExprSeq* posDefaults = kafNew_exprSeq(0, _p->astMem);
	if (!posDefaults) return nullptr;

	ASDLArgSeq* kwOnlyArgs = kafNew_argSeq(0, _p->astMem);
	if (!kwOnlyArgs) return nullptr;

	ASDLExprSeq* kwDefaults = kafNew_exprSeq(0, _p->astMem);
	if (!kwDefaults) return nullptr;


	return kafAST_arguments(posOnlyArgs, posArgs, nullptr, kwOnlyArgs,
		kwDefaults, nullptr, posDefaults, _p->astMem);
}

AugOperator* kafParserEngine_augOperator(KafParser* _p, Operator_ _type) { // 710

	AugOperator* a_ = (AugOperator*)kafASTMem_malloc(_p->astMem, sizeof(AugOperator));
	if (!a_) return nullptr;

	a_->type = _type;
	return a_;
}

static KafIntT seqNumber_ofStarExprs(ASDLSeq* _seq) { // 777
	KafIntT n_ = 0;
	for (KafSizeT i = 0, l = ASDL_SEQ_LEN(_seq); i < l; i++) {
		KeywordOrStar* k_ = (KeywordOrStar*)ASDL_SEQ_GETUNTYPED(_seq, i);
		if (!k_->isKeyword) {
			n_++;
		}
	}
	return n_;
}


StmtTy kafParserEngine_functionDefDecorators(KafParser* _p,
	ASDLExprSeq* _decorators, StmtTy _functionDef) { // 722
	if (_functionDef->type == AsyncFunctionDefK) {
		return kafAST_asyncFunctionDef(
			_functionDef->V.asyncFunctionDef.name,
			_functionDef->V.asyncFunctionDef.args,
			_functionDef->V.asyncFunctionDef.body, _decorators,
			_functionDef->V.asyncFunctionDef.returns,
			//_functionDef->V.asyncFunctionDef.typeComment,
			//_functionDef->V.asyncFunctionDef.typeParams,
			_functionDef->lineNo, _functionDef->colOffset,
			_functionDef->endLineNo, _functionDef->endColOffset, _p->astMem);
	}
	
	return kafAST_functionDef(
		_functionDef->V.functionDef.name,
		_functionDef->V.functionDef.args,
		_functionDef->V.functionDef.body, _decorators,
		_functionDef->V.functionDef.returns,
		//_functionDef->V.functionDef.typeComment,
		//_functionDef->V.functionDef.typeParams,
		_functionDef->lineNo, _functionDef->colOffset,
		_functionDef->endLineNo, _functionDef->endColOffset, _p->astMem);
}

StmtTy kafParserEngine_classDefDecorators(KafParser* _p,
	ASDLExprSeq* _decorators, StmtTy _classDef) { // 750
	return kafAST_classDef(
		_classDef->V.classDef.name,
		_classDef->V.classDef.bases, _classDef->V.classDef.keywords,
		_classDef->V.classDef.body, _decorators,
		//_classDef->V.classDef.typeParams,
		_classDef->lineNo, _classDef->colOffset, _classDef->endLineNo,
		_classDef->endColOffset, _p->astMem);
}


KeywordOrStar* kafParserEngine_keywordOrStarred(KafParser* _p,
	void* _element, KafIntT _isKeyword) { // 764

	KeywordOrStar* a_ = (KeywordOrStar*)kafASTMem_malloc(_p->astMem, sizeof(KeywordOrStar));
	if (!a_) return nullptr;

	a_->element = _element;
	a_->isKeyword = _isKeyword;

	return a_;
}

ASDLExprSeq* kafParserEngine_seqExtractStarExprs(KafParser* _p, ASDLSeq* _kwArgs) { // 791
	KafIntT newLen = seqNumber_ofStarExprs(_kwArgs);
	if (newLen == 0) return nullptr;

	ASDLExprSeq* newSeq = kafNew_exprSeq(newLen, _p->astMem);
	if (!newSeq) return nullptr;

	KafIntT index = 0;
	for (KafSizeT i = 0, len = ASDL_SEQ_LEN(_kwArgs); i < len; i++) {
		KeywordOrStar* k_ = (KeywordOrStar*)ASDL_SEQ_GETUNTYPED(_kwArgs, i);
		if (!k_->isKeyword) {
			ASDL_SEQ_SET(newSeq, index++, (ExprTy)k_->element);
		}
	}

	return newSeq;
}

ASDLKeywordSeq* kafParserEngine_seqDeleteStarExprs(KafParser* _p, ASDLSeq* _kwArgs) { // 814

	KafSizeT len = ASDL_SEQ_LEN(_kwArgs);
	KafSizeT newLen = len - seqNumber_ofStarExprs(_kwArgs);
	if (newLen == 0) return nullptr;

	ASDLKeywordSeq* newSeq = kafNew_keywordSeq(newLen, _p->astMem);
	if (!newSeq) return nullptr;

	KafIntT index_ = 0;
	for (KafSizeT i = 0; i < len; i++) {
		KeywordOrStar* k_ = (KeywordOrStar*)ASDL_SEQ_GETUNTYPED(_kwArgs, i);
		if (k_->isKeyword) {
			ASDL_SEQ_SET(newSeq, index_++, (Keyword*)k_->element);
		}
	}

	return newSeq;
}


ModuleTy kafParserEngine_makeModule(KafParser* _p, ASDLStmtSeq* _a) { // 857
	//ASDLTypeIgnoreSeq* typeIgnores = nullptr;
	//KafSizeT num = _p->typeIgnoreComments.numItems;
	//if (num > 0) {
	//	typeIgnores = kafASDL_typeIgnoreSeqNew(num, _p->astMem);
	//	if (typeIgnores == nullptr) {
	//		return nullptr;
	//	}
	//	for (KafSizeT i = 0; i < num; i++) {
	//		KafObject* tag = kafParserEngine_newTypeComment(_p, _p->typeIgnoreComments.items[i].comment);
	//		if (tag == nullptr) {
	//			return nullptr;
	//		}
	//		TypeIgnoreTy ti = kafAST_typeIgnore(_p->typeIgnoreComments.items[i].lineno,
	//			tag, _p->astMem);
	//		if (ti == nullptr) {
	//			return nullptr;
	//		}
	//		ASDL_SEQ_SET(typeIgnores, i, ti);
	//	}
	//}
	return kafAST_module(_a, /*typeIgnores,*/ _p->astMem);
}


KafObject* kafParserEngine_newTypeComment(KafParser* _p, const char* _s) { // 883
	KafObject* res = kafUStr_decodeUTF8(_s, strlen(_s), nullptr);
	if (res == nullptr) {
		return nullptr;
	}
	if (kafASTMem_listAddKafObj(_p->astMem, res) < 0) {
		KAF_DECREF(res);
		return nullptr;
	}
	return res;
}

ArgTy kafParserEngine_addTypeCommentToArg(KafParser* _p, ArgTy _a,
	KafPToken* _tc) { // 897
	if (_tc == nullptr) {
		return _a;
	}
	const char *bytes = kafBytes_asString(_tc->bytes);
	if (bytes == nullptr) {
		return nullptr;
	}
	KafObject* tco = kafParserEngine_newTypeComment(_p, bytes);
	if (tco == nullptr) {
		return nullptr;
	}
	return kafAST_arg(_a->arg, _a->annotation, tco,
		_a->lineNo, _a->colOffset, _a->endLineNo, _a->endColOffset,
		_p->astMem);
}


static ResultTokenWithMetadata* resultToken_withMetadata(KafParser* _p,
	void* _result, KafObject* _metadata) { // 948

	ResultTokenWithMetadata* res = (ResultTokenWithMetadata*)kafASTMem_malloc(_p->astMem, sizeof(ResultTokenWithMetadata));
	if (res == nullptr) return nullptr;

	res->metadata = _metadata;
	res->result = _result;
	return res;
}

ResultTokenWithMetadata* kafParserEngine_checkFStringConversion(KafParser* _p,
	KafPToken* _convTok, ExprTy _conv) { // 960

	if (_convTok->lineNo != _conv->lineNo or _convTok->endColOffset != _conv->colOffset) {
		//return RAISE_SYNTAX_ERROR_KNOWN_RANGE(
		//	_convTok, _conv,
		//	"f-string: conversion type must come right after the exclamanation mark"
		//);
		return nullptr; // temp
	}

	return resultToken_withMetadata(_p, _conv, _convTok->data);
}

ResultTokenWithMetadata* kafParserEngine_setupFullFormatSpec(KafParser* _p,
	KafPToken* _lit, ASDLExprSeq* _spec, KafIntT _lineNo, KafIntT _colOffset,
	KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) { // 974

	if (!_spec) return nullptr;

	KafSizeT nItems = ASDL_SEQ_LEN(_spec);
	KafSizeT nonEmptyCount = 0;
	for (KafSizeT i = 0; i < nItems; i++) {
		ExprTy item = ASDL_SEQ_GET(_spec, i);
		nonEmptyCount += !(item->type == ExprK_::ConstantK and
			KAFUSTR_CHECKEXACT(item->V.constant.val) and
			KAFUSTR_GET_LENGTH(item->V.constant.val) == 0);
	}
	if (nonEmptyCount != nItems) {
		ASDLExprSeq* resizedSpec =
			kafNew_exprSeq(nonEmptyCount, _p->astMem);
		if (resizedSpec == nullptr) {
			return nullptr;
		}
		KafSizeT j = 0;
		for (KafSizeT i = 0; i < nItems; i++) {
			ExprTy item = ASDL_SEQ_GET(_spec, i);
			if (item->type == ExprK_::ConstantK and
				KAFUSTR_CHECKEXACT(item->V.constant.val) and
				KAFUSTR_GET_LENGTH(item->V.constant.val) == 0) {
				continue;
			}
			ASDL_SEQ_SET(resizedSpec, j++, item);
		}
		_spec = resizedSpec;
	}
	ExprTy res{};
	KafSizeT n = ASDL_SEQ_LEN(_spec);
	if (n == 0 or (n == 1 and ASDL_SEQ_GET(_spec, 0)->type == ExprK_::ConstantK)) {
		res = kafAST_joinedStr(_spec, _lineNo, _colOffset, _endLineNo, _endColOffset, _p->astMem);
	}
	else {
		res = kafParserEngine_concatenateStrings(_p, _spec,
			_lineNo, _colOffset, _endLineNo,
			_endColOffset, _astMem);
	}
	if (!res) return nullptr;

	return resultToken_withMetadata(_p, res, _lit->data);
}

const char* _kafParserEngine_getExprName(ExprTy _e) { // 1028
	switch (_e->type) {
	case AttributeK:
		return "صفة";
	case SubScriptK:
		return "نص فرعي";
	case StarK:
		return "نجمي";
	case NameK:
		return "اسم";
	case ListK:
		return "مصفوفة";
	case TupleK:
		return "مترابطة";
	case LambdaK:
		return "خطية";
	case CallK:
		return "استدعاء دالة";
	case BoolOpK:
	case BinOpK:
	case UnaryOpK:
		return "تعبير";
	case GeneratorExprK:
		return "تعبير توليدي";
	case YieldK:
	case YieldFromK:
		return "تعبير انتج";
	case AwaitK:
		return "تعبير انتظر";
	case ListCompK:
		return "مصفوفة ضمنية";
	case SetCompK:
		return "مميزة ضمنية";
	case DictCompK:
		return "فهرس ضمني";
	case DictK:
		return "فهرس";
	case SetK:
		return "عرض مميزة";
	case JoinStrK:
	case FormattedValK:
		return "تعبير نص منسق";
	case ConstantK: {
		KafObject* value = _e->V.constant.val;
		if (value == KAF_NONE) {
			return "عدم";
		}
		if (value == KAF_FALSE) {
			return "خطأ";
		}
		if (value == KAF_TRUE) {
			return "صح";
		}
		if (value == KAF_ELLIPSIS) {
			return "ellipsis";
		}
		return "حرف";
	}
	case CompareK:
		return "مقارنة";
	case IfExprK:
		return "تعبير شرطي";
	case NamedExprK:
		return "تعبير اسمي";
	default:
		kafErr_format(_kafExcSystemError_,
			"تعبير غير متوقع في الإسناد %d (السطر %d)",
			_e->type, _e->lineNo);
		return nullptr;
	}
}

ExprTy kafParserEngine_collectCallSeqs(KafParser* _p, ASDLExprSeq* _a, ASDLSeq* _b,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 1111

	KafSizeT argsLen = ASDL_SEQ_LEN(_a);
	KafSizeT totalLen = argsLen;

	if (_b == nullptr) {
		return kafAST_call((ExprTy)kafParserEngine_dummyName(_p), _a, nullptr,
			_lineNo, _colOffset, _endLineNo, _endColOffset, _astMem);
	}

	ASDLExprSeq* stars = kafParserEngine_seqExtractStarExprs(_p, _b);
	ASDLKeywordSeq* keywords = kafParserEngine_seqDeleteStarExprs(_p, _b);

	if (stars) totalLen += ASDL_SEQ_LEN(stars);

	ASDLExprSeq* args = kafNew_exprSeq(totalLen, _astMem);
	if (args == nullptr) {
		return nullptr;
	}

	KafSizeT i = 0;
	for (i = 0; i < argsLen; i++) {
		ASDL_SEQ_SET(args, i, ASDL_SEQ_GET(_a, i));
	}
	for (; i < totalLen; i++) {
		ASDL_SEQ_SET(args, i, ASDL_SEQ_GET(stars, i - argsLen));
	}

	return kafAST_call((ExprTy)kafParserEngine_dummyName(_p), args, keywords,
		_lineNo, _colOffset, _endLineNo, _endColOffset, _astMem);
}

ExprTy _kafParserEngine_getInvalidTarget(ExprTy e, TargetsType_ targets_type) { // 1146
	if (e == nullptr) {
		return nullptr;
	}

#define VISIT_CONTAINER(CONTAINER, TYPE) do { \
        KafSizeT len = ASDL_SEQ_LEN((CONTAINER)->V.TYPE.elts);\
        for (KafSizeT i = 0; i < len; i++) {\
            ExprTy other = ASDL_SEQ_GET((CONTAINER)->V.TYPE.elts, i);\
            ExprTy child = _kafParserEngine_getInvalidTarget(other, targets_type);\
            if (child != nullptr) {\
                return child;\
            }\
        }\
    } while (0)

	switch (e->type) {
	case ListK:
		VISIT_CONTAINER(e, list);
		return nullptr;
	case TupleK:
		VISIT_CONTAINER(e, tuple);
		return nullptr;
	case StarK:
		if (targets_type == TargetsType_::Del_Targets) {
			return e;
		}
		return _kafParserEngine_getInvalidTarget(e->V.star.val, targets_type);
	case CompareK:
		if (targets_type == TargetsType_::For_Targets) {
			CmpOp_ cmpop = (CmpOp_)ASDL_SEQ_GET(e->V.compare.ops, 0);
			if (cmpop == In) {
				return _kafParserEngine_getInvalidTarget(e->V.compare.left, targets_type);
			}
			return nullptr;
		}
		return e;
	case NameK:
	case SubScriptK:
	case AttributeK:
		return nullptr;
	default:
		return e;
	}
}

static ExprTy kafParserEngine_decodeFStringPart(KafParser* _p, KafIntT _isRaw,
	ExprTy _const, KafPToken* _token) { // 1248

	const char* bStr = kafUStr_asUTF8(_const->V.constant.val);
	if (bStr == nullptr) return nullptr;

	KafUSizeT len{};
	if (strcmp(bStr, "{{") == 0 or strcmp(bStr, "}}") == 0) {
		len = 1;
	}
	else {
		len = strlen(bStr);
	}

	_isRaw = _isRaw or strchr(bStr, L'\\') == nullptr;
	KafObject* str = kafParserEngine_decodeString(_p, _isRaw, bStr, len, _token);
	if (str == nullptr) {
		//kafParserEngine_raiseDecodeError(_p);
		return nullptr;
	}
	if (kafASTMem_listAddKafObj(_p->astMem, str) < 0) {
		KAF_DECREF(str);
		return nullptr;
	}
	return kafAST_constant(str, nullptr, _const->lineNo, _const->colOffset,
		_const->endLineNo, _const->endColOffset, _p->astMem);
}

static ASDLExprSeq* unpackTopLevel_joinedStrs(KafParser* _p, ASDLExprSeq* _rawExpr) { // 1279
	/* The parser might put multiple f-string values into an individual
	 * JoinedStr node at the top level due to stuff like f-string debugging
	 * expressions. This function flattens those and promotes them to the
	 * upper level. Only simplifies AST, but the compiler already takes care
	 * of the regular output, so this is not necessary if you are not going
	 * to expose the output AST to Kaf level. */

	KafSizeT i_{}, reqSize{}, rawSize{};

	reqSize = rawSize = ASDL_SEQ_LEN(_rawExpr);
	ExprTy expr{};
	for (i_ = 0; i_ < rawSize; i_++) {
		expr = ASDL_SEQ_GET(_rawExpr, i_);
		if (expr->type == JoinStrK) {
			reqSize += ASDL_SEQ_LEN(expr->V.joinStr.vals) - 1;
		}
	}

	ASDLExprSeq* expressions = kafNew_exprSeq(reqSize, _p->astMem);
	if (expressions == nullptr) {
		return nullptr;
	}

	KafSizeT rawIndex{}, reqIndex = 0;
	for (rawIndex = 0; rawIndex < rawSize; rawIndex++) {
		expr = ASDL_SEQ_GET(_rawExpr, rawIndex);
		if (expr->type == JoinStrK) {
			ASDLExprSeq* values = expr->V.joinStr.vals;
			for (KafSizeT n = 0; n < ASDL_SEQ_LEN(values); n++) {
				ASDL_SEQ_SET(expressions, reqIndex, ASDL_SEQ_GET(values, n));
				reqIndex++;
			}
		}
		else {
			ASDL_SEQ_SET(expressions, reqIndex, expr);
			reqIndex++;
		}
	}
	return expressions;
}

ExprTy kafParserEngine_joinedStr(KafParser* _p, KafPToken* _a,
	ASDLExprSeq* _rawExprs, KafPToken* _b) { // 1319
	ASDLExprSeq* expr_ = unpackTopLevel_joinedStrs(_p, _rawExprs);
	KafSizeT nItems = ASDL_SEQ_LEN(expr_);

	const char* quoteStr = kafBytes_asString(_a->bytes);
	if (quoteStr == nullptr) return nullptr;

	KafIntT isRaw = strpbrk(quoteStr, "خ") != nullptr;

	ASDLExprSeq* seq = kafNew_exprSeq(nItems, _p->astMem);
	if (seq == nullptr) return nullptr;


	KafSizeT index = 0;
	for (KafSizeT i = 0; i < nItems; i++) {
		ExprTy item_ = ASDL_SEQ_GET(expr_, i);
		if (item_->type == ExprK_::ConstantK) {
			item_ = kafParserEngine_decodeFStringPart(_p, isRaw, item_, _b);
			if (item_ == nullptr) return nullptr;

			/* Tokenizer emits string parts even when the underlying string
			might become an empty value (e.g. FSTRING_MIDDLE with the value \\n)
			so we need to check for them and simplify it here. */
			if (KAFUSTR_CHECKEXACT(item_->V.constant.val) and
				KAFUSTR_GET_LENGTH(item_->V.constant.val) == 0)
				continue;
		}
		ASDL_SEQ_SET(seq, index++, item_);
	}

	ASDLExprSeq* resizedExprs{};
	if (index != nItems) {
		resizedExprs = kafNew_exprSeq(index, _p->astMem);
		if (resizedExprs == nullptr) return nullptr;

		for (KafSizeT i = 0; i < index; i++) {
			ASDL_SEQ_SET(resizedExprs, i, ASDL_SEQ_GET(seq, i));
		}
	}
	else {
		resizedExprs = seq;
	}

	return kafAST_joinedStr(resizedExprs, _a->lineNo, _a->colOffset, _b->endLineNo, _b->endColOffset, _p->astMem);
}

ExprTy kafParserEngine_decodeConstantFromToken(KafParser* _p, KafPToken* _t) { // 1375

	KafSizeT bSize{};
	char* bStr{};

	if (kafBytes_asStringAndSize(_t->bytes, &bStr, &bSize) == -1) return nullptr;

	KafObject* str = kafParserEngine_decodeString(_p, 0, bStr, bSize, _t);
	if (str == nullptr) return nullptr;

	if (kafASTMem_listAddKafObj(_p->astMem, str) < 0) {
		KAF_DECREF(str);
		return nullptr;
	}

	return kafAST_constant(str, nullptr, _t->lineNo, _t->colOffset, _t->endLineNo, _t->endColOffset, _p->astMem);
}

ExprTy kafParserEngine_constantFromToken(KafParser* _p, KafPToken* _t) {
	char* bStr = kafBytes_asString(_t->bytes);
	if (bStr == nullptr) return nullptr;

	KafObject* str = kafUStr_fromString(bStr);
	if (str == nullptr) return nullptr;

	if (kafASTMem_listAddKafObj(_p->astMem, str) < 0) {
		KAF_DECREF(str);
		return nullptr;
	}

	return kafAST_constant(str, nullptr, _t->lineNo, _t->colOffset, _t->endLineNo, _t->endColOffset, _p->astMem);
}

ExprTy kafParserEngine_constantFromString(KafParser* _p, KafPToken* _tok) { // 1412
	char* str = kafBytes_asString(_tok->bytes);
	if (str == nullptr) return nullptr;

	KafObject* s = kafParserEngine_parseString(_p, _tok);
	if (s == nullptr) return nullptr;

	if (kafASTMem_listAddKafObj(_p->astMem, s) < 0) {
		KAF_DECREF(s);
		return nullptr;
	}
	KafObject* type{};
	if (str and str[1] == (unsigned char)"ت"[1]) {
		type = kafParserEngine_newIdentifier(_p, "ت");
		if (type == nullptr) return nullptr;
	}
	return kafAST_constant(s, type, _tok->lineNo, _tok->colOffset, _tok->endLineNo, _tok->endColOffset, _p->astMem);
}

ExprTy kafParserEngine_formattedValue(KafParser* _p, ExprTy _expr, KafPToken* _d,
	ResultTokenWithMetadata* _c, ResultTokenWithMetadata* _f, KafPToken* _closingBrace,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 1436

	KafIntT conversionVal = -1;
	if (_c != nullptr) {
		ExprTy conversionExpr = (ExprTy)_c->result;
		KafUCS4 first = KAFUSTR_READ_CHAR(conversionExpr->V.name.name, 0);

		if (KAFUSTR_GET_LENGTH(conversionExpr->V.name.name) > 1 or
			!(first == L's' or first == L'r' or first == L'a')) {
			//RAISE_SYNTAX_ERROR_KNOWN_LOCATION(conversionExpr,
			//	"f-string: invalid conversion character %R: expected 's', 'r', or 'a'",
			//	conversionExpr->V.name.name);
			return nullptr;
		}

		conversionVal = KAF_SAFE_DOWNCAST(first, KafUCS4, KafIntT);
	}
	else if (_d and _f) {
		conversionVal = (KafIntT)L'ر';
	}

	ExprTy formattedValue = kafAST_formattedValue(_expr, conversionVal,
		_f ? (ExprTy)_f->result : nullptr,
		_lineNo, _colOffset, _endLineNo, _endColOffset, _astMem);

	if (_d) {
		/*
		.
		.
		*/
	}
	else {
		return formattedValue;
	}

	return nullptr;
}

ExprTy kafParserEngine_concatenateStrings(KafParser* _p, ASDLExprSeq* _strings,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 1502

	KafSizeT len = ASDL_SEQ_LEN(_strings);

	KafIntT fStringFound{};
	KafIntT unicodeStringFound{};
	KafIntT bytesFound{};

	KafSizeT i = 0;
	KafSizeT nFlattenedElems = 0;
	for (i = 0; i < len; i++) {
		ExprTy elem = ASDL_SEQ_GET(_strings, i);
		if (elem->type == ExprK_::ConstantK) {
			if (KAFBYTES_CHECK(elem->V.constant.val)) {
				bytesFound = 1;
			}
			else {
				unicodeStringFound = 1;
			}
			nFlattenedElems++;
		}
		else if (elem->type == ExprK_::JoinStrK) {
			nFlattenedElems += ASDL_SEQ_LEN(elem->V.joinStr.vals);
			fStringFound = 1;
		}
		else {
			nFlattenedElems++;
			fStringFound = 1;
		}
	}

	if ((unicodeStringFound or fStringFound) and bytesFound) {
		// error
		return nullptr;
	}

	if (bytesFound) {
		KafObject* res = kafBytes_fromString("");

		KafObject* type = ASDL_SEQ_GET(_strings, 0)->V.constant.type;
		for (i = 0; i < len; i++) {
			ExprTy element_ = ASDL_SEQ_GET(_strings, i);
			kafBytes_concat(&res, element_->V.constant.val);
		}
		if (!res or kafASTMem_listAddKafObj(_astMem, res) < 0) {
			KAF_XDECREF(res);
			return nullptr;
		}
		return kafAST_constant(res, type, _lineNo, _colOffset, _endLineNo, _endColOffset, _p->astMem);
	}

	if (!fStringFound and len == 1) {
		return ASDL_SEQ_GET(_strings, 0);
	}

	ASDLExprSeq* flattened = kafNew_exprSeq(nFlattenedElems, _p->astMem);
	if (flattened == nullptr) return nullptr;

	/* build flattened list */
	KafSizeT currentPos = 0;
	KafSizeT j = 0;
	for (i = 0; i < len; i++) {
		ExprTy element = ASDL_SEQ_GET(_strings, i);
		if (element->type == ExprK_::JoinStrK) {
			for (j = 0; j < ASDL_SEQ_LEN(element->V.joinStr.vals); j++) {
				ExprTy subVal = ASDL_SEQ_GET(element->V.joinStr.vals, j);
				if (subVal == nullptr) return nullptr;

				ASDL_SEQ_SET(flattened, currentPos++, subVal);
			}
		}
		else {
			ASDL_SEQ_SET(flattened, currentPos++, element);
		}
	}

	/* calculate folded element count */
	KafSizeT nElements = 0;
	KafIntT prevIsConstant = 0;
	for (i = 0; i < nFlattenedElems; i++) {
		ExprTy element_ = ASDL_SEQ_GET(flattened, i);

		if (fStringFound and element_->type == ConstantK and
			KAFUSTR_CHECKEXACT(element_->V.constant.val) and
			KAFUSTR_GET_LENGTH(element_->V.constant.val) == 0)
			continue;

		if (!prevIsConstant or element_->type != ConstantK) nElements++;

		prevIsConstant = element_->type == ConstantK;
	}

	ASDLExprSeq* values = kafNew_exprSeq(nElements, _p->astMem);
	if (values == nullptr) return nullptr;

	/* build folded list */
	currentPos = 0;
	for (i = 0; i < nFlattenedElems; i++) {
		ExprTy elem = ASDL_SEQ_GET(flattened, i);

		if (elem->type == ExprK_::ConstantK) {
			if (i + 1 < nFlattenedElems and
				ASDL_SEQ_GET(flattened, i + 1)->type == ExprK_::ConstantK) {
				ExprTy firstElem = elem;

				/* When a string is getting concatenated, the kind of the string
				   is determined by the first string in the concatenation
				   sequence.

				   u"abc" "def" -> u"abcdef"
				   "abc" u"abc" ->  "abcabc" */
				KafObject* kind = elem->V.constant.type;

				KafUStrWriter* writer = kafUStrWriter_create(0);
				if (writer == nullptr) {
					return nullptr;
				}
				ExprTy lastElem = elem;
				for (j = i; j < nFlattenedElems; j++) {
					ExprTy currentElem = ASDL_SEQ_GET(flattened, j);
					if (currentElem->type == ExprK_::ConstantK) {
						if (kafUStrWriter_writeStr(writer,
							currentElem->V.constant.val)) {
							kafUStrWriter_discard(writer);
							return nullptr;
						}
						lastElem = currentElem;
					}
					else {
						break;
					}
				}
				i = j - 1;

				KafObject* concatStr = kafUStrWriter_finish(writer);
				if (concatStr == nullptr) {
					return nullptr;
				}
				if (kafASTMem_listAddKafObj(_p->astMem, concatStr) < 0) {
					KAF_DECREF(concatStr);
					return nullptr;
				}
				elem = kafAST_constant(concatStr, kind, firstElem->lineNo,
					firstElem->colOffset,
					lastElem->endLineNo,
					lastElem->endColOffset, _p->astMem);
				if (elem == nullptr) {
					return nullptr;
				}
			}

			/* Drop all empty contanst strings */
			if (fStringFound and
				KAFUSTR_CHECKEXACT(elem->V.constant.val) and
				KAFUSTR_GET_LENGTH(elem->V.constant.val) == 0) {
				continue;
			}
		}

		ASDL_SEQ_SET(values, currentPos++, elem);
	}

	if (!fStringFound) {
		ExprTy element = ASDL_SEQ_GET(values, 0);
		return element;
	}

	return kafAST_joinedStr(values, _lineNo, _colOffset, _endLineNo, _endColOffset, _p->astMem);
}
