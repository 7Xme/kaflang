#include "kaf.h"

#include "KafCore_AST.h"
#include "KafCore_Format.h"
#include "KafCore_Long.h"
#include "KafCore_State.h"




class KafASTOptimizeState { // 10
public:
	KafIntT optimize{};
	KafIntT features{};

	KafIntT recursionDepth{};            /* current recursion depth */
	KafIntT recursionLimit{};            /* recursion limit */
};

#define ENTER_RECURSIVE(ST) \
    do { \
        if (++(ST)->recursionDepth > (ST)->recursionLimit) { \
            /*kafErr_setString(_kafExcRecursionError_, \
                "maximum recursion depth exceeded during compilation");*/ \
            return 0; \
        } \
    } while(0)

#define LEAVE_RECURSIVE(ST) \
    do { \
        --(ST)->recursionDepth; \
    } while(0)

static KafIntT make_const(ExprTy _node,
	KafObject* _val, KafASTMem* _astMem) { // 32
	// Even if no new value was calculated, make_const may still
	// need to clear an error (e.g. for division by zero)
	if (_val == nullptr) {
		//if (kafErr_exceptionMatches(_kafExcKeyboardInterrupt_)) {
		//	return 0;
		//}
		kafErr_clear();
		return 1;
	}
	if (kafASTMem_listAddKafObj(_astMem, _val) < 0) {
		KAF_DECREF(_val);
		return 0;
	}
	_node->type = ExprK_::ConstantK;
	_node->V.constant.type = nullptr;
	_node->V.constant.val = _val;
	return 1;
}

#define COPY_NODE(_to, _from) (memcpy((_to), (_from), sizeof(Expr)))

static KafIntT has_starred(ASDLExprSeq* _elts) { // 56
	KafSizeT n = ASDL_SEQ_LEN(_elts);
	for (KafSizeT i = 0; i < n; i++) {
		ExprTy e = (ExprTy)ASDL_SEQ_GET(_elts, i);
		if (e->type == ExprK_::StarK) {
			return 1;
		}
	}
	return 0;
}

static KafObject* unary_not(KafObject* _v) { // 70
	KafIntT r = kafObject_isTrue(_v);
	if (r < 0) return nullptr;
	return kafBool_fromLong(!r);
}

static KafIntT fold_unaryOp(ExprTy _node,
	KafASTMem* _astMem, KafASTOptimizeState* _state) { // 79
	ExprTy arg = _node->V.unaryOp.operand;

	if (arg->type != ExprK_::ConstantK) {
		/* Fold not into comparison */
		if (_node->V.unaryOp.op == UnaryOp_::Not and arg->type == ExprK_::CompareK and
			ASDL_SEQ_LEN(arg->V.compare.ops) == 1) {
			CmpOp_ op = (CmpOp_)ASDL_SEQ_GET(arg->V.compare.ops, 0);
			switch (op) {
			case CmpOp_::Is:
				op = CmpOp_::IsNot;
				break;
			case CmpOp_::IsNot:
				op = CmpOp_::Is;
				break;
			case CmpOp_::In:
				op = CmpOp_::NotIn;
				break;
			case CmpOp_::NotIn:
				op = CmpOp_::In;
				break;
				// The remaining comparison operators can't be safely inverted
			case CmpOp_::Equal:
			case CmpOp_::NotEq:
			case CmpOp_::LessThan:
			case CmpOp_::LessThanEq:
			case CmpOp_::GreaterThan:
			case CmpOp_::GreaterThanEq:
				op = (CmpOp_)0; // The AST enums leave "0" free as an "unused" marker
				break;
				// No default case, so the compiler will emit a warning if new
				// comparison operators are added without being handled here
			}
			if (op) {
				ASDL_SEQ_SET(arg->V.compare.ops, 0, op);
				COPY_NODE(_node, arg);
				return 1;
			}
		}
		return 1;
	}

	typedef KafObject* (*UnaryOp)(KafObject*);
	static const UnaryOp ops[] = {
		nullptr,
		kafNumber_invert,			// [UnaryOp_::Invert]
		unary_not,					// [UnaryOp_::Not] 
		kafNumber_positive,		// [UnaryOp_::UAdd] 
		kafNumber_negative,		// [UnaryOp_::USub] 
	};
	KafObject* newval = ops[_node->V.unaryOp.op](arg->V.constant.val);
	return make_const(_node, newval, _astMem);
}

static KafSizeT check_complexity(KafObject* _obj, KafSizeT _limit) { // 147
	if (KAFTUPLE_CHECK(_obj)) {
		KafSizeT i{};
		_limit -= KAFTUPLE_GET_SIZE(_obj);
		for (i = 0; _limit >= 0 and i < KAFTUPLE_GET_SIZE(_obj); i++) {
			_limit = check_complexity(KAFTUPLE_GET_ITEM(_obj, i), _limit);
		}
		return _limit;
	}
	return _limit;
}

 // 161
#define MAX_INT_SIZE           128  /* bits */
#define MAX_COLLECTION_SIZE    256  /* items */
#define MAX_STR_SIZE          4096  /* characters */
#define MAX_TOTAL_ITEMS       1024  /* including nested collections */

static KafObject* safe_multiply(KafObject* _v, KafObject* _w) { // 166
	if (KAFLONG_CHECK(_v) and KAFLONG_CHECK(_w) and
		!_kafLong_isZero((KafLongObject*)_v) and !_kafLong_isZero((KafLongObject*)_w)) {
		int64_t vBits = _kafLong_numBits(_v);
		int64_t wBits = _kafLong_numBits(_w);
		if (vBits + wBits > MAX_INT_SIZE) {
			return nullptr;
		}
	}
	else if (KAFLONG_CHECK(_v) and KAFTUPLE_CHECK(_w)) {
		KafSizeT size = KAFTUPLE_GET_SIZE(_w);
		if (size) {
			long n = kafLong_asLong(_v);
			if (n < 0 or n > MAX_COLLECTION_SIZE / size) {
				return nullptr;
			}
			if (n and check_complexity(_w, MAX_TOTAL_ITEMS / n) < 0) {
				return nullptr;
			}
		}
	}
	else if (KAFLONG_CHECK(_v) and (KAFUSTR_CHECK(_w) or KAFBYTES_CHECK(_w))) {
		KafSizeT size = KAFUSTR_CHECK(_w) ? KAFUSTR_GET_LENGTH(_w) :
			KAFBYTES_GET_SIZE(_w);
		if (size) {
			long n = kafLong_asLong(_v);
			if (n < 0 or n > MAX_STR_SIZE / size) {
				return nullptr;
			}
		}
	}
	else if (KAFLONG_CHECK(_w)
		and (KAFTUPLE_CHECK(_v)
			or KAFUSTR_CHECK(_v)
			or KAFBYTES_CHECK(_v))
		) {
		return safe_multiply(_w, _v);
	}

	return kafNumber_multiply(_v, _w);
}


static KafObject* safe_power(KafObject* _v, KafObject* _w) { // 212
	if (KAFLONG_CHECK(_v) and KAFLONG_CHECK(_w) and
		!_kafLong_isZero((KafLongObject*)_v) and _kafLong_isPositive((KafLongObject*)_w)) {
		int64_t vBits = _kafLong_numBits(_v);
		KafUSizeT wBits = kafLong_asSizeT(_w);
		if (wBits == (KafUSizeT)-1) {
			return nullptr;
		}
		if ((uint64_t)vBits > MAX_INT_SIZE / wBits) {
			return nullptr;
		}
	}

	return kafNumber_power(_v, _w, KAF_NONE);
}

static KafObject* safe_mod(KafObject* _v, KafObject* _w) { // 250
	if (KAFUSTR_CHECK(_v) or KAFBYTES_CHECK(_v)) {
		return nullptr;
	}

	return kafNumber_remainder(_v, _w);
}

static ExprTy parse_literal(KafObject* _fmt,
	KafSizeT* _ppos, KafASTMem* _astMem) { // 261
	const void* data = KAFUSTR_DATA(_fmt);
	KafIntT kind = KAFUSTR_KIND(_fmt);
	KafSizeT size = KAFUSTR_GET_LENGTH(_fmt);
	KafSizeT start, pos;
	KafIntT hasPercents = 0;
	start = pos = *_ppos;
	while (pos < size) {
		if (KAFUSTR_READ(kind, data, pos) != '%') {
			pos++;
		}
		else if (pos + 1 < size and KAFUSTR_READ(kind, data, pos + 1) == '%') {
			hasPercents = 1;
			pos += 2;
		}
		else {
			break;
		}
	}
	*_ppos = pos;
	if (pos == start) {
		return nullptr;
	}
	KafObject* str = kafUStr_subString(_fmt, start, pos);
	/* str = str.replace('%%', '%') */
	if (str and hasPercents) {
		KAF_SETREF(str, kafUStr_replace(str, &KAF_STR(DblPercent),
			KAF_LATIN1_CHR('%'), -1));
	}
	if (!str) {
		return nullptr;
	}

	if (kafASTMem_listAddKafObj(_astMem, str) < 0) {
		KAF_DECREF(str);
		return nullptr;
	}
	return kafAST_constant(str, nullptr, -1, -1, -1, -1, _astMem);
}

#define MAXDIGITS 3 // 304

static KafIntT simpleFormat_argParse(KafObject* _fmt, KafSizeT* _ppos,
	KafIntT* _spec, KafIntT* _flags, KafIntT* _width, KafIntT* _prec) { // 306
	KafSizeT pos = *_ppos, len = KAFUSTR_GET_LENGTH(_fmt);
	KafUCS4 ch{};

#define NEXTC do {                      \
    if (pos >= len) {                   \
        return 0;                       \
    }                                   \
    ch = KAFUSTR_READ_CHAR(_fmt, pos); \
    pos++;                              \
} while (0)

	*_flags = 0;
	while (1) {
		NEXTC;
		switch (ch) {
		case '-': *_flags |= F_LJUST; continue;
		case '+': *_flags |= F_SIGN; continue;
		case ' ': *_flags |= F_BLANK; continue;
		case '#': *_flags |= F_ALT; continue;
		case '0': *_flags |= F_ZERO; continue;
		}
		break;
	}
	if ('0' <= ch && ch <= '9') {
		*_width = 0;
		KafIntT digits = 0;
		while ('0' <= ch and ch <= '9') {
			*_width = *_width * 10 + (ch - '0');
			NEXTC;
			if (++digits >= MAXDIGITS) {
				return 0;
			}
		}
	}

	if (ch == '.') {
		NEXTC;
		*_prec = 0;
		if ('0' <= ch and ch <= '9') {
			KafIntT digits = 0;
			while ('0' <= ch and ch <= '9') {
				*_prec = *_prec * 10 + (ch - '0');
				NEXTC;
				if (++digits >= MAXDIGITS) {
					return 0;
				}
			}
		}
	}
	*_spec = ch;
	*_ppos = pos;
	return 1;

#undef NEXTC
}

static ExprTy parse_format(KafObject* _fmt, KafSizeT* _ppos,
	ExprTy _arg, KafASTMem* _astMem) { // 366
	KafIntT spec{}, flags{}, width = -1, prec = -1;
	if (!simpleFormat_argParse(_fmt, _ppos, &spec, &flags, &width, &prec)) {
		// Unsupported format.
		return nullptr;
	}
	if (spec == 's' or spec == 'r' or spec == 'a') {
		char buf[1 + MAXDIGITS + 1 + MAXDIGITS + 1], * p = buf;
		if (!(flags & F_LJUST) && width > 0) {
			*p++ = '>';
		}
		if (width >= 0) {
			p += snprintf(p, MAXDIGITS + 1, "%d", width);
		}
		if (prec >= 0) {
			p += snprintf(p, MAXDIGITS + 2, ".%d", prec);
		}
		ExprTy format_spec = nullptr;
		if (p != buf) {
			KafObject* str = kafUStr_fromString(buf);
			if (str == nullptr) {
				return nullptr;
			}
			if (kafASTMem_listAddKafObj(_astMem, str) < 0) {
				KAF_DECREF(str);
				return nullptr;
			}
			format_spec = kafAST_constant(str, nullptr, -1, -1, -1, -1, _astMem);
			if (format_spec == nullptr) {
				return nullptr;
			}
		}
		return kafAST_formattedValue(_arg, spec, format_spec,
			_arg->lineNo, _arg->colOffset,
			_arg->endLineNo, _arg->endColOffset,
			_astMem);
	}
	// Unsupported format.
	return nullptr;
}

static KafIntT optimize_format(ExprTy _node,
	KafObject* _fmt, ASDLExprSeq* _elts, KafASTMem* _astMem) { // 409
	KafSizeT pos = 0;
	KafSizeT cnt = 0;
	ASDLExprSeq* seq = kafNew_exprSeq(ASDL_SEQ_LEN(_elts) * 2 + 1, _astMem);
	if (!seq) {
		return 0;
	}
	seq->size = 0;

	while (1) {
		ExprTy lit = parse_literal(_fmt, &pos, _astMem);
		if (lit) {
			ASDL_SEQ_SET(seq, seq->size++, lit);
		}
		else if (kafErr_occurred()) {
			return 0;
		}

		if (pos >= KAFUSTR_GET_LENGTH(_fmt)) {
			break;
		}
		if (cnt >= ASDL_SEQ_LEN(_elts)) {
			// More format units than items.
			return 1;
		}
		pos++;
		ExprTy expr = parse_format(_fmt, &pos, ASDL_SEQ_GET(_elts, cnt), _astMem);
		cnt++;
		if (!expr) {
			return !kafErr_occurred();
		}
		ASDL_SEQ_SET(seq, seq->size++, expr);
	}
	if (cnt < ASDL_SEQ_LEN(_elts)) {
		// More items than format units.
		return 1;
	}
	ExprTy res = kafAST_joinedStr(seq,
		_node->lineNo, _node->colOffset,
		_node->endLineNo, _node->endColOffset,
		_astMem);
	if (!res) {
		return 0;
	}
	COPY_NODE(_node, res);
	return 1;
}


static KafIntT fold_binOp(ExprTy _node,
	KafASTMem* _astMem, KafASTOptimizeState* _state) { // 461
	ExprTy lhs{}, rhs{};
	lhs = _node->V.binOp.left;
	rhs = _node->V.binOp.right;
	if (lhs->type != ExprK_::ConstantK) {
		return 1;
	}
	KafObject* lv = lhs->V.constant.val;

	if (_node->V.binOp.op == Mod and
		rhs->type == ExprK_::TupleK and
		KAFUSTR_CHECK(lv) and
		!has_starred(rhs->V.tuple.elts))
	{
		return optimize_format(_node, lv, rhs->V.tuple.elts, _astMem);
	}

	if (rhs->type != ExprK_::ConstantK) {
		return 1;
	}

	KafObject* rv = rhs->V.constant.val;
	KafObject* newval = nullptr;

	switch (_node->V.binOp.op) {
	case Operator_::Add:
		newval = kafNumber_add(lv, rv);
		break;
	case Operator_::Sub:
		newval = kafNumber_subtract(lv, rv);
		break;
	case Operator_::Mult:
		newval = safe_multiply(lv, rv);
		break;
	case Operator_::Div:
		newval = kafNumber_trueDivide(lv, rv);
		break;
	case Operator_::Mod:
		newval = safe_mod(lv, rv);
		break;
	case Operator_::Pow:
		newval = safe_power(lv, rv);
		break;
	case Operator_::LShift:
		//newval = safe_lshift(lv, rv);
		break;
	case Operator_::RShift:
		newval = kafNumber_rshift(lv, rv);
		break;
	case Operator_::BitOr:
		newval = kafNumber_or(lv, rv);
		break;
	case Operator_::BitXor:
		newval = kafNumber_xor(lv, rv);
		break;
	case Operator_::BitAnd:
		newval = kafNumber_and(lv, rv);
		break;
	case Operator_::FloorDiv:
		newval = kafNumber_floorDivide(lv, rv);
		break;
		// No builtin constants implement the following operators
	//case Operator_::MatMult:
	//	return 1;
		// No default case, so the compiler will emit a warning if new binary
		// operators are added without being handled here
	}

	return make_const(_node, newval, _astMem);
}

static KafObject* make_constTuple(ASDLExprSeq* _elts) { // 534
	for (KafSizeT i = 0; i < ASDL_SEQ_LEN(_elts); i++) {
		ExprTy e = (ExprTy)ASDL_SEQ_GET(_elts, i);
		if (e->type != ExprK_::ConstantK) {
			return nullptr;
		}
	}

	KafObject* newVal = kafTuple_new(ASDL_SEQ_LEN(_elts));
	if (newVal == nullptr) {
		return nullptr;
	}

	for (KafSizeT i = 0; i < ASDL_SEQ_LEN(_elts); i++) {
		ExprTy e = (ExprTy)ASDL_SEQ_GET(_elts, i);
		KafObject* v = e->V.constant.val;
		KAFTUPLE_SET_ITEM(newVal, i, KAF_NEWREF(v));
	}
	return newVal;
}

static KafIntT fold_tuple(ExprTy _node,
	KafASTMem* _astMem, KafASTOptimizeState* _state) { // 558
	KafObject* newVal{};

	if (_node->V.tuple.ctx != ExprContext_::Load)
		return 1;

	newVal = make_constTuple(_node->V.tuple.elts);
	return make_const(_node, newVal, _astMem);
}

static KafIntT fold_subScr(ExprTy _node,
	KafASTMem* _astMem, KafASTOptimizeState* _state) { // 569
	KafObject* newval{};
	ExprTy arg{}, idx{};

	arg = _node->V.subScript.val;
	idx = _node->V.subScript.slice;
	if (_node->V.subScript.ctx != ExprContext_::Load or
		arg->type != ExprK_::ConstantK or
		idx->type != ExprK_::ConstantK)
	{
		return 1;
	}

	newval = kafObject_getItem(arg->V.constant.val, idx->V.constant.val);
	return make_const(_node, newval, _astMem);
}

static KafIntT fold_iter(ExprTy _arg,
	KafASTMem* _astMem, KafASTOptimizeState* _state) { // 594
	KafObject* newVal{};
	if (_arg->type == ExprK_::ListK) {
		/* First change a list into tuple. */
		ASDLExprSeq* elts = _arg->V.list.elts;
		if (has_starred(elts)) {
			return 1;
		}
		ExprContext_ ctx = _arg->V.list.ctx;
		_arg->type = ExprK_::TupleK;
		_arg->V.tuple.elts = elts;
		_arg->V.tuple.ctx = ctx;
		/* Try to create a constant tuple. */
		newVal = make_constTuple(elts);
	}
	else if (_arg->type == ExprK_::SetK) {
		newVal = make_constTuple(_arg->V.set.elts);
		if (newVal) {
			KAF_SETREF(newVal, kafFrozenSet_new(newVal));
		}
	}
	else {
		return 1;
	}
	return make_const(_arg, newVal, _astMem);
}

static KafIntT fold_compare(ExprTy _node,
	KafASTMem* _astMem, KafASTOptimizeState* _state) { // 623
	ASDLIntSeq* ops{};
	ASDLExprSeq* args{};
	KafSizeT i{};

	ops = _node->V.compare.ops;
	args = _node->V.compare.comparators;
	/* Change literal list or set in 'in' or 'not in' into
	   tuple or frozenset respectively. */
	i = ASDL_SEQ_LEN(ops) - 1;
	KafIntT op = ASDL_SEQ_GET(ops, i);
	if (op == CmpOp_::In or op == CmpOp_::NotIn) {
		if (!fold_iter((ExprTy)ASDL_SEQ_GET(args, i), _astMem, _state)) {
			return 0;
		}
	}
	return 1;
}


static KafIntT astFold_mod(ModuleTy, KafASTMem*, KafASTOptimizeState*); // 644
static KafIntT astFold_stmt(StmtTy, KafASTMem*, KafASTOptimizeState*);
static KafIntT astFold_expr(ExprTy, KafASTMem*, KafASTOptimizeState*);
static KafIntT astFold_arguments(ArgumentsTy, KafASTMem*, KafASTOptimizeState*);
static KafIntT astFold_comprehension(ComprehensionTy, KafASTMem*, KafASTOptimizeState*); // 648
static KafIntT astFold_keyword(KeywordTy, KafASTMem*, KafASTOptimizeState*); //  649
static KafIntT astFold_arg(ArgTy, KafASTMem*, KafASTOptimizeState*); // 650
static KafIntT astFold_withItem(WithItemTy, KafASTMem*, KafASTOptimizeState*); // 652
static KafIntT astFold_exceptHandler(ExcepthandlerTy, KafASTMem*, KafASTOptimizeState*); // 653
static KafIntT astFold_typeParam(TypeParamTy, KafASTMem*, KafASTOptimizeState*); // 655



 // 657
#define CALL(_func, _type, _arg) \
    if (!_func((_arg), _ctx, _state)) \
        return 0;

#define CALL_OPT(_func, _type, _arg) \
    if ((_arg) != nullptr and !_func((_arg), _ctx, _state)) \
        return 0;

#define CALL_SEQ(_func, _type, _arg) { \
    KafSizeT i{}; \
    ASDL ## _type ## Seq *seq = (_arg); /* avoid variable capture */ \
    for (i = 0; i < ASDL_SEQ_LEN(seq); i++) { \
        _type ## Ty elt = (_type ## Ty)ASDL_SEQ_GET(seq, i); \
        if (elt != nullptr and !_func(elt, _ctx, _state)) \
            return 0; \
    } \
}



static KafIntT stmtSeq_removeItem(ASDLStmtSeq* _stmts, KafSizeT _idx) { // 676
	if (_idx >= ASDL_SEQ_LEN(_stmts)) {
		return 0;
	}
	for (KafSizeT i = _idx; i < ASDL_SEQ_LEN(_stmts) - 1; i++) {
		StmtTy st = (StmtTy)ASDL_SEQ_GET(_stmts, i + 1);
		ASDL_SEQ_SET(_stmts, i, st);
	}
	_stmts->size--;
	return 1;
}


static KafIntT astFold_body(ASDLStmtSeq* _stmts,
	KafASTMem* _ctx, KafASTOptimizeState* _state) { // 690
	KafIntT docstring = kafAST_getDocString(_stmts) != nullptr;
	if (docstring and (_state->optimize >= 2)) {
		/* remove the docstring */
		if (!stmtSeq_removeItem(_stmts, 0)) {
			return 0;
		}
		docstring = 0;
	}
	CALL_SEQ(astFold_stmt, Stmt, _stmts);
	if (!docstring and kafAST_getDocString(_stmts) != nullptr) {
		StmtTy st = (StmtTy)ASDL_SEQ_GET(_stmts, 0);
		ASDLExprSeq* values = kafNew_exprSeq(1, _ctx);
		if (!values) {
			return 0;
		}
		ASDL_SEQ_SET(values, 0, st->V.expression.val);
		ExprTy expr = kafAST_joinedStr(values, st->lineNo, st->colOffset,
			st->endLineNo, st->endColOffset,
			_ctx);
		if (!expr) {
			return 0;
		}
		st->V.expression.val = expr;
	}
	return 1;
}


static KafIntT astfold_mod(ModuleTy _node,
	KafASTMem* _ctx, KafASTOptimizeState* _state) { // 699
	switch (_node->type) {
	case ModK_::ModuleK:
		CALL(astFold_body, ASDLSeq, _node->V.module.body);
		break;
	case ModK_::InteractiveK:
		CALL_SEQ(astFold_stmt, Stmt, _node->V.interactive.body);
		break;
	//case ModK_::ExpressionK:
	//	CALL(astFold_expr, ExprTy, _node->V.expression.body);
	//	break;
		// The following top level nodes don't participate in constant folding
	case ModK_::FunctionTypeK:
		break;
		// No default case, so the compiler will emit a warning if new top level
		// compilation nodes are added without being handled here
	}
	return 1;
}


static KafIntT astFold_expr(ExprTy _node,
	KafASTMem* _ctx, KafASTOptimizeState* _state) { // 721
	ENTER_RECURSIVE(_state);
	switch (_node->type) {
	case ExprK_::BoolOpK:
		CALL_SEQ(astFold_expr, Expr, _node->V.boolOp.vals);
		break;
	case ExprK_::BinOpK:
		CALL(astFold_expr, ExprTy, _node->V.binOp.left);
		CALL(astFold_expr, ExprTy, _node->V.binOp.right);
		CALL(fold_binOp, ExprTy, _node);
		break;
	case ExprK_::UnaryOpK:
		CALL(astFold_expr, ExprTy, _node->V.unaryOp.operand);
		CALL(fold_unaryOp, ExprTy, _node);
		break;
	case ExprK_::LambdaK:
		CALL(astFold_arguments, ArgumentsTy, _node->V.lambda.args);
		CALL(astFold_expr, ExprTy, _node->V.lambda.body);
		break;
	case ExprK_::IfExprK:
		CALL(astFold_expr, ExprTy, _node->V.ifExpr.condition);
		CALL(astFold_expr, ExprTy, _node->V.ifExpr.body);
		CALL(astFold_expr, ExprTy, _node->V.ifExpr.else_);
		break;
	case ExprK_::DictK:
		CALL_SEQ(astFold_expr, Expr, _node->V.dict.keys);
		CALL_SEQ(astFold_expr, Expr, _node->V.dict.vals);
		break;
	case ExprK_::SetK:
		CALL_SEQ(astFold_expr, Expr, _node->V.set.elts);
		break;
	case ExprK_::ListCompK:
		CALL(astFold_expr, ExprTy, _node->V.listComp.elt);
		CALL_SEQ(astFold_comprehension, Comprehension, _node->V.listComp.generators);
		break;
	case ExprK_::SetCompK:
		CALL(astFold_expr, ExprTy, _node->V.setComp.elts);
		CALL_SEQ(astFold_comprehension, Comprehension, _node->V.setComp.generators);
		break;
	case ExprK_::DictCompK:
		CALL(astFold_expr, ExprTy, _node->V.dictComp.key);
		CALL(astFold_expr, ExprTy, _node->V.dictComp.val);
		CALL_SEQ(astFold_comprehension, Comprehension, _node->V.dictComp.generators);
		break;
	case ExprK_::AwaitK:
		CALL(astFold_expr, ExprTy, _node->V.await.val);
		break;
	case ExprK_::YieldK:
		CALL_OPT(astFold_expr, ExprTy, _node->V.yield.val);
		break;
	case ExprK_::YieldFromK:
		CALL(astFold_expr, ExprTy, _node->V.yieldFrom.val);
		break;
	case ExprK_::CompareK:
		CALL(astFold_expr, ExprTy, _node->V.compare.left);
		CALL_SEQ(astFold_expr, Expr, _node->V.compare.comparators);
		CALL(fold_compare, ExprTy, _node);
		break;
	case ExprK_::CallK:
		CALL(astFold_expr, ExprTy, _node->V.call.func);
		CALL_SEQ(astFold_expr, Expr, _node->V.call.args);
		CALL_SEQ(astFold_keyword, Keyword, _node->V.call.keywords);
		break;
	case ExprK_::FormattedValK:
		CALL(astFold_expr, ExprTy, _node->V.formattedValue.val);
		CALL_OPT(astFold_expr, ExprTy, _node->V.formattedValue.formatSpec);
		break;
	case ExprK_::JoinStrK:
		CALL_SEQ(astFold_expr, Expr, _node->V.joinStr.vals);
		break;
	case ExprK_::AttributeK:
		CALL(astFold_expr, ExprTy, _node->V.attribute.val);
		break;
	case ExprK_::SubScriptK:
		CALL(astFold_expr, ExprTy, _node->V.subScript.val);
		CALL(astFold_expr, ExprTy, _node->V.subScript.slice);
		CALL(fold_subScr, ExprTy, _node);
		break;
	case ExprK_::StarK:
		CALL(astFold_expr, ExprTy, _node->V.star.val);
		break;
	case ExprK_::SliceK:
		CALL_OPT(astFold_expr, ExprTy, _node->V.slice.lower);
		CALL_OPT(astFold_expr, ExprTy, _node->V.slice.upper);
		CALL_OPT(astFold_expr, ExprTy, _node->V.slice.step);
		break;
	case ExprK_::ListK:
		CALL_SEQ(astFold_expr, Expr, _node->V.list.elts);
		break;
	case ExprK_::TupleK:
		CALL_SEQ(astFold_expr, Expr, _node->V.tuple.elts);
		CALL(fold_tuple, ExprTy, _node);
		break;
	case ExprK_::NameK:
		if (_node->V.name.ctx == ExprContext_::Load and
			_kafUStr_equalToASCIIString(_node->V.name.name, "__debug__")) {
			LEAVE_RECURSIVE(_state);
			return make_const(_node, kafBool_fromLong(!_state->optimize), _ctx);
		}
		break;
	case ExprK_::NamedExprK:
		CALL(astFold_expr, ExprTy, _node->V.namedExpr.val);
		break;
	case ExprK_::ConstantK:
		// Already a constant, nothing further to do
		break;
		// No default case, so the compiler will emit a warning if new expression
		// kinds are added without being handled here
	}
	LEAVE_RECURSIVE(_state);
	return 1;
}

static KafIntT astFold_keyword(KeywordTy _node,
	KafASTMem* _ctx, KafASTOptimizeState* _state) { // 840
	CALL(astFold_expr, ExprTy, _node->val);
	return 1;
}

static KafIntT astFold_comprehension(ComprehensionTy _node,
	KafASTMem* _ctx, KafASTOptimizeState* _state) { // 847
	CALL(astFold_expr, ExprTy, _node->target);
	CALL(astFold_expr, ExprTy, _node->iter);
	CALL_SEQ(astFold_expr, Expr, _node->ifs);

	CALL(fold_iter, ExprTy, _node->iter);
	return 1;
}

static KafIntT astFold_arguments(ArgumentsTy _node,
	KafASTMem* _ctx, KafASTOptimizeState* _state) { // 858
	CALL_SEQ(astFold_arg, Arg, _node->posOnlyArgs);
	CALL_SEQ(astFold_arg, Arg, _node->args);
	CALL_OPT(astFold_arg, ArgTy, _node->varArg);
	CALL_SEQ(astFold_arg, Arg, _node->kwOnlyArgs);
	CALL_SEQ(astFold_expr, Expr, _node->kwDefaults);
	CALL_OPT(astFold_arg, ArgTy, _node->kwArg);
	CALL_SEQ(astFold_expr, Expr, _node->defaults);
	return 1;
}

static KafIntT astFold_arg(ArgTy _node, KafASTMem* _ctx,
	KafASTOptimizeState* _state) { // 871
	if (!(_state->features & CO_FUTURE_ANNOTATIONS)) {
		//CALL_OPT(astFold_expr, ExprTy, _node->annotation);
	}
	return 1;
}

static KafIntT astFold_stmt(StmtTy _node,
	KafASTMem* _ctx, KafASTOptimizeState* _state) { // 880
	ENTER_RECURSIVE(_state);
	switch (_node->type) {
	case StmtK_::FunctionDefK:
		CALL_SEQ(astFold_typeParam, TypeParam, _node->V.functionDef.typeParams);
		CALL(astFold_arguments, ArgumentsTy, _node->V.functionDef.args);
		CALL(astFold_body, ASDLSeq, _node->V.functionDef.body);
		CALL_SEQ(astFold_expr, Expr, _node->V.functionDef.decoratorList);
		if (!(_state->features & CO_FUTURE_ANNOTATIONS)) {
			CALL_OPT(astFold_expr, ExprTy, _node->V.functionDef.returns);
		}
		break;
	case StmtK_::AsyncFunctionDefK:
		CALL_SEQ(astFold_typeParam, TypeParam, _node->V.asyncFunctionDef.typeParams);
		CALL(astFold_arguments, ArgumentsTy, _node->V.asyncFunctionDef.args);
		CALL(astFold_body, ASDLSeq, _node->V.asyncFunctionDef.body);
		CALL_SEQ(astFold_expr, Expr, _node->V.asyncFunctionDef.decoratorList);
		if (!(_state->features & CO_FUTURE_ANNOTATIONS)) {
			//CALL_OPT(astFold_expr, ExprTy, _node->V.asyncFunctionDef.returns);
		}
		break;
	case StmtK_::ClassDefK:
		CALL_SEQ(astFold_typeParam, TypeParam, _node->V.classDef.typeParams);
		CALL_SEQ(astFold_expr, Expr, _node->V.classDef.bases);
		CALL_SEQ(astFold_keyword, Keyword, _node->V.classDef.keywords);
		CALL(astFold_body, asdl_seq, _node->V.classDef.body);
		CALL_SEQ(astFold_expr, Expr, _node->V.classDef.decoratorList);
		break;
	case StmtK_::ReturnK:
		CALL_OPT(astFold_expr, ExprTy, _node->V.return_.val);
		break;
	case StmtK_::DeleteK:
		CALL_SEQ(astFold_expr, Expr, _node->V.delete_.targets);
		break;
	case StmtK_::AssignK:
		CALL_SEQ(astFold_expr, Expr, _node->V.assign.targets);
		CALL(astFold_expr, ExprTy, _node->V.assign.val);
		break;
	case StmtK_::AugAssignK:
		CALL(astFold_expr, ExprTy, _node->V.augAssign.target);
		CALL(astFold_expr, ExprTy, _node->V.augAssign.val);
		break;
	case StmtK_::TypeAliasK:
		CALL(astFold_expr, ExprTy, _node->V.typeAlias.name);
		CALL_SEQ(astFold_typeParam, TypeParam, _node->V.typeAlias.typeParams);
		CALL(astFold_expr, ExprTy, _node->V.typeAlias.val);
		break;
	case StmtK_::ForK:
		CALL(astFold_expr, ExprTy, _node->V.for_.target);
		CALL(astFold_expr, ExprTy, _node->V.for_.iter);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.for_.body);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.for_.then);

		CALL(fold_iter, ExprTy, _node->V.for_.iter);
		break;
	case StmtK_::AsyncForK:
		CALL(astFold_expr, ExprTy, _node->V.asyncFor.target);
		CALL(astFold_expr, ExprTy, _node->V.asyncFor.iter);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.asyncFor.body);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.asyncFor.then);
		break;
	case StmtK_::WhileK:
		CALL(astFold_expr, ExprTy, _node->V.while_.condition);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.while_.body);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.while_.then);
		break;
	case StmtK_::IfK:
		CALL(astFold_expr, ExprTy, _node->V.if_.condition);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.if_.body);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.if_.else_);
		break;
	case StmtK_::WithK:
		CALL_SEQ(astFold_withItem, WithItem, _node->V.with_.items);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.with_.body);
		break;
	case StmtK_::AsyncWithK:
		CALL_SEQ(astFold_withItem, WithItem, _node->V.asyncWith.items);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.asyncWith.body);
		break;
	case StmtK_::TryK:
		CALL_SEQ(astFold_stmt, Stmt, _node->V.try_.body);
		CALL_SEQ(astFold_exceptHandler, Excepthandler, _node->V.try_.handlers);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.try_.else_);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.try_.finalBody);
		break;
	case TryStarK:
		CALL_SEQ(astFold_stmt, Stmt, _node->V.tryStar.body);
		CALL_SEQ(astFold_exceptHandler, Excepthandler, _node->V.tryStar.handlers);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.tryStar.else_);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.tryStar.finalBody);
		break;
	case StmtK_::ExprK:
		CALL(astFold_expr, ExprTy, _node->V.expression.val);
		break;
		// The following statements don't contain any subexpressions to be folded
	case StmtK_::ImportK:
	case StmtK_::ImportFromK:
	case StmtK_::GlobalK:
	case StmtK_::NonlocalK:
	case StmtK_::PassK:
	case StmtK_::BreakK:
	case StmtK_::ContinueK:
		break;
		// No default case, so the compiler will emit a warning if new statement
		// kinds are added without being handled here
	}
	LEAVE_RECURSIVE(_state);
	return 1;
}


static KafIntT astFold_exceptHandler(ExcepthandlerTy _node,
	KafASTMem* _ctx, KafASTOptimizeState* _state) { // 1033
	switch (_node->type) {
	case ExceptHandlerK:
		CALL_OPT(astFold_expr, ExprTy, _node->V.exceptHandler.type);
		CALL_SEQ(astFold_stmt, Stmt, _node->V.exceptHandler.body);
		break;
		// No default case, so the compiler will emit a warning if new handler
		// kinds are added without being handled here
	}
	return 1;
}


static KafIntT astFold_withItem(WithItemTy _node, KafASTMem* _ctx,
	KafASTOptimizeState* _state) { // 1047
	CALL(astFold_expr, ExprTy, _node->contextExpr);
	CALL_OPT(astFold_expr, ExprTy, _node->optionalVars);
	return 1;
}



static KafIntT astFold_typeParam(TypeParamTy _node,
	KafASTMem* _ctx, KafASTOptimizeState* _state) { // 1084
	switch (_node->type) {
	case TypeParamK::TypeVarK:
		CALL_OPT(astFold_expr, ExprTy, _node->V.typeVar.bound);
		CALL_OPT(astFold_expr, ExprTy, _node->V.typeVar.defaultValue);
		break;
	case TypeParamK::ParamSpecK:
		CALL_OPT(astFold_expr, ExprTy, _node->V.paramSpec.defaultValue);
		break;
	case TypeParamK::TypeVarTupleK:
		CALL_OPT(astFold_expr, ExprTy, _node->V.typeVarTuple.defaultValue);
		break;
	}
	return 1;
}

#undef CALL
#undef CALL_OPT
#undef CALL_SEQ




KafIntT kafAST_optimize(ModuleTy _mod, KafASTMem* _astMem,
	KafIntT _optimize, KafIntT _features) { // 1103
	KafThread* thread{};
	KafIntT startingRecursionDepth{};

	KafASTOptimizeState state{};
	state.optimize = _optimize;
	state.features = _features;

	/* Setup recursion depth check counters */
	thread = _kafThread_get();
	if (!thread) {
		return 0;
	}
	/* Be careful here to prevent overflow. */
	KafIntT recursion_depth = KAFCPP_RECURSION_LIMIT - thread->cppRecursionRemaining;
	startingRecursionDepth = recursion_depth;
	state.recursionDepth = startingRecursionDepth;
	state.recursionLimit = KAFCPP_RECURSION_LIMIT;

	KafIntT ret = astfold_mod(_mod, _astMem, &state);

	/* Check that the recursion depth counting balanced correctly */
	if (ret and state.recursionDepth != startingRecursionDepth) {
		kafErr_format(_kafExcSystemError_,
			"يوجد عدم تطابق عمق التكرار في محسن AST (قبل=%d, بعد=%d)",
			startingRecursionDepth, state.recursionDepth);
		return 0;
	}

	return ret;
}
