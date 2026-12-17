#include "KafParserEngine.h"


/*
	محلل لغة كاف نـ5



	دلالات الدوال في ملف المحلل اللغوي :
	nameOfFunc_rule()	: هذه الدالة تعبر عن حالة من حالات قواعد المحلل اللغوي
	kaf000()			: هذه الدالة هي دالة مساعدة، غالبا ما تكون متصلة بدالة التكرار او دالة تجميع
	kaf000_loop0()		: هذه الدالة تعبر عن عدم تكرار او تكرار مرة واكثر كالتالي س* ـ
	kaf000_loop1()		: هذه الدالة تعبر عن تكرار مرة أو اكثر كالتالي س+ ـ
	kaf000_gather()	: هذه الدالة تعبر عن الحالة "س"."ص"+ والتي تختصر الحالة ص (ص س)+ ـ
*/



#define MAXSTACK 6000


static const KafIntT nKeywordList = 7;
static KeywordToken* reservedKeywords[7] = {
	new (KeywordToken[1])  { {nullptr, -1} },  // 0 char
	new (KeywordToken[3])  { {"ك", 501}, {"و", 502}, {nullptr, -1} },  // 1 char
	new (KeywordToken[8])  { {"في", 521}, {"او", 522}, {"أو", 522}, {"من", 523}, {"صح", 524}, {"هو", 525}, {"هي", 525}, {nullptr, -1} },  // 2 chars
	new (KeywordToken[15]) { {"اذا", 541}, {"إذا", 541}, {"ليس", 542}, {"مرر", 543}, {"عدم", 544}, {"صنف", 545}, {"خطا", 546}, {"خطأ", 546}, {"عام", 547}, {"عند", 548}, {"خلل", 549}, {"لكل", 550}, {"اذن", 551}, {"إذن", 551}, { nullptr, -1 }},  // 3 chars
	new (KeywordToken[13])  { {"احذف", 561}, {"دالة", 562}, {"والا", 563}, {"وإلا", 563}, {"توقف", 564}, {"نطاق", 565}, {"ارجع", 566}, {"أرجع", 566}, {"حاول", 567}, {"خطية", 568}, {"انتج", 569}, {"اطلق", 570}, {nullptr, -1}},  // 4 chars
	new (KeywordToken[7])  { {"اواذا", 581}, {"أوإذا", 581}, {"بينما", 582},  {"انتظر", 583}, {"استمر", 584}, {"نهاية", 585}, {nullptr, -1}},  // 5 chars
	new (KeywordToken[3])  { {"مزامنة", 601}, {"استورد", 602}, {nullptr, -1}}  // 6 chars
};
// ^
// |
// |
#define AS_KW 501
#define AND_KW 502
#define IN_KW 521
#define OR_KW 522
#define FROM_KW 523
#define TRUE_KW 524
#define IS_KW 525
#define IF_KW 541
#define NOT_KW 542
#define PASS_KW 543
#define NONE_KW 544
#define CLASS_KW 545
#define FALSE_KW 546
#define GLOBAL_KW 547
#define WITH_KW 548
#define EXCEPT_KW 549
#define FOR_KW 550
#define THEN_KW 551
#define DEL_KW 561
#define FUNC_KW 562
#define ELSE_KW 563
#define BREAK_KW 564
#define NONLOCALE_KW 565
#define RETURN_KW 566
#define TRY_KW 567
#define LAMBDA_KW 568
#define YIELD_KW 569
#define RAISE_KW 570
#define ELIF_KW 581
#define WHILE_KW 582
#define AWAIT_KW 583
#define CONTINUE_KW 584
#define FINALLY_KW 585
#define ASYNC_KW 601
#define IMPORT_KW 602


// الكلمات المفتاحية السياقية: هي الكلمة المفتاحية التي يمكن إستخدامها كاسم متغير
static char* softKeywords[] = {
	(char*)"_", (char*)"نوع", nullptr,
};


#define SIMPLE_STMTS_TYPE 1001
#define SIMPLE_STMT_TYPE 1002
#define DOTTED_NAME_TYPE 1003
#define BLOCK_TYPE 1004
#define EXPRESSIONS_TYPE 1005
#define EXPRESSION_TYPE 1006
#define STAR_EXPRESSION_TYPE 1007
#define START_EXPRESSIONS_TYPE 1008
#define DISJUCTION_TYPE 1009
#define CONJUCTION_TYPE 1010
#define INVERSION_TYPE 1011
#define COMPARISON_TYPE 1012
#define BITWISE_OR_TYPE 1013
#define BITWISE_XOR_TYPE 1014
#define BITWISE_AND_TYPE 1015
#define SHIFT_EXPR_TYPE 1016
#define SUM_TYPE 1017
#define TERM_TYPE 1018
#define FACTOR_TYPE 1019
#define POWER_TYPE 1020
#define AWAIT_PRIMARY_TYPE 1021
#define PRIMARY_TYPE 1022
#define SLICES_TYPE 1023
#define SLICE_TYPE 1024
#define ATOM_TYPE 1025
#define STRING_TYPE 1026
#define STRINGS_TYPE 1027
#define ARGUMENTS_TYPE 1028
#define STAR_TARGET_TYPE 1029
#define TARGETWITH_STARATOM_TYPE 1030
#define T_PRIMARY_TYPE 1031
#define DEL_TARGET_TYPE 1032
#define TYPE_PARAM_TYPE 1100




static ExprTy expression_rule(KafParser*);
static ExprTy disjunction_rule(KafParser*);
static ExprTy sum_rule(KafParser*);
static ExprTy starExpression_rule(KafParser*);
static ExprTy starredExpression_rule(KafParser*);
static ExprTy starSubExpression_rule(KafParser*);
static ASDLExprSeq* starSubExpressions_rule(KafParser*);
static ExprTy primary_rule(KafParser*);
static ExprTy atom_rule(KafParser*);
static ExprTy slices_rule(KafParser*);
static ExprTy targetWithStarAtom_rule(KafParser*);
static ExprTy arguments_rule(KafParser*);
static ExprTy tPrimary_rule(KafParser*);
static ExprTy starTarget_rule(KafParser*);
static ExprTy kaf7(KafParser*);
static ExprTy genExpr_rule(KafParser*);
static ExprTy dottedName_rule(KafParser*);
static ASDLStmtSeq* simpleStmts_rule(KafParser*);
static ASDLStmtSeq* statements_rule(KafParser*);
static ASDLStmtSeq* block_rule(KafParser*);
static ExprTy bitwiseOr_rule(KafParser*);
static ExprTy bitwiseXOr_rule(KafParser*);
static ExprTy bitwiseAnd_rule(KafParser*);
static ExprTy shiftExpr_rule(KafParser*);
static ExprTy term_rule(KafParser*);
static ExprTy factor_rule(KafParser*);
static ExprTy starExpressions_rule(KafParser*);
static ExprTy yieldExpr_rule(KafParser*);
static ExprTy fStringReplacementField_rule(KafParser*);
static KeyValuePair* kvPair_rule(KafParser*);
static void* kaf23(KafParser*);
static void* tLookahead_rule(KafParser*);
static ASDLExprSeq* delTargets_rule(KafParser*);
static ExprTy delTarget_rule(KafParser*);
static ASDLStmtSeq* finallyBlock_rule(KafParser*);
static ASDLStmtSeq* elseBlock_rule(KafParser*);
static ASDLStmtSeq* thenBlock_rule(KafParser*);
static ExprTy lambdef_rule(KafParser*);
static NameDefaultPair* lambdaParamWithDefault_rule(KafParser*);
static ArgTy lambdaParamNoDefault_rule(KafParser*);
static NameDefaultPair* lambdaParamMaybeDefault_rule(KafParser*);
static TypeParamTy typeParam_rule(KafParser*);









// حذف_هدف_جزء: *اسم* > "(" حذف_هدف ")" > "(" حذف_اهداف? ")" > "[" حذف_اهداف? "]"
static ExprTy delTAtom_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // *اسم*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = kafParserEngine_nameToken(_p))) {
			res = kafParserEngine_setExprContext(_p, a_, ExprContext_::Del);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "(" حذف_هدف ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(a_ = delTarget_rule(_p)) // حذف_هدف
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			) {
			res = kafParserEngine_setExprContext(_p, a_, ExprContext_::Del);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "(" حذف_هدف? ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLExprSeq* a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(a_ = delTargets_rule(_p), !_p->errorIndicator) // del_targeta?
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_tuple(a_, ExprContext_::Del, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "(" حذف_هدف? ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLExprSeq* a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LSQR)) // "["
			and
			(a_ = delTargets_rule(_p), !_p->errorIndicator) // del_targeta?
			and
			(literal1 = kafParserEngine_expectToken(_p, RSQR)) // "["
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_list(a_, ExprContext_::Del, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


/*
	حذف_هدف:
		> هدف_اولي "." *اسم* !هدف_تالي
		> هدف_اولي "[" قواطع "]" !هدف_تالي
		> حذف_هدف_جزء
*/
static ExprTy delTarget_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, DEL_TARGET_TYPE, &res)) {
		_p->level--;
		return res;
	}
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // هدف_اولي "." *اسم* !هدف_تالي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = tPrimary_rule(_p)) // هدف_اولي
			and
			(literal = kafParserEngine_expectToken(_p, DOT)) // "."
			and
			(b_ = kafParserEngine_nameToken(_p)) // *اسم*
			and
			kafParserEngine_lookahead(0, tLookahead_rule, _p) // !هدف_تالي
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_attribute(a_, b_->V.name.name, ExprContext_::Del, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // هدف_اولي "[" قواطع "]" !هدف_تالي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = tPrimary_rule(_p)) // هدف_اولي
			and
			(literal = kafParserEngine_expectToken(_p, LSQR)) // "["
			and
			(b_ = slices_rule(_p)) // قواطع
			and
			(literal = kafParserEngine_expectToken(_p, RSQR)) // "]"
			and
			kafParserEngine_lookahead(0, tLookahead_rule, _p) // !هدف_تالي
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_subScript(a_, b_, ExprContext_::Del, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // حذف_هدف_جزء
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = delTAtom_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, DEL_TARGET_TYPE, res);
	_p->level--;
	return res;
}


// كاف31_حلقة0: "," حذف_هدف
static ASDLSeq* kaf31_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," حذف_هدف
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy element{};
		while (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element = delTarget_rule(_p)) // حذف_هدف
			) {
			res = element;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// كاف12_تجميع: حذف_هدف كاف31_حلقة0
static ASDLSeq* kaf12_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // حذف_هدف كاف31_حلقة0
		ExprTy element_{};
		ASDLSeq* seq_{};
		if (
			(element_ = delTarget_rule(_p)) // حذف_هدف
			and
			(seq_ = kaf31_loop0(_p)) // كاف31_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element_, seq_);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// حذف_اهداف: ",".حذف_هدف+ ","?
static ASDLExprSeq* delTargets_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLExprSeq* res{};
	KafIntT mark = _p->mark;

	{ // ",".حذف_هدف+ ","?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* literal{};
		ASDLExprSeq* a_{};
		if (
			(a_ = (ASDLExprSeq*)kaf12_gather(_p)) // ",".حذف_هدف+
			and
			(literal = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// هدف_تالي: "(" > "[" > "."
static void* tLookahead_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "("
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, LPAR))) // "("
		{
			res = literal;
			goto done;
		}
		_p->mark = mark;
	}
	{ // "["
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, LSQR))) // "["
		{
			res = literal;
			goto done;
		}
		_p->mark = mark;
	}
	{ // "."
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, DOT))) // "."
		{
			res = literal;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


static ExprTy tPrimary_raw(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // هدف_اولي "." *اسم* &هدف_تالي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = tPrimary_rule(_p)) // هدف_اولي
			and
			(literal = kafParserEngine_expectToken(_p, DOT)) // "."
			and
			(b_ = kafParserEngine_nameToken(_p)) // *اسم*
			and
			kafParserEngine_lookahead(1, tLookahead_rule, _p)
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_attribute(a_, b_->V.name.name, ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // هدف_اولي "[" قواطع "]" &هدف_تالي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = tPrimary_rule(_p)) // هدف_اولي
			and
			(literal = kafParserEngine_expectToken(_p, LSQR)) // "["
			and
			(b_ = slices_rule(_p)) // قواطع
			and
			(literal1 = kafParserEngine_expectToken(_p, RSQR)) // "]"
			and
			kafParserEngine_lookahead(1, tLookahead_rule, _p)
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_subScript(a_, b_, ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // هدف_اولي تعبير_توليدي &هدف_تالي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a{};
		ExprTy b{};
		if (
			(a = tPrimary_rule(_p))  // هدف_اولي
			and
			(b = genExpr_rule(_p))  // تعبير_توليدي
			and
			kafParserEngine_lookahead(1, (void* (*)(KafParser*)) tLookahead_rule, _p)
			)
		{
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_call(a, (ASDLExprSeq*)kafParserEngine_singletonSeq(_p, b), nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // هدف_اولي "(" الوسيطات? ")" &هدف_تالي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = tPrimary_rule(_p)) // هدف_اولي
			and
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(b_ = arguments_rule(_p), !_p->errorIndicator) // الوسيطات?
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			and
			kafParserEngine_lookahead(1, tLookahead_rule, _p)
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_call(a_, b_ ? b_->V.call.args : nullptr, b_ ? b_->V.call.keywords : nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // جزء &هدف_تالي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if (
			(a_ = atom_rule(_p)) // جزء
			and
			kafParserEngine_lookahead(1, tLookahead_rule, _p) // &هدف_تالي
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
/*
	Left-recursive
	هدف_اولي:
		> هدف_اولي "." *اسم* &هدف_تالي
		> هدف_اولي "[" قواطع "]" &هدف_تالي
		> هدف_اولي تعبير_توليدي &هدف_تالي
		> هدف_اولي "(" الوسيطات? ")" &هدف_تالي
		> جزء &هدف_تالي
*/
static ExprTy tPrimary_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, T_PRIMARY_TYPE, &res)) {
		_p->level--;
		return res;
	}
	KafIntT mark = _p->mark;
	KafIntT resMark = _p->mark;

	while (true) {
		KafIntT var = kafParserEngine_updateMemo(_p, mark, T_PRIMARY_TYPE, res);
		if (var) { _p->level--; return res; }

		_p->mark = mark;
		ExprTy raw = tPrimary_raw(_p);

		if (_p->errorIndicator) { _p->level--; return nullptr; }
		if (raw == nullptr or _p->mark <= resMark)  break;

		resMark = _p->mark;
		res = raw;
	}

	_p->mark = resMark;
	_p->level--;

	return res;
}


/*
	هدف_صفة:
		> هدف_اولي "." *اسم* !هدف_تالي
		> هدف_اولي "[" قواطع "]" !هدف_تالي
*/
static ExprTy singleSubScriptAttributeTarget_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // هدف_اولي "." *اسم* !هدف_تالي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = tPrimary_rule(_p)) // هدف_اولي
			and
			(literal = kafParserEngine_expectToken(_p, DOT)) // "."
			and
			(b_ = kafParserEngine_nameToken(_p)) // *اسم*
			and
			kafParserEngine_lookahead(0, tLookahead_rule, _p) // !هدف_تالي
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_attribute(a_, b_->V.name.name, ExprContext_::Store, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // هدف_اولي "[" قواطع "]" !هدف_تالي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = tPrimary_rule(_p)) // هدف_اولي
			and
			(literal = kafParserEngine_expectToken(_p, LSQR)) // "["
			and
			(b_ = slices_rule(_p)) // قواطع
			and
			(literal = kafParserEngine_expectToken(_p, RSQR)) // "]"
			and
			kafParserEngine_lookahead(0, tLookahead_rule, _p) // !هدف_تالي
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_subScript(a_, b_, ExprContext_::Store, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// هدف: هدف_صفة > *اسم* > "(" هدف ")"
static ExprTy singleTarget_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // هدف_صفة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = singleSubScriptAttributeTarget_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // *اسم*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = kafParserEngine_nameToken(_p))) {
			res = kafParserEngine_setExprContext(_p, a_, ExprContext_::Store);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "(" هدف ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(a_ = singleTarget_rule(_p)) // هدف
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف27: !"*" هدف_نجمة
static ExprTy kaf27(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // !"*" هدف_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if (
			kafParserEngine_lookaheadWithInt(0, kafParserEngine_expectToken, _p, STAR) // "*"
			and
			(a_ = starTarget_rule(_p)) // هدف_نجمة
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// هدف_نجمة: "*" (!"*" هدف_نجمة) > هدف_مع_جزء_نجمة
static ExprTy starTarget_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, STAR_TARGET_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "*" (!"*" هدف_نجمة)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, STAR)) // "*"
			and
			(a_ = kaf27(_p)) // !"*" هدف_نجمة
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_star((ExprTy)kafParserEngine_setExprContext(_p, a_, ExprContext_::Store), ExprContext_::Store, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // هدف_مع_جزء_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = targetWithStarAtom_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, STAR_TARGET_TYPE, res);
	_p->level--;
	return res;
}


// كاف30_حلقة0: "," هدف_نجمة
static ASDLSeq* kaf30_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," هدف_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy element{};
		while (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element = starTarget_rule(_p)) // هدف_نجمة
			) {
			res = element;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// كاف11_تجميع: هدف_نجمة كاف30_حلقة0
static ASDLSeq* kaf11_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // هدف_نجمة كاف30_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy element{};
		ASDLSeq* seq{};
		if (
			(element = starTarget_rule(_p)) // هدف_نجمة
			and
			(seq = kaf30_loop0(_p)) // كاف30_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element, seq);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// تتالي_اهداف_مصفوفة_نجمة: ",".هدف_نجمة+ ","?
static ASDLExprSeq* starTargetsListSeq_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLExprSeq* res{};
	KafIntT mark = _p->mark;

	{ // ",".هدف_نجمة+ ","?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* literal{};
		ASDLExprSeq* a_{};
		if (
			(a_ = (ASDLExprSeq*)kaf11_gather(_p)) // ",".هدف_نجمة+
			and
			(literal = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف26: "," هدف_نجمة
static void* kaf26(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "," هدف_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(a_ = starTarget_rule(_p)) // هدف_نجمة
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف29_حلقة1: ("," هدف_نجمة)
static ASDLSeq* kaf29_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // ("," هدف_نجمة)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var{};
		while (var = kaf26(_p)) {
			res = var;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// تتالي_اهداف_مترابطة_نجمة: هدف_نجمة ("," هدف_نجمة)+ ","? > هدف_نجمة ","
static ASDLExprSeq* starTargetsTupleSeq_rule(KafParser* _p) {
	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLExprSeq* res{};
	KafIntT mark = _p->mark;

	{ // هدف_نجمة ("," هدف_نجمة)+ ","?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* literal{};
		ExprTy a_{};
		ASDLSeq* b_{};
		if (
			(a_ = starTarget_rule(_p)) // هدف_نجمة
			and
			(b_ = kaf29_loop1(_p)) // ("," هدف_نجمة)+
			and
			(literal = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			) {
			res = (ASDLExprSeq*)kafParserEngine_seqInsertInFront(_p, a_, b_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // هدف_نجمة ","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(a_ = starTarget_rule(_p)) // هدف_نجمة
			and
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			) {
			res = (ASDLExprSeq*)kafParserEngine_singletonSeq(_p, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


/*
	جزء_نجمة:
		> *اسم*
		> "(" هدف_مع_جزء_نجمة ")"
		> "(" تتالي_اهداف_مترابطة_نجمة? ")"
		> "[" تتالي_اهداف_مصفوفة_نجمة? "]"
*/
static ExprTy starAtom_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // *اسم*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = kafParserEngine_nameToken(_p))) // *اسم*
		{
			res = kafParserEngine_setExprContext(_p, a_, ExprContext_::Store);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "(" هدف_مع_جزء_نجمة ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(a_ = targetWithStarAtom_rule(_p)) // هدف_مع_جزء_نجمة
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			) {
			res = kafParserEngine_setExprContext(_p, a_, ExprContext_::Store);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "(" تتالي_اهداف_مترابطة_نجمة? ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLExprSeq* a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(a_ = starTargetsTupleSeq_rule(_p), !_p->errorIndicator) // تتالي_اهداف_مترابطة_نجمة?
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_tuple(a_, ExprContext_::Store, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "[" تتالي_اهداف_مصفوفة_نجمة? "]"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLExprSeq* a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LSQR)) // "["
			and
			(a_ = starTargetsListSeq_rule(_p), !_p->errorIndicator) // تتالي_اهداف_مصفوفة_نجمة?
			and
			(literal1 = kafParserEngine_expectToken(_p, RSQR)) // "]"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_list(a_, ExprContext_::Store, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


/*
	هدف_مع_جزء_نجمة:
		> هدف_اولي "." *اسم* !هدف_تالي
		> هدف_اولي "[" قواطع "]" !هدف_تالي
		> جزء_نجمة
*/
static ExprTy targetWithStarAtom_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, TARGETWITH_STARATOM_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // هدف_اولي "." *اسم* !هدف_تالي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = tPrimary_rule(_p)) // هدف_اولي
			and
			(kafParserEngine_expectToken(_p, DOT)) // "."
			and
			(b_ = kafParserEngine_nameToken(_p)) // *اسم*
			and
			kafParserEngine_lookahead(0, tLookahead_rule, _p) // !هدف_تالي
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_attribute(a_, b_->V.name.name, ExprContext_::Store, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // هدف_اولي "[" قواطع "]" !هدف_تالي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = tPrimary_rule(_p)) // هدف_اولي
			and
			(literal = kafParserEngine_expectToken(_p, LSQR)) // "["
			and
			(b_ = slices_rule(_p)) // قواطع
			and
			(literal1 = kafParserEngine_expectToken(_p, RSQR)) // "]"
			and
			kafParserEngine_lookahead(0, tLookahead_rule, _p) // !هدف_تالي
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_subScript(a_, b_, ExprContext_::Store, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // جزء_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy starAtomVar{};
		if ((starAtomVar = starAtom_rule(_p))) // جزء_نجمة
		{
			res = starAtomVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, TARGETWITH_STARATOM_TYPE, res);
	_p->level--;
	return res;
}


// كاف25: "," هدف_نجمة
static void* kaf25(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "," هدف_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(a_ = starTarget_rule(_p)) // هدف_نجمة
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف28_حلقة0: ("," هدف_نجمة)
static ASDLSeq* kaf28_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // ("," هدف_نجمة)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var{};
		while ((var = kaf25(_p))) {
			res = var;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// أهداف_نجمة: هدف_نجمة !"," > هدف_نجمة ("," هدف_نجمة)* ","?
static ExprTy starTargets_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // هدف_نجمة !","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if (
			(a_ = starTarget_rule(_p)) // هدف_نجمة
			and
			kafParserEngine_lookaheadWithInt(0, kafParserEngine_expectToken, _p, COMMA) // !","
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // هدف_نجمة ("," هدف_نجمة)* ","?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* literal{};
		ExprTy a_{};
		ASDLSeq* b_{};
		if (
			(a_ = starTarget_rule(_p)) // هدف_نجمة
			and
			(b_ = kaf28_loop0(_p)) // ("," هدف_نجمة)*
			and
			(literal = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) {
				_p->level--;
				return nullptr;
			}
			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_tuple((ASDLExprSeq*)kafParserEngine_seqInsertInFront(_p, a_, b_), ExprContext_::Store, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// وسيط_مفتاحي_او_نجمة_مضاعفة: *اسم* "=" تعبير > "**" تعبير
static KeywordOrStar* kwArgOrDoubleStar_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	KeywordOrStar* res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // *اسم* "=" تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = kafParserEngine_nameToken(_p)) // *اسم*
			and
			(literal = kafParserEngine_expectToken(_p, EQUAL)) // "="
			and
			(b_ = expression_rule(_p)) // تعبير
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafParserEngine_keywordOrStarred(_p, (Keyword*)kafAST_keyword(a_->V.name.name, b_, EXTRA), 1);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "**" تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, DOUBLESTAR)) // "**"
			and
			(a_ = expression_rule(_p)) // تعبير
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafParserEngine_keywordOrStarred(_p, (Keyword*)kafAST_keyword(nullptr, a_, EXTRA), 1);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// وسيط_مفتاحي_او_نجمة: *اسم* "=" تعبير > تعبير_نجمة
static KeywordOrStar* kwArgOrStar_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	KeywordOrStar* res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // *اسم* "=" تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = kafParserEngine_nameToken(_p)) // *اسم*
			and
			(literal = kafParserEngine_expectToken(_p, EQUAL)) // "="
			and
			(b_ = expression_rule(_p)) // تعبير
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafParserEngine_keywordOrStarred(_p, (Keyword*)kafAST_keyword(a_->V.name.name, b_, EXTRA), 1);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير_نجمي_
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if (
			(a_ = starredExpression_rule(_p)) // تعبير_نجمي_
			) {
			res = kafParserEngine_keywordOrStarred(_p, a_, 0);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف27_حلقة0: "," وسيط_مفتاحي_او_نجمة_مضاعفة
static ASDLSeq* kaf27_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," وسيط_مفتاحي_او_نجمة_مضاعفة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KeywordOrStar* element{};
		while (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element = kwArgOrDoubleStar_rule(_p)) // وسيط_مفتاحي_او_نجمة_مضاعفة
			) {
			res = element;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// كاف10_تجميع: وسيط_مفتاحي_او_نجمة_مضاعفة kaf27_loop0
static ASDLSeq* kaf10_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // وسيط_مفتاحي_او_نجمة_مضاعفة كاف27_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KeywordOrStar* element{};
		ASDLSeq* seq{};
		if (
			(element = kwArgOrDoubleStar_rule(_p)) // وسيط_مفتاحي_او_نجمة_مضاعفة
			and
			(seq = kaf27_loop0(_p)) // كاف27_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element, seq);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف26_حلقة0: "," وسيط_مفتاحي_او_نجمة
static ASDLSeq* kaf26_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," وسيط_مفتاحي_او_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KeywordOrStar* element{};
		while (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element = kwArgOrStar_rule(_p)) // وسيط_مفتاحي_او_نجمة
			) {
			res = element;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// كاف9_تجميع: وسيط_مفتاحي_او_نجمة كاف26_حلقة0
static ASDLSeq* kaf9_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // وسيط_مفتاحي_او_نجمة كاف26_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KeywordOrStar* element{};
		ASDLSeq* seq{};
		if (
			(element = kwArgOrStar_rule(_p)) // وسيط_مفتاحي_او_نجمة
			and
			(seq = kaf26_loop0(_p)) // كاف26_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element, seq);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
/*
	وسيطات_مفتاحية:
		> ",".وسيط_مفتاحي_او_نجمة+ "," ",".وسيط_مفتاحي_او_نجمة_مضاعفة+
		> ",".وسيط_مفتاحي_او_نجمة+
		> ",".وسيط_مفتاحي_او_نجمة_مضاعفة+
*/
static ASDLSeq* kwArgs_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // ",".وسيط_مفتاحي_او_نجمة+ "," ",".وسيط_مفتاحي_او_نجمة_مضاعفة+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ASDLSeq* a_{};
		ASDLSeq* b_{};
		if (
			(a_ = kaf9_gather(_p)) // ",".وسيط_مفتاحي_او_نجمة+
			and
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(b_ = kaf10_gather(_p)) // ",".وسيط_مفتاحي_او_نجمة_مضاعفة+
			) {
			res = kafParserEngine_joinSequences(_p, a_, b_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // ",".وسيط_مفتاحي_او_نجمة+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLSeq* a_{};
		if ((a_ = kaf9_gather(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // ",".وسيط_مفتاحي_او_نجمة_مضاعفة+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLSeq* a_{};
		if ((a_ = kaf10_gather(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}



// تعبير_نجمي_: '*' تعبير
static ExprTy starredExpression_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // '*' تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a{};
		if (
			(literal = kafParserEngine_expectToken(_p, STAR))  // token='*'
			and
			(a = expression_rule(_p))  // تعبير
			) {
			KafPToken* _token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (_token == nullptr) {
				_p->level--;
				return nullptr;
			}
			KafIntT endLineNo = _token->endLineNo;
			KafIntT endColOffset = _token->endColOffset;
			res = kafAST_star(a, Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف24: "," وسيطات_مفتاحية
static void* kaf24(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "," وسيطات_مفتاحية
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal_{};
		ASDLSeq* a_{};
		if (
			(literal_ = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(a_ = kwArgs_rule(_p)) // وسيطات_مفتاحية
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف25_حلقة0: "," (تعبير_نجمة > تعبير !"=")
static ASDLSeq* kaf25_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," (تعبير_نجمة > تعبير !"=")
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		void* element{};
		while (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element = kaf23(_p)) // (تعبير_نجمة > تعبير !"=")
			) {
			res = element;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// كاف23: تعبير_نجمي_ > تعبير !"="
static void* kaf23(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // تعبير_نجمي_
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = starredExpression_rule(_p))) // تعبير_نجمي_
		{
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير !"="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if (
			(a_ = expression_rule(_p)) // تعبير
			and
			kafParserEngine_lookaheadWithInt(0, kafParserEngine_expectToken, _p, EQUAL) // !"="
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف8_تجميع: (تعبير_نجمة > تعبير !"=") كاف25_حلقة0
static ASDLSeq* kaf8_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // (تعبير_نجمة > تعبير !"=") كاف25_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* element{};
		ASDLSeq* seq{};
		if (
			(element = kaf23(_p)) // (تعبير_نجمة > تعبير !"=")
			and
			(seq = kaf25_loop0(_p)) // كاف25_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element, seq);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
/*
	وسيطات:
		> ",".(تعبير_نجمة > تعبير !"=")+ ["," وسيطات_مفتاحية]
		> وسيطات_مفتاحية
*/
static ExprTy args_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // ",".(تعبير_نجمة > تعبير !"=")+ ["," وسيطات_مفتاحية]
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLExprSeq* a_{};
		void* b_{};
		if (
			(a_ = (ASDLExprSeq*)kaf8_gather(_p)) // ",".(تعبير_نجمة > تعبير !"=")+
			and
			(b_ = kaf24(_p), !_p->errorIndicator) // ["," وسيطات_مفتاحية]
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafParserEngine_collectCallSeqs(_p, a_, (ASDLSeq*)b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // وسيطات_مفتاحية
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLSeq* a_{};
		if ((a_ = kwArgs_rule(_p))) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_call((ExprTy)kafParserEngine_dummyName(_p),
				(ASDLExprSeq*)kafParserEngine_seqExtractStarExprs(_p, a_),
				(ASDLKeywordSeq*)kafParserEngine_seqDeleteStarExprs(_p, a_), EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// الوسيطات: وسيطات ","? &")"
static ExprTy arguments_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, ARGUMENTS_TYPE, &res)) {
		_p->level--;
		return res;
	}
	KafIntT mark = _p->mark;

	{ // وسيطات ","? &")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* optVar{};
		ExprTy a_{};
		if (
			(a_ = args_rule(_p)) // وسيطات
			and
			(optVar = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			and
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, RPAR) // ")"
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	kafParserEngine_insertMemo(_p, mark, ARGUMENTS_TYPE, res);
	_p->level--;
	return res;
}


// كاف22: "اذا" انفصال
static void* kaf22(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "اذا" انفصال
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ExprTy a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, IF_KW)) // "اذا"
			and
			(a_ = disjunction_rule(_p)) // انفصال
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف24_حلقة0: ("اذا" انفصال)
static ASDLSeq* kaf24_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // ("اذا" انفصال)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var{};
		while ((var = kaf22(_p))) {
			res = var;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
/*
	لكل_اذا_بند:
		> "مزامنة" "لكل" اهداف_نجمة "في" ~ انفصال ("اذا" انفصال)*
		> "لكل" اهداف_نجمة "في" ~ انفصال ("اذا" انفصال)*
		> "مزامنة"? "لكل" (وحدة_او ("," وحدة_او)* ","?) !"في"
*/
static Comprehension* forIfClause_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	Comprehension* res{};
	KafIntT mark = _p->mark;

	{ // "مزامنة" "لكل" اهداف_نجمة "في" ~ انفصال ("اذا" انفصال)*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafIntT cutVar = 0;
		KafPToken* keyword{};
		KafPToken* keyword1{};
		KafPToken* keyword2{};
		ExprTy a_{};
		ExprTy b_{};
		ASDLExprSeq* c_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, ASYNC_KW)) // "مزامنة"
			and
			(keyword1 = kafParserEngine_expectToken(_p, FOR_KW)) // "لكل"
			and
			(a_ = starTargets_rule(_p)) // اهداف_نجمة
			and
			(keyword2 = kafParserEngine_expectToken(_p, IN_KW)) // "في"
			and
			(cutVar = 1)
			and
			(b_ = disjunction_rule(_p)) // انفصال
			and
			(c_ = (ASDLExprSeq*)kaf24_loop0(_p)) // ("اذا" انفصال)*
			) {
			//res_ = CHECK_VERSION(Comprehension*, 6, "المزامنة الضمنية", kafAST_comprehension(a_, b_, c, 1, _p->astMem));
			res = kafAST_comprehension(a_, b_, c_, 1, _p->astMem);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
		if (cutVar) { _p->level--; return nullptr; }
	}
	{ // "لكل" اهداف_نجمة "في" ~ انفصال ("اذا" انفصال)*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafIntT cutVar = 0;
		KafPToken* keyword{};
		KafPToken* keyword1{};
		ExprTy a_{};
		ExprTy b_{};
		ASDLExprSeq* c_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, FOR_KW)) // "لكل"
			and
			(a_ = starTargets_rule(_p)) // اهداف_نجمة
			and
			(keyword1 = kafParserEngine_expectToken(_p, IN_KW)) // "في"
			and
			(cutVar = 1)
			and
			(b_ = disjunction_rule(_p)) // انفصال
			and
			(c_ = (ASDLExprSeq*)kaf24_loop0(_p)) // ("اذا" انفصال)*
			) {
			res = kafAST_comprehension(a_, b_, c_, 0, _p->astMem);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
		if (cutVar) { _p->level--; return nullptr; }
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف23_حلقة1: لكل_اذا_بند
static ASDLSeq* kaf23_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // لكل_اذا_بند
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		Comprehension* a_{};
		while ((a_ = forIfClause_rule(_p))) {
			res = a_;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// لكل_اذا_بنود: لكل_اذا_بند+
static ASDLComprehensionSeq* forIfClauses_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLComprehensionSeq* res{};
	KafIntT mark = _p->mark;

	{ // لكل_اذا_بند+
		ASDLComprehensionSeq* a_{};
		if ((a_ = (ASDLComprehensionSeq*)kaf23_loop1(_p))) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// مميزة_ضمنية: "{" تعبير_اسمي لكل_اذا_بنود "}"
static ExprTy setComp_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "{" تعبير_اسمي لكل_اذا_بنود "}"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a{};
		ASDLComprehensionSeq* b{};
		if (
			(literal = kafParserEngine_expectToken(_p, LBRACE))  // '{'
			and
			(a = expression_rule(_p))  // تعبير // named_expression
			and
			(b = forIfClauses_rule(_p))  // لكل_اذا_بنود
			and
			(literal1 = kafParserEngine_expectToken(_p, RBRACE))  // '}'
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_setComp(a, b, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// فهرس_ضمني: "{" زوج لكل_اذا_بنود "}"
static ExprTy dictComp_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "{" زوج لكل_اذا_بنود "}"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		KeyValuePair* a_{};
		ASDLComprehensionSeq* b_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LBRACE)) // "{"
			and
			(a_ = kvPair_rule(_p)) // زوج
			and
			(b_ = forIfClauses_rule(_p)) // لكل_اذا_بنود
			and
			(literal1 = kafParserEngine_expectToken(_p, RBRACE)) // "}"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_dictComp(a_->key, a_->val, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// مصفوفة_ضمنية: "[" تعبير لكل_اذا_بنود "]"
static ExprTy listComp_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "[" تعبير لكل_اذا_بنود "]"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		ASDLComprehensionSeq* b_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LSQR)) // "["
			and
			(a_ = expression_rule(_p)) // تعبير
			and
			(b_ = forIfClauses_rule(_p)) // لكل_اذا_بنود
			and
			(literal1 = kafParserEngine_expectToken(_p, RSQR)) // "]"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_listComp(a_, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// زوج: تعبير ":" تعبير
static KeyValuePair* kvPair_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	KeyValuePair* res{};
	KafIntT mark = _p->mark;

	{ // تعبير ":" تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = expression_rule(_p)) // تعبير
			and
			(literal = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(b_ = expression_rule(_p)) // تعبير
			) {
			res = kafParserEngine_keyValuePair(_p, a_, b_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// زوج_نجمة_مضاعفة: "**" وحدة_او > زوج
static KeyValuePair* doubleStarKVPair_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	KeyValuePair* res{};
	KafIntT mark = _p->mark;

	{ // "**" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};

		if (
			(literal = kafParserEngine_expectToken(_p, DOUBLESTAR)) // "**"
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			res = kafParserEngine_keyValuePair(_p, nullptr, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // زوج
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KeyValuePair* a_{};
		if ((a_ = kvPair_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف22_حلقة0: "," زوج_نجمة_مضاعفة
static ASDLSeq* kaf22_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," زوج_نجمة_مضاعفة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KeyValuePair* element{};
		while (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element = doubleStarKVPair_rule(_p)) // زوج_نجمة_مضاعفة
			) {
			res = element;
			if (!res) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// كاف7_تجميع: زوج_نجمة_مضاعفة كاف22_حلقة0
static ASDLSeq* kaf7_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // زوج_نجمة_مضاعفة كاف22_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KeyValuePair* element{};
		ASDLSeq* seq{};
		if (
			(element = doubleStarKVPair_rule(_p)) // زوج_نجمة_مضاعفة
			and
			(seq = kaf22_loop0(_p)) // كاف22_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element, seq);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// زوج_نجمة_مضاعفة: ",".ازواج_نجمة_مضاعفة+ ","?
static ASDLSeq* doubleStarKVPairs_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // ",".زوج_نجمة_مضاعفة+ ","?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* literal{};
		ASDLSeq* a_{};
		if (
			(a_ = kaf7_gather(_p)) // ",".زوج_نجمة_مضاعفة+
			and
			(literal = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// مميزة: "{" تعبيرات_فرعية_نجمة "}"
static ExprTy set_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "{" تعبيرات_فرعية_نجمة "}"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLExprSeq* a{};
		if (
			(literal = kafParserEngine_expectToken(_p, LBRACE))  // "{"
			and
			(a = starSubExpressions_rule(_p))  // تعبيرات_فرعية_نجمة
			and
			(literal1 = kafParserEngine_expectToken(_p, RBRACE))  // "}"
			)
		{
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;

			res = kafAST_set(a , EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// فهرس: "{" ازواج_نجمة_مضاعفة? "}"
static ExprTy dict_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "{" ازواج_نجمة_مضاعفة? "}"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLSeq* a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LBRACE)) // "{"
			and
			(a_ = doubleStarKVPairs_rule(_p), !_p->errorIndicator) // ازواج_نجمة_مضاعفة?
			and
			(literal = kafParserEngine_expectToken(_p, RBRACE)) // "}"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_dict((ASDLExprSeq*)kafParserEngine_getKeys(_p, a_), (ASDLExprSeq*)kafParserEngine_getValues(_p, a_), EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// مصفوفة: "[" تعبيرات_فرعية_نجمة? "]"
static ExprTy list_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "[" تعبيرات_فرعية_نجمة? "]"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLExprSeq* a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LSQR)) // "["
			and
			(a_ = starSubExpressions_rule(_p), !_p->errorIndicator) // تعبيرات_فرعية_نجمة
			and
			(literal1 = kafParserEngine_expectToken(_p, RSQR)) // "]"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_list(a_, ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// نص_تنفيذي_تنسيق: *نص_تنفيذي_وسط* > نص_تنفيذي_مجال  
static ExprTy fStringFormatSpec_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // *نص_تنفيذي_وسط*
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		KafPToken* a_{};
		if ((a_ = kafParserEngine_expectToken(_p, FSTRINGMIDDLE))) {
			res = kafParserEngine_decodeConstantFromToken(_p, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // نص_تنفيذي_مجال  
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = fStringReplacementField_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف21حلقة0: نص_تنفيذي_تنسيق
static ASDLSeq* kaf21_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // نص_تنفيذي_تنسيق
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy var1{};
		while ((var1 = fStringFormatSpec_rule(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// نص_تنفيذي_تنسيق_كامل: ":" نص_تنفيذي_تنسيق*
static ResultTokenWithMetadata* fStringFullFormatSpec_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ResultTokenWithMetadata* res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // ":" نص_تنفيذي_تنسيق*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ASDLSeq* a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(a_ = kaf21_loop0(_p)) // // نص_تنفيذي_تنسيق*
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafParserEngine_setupFullFormatSpec(_p, literal, (ASDLExprSeq*)a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// نص_تنفيذي_تحويل: "!" *اسم*
static ResultTokenWithMetadata* fStringConversion_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ResultTokenWithMetadata* res{};
	KafIntT mark = _p->mark;

	{ // "!" *اسم*
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, EXCLAMATION)) // "!"
			and
			(a_ = kafParserEngine_nameToken(_p)) // *اسم*
			) {
			res = kafParserEngine_checkFStringConversion(_p, literal, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف20: تعبير_انتج > تعبيرات_نجمة
static ExprTy kaf20(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // تعبير_انتج
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = yieldExpr_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبيرات_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = starExpressions_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// نص_تنفيذي_مجال  : "{" (تعبير_انتج > تعبيرات_نجمة) "="? نص_تنفيذي_تحويل? نص_تنفيذي_تنسيق_كامل? "}"
static ExprTy fStringReplacementField_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "{" (تعبير_انتج > تعبيرات_نجمة) "="? نص_تنفيذي_تحويل? نص_تنفيذي_تنسيق_كامل? "}"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		ResultTokenWithMetadata* b_{};
		ResultTokenWithMetadata* c_{};
		KafPToken* d_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LBRACE)) // "{"
			and
			(a_ = kaf20(_p)) // تعبير_انتج > تعبير_نجمة
			and
			(d_ = kafParserEngine_expectToken(_p, EQUAL), !_p->errorIndicator) // "="?
			and
			(c_ = fStringConversion_rule(_p), !_p->errorIndicator) // نص_تنفيذي_تحويل?
			and
			(b_ = fStringFullFormatSpec_rule(_p), !_p->errorIndicator) // نص_تنفيذي_تنسيق_كامل?
			and
			(literal1 = kafParserEngine_expectToken(_p, RBRACE)) // "}"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafParserEngine_formattedValue(_p, a_, d_, c_, b_, literal1, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// نص_تنفيذي_وسط: نص_تنفيذي_مجال   > *نص_تنفيذي_وسط*
static ExprTy fStringMiddle_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // نص_تنفيذي_مجال  
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = fStringReplacementField_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // *نص_تنفيذي_وسط*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* a_{};
		if ((a_ = kafParserEngine_expectToken(_p, FSTRINGMIDDLE))) {
			res = kafParserEngine_constantFromToken(_p, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف20_حلقة0: نص_تنفيذي_وسط
static ASDLSeq* kaf20_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // (نص_تنفيذي > نص)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy var1{};
		while ((var1 = fStringMiddle_rule(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// نص_تنفيذي: *نص_تنفيذي_بداية* نص_تنفيذي_وسط* *نص_تنفيذي_نهاية
static ExprTy fString_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // *نص_تنفيذي_بداية* نص_تنفيذي_وسط* *نص_تنفيذي_نهاية*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* a_{};
		ASDLSeq* b_{};
		KafPToken* c_{};
		if (
			(a_ = kafParserEngine_expectToken(_p, FSTRINGSTART)) // "*نص_تنفيذي_بداية*"
			and
			(b_ = kaf20_loop0(_p)) // نص_تنفيذي_وسط*
			and
			(c_ = kafParserEngine_expectToken(_p, FSTRINGEND)) // "*نص_تنفيذي_نهاية*"
			) {
			res = kafParserEngine_joinedStr(_p, a_, (ASDLExprSeq*)b_, c_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// نص: *نص*
static ExprTy string_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // *نص*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* a_{};
		if ((a_ = (KafPToken*)kafParserEngine_stringToken(_p))) {
			res = kafParserEngine_constantFromString(_p, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف19: نص_تنفيذي > نص
static void* kaf19(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // نص_تنفيذي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = fString_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // نص
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = string_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف19_حلقة1: (نص_تنفيذي > نص)
static ASDLSeq* kaf19_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // (نص_تنفيذي > نص)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var1{};
		while ((var1 = kaf19(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// نصوص: (نص_تنفيذي > نص)+
static ExprTy strings_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, STRINGS_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // (نص_تنفيذي > نص)+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLExprSeq* a_{};
		if ((a_ = (ASDLExprSeq*)kaf19_loop1(_p))) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafParserEngine_concatenateStrings(_p, a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, STRINGS_TYPE, res);
	_p->level--;
	return res;

}


// كاف21: تعبير_فرعي_نجمة "," تعبيرات_فرعية_نجمة?
static ASDLExprSeq* kaf21(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLExprSeq* res{};
	KafIntT mark = _p->mark;

	{ // تعبيرات_فرعية_نجمة "," تعبيرات_فرعية_نجمة?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ASDLExprSeq* b_{};
		if (
			(a_ = starSubExpression_rule(_p)) // تعبير_فرعي_نجمة
			and
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(b_ = starSubExpressions_rule(_p), !_p->errorIndicator) // تعبيرات_فرعية_نجمة?
			) {
			res = (ASDLExprSeq*)kafParserEngine_seqInsertInFront(_p, a_, (ASDLSeq*)b_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// مترابطة: "(" [تعبير_فرعي_نجمة "," تعبيرات_فرعية_نجمة?] ")"
static ExprTy tuple_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "(" [تعبير_فرعي_نجمة "," تعبير_فرعي_نجمة?] ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLExprSeq* a_{}; // casted to ASDLExprSeq*
		if (
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(a_ = kaf21(_p), !_p->errorIndicator) // [تعبير_فرعي_نجمة ',' تعبيرات_فرعية_نجمة?]
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_tuple(a_, ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

static ExprTy kaf31(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res = nullptr;
	KafIntT mark = _p->mark;
	//{ // تعبير_إسناد
	//	if (_p->errorIndicator) { _p->level--; return nullptr; }

	//	ExprTy assignmentExpressionVar{};
	//	if (
	//		(assignmentExpressionVar = assignmentExpression_rule(_p))  // تعبير_إسناد
	//		) {
	//		res = assignmentExpressionVar;
	//		goto done;
	//	}
	//	_p->mark = mark;
	//}
	{ // تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy expressionVar{};
		if (
			(expressionVar = expression_rule(_p))  // تعبير
			) {
			res = expressionVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// تعبير_توليدي: "(" (تعبير_إسناد | تعبير) لكل_اذا_بنود ")"
static ExprTy genExpr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;
	{ // "(" (تعبير_إسناد | تعبير) لكل_اذا_بنود ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a{};
		ASDLComprehensionSeq* b{};
		if (
			(literal = kafParserEngine_expectToken(_p, LPAR))  // "("
			and
			(a = kaf31(_p))  // تعبير_إسناد | تعبير
			and
			(b = forIfClauses_rule(_p))  // لكل_اذا_بنود
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR))  // ")"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }


			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_generatorExp(a, b, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف29: تعبير_انتج > تعبير
static ExprTy kaf29(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // تعبير_انتج
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if (
			(a_ = yieldExpr_rule(_p)) // تعبير_انتج
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if (
			(a_ = expression_rule(_p)) // تعبير
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// مجموعة: "(" تعبير_انتج > تعبير ")"
static ExprTy group_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	{ // "(" تعبير_انتج > تعبير ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(a_ = kaf29(_p)) // تعبير_انتج > تعبير
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف28: مترابطة > مجموعة > تعبير_توليدي
static ExprTy kaf28(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	{ // مترابطة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy tupleVar{};
		if ((tupleVar = tuple_rule(_p))) {
			res = tupleVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // مجموعة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy groupVar{};
		if ((groupVar = group_rule(_p))) {
			res = groupVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير_توليدي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy genExprVar{};
		if ((genExprVar = genExpr_rule(_p))) {
			res = genExprVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف18: فهرس > مميزة > فهرس_ضمني
static ExprTy kaf18(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	{ // فهرس
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy dictVar{};
		if ((dictVar = dict_rule(_p))) {
			res = dictVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // مميزة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy setVar{};
		if (
			(setVar = set_rule(_p))  // set
			)
		{
			res = setVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // فهرس_ضمني
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy dictCompVar{};
		if ((dictCompVar = dictComp_rule(_p))) {
			res = dictCompVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // مميزة_ضمنية
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy setcompVar{};
		if (
			(setcompVar = setComp_rule(_p))  // مميزة_ضمنية
			)
		{
			res = setcompVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف17: مصفوفة > مصفوفة_ضمنية
static ExprTy kaf17(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	{ // مصفوفة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy listVar{};
		if ((listVar = list_rule(_p))) {
			res = listVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // مصفوفة_ضمنية
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy listCompVar{};
		if ((listCompVar = listComp_rule(_p))) {
			res = listCompVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف16 : *نص* > *نص_تنفيذي_بداية*
static void* kaf16(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // *نص*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* stringVar{};
		if (stringVar = kafParserEngine_stringToken(_p)) {
			res = stringVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // *نص_تنفيذي_بداية*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* fStringStart{};
		if ((fStringStart = kafParserEngine_expectToken(_p, FSTRINGSTART))) {
			res = fStringStart;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
/*
	جزء:
		> *اسم*
		> "صح"
		> "خطأ"
		> "عدم"
		> &(*نصوص* > *نص_تنفيذي_بداية*) نص
		> *عدد*
		> &"(" مترابطة
		> &"[" (مصفوفة > مصفوفة_ضمنية)
		> &"{" (فهرس > فهرس_ضمني)
*/
static ExprTy atom_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // *اسم*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy nameVar{};
		if ((nameVar = kafParserEngine_nameToken(_p))) {
			res = nameVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // "صح"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if ((keyword = kafParserEngine_expectToken(_p, TRUE_KW))) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_constant(KAF_TRUE, nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "خطأ"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if ((keyword = kafParserEngine_expectToken(_p, FALSE_KW))) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_constant(KAF_FALSE, nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "عدم"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if ((keyword = kafParserEngine_expectToken(_p, NONE_KW))) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_constant(KAF_NONE, nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // &(*نصوص* > *نص_تنفيذي_بداية*) نص
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy stringsVar{};
		if (
			kafParserEngine_lookahead(1, kaf16, _p)
			and
			(stringsVar = strings_rule(_p)) // نصوص
			) {
			res = stringsVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // *عدد*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy numberVar{};
		if ((numberVar = kafParserEngine_numberToken(_p))) {
			res = numberVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"(" (مترابطة > مجموعة)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy val{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, LPAR) // "("
			and
			(val = kaf28(_p)) // مترابطة > مجموعة > تعبير_توليدي
			) {
			res = val;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"[" (مصفوفة > مصفوفة_ضمنية)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy listVar{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, LSQR) // "["
			and
			(listVar = kaf17(_p)) // مصفوفة > مصفوفة_ضمنية
			) {
			res = listVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"{" (فهرس > فهرس_ضمني)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy dictVar{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, LBRACE) // "{"
			and
			(dictVar = kaf18(_p)) // فهرس > فهرس_ضمني
			) {
			res = dictVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;

}


// كاف15: ":" تعبير?
static ExprTy kaf15(KafParser* _p) {
	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	{ // ":" تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(a_ = expression_rule(_p), !_p->errorIndicator) // تعبير?
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// قاطع: تعبير? ":" تعبير? [":" تعبير?] > تعبير
static ExprTy slice_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		ExprTy c_{};
		if (
			(a_ = expression_rule(_p), !_p->errorIndicator) // تعبير?
			and
			(literal = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(b_ = expression_rule(_p), !_p->errorIndicator) // تعبير?
			and
			(c_ = kaf15(_p), !_p->errorIndicator) // [":" تعبير?]
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_slice(a_, b_, c_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = expression_rule(_p))) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف14: قاطع > تعبير_نجمي_
static void* kaf14(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // قاطع
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = slice_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير_نجمي_
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = starredExpression_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف18_حلقة0: "," (قاطع > تعبير_نجمة)
static ASDLSeq* kaf18_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," (قاطع > تعبير_نجمة)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		void* element{};
		while (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element = kaf14(_p)) // قاطع > تعبير_نجمة
			) {
			res = element;
			if (res == nullptr) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// كاف6_تجميع: (قاطع > تعبير_نجمة) كاف18_حلقة0
static ASDLSeq* kaf6_gather(KafParser* _p) {
	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // (قاطع > تعبير_نجمة) كاف18_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* element{};
		ASDLSeq* seq{};
		if (
			(element = kaf14(_p)) // قاطع > تعبير_نجمة
			and
			(seq = kaf18_loop0(_p)) // كاف18_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element, seq);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// قواطع: قاطع !"," > ",".(قاطع > تعبير_نجمة)+ ","?
static ExprTy slices_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // قاطع !","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if (
			(a_ = slice_rule(_p)) // قاطع
			and
			kafParserEngine_lookaheadWithInt(0, kafParserEngine_expectToken, _p, COMMA) // ","
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // ",".(قاطع > تعبير_نجمة)+ ","?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* optVar{};
		ASDLExprSeq* a_{};
		if (
			(a_ = (ASDLExprSeq*)kaf6_gather(_p)) // ",".(قاطع > تعبير_نجمة)+
			and
			(optVar = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_tuple(a_, ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;

}


static ExprTy primary_raw(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // اولي "." *اسم*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = primary_rule(_p)) // اولي
			and
			(literal = kafParserEngine_expectToken(_p, DOT)) // "."
			and
			(b_ = kafParserEngine_nameToken(_p)) // *اسم*
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_attribute(a_, b_->V.name.name, ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // أولي تعبير_توليدي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a{};
		ExprTy b{};
		if (
			(a = primary_rule(_p))  // أولي
			and
			(b = genExpr_rule(_p))  // تعبير_توليدي
			)
		{
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_call(a, (ASDLExprSeq*)kafParserEngine_singletonSeq(_p, b), nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // اولي "(" وسيطات? ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		void* b_{};
		if (
			(a_ = primary_rule(_p)) // اولي
			and
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(b_ = arguments_rule(_p), !_p->errorIndicator) // وسيطات?
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_call(a_, b_ ? ((ExprTy)b_)->V.call.args : nullptr,
				b_ ? ((ExprTy)b_)->V.call.keywords : nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // اولي "[" قواطع "]"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = primary_rule(_p)) // اولي
			and
			(literal = kafParserEngine_expectToken(_p, LSQR)) // "["
			and
			(b_ = slices_rule(_p)) // قواطع
			and
			(literal1 = kafParserEngine_expectToken(_p, RSQR)) // "]"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_subScript(a_, b_, ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // جزء
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy atom{};
		if (atom = atom_rule(_p)) {
			res = atom;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
/*
	Left-recursive
	اولي:
		> اولي "." *اسم*
		> اولي تعبير_توليدي
		> اولي "(" وسيطات? ")"
		> اولي "[" قواطع "]"
		> جزء
*/
static ExprTy primary_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, PRIMARY_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	KafIntT resMark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	while (true) {
		KafIntT var1 = kafParserEngine_updateMemo(_p, mark, PRIMARY_TYPE, res);
		if (var1) { _p->level--; return res; }

		_p->mark = mark;
		ExprTy raw = primary_raw(_p);

		if (_p->errorIndicator) { _p->level--; return nullptr; }
		if (raw == nullptr or _p->mark <= resMark) break;

		resMark = _p->mark;
		res = raw;
	}

	_p->mark = resMark;
	_p->level--;

	return res;
}


// اولي_انتظر: "انتظر" اولي > اولي
static ExprTy awaitPrimary_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, AWAIT_PRIMARY_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "انتظر" اولي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ExprTy a_{};

		if (
			(keyword = kafParserEngine_expectToken(_p, AWAIT_KW)) // "انتظر"
			and
			(a_ = primary_rule(_p)) // اولي
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			//res = CHECK_VERSION(ExprTy, 5, L"تعبير إنتظر", kafAST_await(a_, EXTRA)); // تمت إضافته فقط للإستفادة منه في المستقبل في حال الحاجة
			res = kafAST_await(a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // اولي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy primaryVar{};
		if (primaryVar = primary_rule(_p)) {
			res = primaryVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, AWAIT_PRIMARY_TYPE, res);
	_p->level--;
	return res;
}


// أس: اولي_انتظر "^" معامل > اولي_انتظر
static ExprTy power_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // اولي_انتظر "^" معامل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = awaitPrimary_rule(_p)) // اولي_انتظر
			and
			(literal = kafParserEngine_expectToken(_p, CIRCUMFLEX)) // "^"
			and
			(b_ = factor_rule(_p)) // معامل
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::Pow, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // اولي_انتظر
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy awaitPrimaryVar{};
		if (awaitPrimaryVar = awaitPrimary_rule(_p)) {
			res = awaitPrimaryVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// معامل: "+" معامل > "-" معامل > "~" > أس
static ExprTy factor_rule(KafParser* _p) {
	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, FACTOR_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "+" معامل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, PLUS)) // "+"
			and
			(a_ = factor_rule(_p)) // معامل
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_unaryOp(UnaryOp_::UAdd, a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "-" معامل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, MINUS)) // "-"
			and
			(a_ = factor_rule(_p)) // معامل
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_unaryOp(UnaryOp_::USub, a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "~" معامل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a{};
		if (
			(literal = kafParserEngine_expectToken(_p, TILDE))  // "~"
			and
			(a = factor_rule(_p))  // معامل
			)
		{
			KafPToken *token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_unaryOp(UnaryOp_::Invert, a, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // أس
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy power{};
		if (power = power_rule(_p)) {
			res = power;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, FACTOR_TYPE, res);
	_p->level--;
	return res;
}


static ExprTy term_raw(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // حد "*" معامل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = term_rule(_p)) // حد
			and
			(literal = kafParserEngine_expectToken(_p, STAR)) // "*"
			and
			(b_ = factor_rule(_p)) // معامل
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::Mult, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // حد "/" معامل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = term_rule(_p)) // حد
			and
			(literal = kafParserEngine_expectToken(_p, SLASH)) // "/"
			and
			(b_ = factor_rule(_p)) // معامل
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::Div, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // حد "/*" معامل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = term_rule(_p)) // حد
			and
			(literal = kafParserEngine_expectToken(_p, SLASHSTAR)) // "/*"
			and
			(b_ = factor_rule(_p)) // معامل
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::FloorDiv, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // حد "//" معامل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = term_rule(_p)) // حد
			and
			(literal = kafParserEngine_expectToken(_p, DOUBLESLASH)) // "//"
			and
			(b_ = factor_rule(_p)) // معامل
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::Mod, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // معامل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy factorVar{};
		if (factorVar = factor_rule(_p)) {
			res = factorVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
/*
	Left-recursive
	حد:
		> حد "*" معامل
		> حد "/" معامل
		> حد "/*" معامل
		> حد "//" معامل
		> معامل
*/
static ExprTy term_rule(KafParser* _p) {
	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, TERM_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	KafIntT resMark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	while (true) {
		KafIntT var1 = kafParserEngine_updateMemo(_p, mark, TERM_TYPE, res);
		if (var1) { _p->level--; return res; }

		_p->mark = mark;
		ExprTy raw = term_raw(_p);

		if (_p->errorIndicator) { _p->level--; return nullptr; }
		if (raw == nullptr or _p->mark <= resMark) break;

		resMark = _p->mark;
		res = raw;
	}

	_p->mark = resMark;
	_p->level--;

	return res;
}


static ExprTy sum_raw(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // جمع "+" حد
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = sum_rule(_p)) // جمع
			and
			(literal = kafParserEngine_expectToken(_p, PLUS))  // "+"
			and
			(b_ = term_rule(_p)) // حد
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::Add, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // جمع "-" حد
		if (_p->errorIndicator) {
			_p->level--;
			return nullptr;
		}
		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = sum_rule(_p)) // جمع
			and
			(literal = kafParserEngine_expectToken(_p, MINUS))  // "-"
			and
			(b_ = term_rule(_p)) // حد
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::Sub, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // حد
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy termVar{};
		if (termVar = term_rule(_p)) {
			res = termVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// Left-recursive
// جمع: جمع "+" حد > جمع "-" حد > حد
static ExprTy sum_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, SUM_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	KafIntT resMark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	while (true) {
		KafIntT var1 = kafParserEngine_updateMemo(_p, mark, SUM_TYPE, res);
		if (var1) { _p->level--; return res; }

		_p->mark = mark;
		ExprTy raw = sum_raw(_p);

		if (_p->errorIndicator) { _p->level--; return nullptr; }
		if (raw == nullptr or _p->mark <= resMark) break;

		resMark = _p->mark;
		res = raw;
	}

	_p->mark = resMark;
	_p->level--;

	return res;
}


static ExprTy shiftExpr_raw(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // تعبير_ازاحة "<<" جمع
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = shiftExpr_rule(_p)) // تعبير_ازاحة
			and
			(literal = kafParserEngine_expectToken(_p, LSHIFT))  // "<<"
			and
			(b_ = sum_rule(_p)) // جمع
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::LShift, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير_ازاحة ">>" جمع
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = shiftExpr_rule(_p)) // تعبير_ازاحة
			and
			(literal = kafParserEngine_expectToken(_p, RSHIFT))  // ">>"
			and
			(b_ = sum_rule(_p)) // جمع
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::RShift, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // جمع
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy sumVar{};
		if (sumVar = sum_rule(_p)) {
			res = sumVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// Left-recursive
// تعبير_ازاحة: تعبير_ازاحة "<<" جمع > تعبير_ازاحة ">>" جمع > جمع
static ExprTy shiftExpr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, SHIFT_EXPR_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	KafIntT resMark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	while (true) {
		KafIntT var1 = kafParserEngine_updateMemo(_p, mark, SHIFT_EXPR_TYPE, res);
		if (var1) { _p->level--; return res; }

		_p->mark = mark;
		ExprTy raw = shiftExpr_raw(_p);

		if (_p->errorIndicator) { _p->level--; return nullptr; }
		if (raw == nullptr or _p->mark <= resMark) break;

		resMark = _p->mark;
		res = raw;
	}

	_p->mark = resMark;
	_p->level--;

	return res;
}


static ExprTy bitwiseAnd_raw(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // وحدة_و "&" تعبير_ازاحة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = bitwiseAnd_rule(_p)) // وحدة_و
			and
			(literal = kafParserEngine_expectToken(_p, AMPER))  // "&"
			and
			(b_ = shiftExpr_rule(_p)) // تعبير_ازاحة
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::BitAnd, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير_ازاحة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy shiftExpr{};
		if (shiftExpr = shiftExpr_rule(_p)) {
			res = shiftExpr;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// Left-recursive
// وحدة_و: وحدة_و "&" تعبير_ازاحة > تعبير_ازاحة
static ExprTy bitwiseAnd_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, BITWISE_AND_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	KafIntT resMark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	while (true) {
		KafIntT var1 = kafParserEngine_updateMemo(_p, mark, BITWISE_AND_TYPE, res);
		if (var1) { _p->level--; return res; }

		_p->mark = mark;
		ExprTy raw = bitwiseAnd_raw(_p);

		if (_p->errorIndicator) { _p->level--; return nullptr; }
		if (raw == nullptr or _p->mark <= resMark) break;

		resMark = _p->mark;
		res = raw;
	}

	_p->mark = resMark;
	_p->level--;

	return res;
}


static ExprTy bitwiseXOr_raw(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // وحدة_او_فقط "*|" وحدة_و
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = bitwiseXOr_rule(_p)) // وحدة_او_فقط
			and
			(literal = kafParserEngine_expectToken(_p, STARVBAR))  // "*|"
			and
			(b_ = bitwiseAnd_rule(_p)) // وحدة_و
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::BitXor, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_و
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy bitwiseAnd{};
		if (bitwiseAnd = bitwiseAnd_rule(_p)) {
			res = bitwiseAnd;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// Left-recursive
// وحدة_او_فقط: وحدة_او_فقط "*|" وحدة_و > وحدة_و
static ExprTy bitwiseXOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, BITWISE_XOR_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	KafIntT resMark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	while (true) {
		KafIntT var1 = kafParserEngine_updateMemo(_p, mark, BITWISE_XOR_TYPE, res);
		if (var1) { _p->level--; return res; }

		_p->mark = mark;
		ExprTy raw_ = bitwiseXOr_raw(_p);

		if (_p->errorIndicator) { _p->level--; return nullptr; }
		if (raw_ == nullptr or _p->mark <= resMark) break;

		resMark = _p->mark;
		res = raw_;
	}

	_p->mark = resMark;
	_p->level--;

	return res;
}


static ExprTy bitwiseOr_raw(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // وحدة_او "|" وحدة_او_فقط
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			and
			(literal = kafParserEngine_expectToken(_p, VBAR))  // "|"
			and
			(b_ = bitwiseXOr_rule(_p)) // وحدة_او_فقط
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_binOp(a_, Operator_::BitOr, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_او_فقط
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy bitwiseXOr{};
		if (bitwiseXOr = bitwiseXOr_rule(_p)) {
			res = bitwiseXOr;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// Left-recursive
// وحدة_او: وحدة_او "|" وحدة_او_فقط > وحدة_او_فقط
static ExprTy bitwiseOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, BITWISE_OR_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	KafIntT resMark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}

	while (true) {
		KafIntT var1 = kafParserEngine_updateMemo(_p, mark, BITWISE_OR_TYPE, res);
		if (var1) { _p->level--; return res; }

		_p->mark = mark;
		ExprTy raw = bitwiseOr_raw(_p);

		if (_p->errorIndicator) { _p->level--; return nullptr; }
		if (raw == nullptr or _p->mark <= resMark) break;

		resMark = _p->mark;
		res = raw;
	}

	_p->mark = resMark;
	_p->level--;

	return res;
}


// وحدة_او_هو: "هو" وحدة_او
static CompExprPair* isBitwiseOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	CompExprPair* res{};
	KafIntT mark = _p->mark;

	{ // "هو" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ExprTy a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, IS_KW))  // "هو"
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			res = kafParserEngine_compExprPair(_p, CmpOp_::Is, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// وحدة_او_هل_ليس: "هو" "ليس" وحدة_او
static CompExprPair* isNotBitwiseOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	CompExprPair* res{};
	KafIntT mark = _p->mark;

	{ // "هو" "ليس" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* keyword1{};
		ExprTy a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, IS_KW))  // "هو"
			and
			(keyword1 = kafParserEngine_expectToken(_p, NOT_KW))  // "ليس"
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			res = kafParserEngine_compExprPair(_p, CmpOp_::IsNot, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// وحدة_او_في: "في" وحدة_او
static CompExprPair* inBitwiseOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	CompExprPair* res{};
	KafIntT mark = _p->mark;

	{ // "في" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ExprTy a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, IN_KW))  // "في"
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			res = kafParserEngine_compExprPair(_p, CmpOp_::In, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// وحدة_او_ليس_في: "ليس" "في" وحدة_او
static CompExprPair* notInBitwiseOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	CompExprPair* res{};
	KafIntT mark = _p->mark;

	{ // "ليس" "في" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* keyword1{};
		ExprTy a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, NOT_KW))  // "ليس"
			and
			(keyword1 = kafParserEngine_expectToken(_p, IN_KW))  // "في"
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			res = kafParserEngine_compExprPair(_p, CmpOp_::NotIn, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// وحدة_او_اكبر_من: ">" وحدة_او
static CompExprPair* greaterThanBitwiseOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	CompExprPair* res{};
	KafIntT mark = _p->mark;

	{ // ">" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LESSTHAN))  // ">"
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			res = kafParserEngine_compExprPair(_p, CmpOp_::GreaterThan, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// وحدة_او_اكبر_من_يساوي: ">=" وحدة_او
static CompExprPair* greaterThanEqBitwiseOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	CompExprPair* res{};
	KafIntT mark = _p->mark;

	{ // ">=" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal_{};
		ExprTy a_{};
		if (
			(literal_ = kafParserEngine_expectToken(_p, GREATEREQUAL))  // ">="
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			res = kafParserEngine_compExprPair(_p, CmpOp_::GreaterThanEq, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// وحدة_او_اصغر_من: "<" وحدة_او
static CompExprPair* lessThanBitwiseOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	CompExprPair* res{};
	KafIntT mark = _p->mark;

	{ // "<" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, GREATERTHAN))  // "<"
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			res = kafParserEngine_compExprPair(_p, CmpOp_::LessThan, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// وحدة_او_اصغر_من_يساوي: "<=" وحدة_او
static CompExprPair* lessThanEqBitwiseOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	CompExprPair* res{};
	KafIntT mark = _p->mark;

	{ // "<=" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LESSEQUAL))  // "<="
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			res = kafParserEngine_compExprPair(_p, CmpOp_::LessThanEq, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// وحدة_او_لا_يساوي: "!=" وحدة_او
static CompExprPair* notEqBitwiseOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	CompExprPair* res{};
	KafIntT mark = _p->mark;

	{ // "!=" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, NOTEQUAL))  // "!=" // from _tmp_89_rule but it's not nessesary
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			res = kafParserEngine_compExprPair(_p, CmpOp_::NotEq, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// وحدة_او_يساوي: "==" وحدة_او
static CompExprPair* eqBitwiseOr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	CompExprPair* res{};
	KafIntT mark = _p->mark;

	{ // "==" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, EQUALEQUAL))  // "=="
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			res = kafParserEngine_compExprPair(_p, CmpOp_::Equal, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


/*
	عملية_مقارنة_وحدة:
		> وحدة_او_مساوي
		> وحدة_او_لا_يساوي
		> وحدة_او_اصغر_من_يساوي
		> وحدة_او_اصغر_من
		> وحدة_او_اكبر_من_يساوي
		> وحدة_او_اكبر_من
		> وحدة_او_ليس_في
		> وحدة_او_في
		> وحدة_او_هل_ليس
		> وحدة_او_هل
*/
static CompExprPair* compareOpBitwiseOrPair_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	CompExprPair* res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // وحدة_او_مساوي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		CompExprPair* eqBitwise{};
		if ((eqBitwise = eqBitwiseOr_rule(_p))) {
			res = eqBitwise;
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_او_لا_يساوي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		CompExprPair* notEqBitwise{};
		if ((notEqBitwise = notEqBitwiseOr_rule(_p))) {
			res = notEqBitwise;
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_او_اصغر_من_يساوي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		CompExprPair* lteBitwise{};
		if ((lteBitwise = lessThanEqBitwiseOr_rule(_p))) {
			res = lteBitwise;
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_او_اصغر_من
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		CompExprPair* ltBitwise{};
		if ((ltBitwise = lessThanBitwiseOr_rule(_p))) {
			res = ltBitwise;
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_او_اكبر_من_يساوي
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		CompExprPair* gteBitwise{};
		if ((gteBitwise = greaterThanEqBitwiseOr_rule(_p))) {
			res = gteBitwise;
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_او_اكبر_من
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		CompExprPair* gtBitwise{};
		if ((gtBitwise = greaterThanBitwiseOr_rule(_p))) {
			res = gtBitwise;
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_او_ليس_في
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		CompExprPair* notInBitwise{};
		if ((notInBitwise = notInBitwiseOr_rule(_p))) {
			res = notInBitwise;
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_او_في
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		CompExprPair* inBitwise{};
		if ((inBitwise = inBitwiseOr_rule(_p))) {
			res = inBitwise;
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_او_هل_ليس
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		CompExprPair* isNotBitwise{};
		if ((isNotBitwise = isNotBitwiseOr_rule(_p))) {
			res = isNotBitwise;
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_او_هل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		CompExprPair* isBitwise{};
		if ((isBitwise = isBitwiseOr_rule(_p))) {
			res = isBitwise;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف17_حلقة1: عملية_مقارنة_وحدة
static ASDLSeq* kaf17_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // عملية_مقارنة_وحدة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		CompExprPair* coboPair{};
		while ((coboPair = compareOpBitwiseOrPair_rule(_p))) {
			res = coboPair;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// مقارنة: وحدة_او عملية_مقارنة_وحدة+ > وحدة_او
static ExprTy comparison_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // وحدة_او عملية_مقارنة_وحدة+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		ASDLSeq* b_{};
		if (
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			and
			(b_ = kaf17_loop1(_p)) // وحدة_او عملية_مقارنة_وحدة+
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_compare(a_, (ASDLIntSeq*)kafParserEngine_getCmpOps(_p, b_),
				kafParserEngine_getExprs(_p, b_), EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy bitwiseOr{};
		if ((bitwiseOr = bitwiseOr_rule(_p))) {
			res = bitwiseOr;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// عكس: "ليس" عكس > مقارنة
static ExprTy inversion_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, INVERSION_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "ليس" عكس
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ExprTy a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, NOT_KW)) // "ليس"
			and
			(a_ = inversion_rule(_p)) // عكس
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_unaryOp(UnaryOp_::Not, a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // مقارنة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy comparisonVar{};
		if (comparisonVar = comparison_rule(_p)) {
			res = comparisonVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, INVERSION_TYPE, res);
	_p->level--;
	return res;
}


// كاف13: "," عكس
static void* kaf13(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark_ = _p->mark;

	{ // "و" عكس
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword_{};
		ExprTy a_{};
		if (
			(keyword_ = kafParserEngine_expectToken(_p, AND_KW)) // "و"
			and
			(a_ = inversion_rule(_p)) // عكس
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark_;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// كاف16_حلقة1: ("و" عكس)
static ASDLSeq* kaf16_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // ("و" عكس)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var1{};
		while ((var1 = kaf13(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// اتصال: عكس ("و" عكس)+ > عكس
static ExprTy conjuction_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, CONJUCTION_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // عكس ("و" عكس)+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		ASDLSeq* b_{};
		if (
			(a_ = inversion_rule(_p)) // عكس
			and
			(b_ = kaf16_loop1(_p)) // ("و" عكس)+
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_boolOp(BoolOp_::And, (ASDLExprSeq*)kafParserEngine_seqInsertInFront(_p, a_, b_), EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // عكس
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy inversionVar{};
		if (inversionVar = inversion_rule(_p)) {
			res = inversionVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, CONJUCTION_TYPE, res);
	_p->level--;
	return res;
}


// كاف12: "او" اتصال
static void* kaf12(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "او" اتصال
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword_{};
		ExprTy a_{};
		if (
			(keyword_ = kafParserEngine_expectToken(_p, OR_KW)) // "او"
			and
			(a_ = conjuction_rule(_p)) // اتصال
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// كاف15_حلقة1: ("او" اتصال)
static ASDLSeq* kaf15_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // ("او" اتصال)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var1{};
		while ((var1 = kaf12(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// انفصال: اتصال ("او" اتصال)+ > اتصال
static ExprTy disjunction_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, DISJUCTION_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // اتصال ("او" اتصال)+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		ASDLSeq* b_{};
		if (
			(a_ = conjuction_rule(_p)) // اتصال
			and
			(b_ = kaf15_loop1(_p)) // ("او" اتصال)+
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_boolOp(BoolOp_::Or, (ASDLExprSeq*)kafParserEngine_seqInsertInFront(_p, a_, b_), EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // اتصال
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy conjuctionVar{};
		if (conjuctionVar = conjuction_rule(_p)) {
			res = conjuctionVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, DISJUCTION_TYPE, res);
	_p->level--;
	return res;
}


/*
	تعبير:
		> انفصال "اذا" انفصال "والا" تعبير
		> انفصال
*/
static ExprTy expression_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, EXPRESSION_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // انفصال "اذا" انفصال "والا" تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* keyword1{};
		ExprTy a_{};
		ExprTy b_{};
		ExprTy c_{};
		if (
			(a_ = disjunction_rule(_p)) // انفصال
			and
			(keyword = kafParserEngine_expectToken(_p, IF_KW)) // "اذا"
			and
			(b_ = disjunction_rule(_p)) // انفصال
			and
			(keyword1 = kafParserEngine_expectToken(_p, ELSE_KW)) // "والا"
			and
			(c_ = expression_rule(_p)) // تعبير
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_ifExpr(b_, a_, c_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // انفصال
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy disjunctionVar{};
		if (disjunctionVar = disjunction_rule(_p)) {
			res = disjunctionVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // دالة خطية
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy lambdefVar{};
		if (
			(lambdefVar = lambdef_rule(_p))  // lambdef
			) {
			res = lambdefVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, EXPRESSION_TYPE, res);
	_p->level--;
	return res;
}


// كاف11: "," تعبير
static void* kaf11(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "," تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};

		if (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(a_ = expression_rule(_p)) // تعبير
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// كاف14_حلقة1: ("," تعبير)
static ASDLSeq* kaf14_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // ("," تعبير)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var1{};
		while ((var1 = kaf11(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// تعبيرات: تعبير ("," تعبير)+ ","? > تعبير "," > تعبير
static ExprTy expressions_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // تعبير("," تعبير)+ ","?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* optVar{};
		ExprTy a_{};
		ASDLSeq* b_{};
		if (
			(a_ = expression_rule(_p)) // تعبير
			and
			(b_ = kaf14_loop1(_p)) // ("," تعبير)+
			and
			(optVar = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_tuple((ASDLExprSeq*)kafParserEngine_seqInsertInFront(_p, a_, b_), Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير ","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal_{};
		ExprTy a_{};
		if (
			(a_ = expression_rule(_p)) // تعبير
			and
			(literal_ = kafParserEngine_expectToken(_p, COMMA)) // ","
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_tuple((ASDLExprSeq*)kafParserEngine_singletonSeq(_p, a_), ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير
		if (_p->errorIndicator) {
			_p->level--;
			return nullptr;
		}
		ExprTy expressionVar{};
		if ((expressionVar = expression_rule(_p))) // تعبير
		{
			res = expressionVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// تعبير_فرعي_نجمة: "*" وحدة_او > تعبير
static ExprTy starSubExpression_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "*" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, STAR)) // "*"
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_star(a_, ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy exprVar{};
		if ((exprVar = expression_rule(_p))) {
			res = exprVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف13_حلقة0: "," تعبير_فرعي_نجمة
static ASDLSeq* kaf13_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," تعبير_فرعي_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal_{};
		ExprTy element_{};
		while (
			(literal_ = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element_ = starSubExpression_rule(_p)) // تعبير_فرعي_نجمة
			) {
			res = element_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// كاف5_تجميع: تعبير_فرعي_نجمة كاف13_حلقة0
static ASDLSeq* kaf5_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // تعبير_فرعي_نجمة كاف13_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy element{};
		ASDLSeq* seq{};
		if (
			(element = starSubExpression_rule(_p)) // تعبير_فرعي_نجمة
			and
			(seq = kaf13_loop0(_p)) // كاف13_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element, seq);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// تعبيرات_فرعية_نجمة: ",".تعبير_فرعي_نجمة+ ","?
static ASDLExprSeq* starSubExpressions_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLExprSeq* res{};
	KafIntT mark = _p->mark;

	{ // ",".تعبير_فرعي_نجمة+ ","?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* optVar{};
		ASDLExprSeq* a_{};
		if (
			(a_ = (ASDLExprSeq*)kaf5_gather(_p)) // ",".تعبير_فرعي_نجمة+
			and
			(optVar = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// تعبير_نجمة: "*" وحدة_او > تعبير
static ExprTy starExpression_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, STAR_EXPRESSION_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "*" وحدة_او
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, STAR)) // "*"
			and
			(a_ = bitwiseOr_rule(_p)) // وحدة_او
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_star(a_, ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy expressionVar{};
		if (expressionVar = expression_rule(_p)) {
			res = expressionVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, STAR_EXPRESSION_TYPE, res);
	_p->level--;
	return res;
}


// كاف10: "," تعبير_نجمة
static void* kaf10(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "," تعبير_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};

		if (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(a_ = starExpression_rule(_p)) // تعبير_نجمة
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// كاف12_حلقة1: ("," تعبير_نجمة)
static ASDLSeq* kaf12_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // ("," تعبير_نجمة)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var1{};
		while ((var1 = kaf10(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
/*
	تعبيرات_نجمة:
		> تعبير_نجمة ("," تعبير_نجمة)+ ","?
		> تعبير_نجمة ","
		> تعبير_نجمة
*/
static ExprTy starExpressions_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // تعبير_نجمة ("," تعبير_نجمة)+ ","?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* optVar{};
		ExprTy a_{};
		ASDLSeq* b_{};
		if (
			(a_ = starExpression_rule(_p)) // تعبير_نجمة
			and
			(b_ = kaf12_loop1(_p)) // ("," تعبير_نجمة)+
			and
			(optVar = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_tuple((ASDLExprSeq*)kafParserEngine_seqInsertInFront(_p, a_, b_), ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير_نجمة ","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(a_ = starExpression_rule(_p)) // تعبير_نجمة
			and
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_tuple((ASDLExprSeq*)kafParserEngine_singletonSeq(_p, a_), ExprContext_::Load, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبير_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy starExpression{};
		if (starExpression = starExpression_rule(_p)) {
			res = starExpression;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// تعبير_انتج: "انتج" "من" تعبير > "انتج" تعبيرات_نجمة?
static ExprTy yieldExpr_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "انتج" "من" تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* keyword1{};
		ExprTy a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, YIELD_KW)) // "انتج"
			and
			(keyword = kafParserEngine_expectToken(_p, FROM_KW)) // "من"
			and
			(a_ = expression_rule(_p)) // تعبير
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_yieldFrom(a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "انتج" تعبيرات_نجمة?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ExprTy a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, YIELD_KW)) // "انتج"
			and
			(a_ = starExpressions_rule(_p), !_p->errorIndicator) // تعبيرات_نجمة?
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_yield(a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف9: "," > ")" > ":"
static void* kaf9(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	KafPToken* res{};
	KafIntT mark = _p->mark;

	{ // ","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, COMMA))) {
			res = literal;
			goto done;
		}
		_p->mark = mark;
	}
	{ // ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, RPAR))) {
			res = literal;
			goto done;
		}
		_p->mark = mark;
	}
	{ // ":"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, COLON))) {
			res = literal;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
/*
	عند_عنصر:
		> تعبير "ك" هدف_نجمة &("," > ")" > ":")
		> تعبير
*/
static WithItemTy withItem_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	WithItemTy res_{};
	KafIntT mark_ = _p->mark;

	{ // تعبير "ك" هدف_نجمة &("," > ")" > ":")
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = expression_rule(_p)) // تعبير
			and
			(keyword = kafParserEngine_expectToken(_p, AS_KW)) // "ك"
			and
			(b_ = starTarget_rule(_p)) // هدف_نجمة
			and
			kafParserEngine_lookahead(1, kaf9, _p)
			) {
			res_ = kafAST_withItem(a_, b_, _p->astMem);
			if (res_ == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark_;
	}
	{ // تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = expression_rule(_p))) {
			res_ = kafAST_withItem(a_, nullptr, _p->astMem);
			if (res_ == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark_;
	}

	res_ = nullptr;
done:
	_p->level--;
	return res_;
}


// كاف11_حلقة0: "," عند_عنصر
static ASDLSeq* kaf11_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," عند_عنصر
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal_{};
		WithItemTy element_{};
		while (
			(literal_ = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element_ = withItem_rule(_p)) // عند_عنصر
			) {
			res = element_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// كاف4_تجميع: عند_عنصر كاف11_حلقة0
static ASDLSeq* kaf4_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // عند_عنصر كاف11_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		WithItemTy element{};
		ASDLSeq* seq{};
		if (
			(element = withItem_rule(_p)) // عند_عنصر
			and
			(seq = kaf11_loop0(_p)) // كاف11_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element, seq);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
/*
	حالة_عند:
		> "عند" "(" ",".عند_عنصر+ ","? ")" ":" كتلة
		> "عند" ",".عند_عنصر+ ":" كتلة
		> "مزامنة" "عند" "(" ",".عند_عنصر+ ","? ")" ":" كتلة
		> "مزامنة" "عند" ",".عند_عنصر+ ":" كتلة
*/
static StmtTy withStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "عند" "(" ",".عند_عنصر+ ","? ")" ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		KafPToken* keyword{};
		KafPToken* literal{};
		KafPToken* literal1{};
		KafPToken* literal2{};
		void* optVar;
		ASDLWithItemSeq* a_{};
		ASDLStmtSeq* b_{};

		if (
			(keyword = kafParserEngine_expectToken(_p, WITH_KW)) // "عند"
			and
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(a_ = (ASDLWithItemSeq*)kaf4_gather(_p)) // ",".عند_عنصر+
			and
			(optVar = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			and
			(literal2 = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(b_ = block_rule(_p)) // كتلة
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_with(a_, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "عند" ",".عند_عنصر+ ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		KafPToken* keyword{};
		KafPToken* literal{};
		ASDLWithItemSeq* a_{};
		ASDLStmtSeq* b_{};

		if (
			(keyword = kafParserEngine_expectToken(_p, WITH_KW)) // "عند"
			and
			(a_ = (ASDLWithItemSeq*)kaf4_gather(_p)) // ",".عند_عنصر+
			and
			(literal = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(b_ = block_rule(_p)) // كتلة
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_with(a_, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "مزامنة" "عند" "(" ",".عند_عنصر+ ","? ")" ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		KafPToken* keyword{};
		KafPToken* keyword1{};
		KafPToken* literal{};
		KafPToken* literal1{};
		KafPToken* literal2{};
		void* optVar;
		ASDLWithItemSeq* a_{};
		ASDLStmtSeq* b_{};

		if (
			(keyword = kafParserEngine_expectToken(_p, ASYNC_KW)) // "مزامنة"
			and
			(keyword1 = kafParserEngine_expectToken(_p, WITH_KW)) // "عند"
			and
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(a_ = (ASDLWithItemSeq*)kaf4_gather(_p)) // ",".عند_عنصر+
			and
			(optVar = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			and
			(literal2 = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(b_ = block_rule(_p)) // كتلة
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_asyncWith(a_, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "مزامنة" "عند" ",".عند_عنصر+ ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		KafPToken* keyword{};
		KafPToken* keyword1{};
		KafPToken* literal{};
		ASDLWithItemSeq* a_{};
		ASDLStmtSeq* b_{};

		if (
			(keyword = kafParserEngine_expectToken(_p, ASYNC_KW)) // "مزامنة"
			and
			(keyword1 = kafParserEngine_expectToken(_p, WITH_KW)) // "عند"
			and
			(a_ = (ASDLWithItemSeq*)kaf4_gather(_p)) // ",".عند_عنصر+
			and
			(literal = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(b_ = block_rule(_p)) // كتلة
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_asyncWith(a_, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

/*
	كتلة_خلل_نجمة:
		| "خلل" "*" تعبير ["ك" اسم] ":" كتلة
*/
static ExcepthandlerTy exceptStarBlock_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExcepthandlerTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "خلل" "*" تعبير ["ك" اسم] ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLStmtSeq* b{};
		ExprTy e{};
		void* t{};
		if (
			(keyword = kafParserEngine_expectToken(_p, EXCEPT_KW))  // "خلل"
			and
			(literal = kafParserEngine_expectToken(_p, STAR))  // "*"
			and
			(e = expression_rule(_p))  // تعبير
			and
			(t = kaf7(_p), !_p->errorIndicator)  // ["ك" اسم]
			and
			(literal1 = kafParserEngine_expectToken(_p, COLON))  // ":"
			and
			(b = block_rule(_p))  // block
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_exceptHandler(e, (t) ? ((ExprTy)t)->V.name.name : nullptr, b, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف31_حلقة1: كتلة_خلل_نجمة
static ASDLSeq* kaf31_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // كتلة_خلل_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExcepthandlerTy var1{};
		while ((var1 = exceptStarBlock_rule(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
/*
// كتلة_خلل:
	| "خلل" تعبير ["ك" اسم] ":" كتلة
	| "خلل" ":" كتلة
*/
static ExcepthandlerTy exceptBlock_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExcepthandlerTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "خلل" تعبير ["ك" اسم] ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		ASDLStmtSeq* b{};
		ExprTy e{};
		void* t{};
		if (
			(keyword = kafParserEngine_expectToken(_p, EXCEPT_KW))  // "خلل"
			and
			(e = expression_rule(_p))  // تعبير
			and
			(t = kaf7(_p), !_p->errorIndicator)  // ["ك" اسم]
			and
			(literal = kafParserEngine_expectToken(_p, COLON))  // ":"
			and
			(b = block_rule(_p))  // كتلة
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_exceptHandler(e, (t) ? ((ExprTy)t)->V.name.name : nullptr, b, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "خلل" ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		ASDLStmtSeq* b{};
		if (
			(keyword = kafParserEngine_expectToken(_p, EXCEPT_KW))  // "خلل"
			and
			(literal = kafParserEngine_expectToken(_p, COLON))  // ":"
			and
			(b = block_rule(_p))  // كتلة
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }
			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_exceptHandler(nullptr, nullptr, b, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف30_حلقة1: كتلة_خلل
static ASDLSeq* kaf30_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // كتلة_خلل_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExcepthandlerTy var1{};
		while ((var1 = exceptBlock_rule(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
/*
حالة_حاول:
	| "حاول" ":" كتلة كتلة_النهاية
	| "حاول" ":" كتلة كتلة_خلل+ كتلة_والا? كتلة_النهاية?
	| "حاول" ":" كتلة كتلة_خلل_نجمة+ كتلة_والا? كتلة_النهاية?
*/
static StmtTy tryStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "حاول" ":" كتلة كتلة_النهاية
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		ASDLStmtSeq* b{};
		ASDLStmtSeq* f{};
		if (
			(keyword = kafParserEngine_expectToken(_p, TRY_KW))  // "حاول"
			and
			(literal = kafParserEngine_expectTokenForced(_p, COLON, ":"))  // ":"
			and
			(b = block_rule(_p))  // كتلة
			and
			(f = finallyBlock_rule(_p))  // كتلة_النهاية
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }
			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_try(b, nullptr, nullptr, f, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "حاول" ":" كتلة كتلة_خلل+ كتلة_والا? كتلة_النهاية?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		ASDLStmtSeq* b{};
		ASDLStmtSeq* el{};
		ASDLExcepthandlerSeq* ex{};
		ASDLStmtSeq* f{};
		if (
			(keyword = kafParserEngine_expectToken(_p, TRY_KW))  // "حاول"
			and
			(literal = kafParserEngine_expectTokenForced(_p, COLON, ":"))  // ":"
			and
			(b = block_rule(_p))  // كتلة
			and
			(ex = (ASDLExcepthandlerSeq*)kaf30_loop1(_p))  // كتلة_خلل+
			and
			(el = elseBlock_rule(_p), !_p->errorIndicator)  // كتلة_والا?
			and
			(f = finallyBlock_rule(_p), !_p->errorIndicator)  // كتلة_النهاية?
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }
			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_try(b, ex, el, f, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "حاول" ":" كتلة كتلة_خلل_نجمة+ كتلة_والا? كتلة_النهاية?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		ASDLStmtSeq* b{};
		ASDLStmtSeq* el{};
		ASDLExcepthandlerSeq* ex{};
		ASDLStmtSeq* f{};
		if (
			(keyword = kafParserEngine_expectToken(_p, TRY_KW))  // "حاول"
			and
			(literal = kafParserEngine_expectTokenForced(_p, COLON, ":"))  // ":"
			and
			(b = block_rule(_p))  // كتلة
			and
			(ex = (ASDLExcepthandlerSeq*)kaf31_loop1(_p))  // كتلة_خلل_نجمة+
			and
			(el = elseBlock_rule(_p), !_p->errorIndicator)  // كتلة_والا?
			and
			(f = finallyBlock_rule(_p), !_p->errorIndicator)  // كتلة_النهاية?
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }
			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_tryStar(b, ex, el, f, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


static void* invalid_forTargetRule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res = nullptr;
	KafIntT mark = _p->mark;
	{ // "مزامنة"? "لكل" تعبيرات_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		KafPToken* keyword{};
		void* optVar{};
		ExprTy a{};
		if (
			(optVar = kafParserEngine_expectToken(_p, ASYNC_KW), !_p->errorIndicator)  // "مزامنة"?
			and
			(keyword = kafParserEngine_expectToken(_p, FOR_KW))  // "لكل"
			and
			(a = starExpressions_rule(_p))  // تعبيرات_نجمة
			) {
			res = RAISE_SYNTAX_ERROR_INVALID_TARGET(TargetsType_::For_Targets, a);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
static void* invalid_forStmtRule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res = nullptr;
	KafIntT mark = _p->mark;
	{ // "مزامنة"? "لكل اهداف_نجمة "في" تعبيرات_نجمة سطر
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* keyword1{};
		void* optVar{};
		KafPToken* newlineVar{};
		ExprTy starExpressionsVar{};
		ExprTy starTargetsVar{};
		if (
			(optVar = kafParserEngine_expectToken(_p, ASYNC_KW), !_p->errorIndicator)  // "مزامنة"?
			and
			(keyword = kafParserEngine_expectToken(_p, FOR_KW))  // "لكل"
			and
			(starTargetsVar = starTargets_rule(_p))  // اهداف_نجمة
			and
			(keyword1 = kafParserEngine_expectToken(_p, IN_KW))  // "في"
			and
			(starExpressionsVar = starExpressions_rule(_p))  // تعبيرات_نجمة
			and
			(newlineVar = kafParserEngine_expectToken(_p, NEWLINE))  // سطر
			) {
			res = RAISE_SYNTAX_ERROR("نسيت ':'");
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "مزامنة"? "لكل اهداف_نجمة "في" تعبيرات_نجمة ":" سطر !مسافة_طويلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		void* optVar{};
		KafPToken* a{};
		KafPToken* newlineVar{};
		ExprTy starExpressionsVar{};
		ExprTy starTargetsVar{};
		if (
			(optVar = kafParserEngine_expectToken(_p, ASYNC_KW), !_p->errorIndicator)  // "مزامنة"?
			and
			(a = kafParserEngine_expectToken(_p, FOR_KW))  // "لكل"
			and
			(starTargetsVar = starTargets_rule(_p))  // اهداف_نجمة
			and
			(keyword = kafParserEngine_expectToken(_p, IN_KW))  // "في"
			and
			(starExpressionsVar = starExpressions_rule(_p))  // تعبيرات_نجمة
			and
			(literal = kafParserEngine_expectToken(_p, COLON))  // ":"
			and
			(newlineVar = kafParserEngine_expectToken(_p, NEWLINE))  // سطر
			and
			kafParserEngine_lookaheadWithInt(0, kafParserEngine_expectToken, _p, INDENT)  // مسافة_طويلة
			) {
			res = RAISE_INDENTATION_ERROR("نسيت إضافة مسافة طويلة 'tab' ضمن حالة 'لكل' في السطر %d", a->lineNo);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
/*
	حالة_لكل:
		> "لكل" أهداف_نجمة "في" ~ تعبيرات_نجمة ":" كتلة حالة_والا؟
		> "مزامنة" "لكل" أهداف_نجمة "في" ~ تعبيرات_نجمة ":" كتلة حالة_والا؟
*/
static StmtTy forStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	if (_p->callInvalidRules) { // حالة_لكل_خاطئة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* invalidForStmtVar{};
		if (
			(invalidForStmtVar = invalid_forStmtRule(_p))  // حالة_لكل_خاطئة
			) {
			res = (StmtTy)invalidForStmtVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // "لكل" أهداف_نجمة "في" ~ تعبيرات_نجمة ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafIntT cutVar = 0;
		KafPToken* keyword{};
		KafPToken* keyword1{};
		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};
		ASDLStmtSeq* c_{};
		ASDLStmtSeq* el{};
		if (
			(keyword = kafParserEngine_expectToken(_p, FOR_KW)) // "لكل"
			and
			(a_ = starTargets_rule(_p)) // أهداف_نجمة
			and
			(keyword1 = kafParserEngine_expectToken(_p, IN_KW)) // "في"
			and
			(cutVar = 1)
			and
			(b_ = starExpressions_rule(_p)) // تعبيرات_نجمة
			and
			(literal = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(c_ = block_rule(_p)) // كتلة
			and
			(el = thenBlock_rule(_p), !_p->errorIndicator)  // حالة_اذن؟
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_for(a_, b_, c_, el, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
		if (cutVar) { _p->level--; return nullptr; }
	}
	{ // "مزامنة" "لكل" أهداف_نجمة "في" ~ تعبيرات_نجمة ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafIntT cutVar = 0;
		KafPToken* keyword{};
		KafPToken* keyword1{};
		KafPToken* keyword2{};
		KafPToken* literal_{};
		ExprTy a_{};
		ExprTy b_{};
		ASDLStmtSeq* c_{};
		ASDLStmtSeq* el{};
		if (
			(keyword = kafParserEngine_expectToken(_p, ASYNC_KW)) // "مزامنة"
			and
			(keyword1 = kafParserEngine_expectToken(_p, FOR_KW)) // "لكل"
			and
			(a_ = starTargets_rule(_p)) // أهداف_نجمة
			and
			(keyword2 = kafParserEngine_expectToken(_p, IN_KW)) // "في"
			and
			(cutVar = 1)
			and
			(b_ = starExpressions_rule(_p)) // تعبيرات_نجمة
			and
			(literal_ = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(c_ = block_rule(_p)) // كتلة
			and
			(el = thenBlock_rule(_p), !_p->errorIndicator)  // حالة_اذن؟
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_asyncFor(a_, b_, c_, el, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
		if (cutVar) { _p->level--; return nullptr; }
	}
	if (_p->callInvalidRules) { // حالة_لكل_خاطئة
		if (_p->errorIndicator) {
			_p->level--;
			return nullptr;
		}
		void* invalidForTargetVar;
		if (
			(invalidForTargetVar = invalid_forTargetRule(_p))  // حالة_لكل_خاطئة
			) {
			res = (StmtTy)invalidForTargetVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

static void* invalid_whileStmtRule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;
	{ // بينما تعبير سطر
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ExprTy namedExpressionVar{};
		KafPToken* newlineVar{};
		if (
			(keyword = kafParserEngine_expectToken(_p, WHILE_KW))  // بينما
			and
			(namedExpressionVar = expression_rule(_p))  // تعبير
			and
			(newlineVar = kafParserEngine_expectToken(_p, NEWLINE))  // سطر
			) {
			res = RAISE_SYNTAX_ERROR("نسيت ':'");
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // بينما تعبير سطر !مسافة_طويلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* a{};
		ExprTy namedExpressionVar{};
		KafPToken* newlineVar{};
		if (
			(a = kafParserEngine_expectToken(_p, WHILE_KW))  // بينما
			and
			(namedExpressionVar = expression_rule(_p))  // تعبير
			and
			(literal = kafParserEngine_expectToken(_p, COLON))  // ":"
			and
			(newlineVar = kafParserEngine_expectToken(_p, NEWLINE))  // سطر
			and
			kafParserEngine_lookaheadWithInt(0, kafParserEngine_expectToken, _p, INDENT)  // مسافة_طويلة
			) {
			res = RAISE_INDENTATION_ERROR("نسيت إضافة مسافة طويلة 'tab' ضمن حالة 'بينما' في السطر %d", a->lineNo);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// حالة_بينما: "بينما" تعبير ":" كتلة
static StmtTy whileStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	if (_p->callInvalidRules) { // حالة_بينما_خاطئة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* invalidWhileStmtVar{};
		if (
			(invalidWhileStmtVar = invalid_whileStmtRule(_p)) // حالة_بينما_خاطئة
			) {
			res = (StmtTy)invalidWhileStmtVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // "بينما" تعبير ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		ExprTy a_{};
		ASDLStmtSeq* b_{};
		ASDLStmtSeq* c_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, WHILE_KW)) // "بينما"
			and
			(a_ = expression_rule(_p)) // تعبير
			and
			(literal = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(b_ = block_rule(_p)) // كتلة
			and
			(c_ = thenBlock_rule(_p), !_p->errorIndicator)  // حالة_اذن؟
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_while(a_, b_, c_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// حالة_اذن "اذن" &":" كتلة
static ASDLStmtSeq* thenBlock_rule(KafParser* _p) { //* kaf

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLStmtSeq* res{};
	KafIntT mark = _p->mark;

	{ // "اذن" &":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		ASDLStmtSeq* b_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, THEN_KW)) // "اذن"
			and
			(literal = kafParserEngine_expectTokenForced(_p, COLON, ":")) // ":"
			and
			(b_ = block_rule(_p)) // كتلة
			) {
			res = b_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// حالة_والا: "والا" &":" كتلة
static ASDLStmtSeq* elseBlock_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLStmtSeq* res{};
	KafIntT mark = _p->mark;

	{ // "والا" &":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		ASDLStmtSeq* b_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, ELSE_KW)) // "والا"
			and
			(literal = kafParserEngine_expectTokenForced(_p, COLON, ":")) // ":"
			and
			(b_ = block_rule(_p)) // كتلة
			) {
			res = b_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


/*
	حالة_اواذا:
		> "اواذا" تعبير ":" كتلة حالة_اواذا
		> "اواذا" تعبير ":" كتلة حالة_والا?
*/
static StmtTy elifStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "اواذا" تعبير ":" كتلة حالة_اواذا
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		ExprTy a_{};
		ASDLStmtSeq* b_{};
		StmtTy c_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, ELIF_KW)) // "اواذا"
			and
			(a_ = expression_rule(_p)) // تعبير
			and
			(literal = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(b_ = block_rule(_p)) // كتلة
			and
			(c_ = elifStmt_rule(_p)) // حالة_اواذا
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_if(a_, b_, (ASDLStmtSeq*)kafParserEngine_singletonSeq(_p, c_), EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "اواذا" تعبير ":" كتلة حالة_والا?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		ExprTy a_{};
		ASDLStmtSeq* b_{};
		ASDLStmtSeq* c_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, ELIF_KW)) // "اواذا"
			and
			(a_ = expression_rule(_p)) // تعبير
			and
			(literal = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(b_ = block_rule(_p)) // كتلة
			and
			(c_ = elseBlock_rule(_p), !_p->errorIndicator) // حالة_والا?
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_if(a_, b_, c_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


/*
	حالة_اذا:
		> "اذا" تعبير ":" كتلة حالة_اواذا
		> "اذا" تعبير ":" كتلة حالة_والا?
*/
static StmtTy ifStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res_{};
	KafIntT mark_ = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark_]->lineNo;
	KafIntT startColOffset = _p->tokens[mark_]->colOffset;

	{ // "اذا" تعبير ":" كتلة حالة_اواذا
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword_{};
		KafPToken* literal_{};
		ExprTy a_{};
		ASDLStmtSeq* b_{};
		StmtTy c_{};

		if (
			(keyword_ = kafParserEngine_expectToken(_p, IF_KW)) // "اذا"
			and
			(a_ = expression_rule(_p)) // تعبير
			and
			(literal_ = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(b_ = block_rule(_p)) // كتلة
			and
			(c_ = elifStmt_rule(_p)) // حالة_اواذا
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res_ = kafAST_if(a_, b_, (ASDLStmtSeq*)kafParserEngine_singletonSeq(_p, c_), EXTRA);
			if (res_ == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark_;
	}
	{ // "اذا" تعبير ":" كتلة حالة_والا?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword_{};
		KafPToken* literal_{};
		ExprTy a_{};
		ASDLStmtSeq* b_{};
		ASDLStmtSeq* c_{};

		if (
			(keyword_ = kafParserEngine_expectToken(_p, IF_KW)) // "اذا"
			and
			(a_ = expression_rule(_p)) // تعبير
			and
			(literal_ = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(b_ = block_rule(_p)) // كتلة
			and
			(c_ = elseBlock_rule(_p), !_p->errorIndicator) // حالة_والا?
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res_ = kafAST_if(a_, b_, c_, EXTRA);
			if (res_ == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark_;
	}

	res_ = nullptr;
done:
	_p->level--;
	return res_;
}


// قيمة_افتراضية: "=" تعبير
static ExprTy default_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // "=" تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, EQUAL)) // "="
			and
			(a_ = expression_rule(_p)) // تعبير
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// معامل_وسيط: *اسم*
static ArgTy param_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ArgTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // *اسم*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = kafParserEngine_nameToken(_p))) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_arg(a_->V.name.name, /*annotation*/nullptr, nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


/*
	معامل_ربما_قيمة:
		> معامل_وسيط قيمة_افتراضية? "," تعليق_نوع؟
		> معامل_وسيط قيمة_افتراضية؟ تعليق_نوع؟ &")" 
*/
static NameDefaultPair* paramMaybeDefault_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	NameDefaultPair* res{};
	KafIntT mark = _p->mark;

	{ // معامل_وسيط قيمة_افتراضية? "," تعليق_نوع؟
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ArgTy a_{};
		ExprTy b_{};
		KafPToken* tc{};
		if (
			(a_ = param_rule(_p)) // معامل_وسيط
			and
			(b_ = default_rule(_p), !_p->errorIndicator) // قيمة_افتراضية؟
			and
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(tc = kafParserEngine_expectToken(_p, TYPE_COMMENT), !_p->errorIndicator)  // تعليق_نوع؟
			) {
			res = kafParserEngine_nameDefaultPair(_p, a_, b_, tc);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // معامل_وسيط قيمة_افتراضية؟ &")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgTy a_{};
		ExprTy b_{};
		KafPToken* tc{};
		if (
			(a_ = param_rule(_p)) // معامل_وسيط
			and
			(b_ = default_rule(_p), !_p->errorIndicator) // قيمة_افتراضية؟
			and
			(tc = kafParserEngine_expectToken(_p, TYPE_COMMENT), !_p->errorIndicator)  // تعليق_نوع؟
			and
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, RPAR) // ")"
			) {
			res = kafParserEngine_nameDefaultPair(_p, a_, b_, tc);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// معاملات_مع_قيمة: معامل_وسيط قيمة_افتراضية "," تعليق_نوع؟ > معامل_وسيط قيمة_افتراضية تعليق_نوع؟ &")"
static NameDefaultPair* paramWithDefault_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	NameDefaultPair* res{};
	KafIntT mark = _p->mark;

	{ // معامل_وسيط قيمة_افتراضية "," تعليق_نوع؟
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ArgTy a_{};
		ExprTy b_{};
		KafPToken* tc{};
		if (
			(a_ = param_rule(_p)) // معامل_وسيط
			and
			(b_ = default_rule(_p)) // قيمة_افتراضية
			and
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(tc = kafParserEngine_expectToken(_p, TYPE_COMMENT), !_p->errorIndicator)  // تعليق_نوع؟
			) {
			res = kafParserEngine_nameDefaultPair(_p, a_, b_, tc);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // معامل_وسيط قيمة_افتراضية تعليق_نوع؟ &")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgTy a_{};
		ExprTy b_{};
		KafPToken* tc{};
		if (
			(a_ = param_rule(_p)) // معامل_وسيط
			and
			(b_ = default_rule(_p)) // قيمة_افتراضية
			and
			(tc = kafParserEngine_expectToken(_p, TYPE_COMMENT), !_p->errorIndicator)  // تعليق_نوع؟
			and
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, RPAR) // ")"
			) {
			res = kafParserEngine_nameDefaultPair(_p, a_, b_, tc);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// معاملات_بدون_قيمة: معامل_وسيط "," تعليق_نوع؟ > معامل_وسيط تعليق_نوع؟ &")"
static ArgTy paramNoDefault_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ArgTy res{};
	KafIntT mark = _p->mark;

	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // معامل_وسيط ","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ArgTy a_{};
		KafPToken* tc{};
		if (
			(a_ = param_rule(_p)) // معامل_وسيط
			and
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(tc = kafParserEngine_expectToken(_p, TYPE_COMMENT), !_p->errorIndicator)  // تعليق_نوع؟
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafParserEngine_addTypeCommentToArg(_p, a_, tc);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // معامل_وسيط تعليق_نوع؟ &")" 
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgTy a_{};
		KafPToken* tc{};
		if (
			(a_ = param_rule(_p)) // معامل_وسيط
			and
			(tc = kafParserEngine_expectToken(_p, TYPE_COMMENT), !_p->errorIndicator)  // تعليق_نوع؟
			and
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, RPAR) // ")"
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafParserEngine_addTypeCommentToArg(_p, a_, tc);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// معامل_كلمات_مفتاحية: "**" معاملات_بدون_قيمة
static ArgTy kwds_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ArgTy res{};
	KafIntT mark = _p->mark;

	{ // "**" معاملات_بدون_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ArgTy a_{};

		if (
			(literal = kafParserEngine_expectToken(_p, DOUBLESTAR)) // "**"
			and
			(a_ = paramNoDefault_rule(_p)) // معاملات_بدون_قيمة
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف10_حلقة1: معامل_ربما_قيمة
static ASDLSeq* kaf10_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // معاملات_مع_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		NameDefaultPair* var1{};
		while ((var1 = paramWithDefault_rule(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// كاف9_حلقة0: معامل_ربما_قيمة
static ASDLSeq* kaf9_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // معامل_ربما_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		NameDefaultPair* var1{};
		while ((var1 = paramMaybeDefault_rule(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
/*
	الباقي_نجمة:
		> "*" معاملات_بدون_قيمة معامل_ربما_قيمة* معامل_كلمات_مفتاحية?
		> "*" "," معامل_ربما_قيمة+ معامل_كلمات_مفتاحية?
		> معامل_كلمات_مفتاحية
*/
static StarEtc* starEtc_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StarEtc* res{};
	KafIntT mark = _p->mark;

	{ // "*" معاملات_بدون_قيمة معامل_ربما_قيمة* معامل_كلمات_مفتاحية?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ArgTy a_{};
		ASDLSeq* b_{};
		ArgTy c_{};
		if (
			(literal = kafParserEngine_expectToken(_p, STAR)) // "*"
			and
			(a_ = paramNoDefault_rule(_p)) // معاملات_بدون_قيمة
			and
			(b_ = kaf9_loop0(_p)) // معامل_ربما_قيمة*
			and
			(c_ = kwds_rule(_p), !_p->errorIndicator) // معامل_كلمات_مفتاحية?
			) {
			res = kafParserEngine_starEtc(_p, a_, b_, c_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "*" معامل_ربما_قيمة+ معامل_كلمات_مفتاحية?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLSeq* a_{};
		ArgTy b_{};
		if (
			(literal = kafParserEngine_expectToken(_p, STAR)) // "*"
			and
			(literal1 = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(a_ = kaf10_loop1(_p)) // معامل_ربما_قيمة+
			and
			(b_ = kwds_rule(_p), !_p->errorIndicator) // معامل_كلمات_مفتاحية?
			) {
			res = kafParserEngine_starEtc(_p, nullptr, a_, b_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // معامل_كلمات_مفتاحية
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgTy a_{};
		if ((a_ = kwds_rule(_p))) {
			res = kafParserEngine_starEtc(_p, nullptr, nullptr, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف8_حلقة1: معاملات_مع_قيمة
static ASDLSeq* kaf8_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // معاملات_مع_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		NameDefaultPair* var1{};
		while ((var1 = paramWithDefault_rule(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// كاف7_حلقة0: معاملات_مع_قيمة
static ASDLSeq* kaf7_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // معاملات_مع_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		NameDefaultPair* var_1{};
		while ((var_1 = paramWithDefault_rule(_p))) {
			res = var_1;
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
// كاف6_حلقة1: معاملات_بدون_قيمة
static ASDLSeq* kaf6_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // معاملات_بدون_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgTy var1{};
		while ((var1 = paramNoDefault_rule(_p))) {
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
// ^
// |
// |
/*
معاملات:
	> معاملات_بدون_قيمة+ معاملات_مع_قيمة* الباقي_نجمة؟
	> معاملات_مع_قيمة+ الباقي_نجمة؟
	> الباقي_نجمة
*/
static ArgumentsTy parameters_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ArgumentsTy res{};
	KafIntT mark = _p->mark;

	{ // معاملات_بدون_قيمة+ معاملات_مع_قيمة* الباقي_نجمة؟
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLArgSeq* a_{};
		ASDLSeq* b_{};
		StarEtc* c_{};
		if (
			(a_ = (ASDLArgSeq*)kaf6_loop1(_p)) // معاملات_بدون_قيمة+
			and
			(b_ = kaf7_loop0(_p)) // معاملات_مع_قيمة*
			and
			(c_ = starEtc_rule(_p), !_p->errorIndicator) // الباقي_نجمة؟ 
			) {
			res = kafParserEngine_makeArguments(_p, nullptr, nullptr, a_, b_, c_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // معاملات_مع_قيمة+ الباقي_نجمة؟
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLSeq* a_{};
		StarEtc* b_{};
		if (
			(a_ = kaf8_loop1(_p)) // معاملات_مع_قيمة+
			and
			(b_ = starEtc_rule(_p), !_p->errorIndicator) // الباقي_نجمة؟ 
			) {
			res = kafParserEngine_makeArguments(_p, nullptr, nullptr, nullptr, a_, b_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // الباقي_نجمة؟
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StarEtc* a_{};
		if ((a_ = starEtc_rule(_p), !_p->errorIndicator)) {
			res = kafParserEngine_makeArguments(_p, nullptr, nullptr, nullptr, nullptr, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف8: "استورد" > "من"
static void* kaf8(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "استورد"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if ((keyword = kafParserEngine_expectToken(_p, IMPORT_KW))) {
			res = keyword;
			goto done;
		}
		_p->mark = mark;
	}
	{ // "من"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if ((keyword = kafParserEngine_expectToken(_p, FROM_KW))) {
			res = keyword;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// كتلة: *سطر* *مسافة_طويلة* حالات *مسافة_راجعة* > حالات_بسيطة
static ASDLStmtSeq* block_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLStmtSeq* res{};
	if (kafParserEngine_isMemorized(_p, BLOCK_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;

	{ // *سطر* *مسافة_طويلة* حالات *مسافة_راجعة*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLStmtSeq* a_{};
		KafPToken* newline{};
		KafPToken* indent{};
		KafPToken* dedent{};
		if (
			(newline = kafParserEngine_expectToken(_p, NEWLINE)) // "*سطر*"
			and
			(indent = kafParserEngine_expectToken(_p, INDENT)) // "*مسافة_طويلة*"
			and
			(a_ = statements_rule(_p)) // حالات
			and
			(dedent = kafParserEngine_expectToken(_p, DEDENT)) // "*مسافة_راجعة*"
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // حالات_بسيطة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLStmtSeq* a_{};
		if ((a_ = simpleStmts_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, BLOCK_TYPE, res);
	_p->level--;
	return res;
}

/*
	كتلة_النهاية: "نهاية" ":" كتلة
*/
static ASDLStmtSeq* finallyBlock_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLStmtSeq* res{};
	KafIntT mark = _p->mark;
	{ // كتلة_النهاية: "نهاية" ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		KafPToken* keyword{};
		KafPToken* literal{};
		ASDLStmtSeq* a{};
		if (
			(keyword = kafParserEngine_expectToken(_p, FINALLY_KW))  // "نهاية"
			and
			(literal = kafParserEngine_expectTokenForced(_p, COLON, ":"))  // ":"
			and
			(a = block_rule(_p))  // block
			) {
			res = a;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

static ExprTy dottedName_raw(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // اسم_نقطة "." *اسم*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		ExprTy b_{};

		if (
			(a_ = dottedName_rule(_p)) // اسم_نقطة
			and
			(literal = kafParserEngine_expectToken(_p, DOT)) // "."
			and
			(b_ = kafParserEngine_nameToken(_p)) // *اسم*
			) {
			res = kafParserEngine_joinNamesWithDot(_p, a_, b_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // *اسم*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = kafParserEngine_nameToken(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// Left-recursive
// اسم_نقطة: اسم_نقطة "." *اسم* > *اسم*
static ExprTy dottedName_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	if (kafParserEngine_isMemorized(_p, DOTTED_NAME_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	KafIntT resMar = _p->mark;

	while (true) {
		KafIntT var1 = kafParserEngine_updateMemo(_p, mark, DOTTED_NAME_TYPE, res);
		if (var1) { _p->level--; return res; }

		_p->mark = mark;
		ExprTy raw = dottedName_raw(_p);
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		if (raw == nullptr or _p->mark <= resMar) break;

		resMar = _p->mark;
		res = raw;
	}

	_p->mark = resMar;
	_p->level--;
	return res;
}


// اسماء_كـ_نقطة: اسم_نقطة ["ك" *اسم*]
static AliasTy dottedAsName_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	AliasTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // اسم_نقطة ["ك" *اسم*]
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = dottedName_rule(_p)) // اسم_نقطة
			and
			(b_ = kaf7(_p), !_p->errorIndicator) // ["ك" *اسم*] // _tmp_31_rule same _tmp_28_rule!
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_alias(a_->V.name.name, b_ ? b_->V.name.name : nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف5_حلقة0: "," اسم_كـ_نقطة
static ASDLSeq* kaf5_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," اسم_كـ_نقطة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal_{};
		AliasTy element_{};
		while (
			(literal_ = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element_ = dottedAsName_rule(_p)) // اسم_كـ_نقطة
			) {
			res = element_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// كاف3_تجميع: اسم_كـ_نقطة كاف5_حلقة0
static ASDLSeq* kaf3_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // اسم_كـ_نقطة كاف5_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		AliasTy element_{};
		ASDLSeq* seq_{};
		if (
			(element_ = dottedAsName_rule(_p)) // اسم_كـ_نقطة
			and
			(seq_ = kaf5_loop0(_p)) // كاف5_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element_, seq_);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// اسماء_كـ_نقطة: ",".اسم_كـ_نقطة+
static ASDLAliasSeq* dottedAsNames_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLAliasSeq* res{};
	KafIntT mark = _p->mark;

	{ // ",".اسماء_كـ_نقطة+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLAliasSeq* a_{};
		if ((a_ = (ASDLAliasSeq*)kaf3_gather(_p))) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف7: "ك" *اسم*
static ExprTy kaf7(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // "ك" *اسم*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ExprTy a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, AS_KW)) // "ك"
			and
			(a_ = kafParserEngine_nameToken(_p)) // *اسم*
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// استورد_كـ_اسم_من: *اسم* ["ك" *اسم*]
static AliasTy importFromAsName_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	AliasTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // *اسم*["ك" *اسم*]
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		ExprTy b_{};
		if (
			(a_ = kafParserEngine_nameToken(_p)) // *اسم*
			and
			(b_ = kaf7(_p), !_p->errorIndicator) // ["ك" *اسم*]
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;

			res = kafAST_alias(a_->V.name.name, b_ ? b_->V.name.name : nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف4_حلقة0: "," استورد_كـ_اسم_من
static ASDLSeq* kaf4_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," استورد_كـ_اسم_من
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		AliasTy element{};
		while (
			(literal = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element = importFromAsName_rule(_p)) // استورد_كـ_اسم_من
			) {
			res = element;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// كاف2_تجميع: استورد_كـ_اسم_من كاف4_حلقة0
static ASDLSeq* kaf2_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // استورد_كـ_اسم_من كاف4_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		AliasTy element{};
		ASDLSeq* seq_{};

		if (
			(element = importFromAsName_rule(_p)) // استورد_كـ_اسم_من
			and
			(seq_ = kaf4_loop0(_p)) // كاف4_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element, seq_);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// استورد_كـ_اسماء_من: ",".استورد_كـ_اسم_من+
static ASDLAliasSeq* importFromAsNames_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLAliasSeq* res{};
	KafIntT mark = _p->mark;

	{ // ",".استورد_كـ_اسم_من+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLAliasSeq* a_{};
		if ((a_ = (ASDLAliasSeq*)kaf2_gather(_p))) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


/*
	استورد_من_أهداف:
		> "(" استورد_كـ_اسماء_من ","? ")"
		> استورد_كـ_اسماء_من !","
		> "*"
*/
static ASDLAliasSeq* importFromTargets_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLAliasSeq* res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "(" استورد_كـ_اسماء_من ","? ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		void* optVar{};
		ASDLAliasSeq* a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(a_ = importFromAsNames_rule(_p)) // استورد_كـ_اسماء_من
			and
			(optVar = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator) // ","?
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // استورد_كـ_اسماء_من !","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLAliasSeq* a_{};
		if (
			(a_ = importFromAsNames_rule(_p)) // استورد_كـ_اسماء_من
			and
			kafParserEngine_lookaheadWithInt(0, kafParserEngine_expectToken, _p, COMMA) // ","?
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "*"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, STAR))) // "*"
		{
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;

			res = (ASDLAliasSeq*)kafParserEngine_singletonSeq(_p, (AliasTy)kafParserEngine_aliasForStar(_p, EXTRA));
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// كاف30: "."
static void* kaf30(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "."
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* a{};
		if (
			(a = kafParserEngine_expectToken(_p, DOT)) // "."
			) {
			res = a;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
// كاف33_حلقة1: (".")+
static ASDLSeq* kaf33_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // (".")+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var{};
		while (
			(var = kaf30(_p)) // (".")+
			) {
			res = var;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// كاف33_حلقة0: (".")*
static ASDLSeq* kaf33_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // (".")*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var{};
		while (
			(var = kaf30(_p)) // (".")*
			) {
			res = var;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// استورد_من:
// "من (".")* " اسم_نقطة "استورد" استورد_من_أهداف
// "من (".")+ " "استورد" استورد_من_أهداف
static StmtTy importFrom_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "من (".")* " اسم_نقطة "استورد" استورد_من_أهداف
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* keyword1{};
		ASDLSeq* a{};
		ExprTy b{};
		ASDLAliasSeq* c{};
		if (
			(keyword = kafParserEngine_expectToken(_p, FROM_KW)) // "من"
			and
			(a = kaf33_loop0(_p)) // (".")*
			and
			(b = dottedName_rule(_p)) // اسم_نقطة
			and
			(keyword1 = kafParserEngine_expectToken(_p, IMPORT_KW)) // "استورد"
			and
			(c = importFromTargets_rule(_p)) // استورد_من_أهداف
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_importFrom(b->V.name.name, c, kafParserEngine_seqCountDots(a), EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "من (".")+ " "استورد" استورد_من_أهداف
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* keyword1{};
		ASDLSeq* a{};
		ASDLAliasSeq* b{};
		if (
			(keyword = kafParserEngine_expectToken(_p, FROM_KW)) // "من"
			and
			(a = kaf33_loop1(_p)) // (".")+
			and
			(keyword1 = kafParserEngine_expectToken(_p, IMPORT_KW)) // "استورد"
			and
			(b = importFromTargets_rule(_p)) // استورد_من_أهداف
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_importFrom(nullptr, b, kafParserEngine_seqCountDots(a), EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// استورد_اسم: "استورد" اسماء_كـ_نقطة
static StmtTy importName_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "استورد" اسماء_نقطة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ASDLAliasSeq* a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, IMPORT_KW)) // "استورد"
			and
			(a_ = dottedAsNames_rule(_p)) // اسماء_كـ_نقطة
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_import(a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// حالة_استورد: > استورد_اسم > استورد_من
static StmtTy importStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	{ // استورد_اسم
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if ((a_ = importName_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // استورد_من
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if ((a_ = importFrom_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// كاف34: 'من' تعبير
static ExprTy kaf34(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	{ // 'من' تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ExprTy z{};
		if (
			(keyword = kafParserEngine_expectToken(_p, FROM_KW))  // "من"
			and
			(z = expression_rule(_p))  // تعبير
			)
		{
			res = z;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// حالة_اطلق: 'اطلق' تعبير ['من' تعبير] | 'اطلق'
static StmtTy raise_stmtRule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;
	{ // 'اطلق' تعبير ['من' تعبير]
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ExprTy a{};
		ExprTy b{};
		if (
			(keyword = kafParserEngine_expectToken(_p, RAISE_KW))  // "اطلق"
			and
			(a = expression_rule(_p))  // تعبير
			and
			(b = kaf34(_p), !_p->errorIndicator)  // ['من' تعبير]
			)
		{
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_raise (a, b, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // 'اطلق'
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if (
			(keyword = kafParserEngine_expectToken(_p, RAISE_KW))  // "اطلق"
			)
		{
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_raise (nullptr, nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// حالة_انتج: تعبير_انتج
static StmtTy yieldStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // تعبير_انتج
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = yieldExpr_rule(_p))) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_expr(a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// حالة_حذف: "حذف" حذف_أهداف &(*سطر*)
static StmtTy delStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "حذف" حذف_أهداف &(*سطر* )
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ASDLExprSeq* a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, DEL_KW)) // "احذف"
			and
			(a_ = delTargets_rule(_p)) // حذف_أهداف
			and
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, NEWLINE) // "*سطر*" // instade of _tmp_22_rule that return ";" or "NEWLINE"
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_delete(a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف3_حلقة0: "," *اسم*
static ASDLSeq* kaf3_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," *اسم*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal_{};
		ExprTy element_{};
		while (
			(literal_ = kafParserEngine_expectToken(_p, COMMA)) // ","
			and
			(element_ = kafParserEngine_nameToken(_p)) // *اسم*
			) {
			res = element_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
static ASDLSeq* kaf1_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // *اسم* كاف3_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		ExprTy element{};
		ASDLSeq* seq{};
		if (
			(element = kafParserEngine_nameToken(_p)) // *اسم*
			and
			(seq = kaf3_loop0(_p)) // كاف3_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, element, seq);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// حالة_عام: "عام" ",".*اسم*+
static StmtTy globalStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "عام" ",".*اسم*+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		ASDLExprSeq* a_{};
		if (
			(keyword = kafParserEngine_expectToken(_p, GLOBAL_KW)) // "عام"
			and
			(a_ = (ASDLExprSeq*)kaf1_gather(_p)) // ",".*اسم*+
			) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_global((ASDLIdentifierSeq*)kafParserEngine_mapNamesToIds(_p, a_), EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// حالة_نطاق: "نطاق" ",".*اسم*+
static StmtTy nonlocalStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "نطاق" ",".*اسم*+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword_{};
		ASDLExprSeq* a_{};
		if (
			(keyword_ = kafParserEngine_expectToken(_p, NONLOCALE_KW)) // "نطاق"
			and
			(a_ = (ASDLExprSeq*)kaf1_gather(_p)) // ",".*اسم*+
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_nonlocal((ASDLIdentifierSeq*)kafParserEngine_mapNamesToIds(_p, a_), EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// حالة_ارجع: "ارجع" تعبيرات_نجمة?
static StmtTy returnStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "ارجع" تعبيرات_نجمة?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword_{};
		ExprTy a_{};
		if (
			(keyword_ = kafParserEngine_expectToken(_p, RETURN_KW)) // "ارجع"
			and
			(a_ = starExpressions_rule(_p), !_p->errorIndicator) // تعبيرات_نجمة?
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_return(a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

/*
	إسناد_رجعي:
		> "+="
		> "-="
		> "*="
		> "/="
		> "^="
		> "//="
		> "/*="
		> "&="
		> "|="
		> "*|="
		> "<<="
		> ">>="
*/
static AugOperator* augAssign_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	AugOperator* res{};
	KafIntT mark = _p->mark;

	{ // "+="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, PLUSEQUAL))) // "+="
		{
			res = kafParserEngine_augOperator(_p, Operator_::Add);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "-="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, MINUSEQUAL))) // "-="
		{
			res = kafParserEngine_augOperator(_p, Operator_::Sub);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "*="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, STAREQUAL))) // "*="
		{
			res = kafParserEngine_augOperator(_p, Operator_::Mult);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "/="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, SLASHEQUAL))) // "/="
		{
			res = kafParserEngine_augOperator(_p, Operator_::Div);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "^="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, CIRCUMFLEXEQUAL))) // "^="
		{
			res = kafParserEngine_augOperator(_p, Operator_::Pow);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "/*="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, SLASHSTAREQUAL))) // "/*="
		{
			res = kafParserEngine_augOperator(_p, Operator_::FloorDiv);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "//="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, DOUBLESLASHEQUAL))) // "//="
		{
			res = kafParserEngine_augOperator(_p, Operator_::Mod);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "&="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, AMPEREQUAL))) // "&="
		{
			res = kafParserEngine_augOperator(_p, Operator_::BitAnd);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "|="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, VBAREQUAL))) // "|="
		{
			res = kafParserEngine_augOperator(_p, Operator_::BitOr);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "*|="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, STARVBAREQUAL))) // "*|="
		{
			res = kafParserEngine_augOperator(_p, Operator_::BitXor);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "<<="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, LSHIFTEQUAL))) // "<<="
		{
			res = kafParserEngine_augOperator(_p, Operator_::LShift);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // ">>="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if ((literal = kafParserEngine_expectToken(_p, RSHIFTEQUAL))) // ">>="
		{
			res = kafParserEngine_augOperator(_p, Operator_::RShift);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}


// معامل_نوع_افتراضي_نجمي: "=" تعبير_نجمة
static ExprTy typeParamStarredDefault_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	{ // "=" تعبير_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy e{};
		if (
			(literal = kafParserEngine_expectToken(_p, EQUAL))  // "="
			and
			(e = starExpression_rule(_p))  // تعبير_نجمة
			)
		{
			res = e;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// معامل_نوع_افتراضي: "=" تعبير
static ExprTy typeParamDefault_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	{ // "=" تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy e{};
		if (
			(literal = kafParserEngine_expectToken(_p, EQUAL))  // "="
			and
			(e = expression_rule(_p))  // تعبير
			) {
			res = e;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// معامل_نوع_حدود: ":" تعبير
static ExprTy typeParamBound_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	{ // ":" تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy e{};
		if (
			(literal = kafParserEngine_expectToken(_p, COLON))  // ":"
			and
			(e = expression_rule(_p))  // تعبير
			)
		{
			res = e;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// kaf37_loop0: "," معامل_نوع
static ASDLSeq* kaf37_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "," معامل_نوع
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		TypeParamTy elem{};
		while (
			(literal = kafParserEngine_expectToken(_p, COMMA))  // ","
			and
			(elem = typeParam_rule(_p))  // معامل_نوع
			)
		{
			res = elem;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
/*
معامل_نوع:
    > اسم معامل_نوع_حدود؟ معامل_نوع_افتراضي؟
    > معامل_نوع_غير_صالحة
    > "*" اسم معامل_نوع_افتراضي_نجمي؟
    > "**" اسم معامل_نوع_افتراضي؟
*/
static TypeParamTy typeParam_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	TypeParamTy res{};
	if (kafParserEngine_isMemorized(_p, TYPE_PARAM_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // اسم معامل_نوع_حدود؟ معامل_نوع_افتراضي؟
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a{};
		ExprTy b{};
		ExprTy c{};
		if (
			(a = kafParserEngine_nameToken(_p))  // اسم
			and
			(b = typeParamBound_rule(_p), !_p->errorIndicator)  // معامل_نوع_حدود?
			and
			(c = typeParamDefault_rule(_p), !_p->errorIndicator)  // معامل_نوع_افتراضي?
			)
		{
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;

			res = kafAST_typeVar(a->V.name.name , b , c , EXTRA );
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "*" اسم معامل_نوع_افتراضي_نجمي؟
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a{};
		ExprTy b{};
		if (
			(literal = kafParserEngine_expectToken(_p, STAR))  // "*"
			and
			(a = kafParserEngine_nameToken(_p))  // اسم
			and
			(b = typeParamStarredDefault_rule(_p), !_p->errorIndicator)  // معامل_نوع_افتراضي_نجمي؟
			)
		{
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;

			res = kafAST_typeVarTuple(a->V.name.name, b, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "**" اسم معامل_نوع_افتراضي؟
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a{};
		ExprTy b{};
		if (
			(literal = kafParserEngine_expectToken(_p, DOUBLESTAR))  // "**"
			and
			(a = kafParserEngine_nameToken(_p))  // اسم
			and
			(b = typeParamDefault_rule(_p), !_p->errorIndicator)  // معامل_نوع_افتراضي؟
			)
		{
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;

			res = kafAST_paramSpec(a->V.name.name, b, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	kafParserEngine_insertMemo(_p, mark, TYPE_PARAM_TYPE, res);
	_p->level--;
	return res;
}
//	^
//	|
//	|
// kaf14_gather: معامل_نوع kaf37_loop0
static ASDLSeq* kaf14_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq * res{};
	KafIntT mark = _p->mark;
	{ // معامل_نوع kaf37_loop0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		TypeParamTy elem{};
		ASDLSeq* seq{};
		if (
			(elem = typeParam_rule(_p))  // معامل_نوع
			and
			(seq = kaf37_loop0(_p))  // kaf37_loop0
			)
		{
			res = kafParserEngine_seqInsertInFront(_p, elem, seq);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// معامل_متسلسل_نوع: ",".معامل_نوع+ ","؟
static ASDLTypeParamSeq* typeParamSeq_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLTypeParamSeq* res{};
	KafIntT mark = _p->mark;
	{ // ",".معامل_نوع+ ","؟
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* optVar{};
		ASDLTypeParamSeq* a{};
		if (
			(a = (ASDLTypeParamSeq*)kaf14_gather(_p))  // ",".معامل_نوع+
			and
			(optVar = kafParserEngine_expectToken(_p, COMMA), !_p->errorIndicator)  // ","?
			)
		{
			res = a;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// معاملات_نوع: معاملات_نوع_غير_صالحة > "[" معامل_متسلسل_نوع "]"
static ASDLTypeParamSeq* typeParams_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLTypeParamSeq* res{};
	KafIntT mark = _p->mark;
	{ // "[" معامل_متسلسل_نوع "]"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLTypeParamSeq* t{};
		if (
			(literal = kafParserEngine_expectToken(_p, LSQR))  // "["
			and
			(t = typeParamSeq_rule(_p))  // معامل_متسلسل_نوع
			and
			(literal1 = kafParserEngine_expectToken(_p, RSQR))  // "]"
			)
		{
			res = t;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// نوع_بديل: "نوع" اسم معاملات_نوع؟ '=' تعبير
static StmtTy typeAlias_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // نوع_بديل: "نوع" اسم معاملات_نوع؟ '=' تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy keyword{};
		KafPToken* literal{};
		ExprTy b{};
		ExprTy n{};
		ASDLTypeParamSeq* t{};
		if (
			(keyword = kafParserEngine_expectSoftKeyword(_p, "نوع"))  // "نوع"
			and
			(n = kafParserEngine_nameToken(_p))  // اسم
			and
			(t = typeParams_rule(_p), !_p->errorIndicator)  // معاملات_نوع؟
			and
			(literal = kafParserEngine_expectToken(_p, EQUAL))  // "="
			and
			(b = expression_rule(_p))  // تعبير
			)
		{
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_typeAlias(kafParserEngine_setExprContext(_p, n, ExprContext_::Store), t , b , EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف6: أهداف_نجمة "="
static void* kaf6(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // أهداف_نجمة "="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy a_{};
		if (
			(a_ = starTargets_rule(_p)) // أهداف_نجمة
			and
			(literal = kafParserEngine_expectToken(_p, EQUAL)) // "="
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// كاف2_حلقة1: (أهداف_نجمة "=")
static ASDLSeq* kaf2_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // (أهداف_نجمة "=")
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var1{};
		while ((var1 = kaf6(_p))) // أهداف_نجمة "="
		{
			res = var1;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// كاف5: تعبير_انتج > تعبيرات_نجمة
static ExprTy kaf5(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // تعبير_انتج
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = yieldExpr_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبيرات_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = starExpressions_rule(_p))) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
/*
إسناد:
	> (أهداف_نجمة "=")+ (تعبير_انتج > تعبيرات_نجمة) !"="
	> هدف إسناد_رجعي ~ (تعبير_انتج > تعبيرات_نجمة)
*/
static StmtTy assignment_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // (تعبيرات_نجمة "=") + (تعبير_انتج > تعبيرات_نجمة) !"="
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLExprSeq* a_{};
		ExprTy b_{};
		if (
			(a_ = (ASDLExprSeq*)kaf2_loop1(_p)) // (أهداف_نجمة "=")+
			and
			(b_ = kaf5(_p)) // تعبير_انتج > تعبيرات_نجمة
			and
			kafParserEngine_lookaheadWithInt(0, kafParserEngine_expectToken, _p, EQUAL) // !"="
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_assign(a_, b_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // هدف إسناد_رجعي ~ (تعبير_انتج > تعبيرات_نجمة)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafIntT cutVar = 0;
		ExprTy a_{};
		AugOperator* b_{};
		ExprTy c_{};
		if (
			(a_ = singleTarget_rule(_p)) // هدف
			and
			(b_ = augAssign_rule(_p)) // إسناد_رجعي
			and
			(cutVar = 1)
			and
			(c_ = kaf5(_p)) // تعبير_انتج > تعبير_نجمة
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_augAssign(a_, b_->type, c_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}


// kaf36_loop0: خطية_معامل_ربما_قيمة
static ASDLSeq* kaf36_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // خطية_معامل_ربما_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		NameDefaultPair* lambdaParamMaybeDefaultVar{};
		while (
			(lambdaParamMaybeDefaultVar = lambdaParamMaybeDefault_rule(_p))  // خطية_معامل_ربما_قيمة
			)
		{
			res = lambdaParamMaybeDefaultVar;
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// kaf35_loop0: خطية_معامل_بدون_قيمة
static ASDLSeq* kaf35_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // خطية_معامل_بدون_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgTy lambdaParamNoDefaultVar{};
		while (
			(lambdaParamNoDefaultVar = lambdaParamNoDefault_rule(_p))  // خطية_معامل_بدون_قيمة
			)
		{
			res = lambdaParamNoDefaultVar;
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// kaf34_loop0: خطية_معامل_مع_قيمة
static ASDLSeq* kaf34_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // خطية_معامل_مع_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		NameDefaultPair* lambdaParamWithDefaultVar{};
		while (
			(lambdaParamWithDefaultVar = lambdaParamWithDefault_rule(_p))  // خطية_معامل_مع_قيمة
			)
		{
			res = lambdaParamWithDefaultVar;
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// kaf36_loop1: خطية_معامل_ربما_قيمة
static ASDLSeq* kaf36_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // خطية_معامل_ربما_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		NameDefaultPair* lambdaParamMaybeDefaultVar{};
		while (
			(lambdaParamMaybeDefaultVar = lambdaParamMaybeDefault_rule(_p))  // خطية_معامل_ربما_قيمة
			)
		{
			res = lambdaParamMaybeDefaultVar;
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// kaf35_loop1: خطية_معامل_بدون_قيمة
static ASDLSeq* kaf35_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // خطية_معامل_بدون_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgTy lambdaParamNoDefaultVar{};
		while (
			(lambdaParamNoDefaultVar = lambdaParamNoDefault_rule(_p))  // خطية_معامل_بدون_قيمة
			)
		{
			res = lambdaParamNoDefaultVar;
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// kaf34_loop1: خطية_معامل_مع_قيمة
static ASDLSeq* kaf34_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // خطية_معامل_مع_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		NameDefaultPair* lambdaParamWithDefaultVar{};
		while (
			(lambdaParamWithDefaultVar = lambdaParamWithDefault_rule(_p))  // خطية_معامل_مع_قيمة
			)
		{
			res = lambdaParamWithDefaultVar;
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// خطية_معامل: اسم
static ArgTy lambdaParam_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ArgTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // اسم
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a{};
		if (
			(a = kafParserEngine_nameToken(_p))  // اسم
			)
		{
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_arg(a->V.name.name , nullptr, nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// خطية_معامل_ربما_قيمة: خطية_معامل قيمة_افتراضية؟ "," > خطية_معامل قيمة_افتراضية؟ &":"
static NameDefaultPair* lambdaParamMaybeDefault_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	NameDefaultPair* res{};
	KafIntT mark = _p->mark;
	{ // خطية_معامل قيمة_افتراضية؟ ","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ArgTy a{};
		ExprTy c{};
		if (
			(a = lambdaParam_rule(_p))  // خطية_معامل
			and
			(c = default_rule(_p), !_p->errorIndicator)  // قيمة_افتراضية؟
			and
			(literal = kafParserEngine_expectToken(_p, COMMA))  // ","
			)
		{
			res = kafParserEngine_nameDefaultPair (_p, a, c, nullptr);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // خطية_معامل قيمة_افتراضية؟ &":"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgTy a{};
		ExprTy c{};
		if (
			(a = lambdaParam_rule(_p))  // خطية_معامل
			and
			(c = default_rule(_p), !_p->errorIndicator)  // قيمة_افتراضية؟
			and
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, COLON)  // ":"
			)
		{
			res = kafParserEngine_nameDefaultPair(_p, a, c, nullptr);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// خطية_معامل_مع_قيمة: خطية_معامل قيمة_افتراضية "," > خطية_معامل قيمة_افتراضية &":"
static NameDefaultPair* lambdaParamWithDefault_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	NameDefaultPair* res{};
	KafIntT mark = _p->mark;
	{ // خطية_معامل قيمة_افتراضية ","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ArgTy a{};
		ExprTy c{};
		if (
			(a = lambdaParam_rule(_p))  // خطية_معامل
			and
			(c = default_rule(_p))  // قيمة_افتراضية
			and
			(literal = kafParserEngine_expectToken(_p, COMMA))  // ","
			)
		{
			res = kafParserEngine_nameDefaultPair(_p, a, c, nullptr);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // خطية_معامل قيمة_افتراضية &":"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgTy a{};
		ExprTy c{};
		if (
			(a = lambdaParam_rule(_p))  // خطية_معامل
			and
			(c = default_rule(_p))  // قيمة_افتراضية
			and
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, COLON)  // ":"
			)
		{
			res = kafParserEngine_nameDefaultPair(_p, a, c, nullptr);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// خطية_معامل_بدون_قيمة: خطية_معامل "," > خطية_معامل &":"
static ArgTy lambdaParamNoDefault_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ArgTy res{};
	KafIntT mark = _p->mark;
	{ // خطية_معامل ","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ArgTy a{};
		if (
			(a = lambdaParam_rule(_p))  // خطية_معامل
			and
			(literal = kafParserEngine_expectToken(_p, COMMA))  // ","
			)
		{
			res = a;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // خطية_معامل &":"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgTy a{};
		if (
			(a = lambdaParam_rule(_p))  // خطية_معامل
			and
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, COLON)  // ":"
			)
		{
			res = a;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// خطية_معامل_كلمات_مفتاحية: "**" خطية_معامل_بدون_قيمة
static ArgTy lambdaKwds_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ArgTy res{};
	KafIntT mark = _p->mark;
	{ // "**" خطية_معامل_بدون_قيمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ArgTy a{};
		if (
			(literal = kafParserEngine_expectToken(_p, DOUBLESTAR))  // "**"
			and
			(a = lambdaParamNoDefault_rule(_p))  // خطية_معامل_بدون_قيمة
			)
		{
			res = a;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
/*
خطية_الباقي_نجمة:
    > "*" خطية_معامل_بدون_قيمة خطية_معامل_ربما_قيمة* خطية_معامل_كلمات_مفتاحية?
    > "*" "," خطية_معامل_ربما_قيمة+ خطية_معامل_كلمات_مفتاحية?
    > خطية_معامل_كلمات_مفتاحية
*/
static StarEtc* lambdaStarEtc_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StarEtc* res{};
	KafIntT mark = _p->mark;
	{ // "*" خطية_معامل_بدون_قيمة خطية_معامل_ربما_قيمة* خطية_معامل_كلمات_مفتاحية?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ArgTy a{};
		ASDLSeq* b{};
		ArgTy c{};
		if (
			(literal = kafParserEngine_expectToken(_p, STAR))  // "*"
			and
			(a = lambdaParamNoDefault_rule(_p))  // خطية_معامل_بدون_قيمة
			and
			(b = kaf36_loop0(_p))  // خطية_معامل_ربما_قيمة*
			and
			(c = lambdaKwds_rule(_p), !_p->errorIndicator)  // خطية_معامل_كلمات_مفتاحية?
			)
		{
			res = kafParserEngine_starEtc(_p, a, b, c);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // '*' ',' خطية_معامل_ربما_قيمة+ خطية_معامل_كلمات_مفتاحية?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLSeq* b{};
		ArgTy c{};
		if (
			(literal = kafParserEngine_expectToken(_p, STAR))  // "*"
			and
			(literal1 = kafParserEngine_expectToken(_p, COMMA))  // ","
			and
			(b = kaf36_loop1(_p))  // خطية_معامل_ربما_قيمة+
			and
			(c = lambdaKwds_rule(_p), !_p->errorIndicator)  // خطية_معامل_كلمات_مفتاحية?
			)
		{
			res = kafParserEngine_starEtc(_p, nullptr, b, c);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // خطية_معامل_كلمات_مفتاحية
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgTy a{};
		if (
			(a = lambdaKwds_rule(_p))  // خطية_معامل_كلمات_مفتاحية
			)
		{
			res = kafParserEngine_starEtc(_p, nullptr, nullptr, a);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
/*
خطية_معامل_مع_قيمة_شرطة:
    > خطية_معامل_بدون_قيمة* خطية_معامل_مع_قيمة+ "/" ","
    > خطية_معامل_بدون_قيمة* خطية_معامل_مع_قيمة+ "/" &":"
*/
static SlashWithDefault* lambdaSlashWithDefault_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	SlashWithDefault* res{};
	KafIntT mark = _p->mark;
	{ // خطية_معامل_بدون_قيمة* خطية_معامل_مع_قيمة+ "/" ","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLSeq* a{};
		ASDLSeq* b{};
		if (
			(a = kaf35_loop0(_p))  // خطية_معامل_بدون_قيمة*
			and
			(b = kaf34_loop1(_p))  // خطية_معامل_مع_قيمة+
			and
			(literal = kafParserEngine_expectToken(_p, SLASH))  // "/"
			and
			(literal1 = kafParserEngine_expectToken(_p, COMMA))  // ","
			)
		{
			res = kafParserEngine_slashWithDefault(_p, (ASDLArgSeq*)a, b);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // خطية_معامل_بدون_قيمة* خطية_معامل_مع_قيمة+ "/" &":"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ASDLSeq* a{};
		ASDLSeq* b{};
		if (
			(a = kaf35_loop0(_p))  // خطية_معامل_بدون_قيمة*
			and
			(b = kaf34_loop1(_p))  // خطية_معامل_مع_قيمة+
			and
			(literal = kafParserEngine_expectToken(_p, SLASH))  // "/"
			and
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, COLON)  // ":"
			)
		{
			res = kafParserEngine_slashWithDefault(_p, (ASDLArgSeq*)a ,b);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
/*
خطية_معامل_بدون_قيمة_شرطة:
    > خطية_معامل_بدون_قيمة+ "/" ","
    > خطية_معامل_بدون_قيمة+ "/" &":"
*/
static ASDLArgSeq* lambdaSlashNoDefault_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLArgSeq* res{};
	KafIntT mark = _p->mark;
	{ // خطية_معامل_بدون_قيمة+ "/" ","
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ASDLArgSeq* a{};
		if (
			(a = (ASDLArgSeq*)kaf35_loop1(_p))  // خطية_معامل_بدون_قيمة+
			and
			(literal = kafParserEngine_expectToken(_p, SLASH))  // "/"
			and
			(literal1 = kafParserEngine_expectToken(_p, COMMA))  // ","
			)
		{
			res = a;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // خطية_معامل_بدون_قيمة+ "/" &":"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ASDLArgSeq* a{};
		if (
			(a = (ASDLArgSeq*)kaf35_loop1(_p))  // خطية_معامل_بدون_قيمة+
			and
			(literal = kafParserEngine_expectToken(_p, SLASH))  // "/"
			and
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, COLON)  // ":"
			)
		{
			res = a;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
/*
معاملات_خطية:
    > خطية_معامل_بدون_قيمة_شرطة خطية_معامل_بدون_قيمة* خطية_معامل_مع_قيمة* خطية_الباقي_نجمة?
    > خطية_معامل_مع_قيمة_شرطة خطية_معامل_مع_قيمة* خطية_الباقي_نجمة?
    > خطية_معامل_بدون_قيمة+ خطية_معامل_مع_قيمة_شرطة* خطية_الباقي_نجمة?
    > خطية_معامل_مع_قيمة+ خطية_الباقي_نجمة?
    > خطية_الباقي_نجمة
*/
static ArgumentsTy lambdaParameters_rule(KafParser* _p) {
	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ArgumentsTy res = nullptr;
	KafIntT mark = _p->mark;
	{ // خطية_معامل_بدون_قيمة_شرطة خطية_معامل_بدون_قيمة* خطية_معامل_مع_قيمة* خطية_الباقي_نجمة?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLArgSeq* a{};
		ASDLArgSeq* b{};
		ASDLSeq* c{};
		StarEtc* d{};
		if (
			(a = lambdaSlashNoDefault_rule(_p))  // خطية_معامل_بدون_قيمة_شرطة
			and
			(b = (ASDLArgSeq*)kaf35_loop0(_p))  // خطية_معامل_بدون_قيمة*
			and
			(c = kaf34_loop0(_p))  // خطية_معامل_مع_قيمة*
			and
			(d = lambdaStarEtc_rule(_p), !_p->errorIndicator)  // خطية_الباقي_نجمة?
			)
		{
			res = kafParserEngine_makeArguments(_p, a, nullptr, b, c, d);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // خطية_معامل_مع_قيمة_شرطة خطية_معامل_مع_قيمة* خطية_الباقي_نجمة?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		SlashWithDefault* a{};
		ASDLSeq* b{};
		StarEtc* c{};
		if (
			(a = lambdaSlashWithDefault_rule(_p))  // خطية_معامل_مع_قيمة_شرطة
			and
			(b = kaf34_loop0(_p))  // خطية_معامل_مع_قيمة*
			and
			(c = lambdaStarEtc_rule(_p), !_p->errorIndicator)  // خطية_الباقي_نجمة?
			)
		{
			res = kafParserEngine_makeArguments(_p, nullptr, a, nullptr, b, c);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // خطية_معامل_بدون_قيمة+ خطية_معامل_مع_قيمة_شرطة* خطية_الباقي_نجمة?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLArgSeq* a{};
		ASDLSeq* b{};
		StarEtc* c{};
		if (
			(a = (ASDLArgSeq*)kaf35_loop1(_p))  // خطية_معامل_بدون_قيمة+
			and
			(b = kaf34_loop0(_p))  // خطية_معامل_مع_قيمة_شرطة*
			and
			(c = lambdaStarEtc_rule(_p), !_p->errorIndicator)  // خطية_الباقي_نجمة?
			)
		{
			res = kafParserEngine_makeArguments (_p, nullptr, nullptr, a, b, c);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // خطية_معامل_مع_قيمة+ خطية_الباقي_نجمة?
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLSeq* a{};
		StarEtc* b{};
		if (
			(a = kaf34_loop1(_p))  // خطية_معامل_مع_قيمة+
			and
			(b = lambdaStarEtc_rule(_p), !_p->errorIndicator)  // خطية_الباقي_نجمة?
			)
		{
			res = kafParserEngine_makeArguments(_p, nullptr, nullptr, nullptr, a, b);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // خطية_الباقي_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StarEtc* a{};
		if (
			(a = lambdaStarEtc_rule(_p))  // خطية_الباقي_نجمة
			)
		{
			res = kafParserEngine_makeArguments(_p, nullptr, nullptr, nullptr, nullptr, a);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// _معاملات_خطية: معاملات_خطية
static ArgumentsTy lambdaParams_rule(KafParser *_p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ArgumentsTy res = nullptr;
	KafIntT mark = _p->mark;
	{ // معاملات_خطية
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ArgumentsTy lambdaParametersVar{};
		if (
			(lambdaParametersVar = lambdaParameters_rule(_p))  // معاملات_خطية
			)
		{
			res = lambdaParametersVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// تعريف_الخطية: "خطية" معاملات_خطية? ":" تعبير
static ExprTy lambdef_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;
	{ // "خطية" معاملات_خطية? ":" تعبير
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		ArgumentsTy a{};
		ExprTy b{};
		if (
			(keyword = kafParserEngine_expectToken(_p, 568))  // "خطية"
			and
			(a = lambdaParams_rule(_p), !_p->errorIndicator)  // معاملات_خطية?
			and
			(literal = kafParserEngine_expectToken(_p, 11))  // ":"
			and
			(b = expression_rule(_p))  // تعبير
			)
		{
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_lambda((a) ? a : kafParserEngine_emptyArguments(_p), b, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// kaf32: '@' تعبير_اسمي سطر
static void* kaf32(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;
	{ // '@' تعبير_اسمي سطر
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		ExprTy f{};
		KafPToken* newlineVar{};
		if (
			(literal = kafParserEngine_expectToken(_p, AT))  // '@'
			and
			(f = expression_rule(_p))  // تعبير_اسمي
			and
			(newlineVar = kafParserEngine_expectToken(_p, NEWLINE))  // 'سطر'
			)
		{
			res = f;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// kaf20_loop1: ('@' تعبير_اسمي سطر)
static ASDLSeq* kaf20_loop1(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // ('@' تعبير_اسمي سطر)
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* var1{};
		while (
			(var1 = kaf32(_p))  // '@' تعبير_اسمي سطر
			)
		{
			res = var1;
			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// تغليف: (('@' تعبير_اسمي سطر))+
static ASDLExprSeq* decorators_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLExprSeq* res{};
	KafIntT mark = _p->mark;
	{ // (('@' تعبير_اسمي سطر))+
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLExprSeq* a{};
		if (
			(a = (ASDLExprSeq*)kaf20_loop1(_p))  // (('@' تعبير_اسمي سطر))+
			)
		{
			res = a;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

/*
	تعريف_دالة:
		> "دالة" *اسم* "(" معاملات_? ")" ":" كتلة
		> "مزامنة" "دالة" *اسم* "(" معاملات_? ")" ":" كتلة
*/
static StmtTy functionDefRaw_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // "دالة" *اسم* "(" معاملات؟ ")" ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		KafPToken* literal{};
		KafPToken* literal1{};
		KafPToken* literal2{};
		ExprTy a_{};
		ArgumentsTy b_{};
		ASDLStmtSeq* c_{};

		if (
			(keyword = kafParserEngine_expectToken(_p, FUNC_KW)) // "دالة"
			and
			(a_ = kafParserEngine_nameToken(_p)) // *اسم*
			and
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(b_ = parameters_rule(_p), !_p->errorIndicator) // معاملات?
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			and
			(literal2 = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(c_ = block_rule(_p)) // كتلة
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_functionDef(a_->V.name.name, b_ ? b_ : (ArgumentsTy)kafParserEngine_emptyArguments(_p), c_, nullptr, nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "مزامنة" "دالة" *اسم* "(" معاملات_؟ ")" ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword_{};
		KafPToken* keyword_1{};
		KafPToken* literal_{};
		KafPToken* literal_1{};
		KafPToken* literal_2{};
		ExprTy a_{};
		ArgumentsTy b_{};
		ASDLStmtSeq* c_{};

		if (
			(keyword_ = kafParserEngine_expectToken(_p, CLASS_KW)) // "مزامنة"
			and
			(keyword_1 = kafParserEngine_expectToken(_p, FUNC_KW)) // "دالة"
			and
			(a_ = kafParserEngine_nameToken(_p)) // *اسم*
			and
			(literal_ = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(b_ = parameters_rule(_p), !_p->errorIndicator) // معاملات؟
			and
			(literal_1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			and
			(literal_2 = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(c_ = block_rule(_p)) // كتلة
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_asyncFunctionDef(a_->V.name.name, b_ ? b_ : (ArgumentsTy)kafParserEngine_emptyArguments(_p), c_, nullptr, nullptr, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// تعريف_دالة: تغليف تعريف_دالة_خام | تعريف_دالة_خام
static StmtTy functionDef_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	{ // تغليف تعريف_دالة_خام
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLExprSeq* d{};
		StmtTy f{};
		if (
			(d = decorators_rule(_p))  // تغليف
			and
			(f = functionDefRaw_rule(_p))  // تعريف_دالة_خام
			)
		{
			res = kafParserEngine_functionDefDecorators (_p, d, f);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعريف_دالة_خام
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy functionDefRawVar{};
		if (
			(functionDefRawVar = functionDefRaw_rule(_p))  // تعريف_دالة_خام
			)
		{
			res = functionDefRawVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}


// كاف33: 'صنف' > '@'
static void * kaf33(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // 'صنف'
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if (
			(keyword = kafParserEngine_expectToken(_p, CLASS_KW))  // 'صنف'
			)
		{
			res = keyword;
			goto done;
		}
		_p->mark = mark;
	}
	{ // '@'
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* _literal;
		if (
			(_literal = kafParserEngine_expectToken(_p, AT))  // '@'
			)
		{
			res = _literal;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// كاف4: "(" وسيطات? ")"
static ExprTy kaf4(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ExprTy res{};
	KafIntT mark = _p->mark;

	{ // "(" وسيطات? ")"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		KafPToken* literal1{};
		ExprTy a_{};
		if (
			(literal = kafParserEngine_expectToken(_p, LPAR)) // "("
			and
			(a_ = arguments_rule(_p), !_p->errorIndicator) // وسيطات?
			and
			(literal1 = kafParserEngine_expectToken(_p, RPAR)) // ")"
			) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}
//	^
//	|
//	|
// تعريف_صنف_خام:
//     > "صنف" *اسم* ["(" وسيطات? ")"] ":" كتلة
static StmtTy classDefRaw_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res_{};
	KafIntT mark_ = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark_]->lineNo;
	KafIntT startColOffset = _p->tokens[mark_]->colOffset;

	{ // "صنف" *اسم* ["(" وسيطات? ")"] ":" كتلة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword_{};
		KafPToken* literal_{};
		ExprTy a_{};
		ExprTy b_{};
		ASDLStmtSeq* c_{};

		if (
			(keyword_ = kafParserEngine_expectToken(_p, CLASS_KW)) // "صنف"
			and
			(a_ = kafParserEngine_nameToken(_p)) // *اسم*
			and
			(b_ = kaf4(_p), !_p->errorIndicator) // ["(" وسيطات? ")"]
			and
			(literal_ = kafParserEngine_expectToken(_p, COLON)) // ":"
			and
			(c_ = block_rule(_p), !_p->errorIndicator) // كتلة
			) {
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res_ = kafAST_classDef(a_->V.name.name, b_ ? b_->V.call.args : nullptr, b_ ? b_->V.call.keywords : nullptr, c_, nullptr, EXTRA);
			if (res_ == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark_;
	}

	res_ = nullptr;

done:
	_p->level--;
	return res_;
}
//	^
//	|
//	|
//	تعريف_صنف:
//		> تغليف تعريف_صنف_خام | تعريف_صنف_خام
static StmtTy classDef_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;
	{ // تغليف تعريف_صنف_خام
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLExprSeq* a{};
		StmtTy b{};
		if (
			(a = decorators_rule(_p))  // تغليف
			and
			(b = classDefRaw_rule(_p))  // تعريف_صنف_خام
			)
		{
			res = kafParserEngine_classDefDecorators(_p, a, b);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعريف_صنف_خام
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy classDefRawVar{};
		if (
			(classDefRawVar = classDefRaw_rule(_p))  // تعريف_صنف_خام
			)
		{
			res = classDefRawVar;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}


/*
	حالة_بسيطة:
		> إسناد
		> &"نوع" نوع_بديل
		> تعبيرات_نجمة
		> &"ارجع" حالة_ارجع
		> &("استورد" > "من") حالة_استورد
		> "مرر"
		> &"حذف" حالة_حذف
		> &"انتج" حالة_انتج
		> "توقف"
		> "استمر"
		> &"عام" حالة_عام
		> &"نطاق" حالة_نطاق
*/
static StmtTy simpleStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	if (kafParserEngine_isMemorized(_p, SIMPLE_STMT_TYPE, &res)) {
		_p->level--;
		return res;
	}

	KafIntT mark = _p->mark;
	if (_p->mark == _p->fill
		and
		kafParserEngine_fillToken(_p) < 0) {
		_p->errorIndicator = 1;
		_p->level--;
		return nullptr;
	}
	KafIntT startLineNo = _p->tokens[mark]->lineNo;
	KafIntT startColOffset = _p->tokens[mark]->colOffset;

	{ // إسناد
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy assignmentVar{};
		if ((assignmentVar = assignment_rule(_p))) {
			res = assignmentVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"نوع" نوع_بديل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy typeAliasVar{};
		if (
			kafParserEngine_lookaheadWithString(1, kafParserEngine_expectSoftKeyword, _p, "نوع")
			and
			(typeAliasVar = typeAlias_rule(_p))  // نوع_بديل
			) {
			res = typeAliasVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // تعبيرات_نجمة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ExprTy a_{};
		if ((a_ = starExpressions_rule(_p))) {
			KafPToken* token = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token->endLineNo;
			KafIntT endColOffset = token->endColOffset;
			res = kafAST_expr(a_, EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"ارجع" حالة_ارجع
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, RETURN_KW) // "ارجع"
			and
			(a_ = returnStmt_rule(_p)) // حالة_ارجع
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &("استورد" > "من") حالة_استورد
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookahead(1, kaf8, _p)
			and
			(a_ = importStmt_rule(_p)) // حالة_استورد
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"اطلق" حالة_اطلق
		if (_p->errorIndicator) { _p->level--; return nullptr; }
		StmtTy raiseStmtVar{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, RAISE_KW)  // "اطلق"
			and
			(raiseStmtVar = raise_stmtRule(_p))  // حالة_اطلق
			)
		{
			res = raiseStmtVar;
			goto done;
		}
		_p->mark = mark;
	}
	{ // "مرر"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* a_{};
		if ((a_ = kafParserEngine_expectToken(_p, PASS_KW))) // "مرر"
		{
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_pass(EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"حذف" حالة_حذف
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, DEL_KW) // "احذف"
			and
			(a_ = delStmt_rule(_p)) // حالة_حذف
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"انتج" حالة_انتج
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, YIELD_KW) // "انتج"
			and
			(a_ = yieldStmt_rule(_p)) // حالة_انتج
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // "توقف"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* a_{};
		if ((a_ = kafParserEngine_expectToken(_p, BREAK_KW))) // "توقف"
		{
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_break(EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "استمر"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* a_{};
		if ((a_ = kafParserEngine_expectToken(_p, CONTINUE_KW))) // "استمر"
		{
			KafPToken* token_ = kafParserEngine_getLastNonWhitespaceToken(_p);
			if (token_ == nullptr) { _p->level--; return nullptr; }

			KafIntT endLineNo = token_->endLineNo;
			KafIntT endColOffset = token_->endColOffset;
			res = kafAST_continue(EXTRA);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"عام" حالة_عام
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, GLOBAL_KW) // "global"
			and
			(a_ = globalStmt_rule(_p)) // حالة_عام
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"نطاق" حالة_نطاق
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, NONLOCALE_KW) // "nonlocal"
			and
			(a_ = nonlocalStmt_rule(_p)) // حالة_نطاق
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	kafParserEngine_insertMemo(_p, mark, SIMPLE_STMT_TYPE, res);
	_p->level--;
	return res;
}

// كاف32_حلقة0: "؛" حالة_بسيطة
static ASDLSeq* kaf32_loop0(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // "؛" حالة_بسيطة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		StmtTy element{};
		while (
			(literal = kafParserEngine_expectToken(_p, SEMI))  // "؛"
			and
			(element = simpleStmt_rule(_p))  // حالة_بسيطة
			) {
			res = element;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// كاف13_تجميع: حالة_بسيطة كاف32_حلقة0
static ASDLSeq* kaf13_gather(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLSeq* res{};
	KafIntT mark = _p->mark;

	{ // حالة_بسيطة كاف32_حلقة0
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy elem{};
		ASDLSeq* seq{};
		if (
			(elem = simpleStmt_rule(_p))  // حالة_بسيطة
			and
			(seq = kaf32_loop0(_p))  // كاف32_حلقة0
			) {
			res = kafParserEngine_seqInsertInFront(_p, elem, seq);
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}
// ^
// |
// |
/*
	حالات بسيطة:
		| حالة_بسيطة !"؛" سطر
		| "؛".حالة_بسيطة+ "؛"؟ سطر
*/
static ASDLStmtSeq* simpleStmts_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLStmtSeq* res{};
	KafIntT mark = _p->mark;

	{ // حالة_بسيطة *سطر*
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		KafPToken* newline{};
		if (
			(a_ = simpleStmt_rule(_p)) // حالة_بسيطة
			and
			kafParserEngine_lookaheadWithInt(0, kafParserEngine_expectToken, _p, SEMI)  // "؛"
			and
			(newline = kafParserEngine_expectToken(_p, NEWLINE)) // سطر
			) {
			res = (ASDLStmtSeq*)kafParserEngine_singletonSeq(_p, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // "؛".حالة_بسيطة+ ";"? سطر
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		void* optVar{};
		ASDLStmtSeq* a{};
		KafPToken* newlineVar{};
		if (
			(a = (ASDLStmtSeq*)kaf13_gather(_p))  // "؛".حالة_بسيطة+
			and
			(optVar = kafParserEngine_expectToken(_p, SEMI), !_p->errorIndicator)  // "؛"?
			and
			(newlineVar = kafParserEngine_expectToken(_p, NEWLINE))  // سطر
			) {
			res = a;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}


// كاف3: "دالة" > "@" > "مزامنة"
static void* kaf3(KafParser* _p) {
	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "دالة"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if ((keyword = kafParserEngine_expectToken(_p, FUNC_KW))) // "دالة"
		{
			res = keyword;
			goto done;
		}
		_p->mark = mark;
	}
	{ // '@'
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* literal{};
		if (
			(literal = kafParserEngine_expectToken(_p, AT))  // "@"
			)
		{
			res = literal;
			goto done;
		}
		_p->mark = mark;
	}
	{ // "مزامنة"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if ((keyword = kafParserEngine_expectToken(_p, ASYNC_KW))) // "مزامنة"
		{
			res = keyword;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}

// كاف2: "عند" > "مزامنة"
static void* kaf2(KafParser* _p) {
	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "عند"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if ((keyword = kafParserEngine_expectToken(_p, WITH_KW))) // "عند"
		{
			res = keyword;
			goto done;
		}
		_p->mark = mark;
	}
	{ // "مزامنة"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if ((keyword = kafParserEngine_expectToken(_p, ASYNC_KW))) // "مزامنة"
		{
			res = keyword;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}

// كاف1: "لكل" > "مزامنة"
static void* kaf1(KafParser* _p) {
	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	{ // "لكل"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword{};
		if ((keyword = kafParserEngine_expectToken(_p, FOR_KW))) // "لكل"
		{
			res = keyword;
			goto done;
		}
		_p->mark = mark;
	}
	{ // "مزامنة"
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		KafPToken* keyword_{};
		if ((keyword_ = kafParserEngine_expectToken(_p, ASYNC_KW))) // "مزامنة"
		{
			res = keyword_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}


/*
	حالة_مركبة:
		| &("دالة" > "@" > "مزامنة") تعريف_دالة
		| &"اذا" حالة_اذا
		| &("صنف" | "@") تعريف_صنف
		| &("عند" > "مزامنة") حالة_عند
		| &"حاول" حالة_حاول
		| &("لكل" > "مزامنة") حالة_لكل
		| &'بينما' حالة_بينما
*/
static StmtTy compoundStmt_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	StmtTy res{};
	KafIntT mark = _p->mark;

	{ // &("دالة" > "@" > "مزامنة") تعريف_دالة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookahead(1, kaf3, _p)
			and
			(a_ = functionDef_rule(_p)) // تعريف_دالة
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"اذا" حالة_اذا
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, IF_KW) // "اذا"
			and
			(a_ = ifStmt_rule(_p)) // حالة_اذا
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"صنف" تعريف_صنف
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookahead(1, kaf33, _p) // "صنف"
			and
			(a_ = classDef_rule(_p)) // تعريف_صنف
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &("عند" > "مزامنة") حالة_عند
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookahead(1, kaf2, _p)
			and
			(a_ = withStmt_rule(_p)) // حالة_عند
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &("لكل" > "مزامنة") حالة_لكل
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookahead(1, kaf1, _p)
			and
			(a_ = forStmt_rule(_p)) // حالة_لكل
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"حاول" حالة_حاول
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, TRY_KW)
			and
			(a_ = tryStmt_rule(_p)) // حالة_حاول
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}
	{ // &"بينما" حالة_بينما
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if (
			kafParserEngine_lookaheadWithInt(1, kafParserEngine_expectToken, _p, WHILE_KW) // "while"
			and
			(a_ = whileStmt_rule(_p)) // حالة_بينما
			) {
			res = a_;
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;

done:
	_p->level--;
	return res;
}


// حالة: حالة_مركبة > حالة_بسيطة
static ASDLStmtSeq* statement_rule(KafParser* _p) {
	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLStmtSeq* res{};
	KafIntT mark = _p->mark;

	{ // حالة_مركبة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		StmtTy a_{};
		if ((a_ = compoundStmt_rule(_p))) {
			res = (ASDLStmtSeq*)kafParserEngine_singletonSeq(_p, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}
	{ // حالات_بسيطة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLStmtSeq* a_{};
		if ((a_ = (ASDLStmtSeq*)simpleStmts_rule(_p))) {
			res = a_;
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}


// كاف1_حلقة1: حالة
static ASDLSeq* kaf1_loop1(KafParser* _p) {
	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	void* res{};
	KafIntT mark = _p->mark;

	KafPArray children{};
	if (!children.data) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}

	{ // حالة
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLStmtSeq* statementVar{};
		while ((statementVar = statement_rule(_p))) // حالة
		{
			res = statementVar;

			if (!children.push_back(res)) {
				_p->errorIndicator = 1;
				// kafErr_noMemory();
				_p->level--;
				return nullptr;
			}
			mark = _p->mark;
		}
		_p->mark = mark;
	}

	KafSizeT size = children.size;
	if (size == 0 or _p->errorIndicator) {
		_p->level--;
		return nullptr;
	}
	ASDLSeq* seq = (ASDLSeq*)kafNew_genericSeq(size, _p->astMem);
	if (!seq) {
		_p->errorIndicator = 1;
		// kafErr_noMemory();
		_p->level--;
		return nullptr;
	}
	for (KafIntT i = 0; i < size; i++) ASDL_SEQ_SETUNTYPED(seq, i, children[i]);

	_p->level--;
	return seq;
}
//	^
//	|
//	|
// حالات: حالة+ـ
static ASDLStmtSeq* statements_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ASDLStmtSeq* res{};
	KafIntT mark = _p->mark;
	{ // حالات: حالة+ـ
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLSeq* a_{};
		if (a_ = kaf1_loop1(_p)) // حالة+ـ
		{
			res = (ASDLStmtSeq*)kafParserEngine_seqFlatten(_p, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

// طرفية: حالة_سطر
static ModuleTy interactiveRun_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ModuleTy res = nullptr;
	KafIntT mark = _p->mark;
	{ // طرفية: حالة_سطر
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLStmtSeq* a_{};
		//if (
		//	(a_ = statementNewline_rule(_p))  // طرفية: حالة_سطر
		//	)
		//{
		//	res_ = kafAST_interactive(a_, _p->astMem);
		//	if (res_ == nullptr
		//		and kafErr_occurred())
		//	{
		//		_p->errorIndicator = 1;
		//		_p->level--;
		//		return nullptr;
		//	}
		//	goto done;
		//}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

static ModuleTy evalRun_rule(KafParser* _p) {
	return nullptr;//
}
static ModuleTy funcRun_rule(KafParser* _p) {
	return nullptr;//
}


// ملف: حالات؟ $ـ
static ModuleTy fileRun_rule(KafParser* _p) {

	if (_p->level++ == MAXSTACK) kafParserEngineError_stackOverflow(_p);
	if (_p->errorIndicator) { _p->level--; return nullptr; }

	ModuleTy res{};
	KafIntT mark = _p->mark;
	{ // ملف: حالات؟ $ـ
		if (_p->errorIndicator) { _p->level--; return nullptr; }

		ASDLStmtSeq* a_{};
		KafPToken* endMarkerVar{};
		if (
			(a_ = statements_rule(_p), !_p->errorIndicator)  // حالات؟
			and
			(endMarkerVar = kafParserEngine_expectToken(_p, ENDMARKER)) // نهاية
			) {
			res = kafParserEngine_makeModule(_p, a_);
			if (res == nullptr
				and kafErr_occurred()) {
				_p->errorIndicator = 1;
				_p->level--;
				return nullptr;
			}
			goto done;
		}
		_p->mark = mark;
	}

	res = nullptr;
done:
	_p->level--;
	return res;
}

void* kafParserEngine_parse(KafParser* _p) {
	// تهيئة الكلمات المفتاحية
	_p->keywords = reservedKeywords;
	_p->nKeywordList = nKeywordList;
	_p->softKeyword = softKeywords;

	// بدأ تحليل النص
	void* result{};

	if (_p->startRule == KAF_FILE_INPUT) {
		result = fileRun_rule(_p);
	}
	else if (_p->startRule == KAF_SINGLE_INPUT) {
		result = interactiveRun_rule(_p);
	}
	else if (_p->startRule == KAF_EVAL_INPUT) {
		result = evalRun_rule(_p);
	}
	else if (_p->startRule == KAF_FUNC_TYPE_INPUT) {
		result = funcRun_rule(_p);
	}

	return result;
}



//* assignment_rule
