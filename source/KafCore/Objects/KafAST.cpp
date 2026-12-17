#include "kaf.h"

#include "KafCore_AST.h"
#include "KafCore_ASTState.h"
#include "KafCore_Eval.h"
#include "KafCore_Interpreter.h"
#include "KafCore_State.h"
#include "KafCore_Memory.h"

class Validator { // 16
public:
	KafIntT recursionDepth;            /* current recursion depth */
	KafIntT recursionLimit;            /* recursion limit */
};

// Forward declaration
static KafIntT init_types(void*);

static class ASTState* get_astState(void) { // 24
	KafInterpreter* interp = _kafInterpreter_get();
	class ASTState* state = &interp->ast;
	if (_kafOnceFlag_callOnce(&state->once, (KafOnceFnT*)&init_types, state) < 0) {
		return nullptr;
	}
	return state;
}


static KafIntT init_identifiers(ASTState* _state) { // 286
	if ((_state->__dict__ = kafUStr_internFromString("__dict__")) == nullptr) return -1;
	if ((_state->__doc__ = kafUStr_internFromString("__doc__")) == nullptr) return -1;
	if ((_state->__match_args__ = kafUStr_internFromString("__match_args__")) == nullptr) return -1;
	if ((_state->__module__ = kafUStr_internFromString("__module__")) == nullptr) return -1;
	if ((_state->_attributes = kafUStr_internFromString("_attributes")) == nullptr) return -1;
	if ((_state->_fields = kafUStr_internFromString("_fields")) == nullptr) return -1;
	if ((_state->annotation = kafUStr_internFromString("annotation")) == nullptr) return -1;
	if ((_state->arg = kafUStr_internFromString("arg")) == nullptr) return -1;
	if ((_state->args = kafUStr_internFromString("args")) == nullptr) return -1;
	if ((_state->argtypes = kafUStr_internFromString("argtypes")) == nullptr) return -1;
	if ((_state->asname = kafUStr_internFromString("asname")) == nullptr) return -1;
	if ((_state->ast = kafUStr_internFromString("ast")) == nullptr) return -1;
	if ((_state->attr = kafUStr_internFromString("attr")) == nullptr) return -1;
	if ((_state->bases = kafUStr_internFromString("bases")) == nullptr) return -1;
	if ((_state->body = kafUStr_internFromString("body")) == nullptr) return -1;
	if ((_state->bound = kafUStr_internFromString("bound")) == nullptr) return -1;
	if ((_state->cases = kafUStr_internFromString("cases")) == nullptr) return -1;
	if ((_state->cause = kafUStr_internFromString("cause")) == nullptr) return -1;
	if ((_state->cls = kafUStr_internFromString("cls")) == nullptr) return -1;
	if ((_state->colOffset = kafUStr_internFromString("colOffset")) == nullptr) return -1;
	if ((_state->comparators = kafUStr_internFromString("comparators")) == nullptr) return -1;
	if ((_state->context_expr = kafUStr_internFromString("context_expr")) == nullptr) return -1;
	if ((_state->conversion = kafUStr_internFromString("conversion")) == nullptr) return -1;
	if ((_state->ctx = kafUStr_internFromString("ctx")) == nullptr) return -1;
	if ((_state->decorator_list = kafUStr_internFromString("decorator_list")) == nullptr) return -1;
	if ((_state->default_value = kafUStr_internFromString("default_value")) == nullptr) return -1;
	if ((_state->defaults = kafUStr_internFromString("defaults")) == nullptr) return -1;
	if ((_state->elt = kafUStr_internFromString("elt")) == nullptr) return -1;
	if ((_state->elts = kafUStr_internFromString("elts")) == nullptr) return -1;
	if ((_state->endColOffset = kafUStr_internFromString("endColOffset")) == nullptr) return -1;
	if ((_state->endLineNo = kafUStr_internFromString("endLineno")) == nullptr) return -1;
	if ((_state->exc = kafUStr_internFromString("exc")) == nullptr) return -1;
	if ((_state->finalbody = kafUStr_internFromString("finalbody")) == nullptr) return -1;
	if ((_state->format_spec = kafUStr_internFromString("format_spec")) == nullptr) return -1;
	if ((_state->func = kafUStr_internFromString("func")) == nullptr) return -1;
	if ((_state->generators = kafUStr_internFromString("generators")) == nullptr) return -1;
	if ((_state->guard = kafUStr_internFromString("guard")) == nullptr) return -1;
	if ((_state->handlers = kafUStr_internFromString("handlers")) == nullptr) return -1;
	if ((_state->id = kafUStr_internFromString("id")) == nullptr) return -1;
	if ((_state->ifs = kafUStr_internFromString("ifs")) == nullptr) return -1;
	if ((_state->isAsync = kafUStr_internFromString("isAsync")) == nullptr) return -1;
	if ((_state->items = kafUStr_internFromString("items")) == nullptr) return -1;
	if ((_state->iter = kafUStr_internFromString("iter")) == nullptr) return -1;
	if ((_state->key = kafUStr_internFromString("key")) == nullptr) return -1;
	if ((_state->keys = kafUStr_internFromString("keys")) == nullptr) return -1;
	if ((_state->keywords = kafUStr_internFromString("keywords")) == nullptr) return -1;
	if ((_state->kind = kafUStr_internFromString("kind")) == nullptr) return -1;
	if ((_state->kwDefaults = kafUStr_internFromString("kwDefaults")) == nullptr) return -1;
	if ((_state->kwarg = kafUStr_internFromString("kwarg")) == nullptr) return -1;
	if ((_state->kwd_attrs = kafUStr_internFromString("kwd_attrs")) == nullptr) return -1;
	if ((_state->kwd_patterns = kafUStr_internFromString("kwd_patterns")) == nullptr) return -1;
	if ((_state->kwonlyargs = kafUStr_internFromString("kwonlyargs")) == nullptr) return -1;
	if ((_state->left = kafUStr_internFromString("left")) == nullptr) return -1;
	if ((_state->level = kafUStr_internFromString("level")) == nullptr) return -1;
	if ((_state->lineno = kafUStr_internFromString("lineno")) == nullptr) return -1;
	if ((_state->lower = kafUStr_internFromString("lower")) == nullptr) return -1;
	if ((_state->module = kafUStr_internFromString("module")) == nullptr) return -1;
	if ((_state->msg = kafUStr_internFromString("msg")) == nullptr) return -1;
	if ((_state->name = kafUStr_internFromString("name")) == nullptr) return -1;
	if ((_state->names = kafUStr_internFromString("names")) == nullptr) return -1;
	if ((_state->op = kafUStr_internFromString("op")) == nullptr) return -1;
	if ((_state->operand = kafUStr_internFromString("operand")) == nullptr) return -1;
	if ((_state->ops = kafUStr_internFromString("ops")) == nullptr) return -1;
	if ((_state->optional_vars = kafUStr_internFromString("optional_vars")) == nullptr) return -1;
	if ((_state->else_ = kafUStr_internFromString("else_")) == nullptr) return -1;
	if ((_state->pattern = kafUStr_internFromString("pattern")) == nullptr) return -1;
	if ((_state->patterns = kafUStr_internFromString("patterns")) == nullptr) return -1;
	if ((_state->posonlyargs = kafUStr_internFromString("posonlyargs")) == nullptr) return -1;
	if ((_state->rest = kafUStr_internFromString("rest")) == nullptr) return -1;
	if ((_state->returns = kafUStr_internFromString("returns")) == nullptr) return -1;
	if ((_state->right = kafUStr_internFromString("right")) == nullptr) return -1;
	if ((_state->simple = kafUStr_internFromString("simple")) == nullptr) return -1;
	if ((_state->slice = kafUStr_internFromString("slice")) == nullptr) return -1;
	if ((_state->step = kafUStr_internFromString("step")) == nullptr) return -1;
	if ((_state->subject = kafUStr_internFromString("subject")) == nullptr) return -1;
	if ((_state->tag = kafUStr_internFromString("tag")) == nullptr) return -1;
	if ((_state->target = kafUStr_internFromString("target")) == nullptr) return -1;
	if ((_state->targets = kafUStr_internFromString("targets")) == nullptr) return -1;
	if ((_state->test = kafUStr_internFromString("test")) == nullptr) return -1;
	if ((_state->type = kafUStr_internFromString("type")) == nullptr) return -1;
	if ((_state->typeComment = kafUStr_internFromString("typeComment")) == nullptr) return -1;
	if ((_state->type_ignores = kafUStr_internFromString("type_ignores")) == nullptr) return -1;
	if ((_state->typeParams = kafUStr_internFromString("type_params")) == nullptr) return -1;
	if ((_state->upper = kafUStr_internFromString("upper")) == nullptr) return -1;
	if ((_state->value = kafUStr_internFromString("value")) == nullptr) return -1;
	if ((_state->values = kafUStr_internFromString("values")) == nullptr) return -1;
	if ((_state->vararg = kafUStr_internFromString("vararg")) == nullptr) return -1;
	return 0;
};


// 382
GENERATE_SEQ_CONSTRUCTOR(Mod, mod, ModuleTy); // هذه الماكرو تقوم بإنشاء جسم دالة عن طريق تمرير المعاملات ك نصوص لإستخدامها ضمن مولد الدالة
GENERATE_SEQ_CONSTRUCTOR(Stmt, stmt, StmtTy);
GENERATE_SEQ_CONSTRUCTOR(Expr, expr, ExprTy);
GENERATE_SEQ_CONSTRUCTOR(Arg, arg, ArgTy);
GENERATE_SEQ_CONSTRUCTOR(Keyword, keyword, KeywordTy);


static const char* const _moduleFields_[] = { // 394
	"body",
	"type_ignores",
};
static const char* const _interactiveFields_[] = {
	"body",
};
static const char* const _expressionFields_[] = {
	"body",
};
static const char* const _functionTypeFields_[] = {
	"argtypes",
	"returns",
};
static const char* const _stmtAttributes_[] = {
	"lineno",
	"colOffset",
	"endLineno",
	"endColOffset",
};
static KafObject* ast2obj_stmt(ASTState*, Validator*, void*);
static const char* const _functionDefFields_[] = {
	"name",
	"args",
	"body",
	"decorator_list",
	"returns",
	"typeComment",
	"type_params",
};
static const char* const _asyncFunctionDefFields_[] = {
	"name",
	"args",
	"body",
	"decorator_list",
	"returns",
	"typeComment",
	"type_params",
};
static const char* const _classDefFields_[] = {
	"name",
	"bases",
	"keywords",
	"body",
	"decorator_list",
	"type_params",
};
static const char* const _returnFields_[] = {
	"value",
};
static const char* const _deleteFields_[] = {
	"targets",
};
static const char* const _assignFields_[] = {
	"targets",
	"value",
	"typeComment",
};
static const char* const _typeAliasFields_[] = {
	"name",
	"type_params",
	"value",
};
static const char* const _augAssignFields_[] = {
	"target",
	"op",
	"value",
};
static const char* const _annAssignFields_[] = {
	"target",
	"annotation",
	"value",
	"simple",
};
static const char* const _forFields_[] = {
	"target",
	"iter",
	"body",
	"else_",
	"typeComment",
};
static const char* const _asyncForFields_[] = {
	"target",
	"iter",
	"body",
	"else_",
	"typeComment",
};
static const char* const _whileFields_[] = {
	"test",
	"body",
	"else_",
};
static const char* const _ifFields_[] = {
	"test",
	"body",
	"else_",
};
static const char* const _withFields_[] = {
	"items",
	"body",
	"typeComment",
};
static const char* const _asyncWithFields_[] = {
	"items",
	"body",
	"typeComment",
};
static const char* const _matchFields_[] = {
	"subject",
	"cases",
};
static const char* const _raiseFields_[] = {
	"exc",
	"cause",
};
static const char* const _tryFields_[] = {
	"body",
	"handlers",
	"else_",
	"finalbody",
};
static const char* const _tryStarFields_[] = {
	"body",
	"handlers",
	"else_",
	"finalbody",
};
static const char* const _assertFields_[] = {
	"test",
	"msg",
};
static const char* const _importFields_[] = {
	"names",
};
static const char* const _importFromFields_[] = {
	"module",
	"names",
	"level",
};
static const char* const _globalFields_[] = {
	"names",
};
static const char* const _nonlocalFields_[] = {
	"names",
};
static const char* const _exprFields_[] = {
	"value",
};
static const char* const _exprAttributes_[] = {
	"lineno",
	"colOffset",
	"endLineno",
	"endColOffset",
};
static KafObject* ast2obj_expr(ASTState*, Validator*, void*); // 553
static const char* const _boolOpFields_[] = {
	"op",
	"values",
};
static const char* const _namedExprFields_[] = {
	"target",
	"value",
};
static const char* const _binOpFields_[] = {
	"left",
	"op",
	"right",
};
static const char* const _unaryOpFields_[] = {
	"op",
	"operand",
};
static const char* const _lambdaFields_[] = {
	"args",
	"body",
};
static const char* const _ifExpFields_[] = {
	"test",
	"body",
	"else_",
};
static const char* const _dictFields_[] = {
	"keys",
	"values",
};
static const char* const _setFields_[] = {
	"elts",
};
static const char* const _listCompFields_[] = {
	"elt",
	"generators",
};
static const char* const _setCompFields_[] = {
	"elt",
	"generators",
};
static const char* const _dictCompFields_[] = {
	"key",
	"value",
	"generators",
};
static const char* const _generatorExpFields_[] = {
	"elt",
	"generators",
};
static const char* const _awaitFields_[] = {
	"value",
};
static const char* const _yieldFields_[] = {
	"value",
};
static const char* const _yieldFromFields_[] = {
	"value",
};
static const char* const _compareFields_[] = {
	"left",
	"ops",
	"comparators",
};
static const char* const _callFields_[] = {
	"func",
	"args",
	"keywords",
};
static const char* const _formattedValueFields_[] = {
	"value",
	"conversion",
	"format_spec",
};
static const char* const _joinedStrFields_[] = {
	"values",
};
static const char* const _constantFields_[] = {
	"value",
	"kind",
};
static const char* const _attributeFields_[] = {
	"value",
	"attr",
	"ctx",
};
static const char* const _subScriptFields_[] = {
	"value",
	"slice",
	"ctx",
};
static const char* const _starredFields_[] = {
	"value",
	"ctx",
};
static const char* const _nameFields_[] = {
	"id",
	"ctx",
};
static const char* const _listFields_[] = {
	"elts",
	"ctx",
};
static const char* const _tupleFields_[] = {
	"elts",
	"ctx",
};
static const char* const _sliceFields_[] = { // 662
	"lower",
	"upper",
	"step",
};
static KafObject* ast2obj_exprContext(ASTState*, Validator*, ExprContext_); // 667
static KafObject* ast2obj_boolOp(ASTState*, Validator*, BoolOp_);
static KafObject* ast2obj_operator(ASTState*, Validator*, Operator_);
static KafObject* ast2obj_unaryOp(ASTState*, Validator*, UnaryOp_); // 673
static KafObject* ast2obj_cmpOp(ASTState*, Validator*, CmpOp_); // 675
static KafObject* ast2obj_comprehension(ASTState*, Validator*, void*);; // 677
static const char* const _comprehensionFields_[] = {
	"target",
	"iter",
	"ifs",
	"isAsync",
};
static const char* const _excepthandlerAttributes_[] = {
	"lineno",
	"colOffset",
	"endLineno",
	"endColOffset",
};
static KafObject* ast2obj_exceptHandler(ASTState*, Validator*, void*); // 691
static const char* const _exceptHandlerFields_[] = {
	"type",
	"name",
	"body",
};
static KafObject* ast2obj_arguments(ASTState*, Validator*, void*); // 698
static const char* const _argumentsFields_[] = {
	"posonlyargs",
	"args",
	"vararg",
	"kwonlyargs",
	"kwDefaults",
	"kwarg",
	"defaults",
};
static KafObject* ast2obj_arg(ASTState*, Validator*, void*); // 709
static const char* const _argAttributes_[] = {
	"lineno",
	"colOffset",
	"endLineno",
	"endColOffset",
};
static const char* const _argFields_[] = {
	"arg",
	"annotation",
	"typeComment",
};
static KafObject* ast2obj_keyword(ASTState*, Validator*, void*); // 722
static const char* const _keywordAttributes_[] = {
	"lineno",
	"colOffset",
	"endLineno",
	"endColOffset",
};
static const char* const _keywordFields_[] = {
	"arg",
	"value",
};
static KafObject* ast2obj_alias(ASTState*, Validator*, void*); // 734
static const char* const _aliasAttributes_[] = {
	"lineno",
	"colOffset",
	"endLineno",
	"endColOffset",
};
static const char* const _aliasFields_[] = {
	"name",
	"asname",
};
static KafObject* ast2obj_withItem(ASTState*, Validator*, void*); // 746
static const char* const _withItemFields_[] = {
	"context_expr",
	"optional_vars",
};
//static KafObject* ast2obj_matchCase(ASTState*, Validator*, void*);
static const char* const _matchCaseFields_[] = {
	"pattern",
	"guard",
	"body",
};
static const char* const _patternAttributes_[] = {
	"lineno",
	"colOffset",
	"endLineno",
	"endColOffset",
};
//static KafObject* ast2obj_pattern(ASTState*, Validator*, void*);
static const char* const _MatchValueFields_[] = {
	"value",
};
static const char* const _matchSingletonFields_[] = {
	"value",
};
static const char* const _MatchSequenceFields_[] = {
	"patterns",
};
static const char* const _matchMappingFields_[] = {
	"keys",
	"patterns",
	"rest",
};
static const char* const _matchClassFields_[] = {
	"cls",
	"patterns",
	"kwd_attrs",
	"kwd_patterns",
};
static const char* const _matchStarFields_[] = {
	"name",
};
static const char* const _matchAsFields_[] = {
	"pattern",
	"name",
};
static const char* const _matchOrFields_[] = { // 794
	"patterns",
};
//static KafObject* ast2obj_typeIgnore(ASTState*, Validator*, void*);
static const char* const _typeIgnoreFields_[] = {
	"lineno",
	"tag",
};
static const char* const _typeParamAttributes_[] = {
	"lineno",
	"colOffset",
	"endLineno",
	"endColOffset",
};
static KafObject* ast2obj_typeParam(ASTState*, Validator*, void*); // 809
static const char* const _typeVarFields_[] = {
	"name",
	"bound",
	"default_value",
};
static const char* const _paramSpecFields_[] = {
	"name",
	"default_value",
};
static const char* const _typeVarTupleFields_[] = { // 820
	"name",
	"default_value",
};
















class ASTObject { // 5035
public:
	KAFOBJECT_HEAD;
	KafObject* dict;
};



static KafIntT ast_typeInit(KafObject* self, KafObject* args, KafObject* kw) { // 5075
	ASTState* state = get_astState();
	if (state == nullptr) {
		return -1;
	}

	KafSizeT i{}, numfields = 0;
	KafIntT res = -1;
	KafObject* key{}, * value{}, * fields{}, * attributes = nullptr, * remaining_fields = nullptr;

	fields = kafObject_getAttr((KafObject*)KAF_TYPE(self), state->_fields);
	if (fields == nullptr) {
		goto cleanup;
	}

	numfields = kafSequence_size(fields);
	if (numfields == -1) {
		goto cleanup;
	}
	remaining_fields = kafSet_new(fields);
	if (remaining_fields == nullptr) {
		goto cleanup;
	}

	res = 0; /* if no error occurs, this stays 0 to the end */
	if (numfields < KAFTUPLE_GET_SIZE(args)) {
		kafErr_format(_kafExcTypeError_, "%.400s المعرف يحتاج على الأكثر "
			"%zd معاملات مكانية%s",
			_kafType_name(KAF_TYPE(self)),
			numfields/*, numfields == 1 ? "" : "s"*/);
		res = -1;
		goto cleanup;
	}
	for (i = 0; i < KAFTUPLE_GET_SIZE(args); i++) {
		/* cannot be reached when fields is nullptr */
		KafObject* name = kafSequence_getItem(fields, i);
		if (!name) {
			res = -1;
			goto cleanup;
		}
		res = kafObject_setAttr(self, name, KAFTUPLE_GET_ITEM(args, i));
		if (kafSet_discard(remaining_fields, name) < 0) {
			res = -1;
			KAF_DECREF(name);
			goto cleanup;
		}
		KAF_DECREF(name);
		if (res < 0) {
			goto cleanup;
		}
	}
	if (kw) {
		i = 0;  /* needed by kafDict_next */
		while (kafDict_next(kw, &i, &key, &value)) {
			KafIntT contains = kafSequence_contains(fields, key);
			if (contains == -1) {
				res = -1;
				goto cleanup;
			}
			else if (contains == 1) {
				KafIntT p = kafSet_discard(remaining_fields, key);
				if (p == -1) {
					res = -1;
					goto cleanup;
				}
				if (p == 0) {
					kafErr_format(_kafExcTypeError_,
						"%.400s حصل على قيم متعددة للمعامل '%U'",
						KAF_TYPE(self)->name, key);
					res = -1;
					goto cleanup;
				}
			}
			else {
				// Lazily initialize "attributes"
				if (attributes == nullptr) {
					attributes = kafObject_getAttr((KafObject*)KAF_TYPE(self), state->_attributes);
					if (attributes == nullptr) {
						res = -1;
						goto cleanup;
					}
				}
				KafIntT contains = kafSequence_contains(attributes, key);
				if (contains == -1) {
					res = -1;
					goto cleanup;
				}
				else if (contains == 0) {
					//if (kafErr_warnFormat(
					//	_kafExcDeprecationWarning_, 1,
					//	"%.400s.__init__ got an unexpected keyword argument '%U'. "
					//	"Support for arbitrary keyword arguments is deprecated "
					//	"and will be removed in Kaf 5.0.",
					//	KAF_TYPE(self)->name, key
					//) < 0) {
					//	res = -1;
					//	goto cleanup;
					//}
				}
			}
			res = kafObject_setAttr(self, key, value);
			if (res < 0) {
				goto cleanup;
			}
		}
	}
	KafSizeT size; size = kafSet_size(remaining_fields);
	KafObject* field_types; field_types = nullptr;
	KafObject* remaining_list; remaining_list = nullptr;
	if (size > 0) {
		if (kafObject_getOptionalAttr((KafObject*)KAF_TYPE(self), &KAF_ID(_fieldTypes),
			&field_types) < 0) {
			res = -1;
			goto cleanup;
		}
		if (field_types == nullptr) {
			goto cleanup;
		}
		remaining_list = kafSequence_list(remaining_fields);
		if (!remaining_list) {
			goto set_remaining_cleanup;
		}
		for (KafSizeT i = 0; i < size; i++) {
			KafObject* name = KAFLIST_GET_ITEM(remaining_list, i);
			KafObject* type = kafDict_getItemWithError(field_types, name);
			if (!type) {
				if (kafErr_occurred()) {
					goto set_remaining_cleanup;
				}
				else {
					//if (kafErr_warnFormat(
					//	_kafExcDeprecationWarning_, 1,
					//	"Field '%U' is مفقود من %.400s._field_types. "
					//	"This will become an error in Kaf 5.0.",
					//	name, KAF_TYPE(self)->name
					//) < 0) {
					//	goto set_remaining_cleanup;
					//}
				}
			}
			//else if (KAFUNION_CHECK(type)) {
			//	// optional field
			//	// do nothing, we'll have set a None default on the class
			//}
			else if (KAF_IS_TYPE(type, &_kafGenericAliasType_)) {
				// list field
				KafObject* empty = kafList_new(0);
				if (!empty) {
					goto set_remaining_cleanup;
				}
				res = kafObject_setAttr(self, name, empty);
				KAF_DECREF(empty);
				if (res < 0) {
					goto set_remaining_cleanup;
				}
			}
			else if (type == state->expr_context_type) {
				// special case for expr_context: default to Load()
				res = kafObject_setAttr(self, name, state->LoadSingleton);
				if (res < 0) {
					goto set_remaining_cleanup;
				}
			}
			else {
				// simple field (e.g., Identifier)
				//if (kafErr_warnFormat(
				//	_kafExcDeprecationWarning_, 1,
				//	"%.400s.__init__ missing 1 required positional argument: '%U'. "
				//	"This will become an error in Kaf 5.0.",
				//	KAF_TYPE(self)->name, name
				//) < 0) {
				//	goto set_remaining_cleanup;
				//}
			}
		}
		KAF_DECREF(remaining_list);
		KAF_DECREF(field_types);
	}
cleanup:
	KAF_XDECREF(attributes);
	KAF_XDECREF(fields);
	KAF_XDECREF(remaining_fields);
	return res;
set_remaining_cleanup:
	KAF_XDECREF(remaining_list);
	KAF_XDECREF(field_types);
	res = -1;
	goto cleanup;
}



static KafTypeSlot _astTypeSlots_[] = { // 5846
	//{KAF_TP_DEALLOC, ast_dealloc},
	//{KAF_TP_REPR, ast_repr},
	{KAF_TP_GETATTRO, (void*)kafObject_genericGetAttr},
	//{KAF_TP_SETATTRO, kafObject_genericSetAttr},
	//{KAF_TP_TRAVERSE, ast_traverse},
	//{KAF_TP_CLEAR, ast_clear},
	//{KAF_TP_MEMBERS, _astTypeMembers_},
	//{KAF_TP_METHODS, _astTypeMethods_},
	//{KAF_TP_GETSET, _astTypeGetSets_},
	{KAF_TP_INIT, (void*)ast_typeInit},
	//{KAF_TP_ALLOC, kafType_genericAlloc},
	{KAF_TP_NEW, (void*)kafType_genericNew},
	//{KAF_TP_FREE, kafObject_gcDel},
	{0, 0},
};

static KafTypeSpec _astTypeSpec_ = { // 5863
	"ast.AST",
	sizeof(ASTObject),
	0,
	KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC,
	_astTypeSlots_
};

static KafObject* make_type(ASTState* _state, const char* _type, KafObject* _base,
	const char* const* _fields, KafIntT _numFields, const char* _doc) { // 5885
	KafObject* fnames{}, * result{};
	KafIntT i{};
	fnames = kafTuple_new(_numFields);
	if (!fnames) return nullptr;
	for (i = 0; i < _numFields; i++) {
		KafObject* field = kafUStr_internFromString(_fields[i]);
		if (!field) {
			KAF_DECREF(fnames);
			return nullptr;
		}
		KAFTUPLE_SET_ITEM(fnames, i, field);
	}
	result = kafObject_callFunction((KafObject*)&_kafTypeType_, "s(O){OOOOOOOs}",
		_type, _base,
		_state->_fields, fnames,
		_state->__match_args__, fnames,
		_state->__module__,
		_state->ast,
		_state->__doc__, _doc);
	KAF_DECREF(fnames);
	return result;
}

static KafIntT add_attributes(ASTState* _state, KafObject* _type,
	const char* const* _attrs, KafIntT _numFields) { // 5912
	KafIntT i{}, result{};
	KafObject* s, * l = kafTuple_new(_numFields);
	if (!l)
		return -1;
	for (i = 0; i < _numFields; i++) {
		s = kafUStr_internFromString(_attrs[i]);
		if (!s) {
			KAF_DECREF(l);
			return -1;
		}
		KAFTUPLE_SET_ITEM(l, i, s);
	}
	result = kafObject_setAttr(_type, _state->_attributes, l);
	KAF_DECREF(l);
	return result;
}

static KafObject* ast2obj_list(ASTState* state, Validator* vstate, ASDLSeq* seq,
	KafObject* (*func)(ASTState* state, Validator* vstate, void*)) { // 5934
	KafSizeT i{}, n = ASDL_SEQ_LEN(seq);
	KafObject* result = kafList_new(n);
	KafObject* value;
	if (!result)
		return nullptr;
	for (i = 0; i < n; i++) {
		value = func(state, vstate, ASDL_SEQ_GETUNTYPED(seq, i));
		if (!value) {
			KAF_DECREF(result);
			return nullptr;
		}
		KAFLIST_SET_ITEM(result, i, value);
	}
	return result;
}

static KafObject* ast2obj_object(ASTState* KAF_UNUSED(state),
	Validator* KAF_UNUSED(vstate), void* _o) { // 5953
	KafObject* op = (KafObject*)_o;
	if (!op) {
		op = KAF_NONE;
	}
	return KAF_NEWREF(op);
}
#define AST2OBJ_CONSTANT ast2obj_object
#define AST2OBJ_IDENTIFIER ast2obj_object
#define AST2OBJ_STRING ast2obj_object // 5963

static KafObject* ast2obj_int(ASTState* KAF_UNUSED(state),
	Validator* KAF_UNUSED(vstate), long b) { // 5965
	return kafLong_fromLong(b);
}


static KafIntT obj2ast_int(ASTState* KAF_UNUSED(_state), KafObject* _obj,
	KafIntT* out, KafASTMem* _astMem) { // 6015
	KafIntT i{};
	if (!KAFLONG_CHECK(_obj)) {
		kafErr_format(_kafExcValueError_, "قيمة عدد صحيح غير صالحة: %R", _obj);
		return -1;
	}

	i = kafLong_asInt(_obj);
	if (i == -1 and kafErr_occurred())
		return -1;
	*out = i;
	return 0;
}

static KafIntT add_astFields(ASTState* state) { // 6030
	KafObject* emptyTuple{};
	emptyTuple = kafTuple_new(0);
	if (!emptyTuple or
		kafObject_setAttrString(state->astType, "_fields", emptyTuple) < 0 or
		kafObject_setAttrString(state->astType, "__match_args__", emptyTuple) < 0 or
		kafObject_setAttrString(state->astType, "_attributes", emptyTuple) < 0) {
		KAF_XDECREF(emptyTuple);
		return -1;
	}
	KAF_DECREF(emptyTuple);
	return 0;
}

static KafIntT init_types(void* arg) { // 6049
	ASTState* state = (ASTState*)arg;
	if (init_identifiers(state) < 0) {
		return -1;
	}
	state->astType = kafType_fromSpec(&_astTypeSpec_);
	if (!state->astType) {
		return -1;
	}
	if (add_astFields(state) < 0) {
		return -1;
	}
	state->mod_type = make_type(state, "mod", state->astType, nullptr, 0,
		"mod = Module(stmt* body, type_ignore* type_ignores)\n"
		"    | Interactive(stmt* body)\n"
		"    | Expression(expr body)\n"
		"    | FunctionType(expr* argtypes, expr returns)");
	if (!state->mod_type) return -1;
	if (add_attributes(state, state->mod_type, nullptr, 0) < 0) return -1;
	state->Module_type = make_type(state, "Module", state->mod_type,
		_moduleFields_, 2,
		"Module(stmt* body, type_ignore* type_ignores)");
	if (!state->Module_type) return -1;
	state->Interactive_type = make_type(state, "Interactive", state->mod_type,
		_interactiveFields_, 1,
		"Interactive(stmt* body)");
	if (!state->Interactive_type) return -1;
	state->Expression_type = make_type(state, "Expression", state->mod_type,
		_expressionFields_, 1,
		"Expression(expr body)");
	if (!state->Expression_type) return -1;
	state->FunctionType_type = make_type(state, "FunctionType",
		state->mod_type, _functionTypeFields_,
		2,
		"FunctionType(expr* argtypes, expr returns)");
	if (!state->FunctionType_type) return -1;
	state->stmt_type = make_type(state, "stmt", state->astType, nullptr, 0,
		"stmt = FunctionDef(Identifier name, arguments args, stmt* body, expr* decorator_list, expr? returns, String? typeComment, type_param* type_params)\n"
		"     | AsyncFunctionDef(Identifier name, arguments args, stmt* body, expr* decorator_list, expr? returns, String? typeComment, type_param* type_params)\n"
		"     | ClassDef(Identifier name, expr* bases, keyword* keywords, stmt* body, expr* decorator_list, type_param* type_params)\n"
		"     | Return(expr? value)\n"
		"     | Delete(expr* targets)\n"
		"     | Assign(expr* targets, expr value, String? typeComment)\n"
		"     | TypeAlias(expr name, type_param* type_params, expr value)\n"
		"     | AugAssign(expr target, operator op, expr value)\n"
		"     | AnnAssign(expr target, expr annotation, expr? value, KafIntT simple)\n"
		"     | For(expr target, expr iter, stmt* body, stmt* else_, String? typeComment)\n"
		"     | AsyncFor(expr target, expr iter, stmt* body, stmt* else_, String? typeComment)\n"
		"     | While(expr test, stmt* body, stmt* else_)\n"
		"     | If(expr test, stmt* body, stmt* else_)\n"
		"     | With(withitem* items, stmt* body, String? typeComment)\n"
		"     | AsyncWith(withitem* items, stmt* body, String? typeComment)\n"
		"     | Match(expr subject, match_case* cases)\n"
		"     | Raise(expr? exc, expr? cause)\n"
		"     | Try(stmt* body, excepthandler* handlers, stmt* else_, stmt* finalbody)\n"
		"     | TryStar(stmt* body, excepthandler* handlers, stmt* else_, stmt* finalbody)\n"
		"     | Assert(expr test, expr? msg)\n"
		"     | Import(alias* names)\n"
		"     | ImportFrom(Identifier? module, alias* names, KafIntT? level)\n"
		"     | Global(Identifier* names)\n"
		"     | Nonlocal(Identifier* names)\n"
		"     | Expr(expr value)\n"
		"     | Pass\n"
		"     | Break\n"
		"     | Continue");
	if (!state->stmt_type) return -1;
	if (add_attributes(state, state->stmt_type, _stmtAttributes_, 4) < 0) return
		-1;
	if (kafObject_setAttr(state->stmt_type, state->endLineNo, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->stmt_type, state->endColOffset, KAF_NONE) ==
		-1)
		return -1;
	state->FunctionDefType = make_type(state, "FunctionDef", state->stmt_type,
		_functionDefFields_, 7,
		"FunctionDef(Identifier name, arguments args, stmt* body, expr* decorator_list, expr? returns, String? typeComment, type_param* type_params)");
	if (!state->FunctionDefType) return -1;
	if (kafObject_setAttr(state->FunctionDefType, state->returns, KAF_NONE) ==
		-1)
		return -1;
	if (kafObject_setAttr(state->FunctionDefType, state->typeComment, KAF_NONE)
		== -1)
		return -1;
	state->AsyncFunctionDef_type = make_type(state, "AsyncFunctionDef",
		state->stmt_type,
		_asyncFunctionDefFields_, 7,
		"AsyncFunctionDef(Identifier name, arguments args, stmt* body, expr* decorator_list, expr? returns, String? typeComment, type_param* type_params)");
	if (!state->AsyncFunctionDef_type) return -1;
	if (kafObject_setAttr(state->AsyncFunctionDef_type, state->returns, KAF_NONE)
		== -1)
		return -1;
	if (kafObject_setAttr(state->AsyncFunctionDef_type, state->typeComment,
		KAF_NONE) == -1)
		return -1;
	state->ClassDef_type = make_type(state, "ClassDef", state->stmt_type,
		_classDefFields_, 6,
		"ClassDef(Identifier name, expr* bases, keyword* keywords, stmt* body, expr* decorator_list, type_param* type_params)");
	if (!state->ClassDef_type) return -1;
	state->ReturnType = make_type(state, "Return", state->stmt_type,
		_returnFields_, 1,
		"Return(expr? value)");
	if (!state->ReturnType) return -1;
	if (kafObject_setAttr(state->ReturnType, state->value, KAF_NONE) == -1)
		return -1;
	state->DeleteType = make_type(state, "Delete", state->stmt_type,
		_deleteFields_, 1,
		"Delete(expr* targets)");
	if (!state->DeleteType) return -1;
	state->AssignType = make_type(state, "Assign", state->stmt_type,
		_assignFields_, 3,
		"Assign(expr* targets, expr value, String? typeComment)");
	if (!state->AssignType) return -1;
	if (kafObject_setAttr(state->AssignType, state->typeComment, KAF_NONE) ==
		-1)
		return -1;
	state->TypeAlias_type = make_type(state, "TypeAlias", state->stmt_type,
		_typeAliasFields_, 3,
		"TypeAlias(expr name, type_param* type_params, expr value)");
	if (!state->TypeAlias_type) return -1;
	state->AugAssign_type = make_type(state, "AugAssign", state->stmt_type,
		_augAssignFields_, 3,
		"AugAssign(expr target, operator op, expr value)");
	if (!state->AugAssign_type) return -1;
	state->AnnAssign_type = make_type(state, "AnnAssign", state->stmt_type,
		_annAssignFields_, 4,
		"AnnAssign(expr target, expr annotation, expr? value, KafIntT simple)");
	if (!state->AnnAssign_type) return -1;
	if (kafObject_setAttr(state->AnnAssign_type, state->value, KAF_NONE) == -1)
		return -1;
	state->For_type = make_type(state, "For", state->stmt_type, _forFields_, 5,
		"For(expr target, expr iter, stmt* body, stmt* else_, String? typeComment)");
	if (!state->For_type) return -1;
	if (kafObject_setAttr(state->For_type, state->typeComment, KAF_NONE) == -1)
		return -1;
	state->AsyncFor_type = make_type(state, "AsyncFor", state->stmt_type,
		_asyncForFields_, 5,
		"AsyncFor(expr target, expr iter, stmt* body, stmt* else_, String? typeComment)");
	if (!state->AsyncFor_type) return -1;
	if (kafObject_setAttr(state->AsyncFor_type, state->typeComment, KAF_NONE) ==
		-1)
		return -1;
	state->While_type = make_type(state, "While", state->stmt_type,
		_whileFields_, 3,
		"While(expr test, stmt* body, stmt* else_)");
	if (!state->While_type) return -1;
	state->If_type = make_type(state, "If", state->stmt_type, _ifFields_, 3,
		"If(expr test, stmt* body, stmt* else_)");
	if (!state->If_type) return -1;
	state->With_type = make_type(state, "With", state->stmt_type, _withFields_,
		3,
		"With(withitem* items, stmt* body, String? typeComment)");
	if (!state->With_type) return -1;
	if (kafObject_setAttr(state->With_type, state->typeComment, KAF_NONE) == -1)
		return -1;
	state->AsyncWith_type = make_type(state, "AsyncWith", state->stmt_type,
		_asyncWithFields_, 3,
		"AsyncWith(withitem* items, stmt* body, String? typeComment)");
	if (!state->AsyncWith_type) return -1;
	if (kafObject_setAttr(state->AsyncWith_type, state->typeComment, KAF_NONE)
		== -1)
		return -1;
	state->Match_type = make_type(state, "Match", state->stmt_type,
		_matchFields_, 2,
		"Match(expr subject, match_case* cases)");
	if (!state->Match_type) return -1;
	state->Raise_type = make_type(state, "Raise", state->stmt_type,
		_raiseFields_, 2,
		"Raise(expr? exc, expr? cause)");
	if (!state->Raise_type) return -1;
	if (kafObject_setAttr(state->Raise_type, state->exc, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->Raise_type, state->cause, KAF_NONE) == -1)
		return -1;
	state->Try_type = make_type(state, "Try", state->stmt_type, _tryFields_, 4,
		"Try(stmt* body, excepthandler* handlers, stmt* else_, stmt* finalbody)");
	if (!state->Try_type) return -1;
	state->TryStar_type = make_type(state, "TryStar", state->stmt_type,
		_tryStarFields_, 4,
		"TryStar(stmt* body, excepthandler* handlers, stmt* else_, stmt* finalbody)");
	if (!state->TryStar_type) return -1;
	state->Assert_type = make_type(state, "Assert", state->stmt_type,
		_assertFields_, 2,
		"Assert(expr test, expr? msg)");
	if (!state->Assert_type) return -1;
	if (kafObject_setAttr(state->Assert_type, state->msg, KAF_NONE) == -1)
		return -1;
	state->Import_type = make_type(state, "Import", state->stmt_type,
		_importFields_, 1,
		"Import(alias* names)");
	if (!state->Import_type) return -1;
	state->ImportFrom_type = make_type(state, "ImportFrom", state->stmt_type,
		_importFromFields_, 3,
		"ImportFrom(Identifier? module, alias* names, KafIntT? level)");
	if (!state->ImportFrom_type) return -1;
	if (kafObject_setAttr(state->ImportFrom_type, state->module, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->ImportFrom_type, state->level, KAF_NONE) == -1)
		return -1;
	state->Global_type = make_type(state, "Global", state->stmt_type,
		_globalFields_, 1,
		"Global(Identifier* names)");
	if (!state->Global_type) return -1;
	state->Nonlocal_type = make_type(state, "Nonlocal", state->stmt_type,
		_nonlocalFields_, 1,
		"Nonlocal(Identifier* names)");
	if (!state->Nonlocal_type) return -1;
	state->ExprType = make_type(state, "Expr", state->stmt_type, _exprFields_,
		1,
		"Expr(expr value)");
	if (!state->ExprType) return -1;
	state->Pass_type = make_type(state, "Pass", state->stmt_type, nullptr, 0,
		"Pass");
	if (!state->Pass_type) return -1;
	state->Break_type = make_type(state, "Break", state->stmt_type, nullptr, 0,
		"Break");
	if (!state->Break_type) return -1;
	state->Continue_type = make_type(state, "Continue", state->stmt_type, nullptr,
		0,
		"Continue");
	if (!state->Continue_type) return -1;
	state->expr_type = make_type(state, "expr", state->astType, nullptr, 0,
		"expr = BoolOp(boolop op, expr* values)\n"
		"     | NamedExpr(expr target, expr value)\n"
		"     | BinOp(expr left, operator op, expr right)\n"
		"     | UnaryOp(unaryop op, expr operand)\n"
		"     | Lambda(arguments args, expr body)\n"
		"     | IfExp(expr test, expr body, expr else_)\n"
		"     | Dict(expr* keys, expr* values)\n"
		"     | Set(expr* elts)\n"
		"     | ListComp(expr elt, comprehension* generators)\n"
		"     | SetComp(expr elt, comprehension* generators)\n"
		"     | DictComp(expr key, expr value, comprehension* generators)\n"
		"     | GeneratorExp(expr elt, comprehension* generators)\n"
		"     | Await(expr value)\n"
		"     | Yield(expr? value)\n"
		"     | YieldFrom(expr value)\n"
		"     | Compare(expr left, cmpop* ops, expr* comparators)\n"
		"     | Call(expr func, expr* args, keyword* keywords)\n"
		"     | FormattedValue(expr value, KafIntT conversion, expr? format_spec)\n"
		"     | JoinedStr(expr* values)\n"
		"     | Constant(constant value, String? kind)\n"
		"     | Attribute(expr value, Identifier attr, expr_context ctx)\n"
		"     | Subscript(expr value, expr slice, expr_context ctx)\n"
		"     | Starred(expr value, expr_context ctx)\n"
		"     | Name(Identifier id, expr_context ctx)\n"
		"     | List(expr* elts, expr_context ctx)\n"
		"     | Tuple(expr* elts, expr_context ctx)\n"
		"     | Slice(expr? lower, expr? upper, expr? step)");
	if (!state->expr_type) return -1;
	if (add_attributes(state, state->expr_type, _exprAttributes_, 4) < 0) return
		-1;
	if (kafObject_setAttr(state->expr_type, state->endLineNo, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->expr_type, state->endColOffset, KAF_NONE) ==
		-1)
		return -1;
	state->BoolOp_type = make_type(state, "BoolOp", state->expr_type,
		_boolOpFields_, 2,
		"BoolOp(boolop op, expr* values)");
	if (!state->BoolOp_type) return -1;
	state->NamedExpr_type = make_type(state, "NamedExpr", state->expr_type,
		_namedExprFields_, 2,
		"NamedExpr(expr target, expr value)");
	if (!state->NamedExpr_type) return -1;
	state->BinOp_type = make_type(state, "BinOp", state->expr_type,
		_binOpFields_, 3,
		"BinOp(expr left, operator op, expr right)");
	if (!state->BinOp_type) return -1;
	state->UnaryOp_type = make_type(state, "UnaryOp", state->expr_type,
		_unaryOpFields_, 2,
		"UnaryOp(unaryop op, expr operand)");
	if (!state->UnaryOp_type) return -1;
	state->Lambda_type = make_type(state, "Lambda", state->expr_type,
		_lambdaFields_, 2,
		"Lambda(arguments args, expr body)");
	if (!state->Lambda_type) return -1;
	state->IfExp_type = make_type(state, "IfExp", state->expr_type,
		_ifExpFields_, 3,
		"IfExp(expr test, expr body, expr else_)");
	if (!state->IfExp_type) return -1;
	state->Dict_type = make_type(state, "Dict", state->expr_type, _dictFields_,
		2,
		"Dict(expr* keys, expr* values)");
	if (!state->Dict_type) return -1;
	state->Set_type = make_type(state, "Set", state->expr_type, _setFields_, 1,
		"Set(expr* elts)");
	if (!state->Set_type) return -1;
	state->ListComp_type = make_type(state, "ListComp", state->expr_type,
		_listCompFields_, 2,
		"ListComp(expr elt, comprehension* generators)");
	if (!state->ListComp_type) return -1;
	state->SetComp_type = make_type(state, "SetComp", state->expr_type,
		_setCompFields_, 2,
		"SetComp(expr elt, comprehension* generators)");
	if (!state->SetComp_type) return -1;
	state->DictComp_type = make_type(state, "DictComp", state->expr_type,
		_dictCompFields_, 3,
		"DictComp(expr key, expr value, comprehension* generators)");
	if (!state->DictComp_type) return -1;
	state->GeneratorExp_type = make_type(state, "GeneratorExp",
		state->expr_type, _generatorExpFields_,
		2,
		"GeneratorExp(expr elt, comprehension* generators)");
	if (!state->GeneratorExp_type) return -1;
	state->Await_type = make_type(state, "Await", state->expr_type,
		_awaitFields_, 1,
		"Await(expr value)");
	if (!state->Await_type) return -1;
	state->Yield_type = make_type(state, "Yield", state->expr_type,
		_yieldFields_, 1,
		"Yield(expr? value)");
	if (!state->Yield_type) return -1;
	if (kafObject_setAttr(state->Yield_type, state->value, KAF_NONE) == -1)
		return -1;
	state->YieldFrom_type = make_type(state, "YieldFrom", state->expr_type,
		_yieldFromFields_, 1,
		"YieldFrom(expr value)");
	if (!state->YieldFrom_type) return -1;
	state->Compare_type = make_type(state, "Compare", state->expr_type,
		_compareFields_, 3,
		"Compare(expr left, cmpop* ops, expr* comparators)");
	if (!state->Compare_type) return -1;
	state->Call_type = make_type(state, "Call", state->expr_type, _callFields_,
		3,
		"Call(expr func, expr* args, keyword* keywords)");
	if (!state->Call_type) return -1;
	state->FormattedValue_type = make_type(state, "FormattedValue",
		state->expr_type,
		_formattedValueFields_, 3,
		"FormattedValue(expr value, KafIntT conversion, expr? format_spec)");
	if (!state->FormattedValue_type) return -1;
	if (kafObject_setAttr(state->FormattedValue_type, state->format_spec,
		KAF_NONE) == -1)
		return -1;
	state->JoinedStr_type = make_type(state, "JoinedStr", state->expr_type,
		_joinedStrFields_, 1,
		"JoinedStr(expr* values)");
	if (!state->JoinedStr_type) return -1;
	state->Constant_type = make_type(state, "Constant", state->expr_type,
		_constantFields_, 2,
		"Constant(constant value, String? kind)");
	if (!state->Constant_type) return -1;
	if (kafObject_setAttr(state->Constant_type, state->kind, KAF_NONE) == -1)
		return -1;
	state->Attribute_type = make_type(state, "Attribute", state->expr_type,
		_attributeFields_, 3,
		"Attribute(expr value, Identifier attr, expr_context ctx)");
	if (!state->Attribute_type) return -1;
	state->Subscript_type = make_type(state, "Subscript", state->expr_type,
		_subScriptFields_, 3,
		"Subscript(expr value, expr slice, expr_context ctx)");
	if (!state->Subscript_type) return -1;
	state->Starred_type = make_type(state, "Starred", state->expr_type,
		_starredFields_, 2,
		"Starred(expr value, expr_context ctx)");
	if (!state->Starred_type) return -1;
	state->Name_type = make_type(state, "Name", state->expr_type, _nameFields_,
		2,
		"Name(Identifier id, expr_context ctx)");
	if (!state->Name_type) return -1;
	state->List_type = make_type(state, "List", state->expr_type, _listFields_,
		2,
		"List(expr* elts, expr_context ctx)");
	if (!state->List_type) return -1;
	state->Tuple_type = make_type(state, "Tuple", state->expr_type,
		_tupleFields_, 2,
		"Tuple(expr* elts, expr_context ctx)");
	if (!state->Tuple_type) return -1;
	state->Slice_type = make_type(state, "Slice", state->expr_type,
		_sliceFields_, 3,
		"Slice(expr? lower, expr? upper, expr? step)");
	if (!state->Slice_type) return -1;
	if (kafObject_setAttr(state->Slice_type, state->lower, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->Slice_type, state->upper, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->Slice_type, state->step, KAF_NONE) == -1)
		return -1;
	state->expr_context_type = make_type(state, "expr_context",
		state->astType, nullptr, 0,
		"expr_context = Load | Store | Del");
	if (!state->expr_context_type) return -1;
	if (add_attributes(state, state->expr_context_type, nullptr, 0) < 0) return -1;
	state->Load_type = make_type(state, "Load", state->expr_context_type, nullptr,
		0,
		"Load");
	if (!state->Load_type) return -1;
	state->LoadSingleton = kafType_genericNew((KafTypeObject*)state->Load_type,
		nullptr, nullptr);
	if (!state->LoadSingleton) return -1;
	state->Store_type = make_type(state, "Store", state->expr_context_type,
		nullptr, 0,
		"Store");
	if (!state->Store_type) return -1;
	state->StoreSingleton = kafType_genericNew((KafTypeObject
		*)state->Store_type, nullptr, nullptr);
	if (!state->StoreSingleton) return -1;
	state->Del_type = make_type(state, "Del", state->expr_context_type, nullptr, 0,
		"Del");
	if (!state->Del_type) return -1;
	state->DelSingleton = kafType_genericNew((KafTypeObject*)state->Del_type,
		nullptr, nullptr);
	if (!state->DelSingleton) return -1;
	state->boolop_type = make_type(state, "boolop", state->astType, nullptr, 0,
		"boolop = And | Or");
	if (!state->boolop_type) return -1;
	if (add_attributes(state, state->boolop_type, nullptr, 0) < 0) return -1;
	state->And_type = make_type(state, "And", state->boolop_type, nullptr, 0,
		"And");
	if (!state->And_type) return -1;
	state->And_singleton = kafType_genericNew((KafTypeObject*)state->And_type,
		nullptr, nullptr);
	if (!state->And_singleton) return -1;
	state->Or_type = make_type(state, "Or", state->boolop_type, nullptr, 0,
		"Or");
	if (!state->Or_type) return -1;
	state->Or_singleton = kafType_genericNew((KafTypeObject*)state->Or_type,
		nullptr, nullptr);
	if (!state->Or_singleton) return -1;
	state->operator_type = make_type(state, "operator", state->astType, nullptr,
		0,
		"operator = Add | Sub | Mult | MatMult | Div | Mod | Pow | LShift | RShift | BitOr | BitXor | BitAnd | FloorDiv");
	if (!state->operator_type) return -1;
	if (add_attributes(state, state->operator_type, nullptr, 0) < 0) return -1;
	state->Add_type = make_type(state, "Add", state->operator_type, nullptr, 0,
		"Add");
	if (!state->Add_type) return -1;
	state->AddSingleton = kafType_genericNew((KafTypeObject*)state->Add_type,
		nullptr, nullptr);
	if (!state->AddSingleton) return -1;
	state->Sub_type = make_type(state, "Sub", state->operator_type, nullptr, 0,
		"Sub");
	if (!state->Sub_type) return -1;
	state->SubSingleton = kafType_genericNew((KafTypeObject*)state->Sub_type,
		nullptr, nullptr);
	if (!state->SubSingleton) return -1;
	state->Mult_type = make_type(state, "Mult", state->operator_type, nullptr, 0,
		"Mult");
	if (!state->Mult_type) return -1;
	state->MultSingleton = kafType_genericNew((KafTypeObject*)state->Mult_type,
		nullptr, nullptr);
	if (!state->MultSingleton) return -1;
	state->MatMult_type = make_type(state, "MatMult", state->operator_type,
		nullptr, 0,
		"MatMult");
	if (!state->MatMult_type) return -1;
	state->MatMultSingleton = kafType_genericNew((KafTypeObject
		*)state->MatMult_type, nullptr,
		nullptr);
	if (!state->MatMultSingleton) return -1;
	state->Div_type = make_type(state, "Div", state->operator_type, nullptr, 0,
		"Div");
	if (!state->Div_type) return -1;
	state->DivSingleton = kafType_genericNew((KafTypeObject*)state->Div_type,
		nullptr, nullptr);
	if (!state->DivSingleton) return -1;
	state->Mod_type = make_type(state, "Mod", state->operator_type, nullptr, 0,
		"Mod");
	if (!state->Mod_type) return -1;
	state->ModSingleton = kafType_genericNew((KafTypeObject*)state->Mod_type,
		nullptr, nullptr);
	if (!state->ModSingleton) return -1;
	state->Pow_type = make_type(state, "Pow", state->operator_type, nullptr, 0,
		"Pow");
	if (!state->Pow_type) return -1;
	state->PowSingleton = kafType_genericNew((KafTypeObject*)state->Pow_type,
		nullptr, nullptr);
	if (!state->PowSingleton) return -1;
	state->LShift_type = make_type(state, "LShift", state->operator_type, nullptr,
		0,
		"LShift");
	if (!state->LShift_type) return -1;
	state->LShiftSingleton = kafType_genericNew((KafTypeObject
		*)state->LShift_type, nullptr,
		nullptr);
	if (!state->LShiftSingleton) return -1;
	state->RShift_type = make_type(state, "RShift", state->operator_type, nullptr,
		0,
		"RShift");
	if (!state->RShift_type) return -1;
	state->RShiftSingleton = kafType_genericNew((KafTypeObject
		*)state->RShift_type, nullptr,
		nullptr);
	if (!state->RShiftSingleton) return -1;
	state->BitOr_type = make_type(state, "BitOr", state->operator_type, nullptr, 0,
		"BitOr");
	if (!state->BitOr_type) return -1;
	state->BitOrSingleton = kafType_genericNew((KafTypeObject
		*)state->BitOr_type, nullptr, nullptr);
	if (!state->BitOrSingleton) return -1;
	state->BitXor_type = make_type(state, "BitXor", state->operator_type, nullptr,
		0,
		"BitXor");
	if (!state->BitXor_type) return -1;
	state->BitXorSingleton = kafType_genericNew((KafTypeObject
		*)state->BitXor_type, nullptr,
		nullptr);
	if (!state->BitXorSingleton) return -1;
	state->BitAnd_type = make_type(state, "BitAnd", state->operator_type, nullptr,
		0,
		"BitAnd");
	if (!state->BitAnd_type) return -1;
	state->BitAndSingleton = kafType_genericNew((KafTypeObject
		*)state->BitAnd_type, nullptr,
		nullptr);
	if (!state->BitAndSingleton) return -1;
	state->FloorDiv_type = make_type(state, "FloorDiv", state->operator_type,
		nullptr, 0,
		"FloorDiv");
	if (!state->FloorDiv_type) return -1;
	state->FloorDivSingleton = kafType_genericNew((KafTypeObject
		*)state->FloorDiv_type, nullptr,
		nullptr);
	if (!state->FloorDivSingleton) return -1;
	state->unaryop_type = make_type(state, "unaryop", state->astType, nullptr, 0,
		"unaryop = Invert | Not | UAdd | USub");
	if (!state->unaryop_type) return -1;
	if (add_attributes(state, state->unaryop_type, nullptr, 0) < 0) return -1;
	state->Invert_type = make_type(state, "Invert", state->unaryop_type, nullptr,
		0,
		"Invert");
	if (!state->Invert_type) return -1;
	state->InvertSingleton = kafType_genericNew((KafTypeObject
		*)state->Invert_type, nullptr,
		nullptr);
	if (!state->InvertSingleton) return -1;
	state->Not_type = make_type(state, "Not", state->unaryop_type, nullptr, 0,
		"Not");
	if (!state->Not_type) return -1;
	state->NotSingleton = kafType_genericNew((KafTypeObject*)state->Not_type,
		nullptr, nullptr);
	if (!state->NotSingleton) return -1;
	state->UAdd_type = make_type(state, "UAdd", state->unaryop_type, nullptr, 0,
		"UAdd");
	if (!state->UAdd_type) return -1;
	state->UAddSingleton = kafType_genericNew((KafTypeObject*)state->UAdd_type,
		nullptr, nullptr);
	if (!state->UAddSingleton) return -1;
	state->USub_type = make_type(state, "USub", state->unaryop_type, nullptr, 0,
		"USub");
	if (!state->USub_type) return -1;
	state->USubSingleton = kafType_genericNew((KafTypeObject*)state->USub_type,
		nullptr, nullptr);
	if (!state->USubSingleton) return -1;
	state->cmpop_type = make_type(state, "cmpop", state->astType, nullptr, 0,
		"cmpop = Eq | NotEq | Lt | LtE | Gt | GtE | Is | IsNot | In | NotIn");
	if (!state->cmpop_type) return -1;
	if (add_attributes(state, state->cmpop_type, nullptr, 0) < 0) return -1;
	state->Eq_type = make_type(state, "Eq", state->cmpop_type, nullptr, 0,
		"Eq");
	if (!state->Eq_type) return -1;
	state->EqSingleton = kafType_genericNew((KafTypeObject*)state->Eq_type,
		nullptr, nullptr);
	if (!state->EqSingleton) return -1;
	state->NotEq_type = make_type(state, "NotEq", state->cmpop_type, nullptr, 0,
		"NotEq");
	if (!state->NotEq_type) return -1;
	state->NotEqSingleton = kafType_genericNew((KafTypeObject
		*)state->NotEq_type, nullptr, nullptr);
	if (!state->NotEqSingleton) return -1;
	state->Lt_type = make_type(state, "Lt", state->cmpop_type, nullptr, 0,
		"Lt");
	if (!state->Lt_type) return -1;
	state->LtSingleton = kafType_genericNew((KafTypeObject*)state->Lt_type,
		nullptr, nullptr);
	if (!state->LtSingleton) return -1;
	state->LtE_type = make_type(state, "LtE", state->cmpop_type, nullptr, 0,
		"LtE");
	if (!state->LtE_type) return -1;
	state->LtESingleton = kafType_genericNew((KafTypeObject*)state->LtE_type,
		nullptr, nullptr);
	if (!state->LtESingleton) return -1;
	state->Gt_type = make_type(state, "Gt", state->cmpop_type, nullptr, 0,
		"Gt");
	if (!state->Gt_type) return -1;
	state->GtSingleton = kafType_genericNew((KafTypeObject*)state->Gt_type,
		nullptr, nullptr);
	if (!state->GtSingleton) return -1;
	state->GtE_type = make_type(state, "GtE", state->cmpop_type, nullptr, 0,
		"GtE");
	if (!state->GtE_type) return -1;
	state->GtESingleton = kafType_genericNew((KafTypeObject*)state->GtE_type,
		nullptr, nullptr);
	if (!state->GtESingleton) return -1;
	state->Is_type = make_type(state, "Is", state->cmpop_type, nullptr, 0,
		"Is");
	if (!state->Is_type) return -1;
	state->IsSingleton = kafType_genericNew((KafTypeObject*)state->Is_type,
		nullptr, nullptr);
	if (!state->IsSingleton) return -1;
	state->IsNot_type = make_type(state, "IsNot", state->cmpop_type, nullptr, 0,
		"IsNot");
	if (!state->IsNot_type) return -1;
	state->IsNotSingleton = kafType_genericNew((KafTypeObject
		*)state->IsNot_type, nullptr, nullptr);
	if (!state->IsNotSingleton) return -1;
	state->In_type = make_type(state, "In", state->cmpop_type, nullptr, 0,
		"In");
	if (!state->In_type) return -1;
	state->InSingleton = kafType_genericNew((KafTypeObject*)state->In_type,
		nullptr, nullptr);
	if (!state->InSingleton) return -1;
	state->NotIn_type = make_type(state, "NotIn", state->cmpop_type, nullptr, 0,
		"NotIn");
	if (!state->NotIn_type) return -1;
	state->NotInSingleton = kafType_genericNew((KafTypeObject
		*)state->NotIn_type, nullptr, nullptr);
	if (!state->NotInSingleton) return -1;
	state->comprehension_type = make_type(state, "comprehension",
		state->astType,
		_comprehensionFields_, 4,
		"comprehension(expr target, expr iter, expr* ifs, KafIntT isAsync)");
	if (!state->comprehension_type) return -1;
	if (add_attributes(state, state->comprehension_type, nullptr, 0) < 0) return
		-1;
	state->excepthandler_type = make_type(state, "excepthandler",
		state->astType, nullptr, 0,
		"excepthandler = ExceptHandler(expr? type, Identifier? name, stmt* body)");
	if (!state->excepthandler_type) return -1;
	if (add_attributes(state, state->excepthandler_type,
		_excepthandlerAttributes_, 4) < 0) return -1;
	if (kafObject_setAttr(state->excepthandler_type, state->endLineNo, KAF_NONE)
		== -1)
		return -1;
	if (kafObject_setAttr(state->excepthandler_type, state->endColOffset,
		KAF_NONE) == -1)
		return -1;
	state->ExceptHandler_type = make_type(state, "ExceptHandler",
		state->excepthandler_type,
		_exceptHandlerFields_, 3,
		"ExceptHandler(expr? type, Identifier? name, stmt* body)");
	if (!state->ExceptHandler_type) return -1;
	if (kafObject_setAttr(state->ExceptHandler_type, state->type, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->ExceptHandler_type, state->name, KAF_NONE) == -1)
		return -1;
	state->arguments_type = make_type(state, "arguments", state->astType,
		_argumentsFields_, 7,
		"arguments(arg* posonlyargs, arg* args, arg? vararg, arg* kwonlyargs, expr* kwDefaults, arg? kwarg, expr* defaults)");
	if (!state->arguments_type) return -1;
	if (add_attributes(state, state->arguments_type, nullptr, 0) < 0) return -1;
	if (kafObject_setAttr(state->arguments_type, state->vararg, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->arguments_type, state->kwarg, KAF_NONE) == -1)
		return -1;
	state->arg_type = make_type(state, "arg", state->astType, _argFields_, 3,
		"arg(Identifier arg, expr? annotation, String? typeComment)");
	if (!state->arg_type) return -1;
	if (add_attributes(state, state->arg_type, _argAttributes_, 4) < 0) return
		-1;
	if (kafObject_setAttr(state->arg_type, state->annotation, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->arg_type, state->typeComment, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->arg_type, state->endLineNo, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->arg_type, state->endColOffset, KAF_NONE) == -1)
		return -1;
	state->keywordType = make_type(state, "keyword", state->astType,
		_keywordFields_, 2,
		"keyword(Identifier? arg, expr value)");
	if (!state->keywordType) return -1;
	if (add_attributes(state, state->keywordType, _keywordAttributes_, 4) < 0)
		return -1;
	if (kafObject_setAttr(state->keywordType, state->arg, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->keywordType, state->endLineNo, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->keywordType, state->endColOffset, KAF_NONE)
		== -1)
		return -1;
	state->alias_type = make_type(state, "alias", state->astType,
		_aliasFields_, 2,
		"alias(Identifier name, Identifier? asname)");
	if (!state->alias_type) return -1;
	if (add_attributes(state, state->alias_type, _aliasAttributes_, 4) < 0)
		return -1;
	if (kafObject_setAttr(state->alias_type, state->asname, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->alias_type, state->endLineNo, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->alias_type, state->endColOffset, KAF_NONE) ==
		-1)
		return -1;
	state->withitem_type = make_type(state, "withitem", state->astType,
		_withItemFields_, 2,
		"withitem(expr context_expr, expr? optional_vars)");
	if (!state->withitem_type) return -1;
	if (add_attributes(state, state->withitem_type, nullptr, 0) < 0) return -1;
	if (kafObject_setAttr(state->withitem_type, state->optional_vars, KAF_NONE)
		== -1)
		return -1;
	state->match_case_type = make_type(state, "match_case", state->astType,
		_matchCaseFields_, 3,
		"match_case(pattern pattern, expr? guard, stmt* body)");
	if (!state->match_case_type) return -1;
	if (add_attributes(state, state->match_case_type, nullptr, 0) < 0) return -1;
	if (kafObject_setAttr(state->match_case_type, state->guard, KAF_NONE) == -1)
		return -1;
	state->pattern_type = make_type(state, "pattern", state->astType, nullptr, 0,
		"pattern = MatchValue(expr value)\n"
		"        | MatchSingleton(constant value)\n"
		"        | MatchSequence(pattern* patterns)\n"
		"        | MatchMapping(expr* keys, pattern* patterns, Identifier? rest)\n"
		"        | MatchClass(expr cls, pattern* patterns, Identifier* kwd_attrs, pattern* kwd_patterns)\n"
		"        | MatchStar(Identifier? name)\n"
		"        | MatchAs(pattern? pattern, Identifier? name)\n"
		"        | MatchOr(pattern* patterns)");
	if (!state->pattern_type) return -1;
	if (add_attributes(state, state->pattern_type, _patternAttributes_, 4) < 0)
		return -1;
	state->MatchValue_type = make_type(state, "MatchValue",
		state->pattern_type, _MatchValueFields_,
		1,
		"MatchValue(expr value)");
	if (!state->MatchValue_type) return -1;
	state->MatchSingleton_type = make_type(state, "MatchSingleton",
		state->pattern_type,
		_matchSingletonFields_, 1,
		"MatchSingleton(constant value)");
	if (!state->MatchSingleton_type) return -1;
	state->MatchSequence_type = make_type(state, "MatchSequence",
		state->pattern_type,
		_MatchSequenceFields_, 1,
		"MatchSequence(pattern* patterns)");
	if (!state->MatchSequence_type) return -1;
	state->MatchMapping_type = make_type(state, "MatchMapping",
		state->pattern_type,
		_matchMappingFields_, 3,
		"MatchMapping(expr* keys, pattern* patterns, Identifier? rest)");
	if (!state->MatchMapping_type) return -1;
	if (kafObject_setAttr(state->MatchMapping_type, state->rest, KAF_NONE) == -1)
		return -1;
	state->MatchClass_type = make_type(state, "MatchClass",
		state->pattern_type, _matchClassFields_,
		4,
		"MatchClass(expr cls, pattern* patterns, Identifier* kwd_attrs, pattern* kwd_patterns)");
	if (!state->MatchClass_type) return -1;
	state->MatchStar_type = make_type(state, "MatchStar", state->pattern_type,
		_matchStarFields_, 1,
		"MatchStar(Identifier? name)");
	if (!state->MatchStar_type) return -1;
	if (kafObject_setAttr(state->MatchStar_type, state->name, KAF_NONE) == -1)
		return -1;
	state->MatchAs_type = make_type(state, "MatchAs", state->pattern_type,
		_matchAsFields_, 2,
		"MatchAs(pattern? pattern, Identifier? name)");
	if (!state->MatchAs_type) return -1;
	if (kafObject_setAttr(state->MatchAs_type, state->pattern, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->MatchAs_type, state->name, KAF_NONE) == -1)
		return -1;
	state->MatchOr_type = make_type(state, "MatchOr", state->pattern_type,
		_matchOrFields_, 1,
		"MatchOr(pattern* patterns)");
	if (!state->MatchOr_type) return -1;
	state->type_ignore_type = make_type(state, "type_ignore", state->astType,
		nullptr, 0,
		"type_ignore = TypeIgnore(KafIntT lineno, String tag)");
	if (!state->type_ignore_type) return -1;
	if (add_attributes(state, state->type_ignore_type, nullptr, 0) < 0) return -1;
	state->TypeIgnore_type = make_type(state, "TypeIgnore",
		state->type_ignore_type,
		_typeIgnoreFields_, 2,
		"TypeIgnore(KafIntT lineno, String tag)");
	if (!state->TypeIgnore_type) return -1;
	state->type_param_type = make_type(state, "type_param", state->astType,
		nullptr, 0,
		"type_param = TypeVar(Identifier name, expr? bound, expr? default_value)\n"
		"           | ParamSpec(Identifier name, expr? default_value)\n"
		"           | TypeVarTuple(Identifier name, expr? default_value)");
	if (!state->type_param_type) return -1;
	if (add_attributes(state, state->type_param_type, _typeParamAttributes_, 4)
		< 0) return -1;
	state->TypeVar_type = make_type(state, "TypeVar", state->type_param_type,
		_typeVarFields_, 3,
		"TypeVar(Identifier name, expr? bound, expr? default_value)");
	if (!state->TypeVar_type) return -1;
	if (kafObject_setAttr(state->TypeVar_type, state->bound, KAF_NONE) == -1)
		return -1;
	if (kafObject_setAttr(state->TypeVar_type, state->default_value, KAF_NONE) ==
		-1)
		return -1;
	state->ParamSpecType = make_type(state, "ParamSpec",
		state->type_param_type, _paramSpecFields_,
		2,
		"ParamSpec(Identifier name, expr? default_value)");
	if (!state->ParamSpecType) return -1;
	if (kafObject_setAttr(state->ParamSpecType, state->default_value, KAF_NONE)
		== -1)
		return -1;
	state->TypeVarTuple_type = make_type(state, "TypeVarTuple",
		state->type_param_type,
		_typeVarTupleFields_, 2,
		"TypeVarTuple(Identifier name, expr? default_value)");
	if (!state->TypeVarTuple_type) return -1;
	if (kafObject_setAttr(state->TypeVarTuple_type, state->default_value,
		KAF_NONE) == -1)
		return -1;

	//if (!add_ast_annotations(state)) {
	//	return -1;
	//}
	return 0;
}


ModuleTy kafAST_module(ASDLStmtSeq* _body, KafASTMem* _astMem) { // 6673
	ModuleTy p{};
	p = (ModuleTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;
	p->type = ModK_::ModuleK;
	p->V.module.body = _body;
	return p;
}

ModuleTy kafAST_interactive(ASDLStmtSeq* _body, KafASTMem* _astMem) { // 6687
	ModuleTy p{};
	p = (ModuleTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;
	p->type = ModK_::InteractiveK;
	p->V.interactive.body = _body;
	return p;
}

ModuleTy kafAST_expression(ExprTy _body, KafASTMem* _astMem) { // 6920
	ModuleTy p{};
	if (!_body) {
		kafErr_setString(_kafExcValueError_,
			"المجال 'الجسم' مطلوب للتعبير");
		return nullptr;
	}
	p = (ModuleTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = ModK_::ExpressionK;
	p->V.expression.body = _body;
	return p;
}

ModuleTy kafAST_functionType(ASDLExprSeq* _argtypes,
	ExprTy _returns, KafASTMem* _astMem) { // 6937
	ModuleTy p{};
	if (!_returns) {
		kafErr_setString(_kafExcValueError_,
			"المجال 'ارجع' مطلوب لـ نوع_الدالة");
		return nullptr;
	}
	p = (ModuleTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = ModK_::FunctionTypeK;
	p->V.functionType.argTypes = _argtypes;
	p->V.functionType.returns = _returns;
	return p;
}

StmtTy kafAST_assign(ASDLExprSeq* _targets, ExprTy _val,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 6869
	StmtTy p{};
	if (!_val) {
		kafErr_setString(_kafExcValueError_,
			"الاسناد يحتاج الى قيمة");
		return nullptr;
	}
	p = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;
	p->type = AssignK;
	p->V.assign.targets = _targets;
	p->V.assign.val = _val;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

StmtTy kafAST_expr(ExprTy _val,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 7321
	StmtTy p{};
	if (!_val) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'value' مطلوب لـ Expr");
		return nullptr;
	}
	p = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;
	p->type = ExprK;
	p->V.expression.val = _val;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

ExprTy kafAST_constant(KafObject* _val, KafObject* _type,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 7856

	ExprTy p{};
	if (!_val) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'value' مطلوب لـ Constant");
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;
	p->type = ConstantK;
	p->V.constant.val = _val;
	p->V.constant.type = _type;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

StmtTy kafAST_asyncFunctionDef(KafObject* _name, Arguments* _args,
	ASDLStmtSeq* _body, ASDLExprSeq* _decoratorList, ExprTy _returns, KafIntT _lineNo, KafIntT _colOffset,
	KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) { // 6770

	StmtTy p_{};
	if (!_name) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'name' مطلوب لـ AsyncFunctionDef");
		return nullptr;
	}
	if (!_args) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'args' مطلوب لـ AsyncFunctionDef");
		return nullptr;
	}
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_) return nullptr;

	p_->type = StmtK_::AsyncFunctionDefK;
	p_->V.asyncFunctionDef.name = _name;
	p_->V.asyncFunctionDef.args = _args;
	p_->V.asyncFunctionDef.body = _body;
	p_->V.asyncFunctionDef.decoratorList = _decoratorList;
	p_->V.asyncFunctionDef.returns = _returns;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_functionDef(KafObject* _name, Arguments* _args,
	ASDLStmtSeq* _body, ASDLExprSeq* _decoratorList, ExprTy _returns, KafIntT _lineNo, KafIntT _colOffset,
	KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) { // 6734

	StmtTy p_{};
	if (!_name) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'name' مطلوب لـ FunctionDef");
		return nullptr;
	}
	if (!_args) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'args' مطلوب لـ FunctionDef");
		return nullptr;
	}
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_) return nullptr;

	p_->type = StmtK_::FunctionDefK;
	p_->V.asyncFunctionDef.name = _name;
	p_->V.asyncFunctionDef.args = _args;
	p_->V.asyncFunctionDef.body = _body;
	p_->V.functionDef.decoratorList = _decoratorList;
	p_->V.functionDef.returns = _returns;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_return(ExprTy _val, KafIntT _lineNo,
	KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 6835

	StmtTy p_{};
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = ReturnK;
	p_->V.return_.val = _val;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_delete(ASDLExprSeq* _targets,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 6852

	StmtTy p_{};
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = StmtK_::DeleteK;
	p_->V.delete_.targets = _targets;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_classDef(KafObject* _name, ASDLExprSeq* _bases,
	ASDLKeywordSeq* _keywords, ASDLStmtSeq* _body, ASDLExprSeq* _decoratorList,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 6806

	StmtTy p_{};
	if (!_name) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'name' مطلوب لـ ClassDef");
		return nullptr;
	}
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_) return nullptr;

	p_->type = StmtK_::ClassDefK;
	p_->V.classDef.name = _name;
	p_->V.classDef.bases = _bases;
	p_->V.classDef.keywords = _keywords;
	p_->V.classDef.body = _body;
	p_->V.classDef.decoratorList = _decoratorList;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_augAssign(ExprTy _target, Operator_ _op, ExprTy _val,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 6924

	StmtTy p_{};
	if (!_target) {
		// error
		return nullptr;
	}
	if (!_op) {
		// error
		return nullptr;
	}
	if (!_val) {
		// error
		return nullptr;
	}
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_) return nullptr;

	p_->type = StmtK_::AugAssignK;
	p_->V.augAssign.target = _target;
	p_->V.augAssign.op = _op;
	p_->V.augAssign.val = _val;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_for(ExprTy _target, ExprTy _iter,
	ASDLStmtSeq* _body, ASDLStmtSeq* _then, KafIntT _lineNo, KafIntT _colOffset,
	KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) { // 6989

	StmtTy p_{};
	if (!_target) {
		// error
		return nullptr;
	}
	if (!_iter) {
		// error
		return nullptr;
	}
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_) return nullptr;

	p_->type = StmtK_::ForK;
	p_->V.for_.target = _target;
	p_->V.for_.iter = _iter;
	p_->V.for_.body = _body;
	p_->V.for_.then = _then;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_asyncFor(ExprTy _target, ExprTy _iter, ASDLStmtSeq* _body, ASDLStmtSeq* _then,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 7021

	StmtTy p_{};
	if (!_target) {
		// error
		return nullptr;
	}
	if (!_iter) {
		// error
		return nullptr;
	}
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_) return nullptr;

	p_->type = StmtK_::ForK;
	p_->V.asyncFor.target = _target;
	p_->V.asyncFor.iter = _iter;
	p_->V.asyncFor.body = _body;
	p_->V.asyncFor.then = _then;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_while(ExprTy _condetion, ASDLStmtSeq* _body, ASDLStmtSeq* _then,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 7053

	StmtTy p_{};
	if (!_condetion) {
		// error
		return nullptr;
	}
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_) return nullptr;

	p_->type = StmtK_::WhileK;
	p_->V.while_.condition = _condetion;
	p_->V.while_.body = _body;
	p_->V.while_.then = _then;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_typeAlias(ExprTy _name, ASDLTypeParamSeq* _typeParams, ExprTy
	_value, KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT
	_endColOffset, KafASTMem* _astMem) { // 7115
	StmtTy p{};
	if (!_name) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'name' مطلوب لـ TypeAlias");
		return nullptr;
	}
	if (!_value) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'value' مطلوب لـ TypeAlias");
		return nullptr;
	}
	p = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = StmtK_::TypeAliasK;
	p->V.typeAlias.name = _name;
	p->V.typeAlias.typeParams = _typeParams;
	p->V.typeAlias.val = _value;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

ExprTy kafAST_lambda(ArgumentsTy _args, ExprTy _body, KafIntT _lineNo,
	KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 7725
	ExprTy p{};
	if (!_args) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'args' مطلوب لـ Lambda");
		return nullptr;
	}
	if (!_body) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'body' مطلوب لـ Lambda");
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = ExprK_::LambdaK;
	p->V.lambda.args = _args;
	p->V.lambda.body = _body;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

ExcepthandlerTy kafAST_exceptHandler(ExprTy _type, Identifier _name,
	ASDLStmtSeq* _body, KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 8318

	ExcepthandlerTy p{};
	p = (ExcepthandlerTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = ExceptHandlerK;
	p->V.exceptHandler.type = _type;
	p->V.exceptHandler.name = _name;
	p->V.exceptHandler.body = _body;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

StmtTy kafAST_if(ExprTy _condition, ASDLStmtSeq* _body, ASDLStmtSeq* _else,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {

	StmtTy p_{};
	if (!_condition) {
		// error
		return nullptr;
	}
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_) return nullptr;

	p_->type = StmtK_::IfK;
	p_->V.if_.condition = _condition;
	p_->V.if_.body = _body;
	p_->V.if_.else_ = _else;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_raise(ExprTy _exc, ExprTy _cause,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {
	StmtTy p{};
	p = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = RaiseK;
	p->V.raise.exc = _exc;
	p->V.raise.cause = _cause;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

StmtTy kafAST_try(ASDLStmtSeq* _body, ASDLExcepthandlerSeq* _handlers,
	ASDLStmtSeq* _else, ASDLStmtSeq* _finalBody, KafIntT _lineNo, KafIntT
	_colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) { // 7407
	StmtTy p{};
	p = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = TryK;
	p->V.try_.body = _body;
	p->V.try_.handlers = _handlers;
	p->V.try_.else_ = _else;
	p->V.try_.finalBody = _finalBody;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

StmtTy kafAST_tryStar(ASDLStmtSeq* _body, ASDLExcepthandlerSeq* _handlers, ASDLStmtSeq* _else,
	ASDLStmtSeq* _finalBody, KafIntT _lineNo, KafIntT _colOffset,
	KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) { // 7428
	StmtTy p{};
	p = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = TryStarK;
	p->V.tryStar.body = _body;
	p->V.tryStar.handlers = _handlers;
	p->V.tryStar.else_ = _else;
	p->V.tryStar.finalBody = _finalBody;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

StmtTy kafAST_with(ASDLWithItemSeq* _items, ASDLStmtSeq* _body,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {

	StmtTy p_{};
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = StmtK_::WithK;
	p_->V.with_.items = _items;
	p_->V.with_.body = _body;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_asyncWith(ASDLWithItemSeq* _items, ASDLStmtSeq* _body,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	StmtTy p_{};
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = StmtK_::AsyncWithK;
	p_->V.with_.items = _items;
	p_->V.with_.body = _body;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_import(ASDLAliasSeq* _names,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {

	StmtTy p_{};
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = StmtK_::ImportK;
	p_->V.import.names = _names;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_importFrom(KafObject* _module, ASDLAliasSeq* _names,
	KafIntT _level, KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {

	StmtTy p_{};
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = StmtK_::ImportFromK;
	p_->V.importFrom.module = _module;
	p_->V.importFrom.names = _names;
	p_->V.importFrom.level = _level;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_global(ASDLIdentifierSeq* _names,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	StmtTy p_{};
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = StmtK_::GlobalK;
	p_->V.global.names = _names;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_nonlocal(ASDLIdentifierSeq* _names,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	StmtTy p_{};
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = StmtK_::NonlocalK;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_pass(KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {
	StmtTy p_{};
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = StmtK_::PassK;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_break(KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {
	StmtTy p_{};
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = StmtK_::BreakK;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

StmtTy kafAST_continue(KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {
	StmtTy p_{};
	p_ = (StmtTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = StmtK_::ContinueK;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

ExprTy kafAST_boolOp(BoolOp_ _op, ASDLExprSeq* _vals,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p_{};
	if (!_op) {
		// error
		return nullptr;
	}
	p_ = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = ExprK_::BoolOpK;
	p_->V.boolOp.op = _op;
	p_->V.boolOp.vals = _vals;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

ExprTy kafAST_binOp(ExprTy _left, Operator_ _op, ExprTy _right, KafIntT _lineNo,
	KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {
	ExprTy p_{};
	if (!_left) {
		// error
		return nullptr;
	}
	if (!_op) {
		// error
		return nullptr;
	}
	if (!_right) {
		// error
		return nullptr;
	}
	p_ = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_)
		return nullptr;

	p_->type = BinOpK;
	p_->V.binOp.left = _left;
	p_->V.binOp.op = _op;
	p_->V.binOp.right = _right;
	p_->lineNo = _lineNo;
	p_->colOffset = _colOffset;
	p_->endLineNo = _endLineNo;
	p_->endColOffset = _endColOffset;

	return p_;
}

ExprTy kafAST_unaryOp(UnaryOp_ _op, ExprTy _operand,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {
	ExprTy p{};
	if (!_op) {
		// error
		return nullptr;
	}
	if (!_operand) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = UnaryOpK;
	p->V.unaryOp.op = _op;
	p->V.unaryOp.operand = _operand;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_ifExpr(ExprTy _condition, ExprTy _body, ExprTy _else,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {
	ExprTy p{};
	if (!_condition) {
		// error
		return nullptr;
	}
	if (!_body) {
		// error
		return nullptr;
	}
	if (!_else) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = ExprK_::IfExprK;
	p->V.ifExpr.condition = _condition;
	p->V.ifExpr.body = _body;
	p->V.ifExpr.else_ = _else;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_dict(ASDLExprSeq* _keys, ASDLExprSeq* _vals,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = DictK;
	p->V.dict.keys = _keys;
	p->V.dict.vals = _vals;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_listComp(ExprTy _elt, ASDLComprehensionSeq* _generators,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};
	if (!_elt) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = ListCompK;
	p->V.listComp.elt = _elt;
	p->V.listComp.generators = _generators;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_setComp(ExprTy _elt, ASDLComprehensionSeq* _generators,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {
	ExprTy p{};
	if (!_elt) {
		kafErr_setString(_kafExcValueError_,
			"المعامل 'elt' مطلوب للمميزة_الضمنية");
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return NULL;
	p->type = ExprK_::SetCompK;
	p->V.setComp.elts = _elt;
	p->V.setComp.generators = _generators;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

ExprTy kafAST_dictComp(ExprTy _key, ExprTy _val, ASDLComprehensionSeq* _generators,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};
	if (!_key) {
		// error
		return nullptr;
	}
	if (!_val) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = DictCompK;
	p->V.dictComp.key = _key;
	p->V.dictComp.val = _val;
	p->V.dictComp.generators = _generators;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_generatorExp(ExprTy _elt, ASDLComprehensionSeq* _generators, KafIntT
	_lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset,
	KafASTMem* _astMem) {
	ExprTy p{};
	if (!_elt) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'elt' مطلوب لـ GeneratorExp");
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = GeneratorExprK;
	p->V.generatorExp.elt = _elt;
	p->V.generatorExp.generators = _generators;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

ExprTy kafAST_await(ExprTy _val,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};
	if (!_val) {
		// error
		return  nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = AwaitK;
	p->V.await.val = _val;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_yield(ExprTy _val,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = YieldK;
	p->V.yield.val = _val;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_yieldFrom(ExprTy _val,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};
	if (!_val) {
		// error
		return  nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = YieldFromK;
	p->V.yieldFrom.val = _val;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_compare(ExprTy _left, ASDLIntSeq* _ops, ASDLExprSeq* _comparators,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {
	ExprTy p{};
	if (!_left) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	p->type = ExprK_::CompareK;
	p->V.compare.left = _left;
	p->V.compare.ops = _ops;
	p->V.compare.comparators = _comparators;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_call(ExprTy _func, ASDLExprSeq* _args, ASDLKeywordSeq* _keywords,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};
	if (!_func) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	p->type = CallK;
	p->V.call.func = _func;
	p->V.call.args = _args;
	p->V.call.keywords = _keywords;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_formattedValue(ExprTy _val, KafIntT _conversion, ExprTy _formatSpec,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};
	if (!_val) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = FormattedValK;
	p->V.formattedValue.val = _val;
	p->V.formattedValue.conversion = _conversion;
	p->V.formattedValue.formatSpec = _formatSpec;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_joinedStr(ASDLExprSeq* _vals,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};

	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = JoinStrK;
	p->V.joinStr.vals = _vals;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_attribute(ExprTy _val, KafObject* _attr, ExprContext_ _ctx,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {
	ExprTy p{};
	if (!_val) {
		// error
		return nullptr;
	}
	if (!_attr) {
		// error
		return nullptr;
	}
	if (!_ctx) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = AttributeK;
	p->V.attribute.val = _val;
	p->V.attribute.attr = _attr;
	p->V.attribute.ctx = _ctx;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_subScript(ExprTy _val, ExprTy _slice, ExprContext_ _ctx,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {
	ExprTy p{};
	if (!_val) {
		// error
		return nullptr;
	}
	if (!_slice) {
		// error
		return nullptr;
	}
	if (!_ctx) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = SubScriptK;
	p->V.subScript.val = _val;
	p->V.subScript.slice = _slice;
	p->V.subScript.ctx = _ctx;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

ExprTy kafAST_star(ExprTy _val, ExprContext_ _ctx,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {
	ExprTy p{};
	if (!_val) {
		// error
		return nullptr;
	}
	if (!_ctx) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;
	p->type = StarK;
	p->V.star.val = _val;
	p->V.star.ctx = _ctx;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

ExprTy kafAST_name(KafObject* _id, ExprContext_ _ctx,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {
	ExprTy p{};
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;
	p->type = NameK;
	p->V.name.name = _id;
	p->V.name.ctx = _ctx;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

ExprTy kafAST_set(ASDLExprSeq* _elts, KafIntT _lineNo, KafIntT _colOffset,
	KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) { // 7805
	ExprTy p{};
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = ExprK_::SetK;
	p->V.set.elts = _elts;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

ExprTy kafAST_list(ASDLExprSeq* _elts, ExprContext_ _ctx,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};
	if (!_ctx) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;
	p->type = ListK;
	p->V.list.elts = _elts;
	p->V.list.ctx = _ctx;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

ExprTy kafAST_tuple(ASDLExprSeq* _elts, ExprContext_ _ctx,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};
	if (!_ctx) {
		// error
		return nullptr;
	}
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;
	p->type = TupleK;
	p->V.tuple.elts = _elts;
	p->V.tuple.ctx = _ctx;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

ExprTy kafAST_slice(ExprTy _lower, ExprTy _upper, ExprTy _step,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {

	ExprTy p{};
	p = (ExprTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->type = SliceK;
	p->V.slice.lower = _lower;
	p->V.slice.upper = _upper;
	p->V.slice.step = _step;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

Comprehension* kafAST_comprehension(ExprTy _target, ExprTy _iter, ASDLExprSeq* _ifs,
	KafIntT _isAsync, KafASTMem* _astMem) {

	Comprehension* p{};
	if (!_target) {
		// error
		return nullptr;
	}
	if (!_iter) {
		// error
		return nullptr;
	}
	p = (Comprehension*)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;
	p->target = _target;
	p->iter = _iter;
	p->ifs = _ifs;
	p->isAsync = _isAsync;

	return p;
}

Arguments* kafAST_arguments(ASDLArgSeq* _posOnlyArgs, ASDLArgSeq* _args, Arg* _varArg, ASDLArgSeq* _kwOnlyArgs,
	ASDLExprSeq* _kwDefaults, Arg* _kwArg, ASDLExprSeq* _defaults, KafASTMem* _astMem) {

	Arguments* p{};
	p = (Arguments*)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->posOnlyArgs = _posOnlyArgs;
	p->args = _args;
	p->varArg = _varArg;
	p->kwOnlyArgs = _kwOnlyArgs;
	p->kwDefaults = _kwDefaults;
	p->kwArg = _kwArg;
	p->defaults = _defaults;

	return p;
}

Arg* kafAST_arg(Identifier _arg, ExprTy _annotation,
	String _typeComment, KafIntT _lineNo, KafIntT _colOffset,
	KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	Arg* p{};
	if (!_arg) {
		kafErr_setString(_kafExcValueError_,
			"الحقل 'arg' مطلوب لـ arg");
		return nullptr;
	}
	p = (Arg*)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->arg = _arg;
	//p->annotation = _annotation;
	//p->typeComment = _typeComment;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

Keyword* kafAST_keyword(KafObject* _arg, ExprTy _val,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	Keyword* p{};
	if (!_val) {
		// error
		return nullptr;
	}
	p = (Keyword*)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->arg = _arg;
	p->val = _val;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

Alias* kafAST_alias(KafObject* _name, KafObject* _asName,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo, KafIntT _endColOffset, KafASTMem* _astMem) {

	Alias* p{};
	p = (Alias*)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p) return nullptr;

	p->name = _name;
	p->asName = _asName;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;

	return p;
}

WithItemTy kafAST_withItem(ExprTy _exprCTX, ExprTy _optVars, KafASTMem* _astMem) {

	WithItemTy p_{};
	if (!_exprCTX) {
		// error
		return nullptr;
	}

	p_ = (WithItemTy)kafASTMem_malloc(_astMem, sizeof(*p_));
	if (!p_) return nullptr;

	p_->contextExpr = _exprCTX;
	p_->optionalVars = _optVars;

	return p_;
}




KafObject* kafAST_getDocString(ASDLStmtSeq* _body) {
	if (!ASDL_SEQ_LEN(_body)) return nullptr;

	StmtTy stmt = ASDL_SEQ_GET(_body, 0);
	if (stmt->type != StmtK_::ExprK) return nullptr;

	ExprTy expr = stmt->V.expression.val;
	if (expr->type == ExprK_::ConstantK and KAFUSTR_CHECKEXACT(expr->V.constant.val)) {
		return expr->V.constant.val;
	}

	return nullptr;
}



TypeParamTy kafAST_typeVar(Identifier _name, ExprTy _bound,
	ExprTy _defaultValue, KafIntT _lineNo, KafIntT _colOffset,
	KafIntT _endLineNo, KafIntT _endColOffset,
	KafASTMem* _astMem) { // 8637
	TypeParamTy p{};
	if (!_name) {
		kafErr_setString(_kafExcValueError_,
			"الحثل 'name' مطلوب لـ TypeVar");
		return nullptr;
	}
	p = (TypeParamTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = TypeParamK::TypeVarK;
	p->V.typeVar.name = _name;
	p->V.typeVar.bound = _bound;
	p->V.typeVar.defaultValue = _defaultValue;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

TypeParamTy kafAST_paramSpec(Identifier _name, ExprTy _defaultValue,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) {

	TypeParamTy p{};
	if (!_name) {
		kafErr_setString(_kafExcValueError_,
			"الحثل 'name' مطلوب لـ ParamSpec");
		return nullptr;
	}
	p = (TypeParamTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = TypeParamK::ParamSpecK;
	p->V.paramSpec.name = _name;
	p->V.paramSpec.defaultValue = _defaultValue;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}

TypeParamTy kafAST_typeVarTuple(Identifier _name, ExprTy _defaultValue,
	KafIntT _lineNo, KafIntT _colOffset, KafIntT _endLineNo,
	KafIntT _endColOffset, KafASTMem* _astMem) { // 8685

	TypeParamTy p{};
	if (!_name) {
		kafErr_setString(_kafExcValueError_,
			"الحثل 'name' مطلوب لـ TypeVarTuple");
		return nullptr;
	}
	p = (TypeParamTy)kafASTMem_malloc(_astMem, sizeof(*p));
	if (!p)
		return nullptr;
	p->type = TypeParamK::TypeVarTupleK;
	p->V.typeVarTuple.name = _name;
	p->V.typeVarTuple.defaultValue = _defaultValue;
	p->lineNo = _lineNo;
	p->colOffset = _colOffset;
	p->endLineNo = _endLineNo;
	p->endColOffset = _endColOffset;
	return p;
}



KafObject* ast2obj_mod(ASTState* state, Validator* vstate, void* _o) { // 8712
	ModuleTy o = (ModuleTy)_o;
	KafObject* result = nullptr, * value = nullptr;
	KafTypeObject* tp;
	if (!o) {
		return KAF_NONE;
	}
	if (++vstate->recursionDepth > vstate->recursionLimit) {
		//kafErr_setString(_kafExcRecursionError_,
		//	"maximum recursion depth exceeded during ast construction");
		return nullptr;
	}
	switch (o->type) {
	case ModK_::ModuleK:
		tp = (KafTypeObject*)state->Module_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.module.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		//value = ast2obj_list(state, vstate,
		//	(ASDLSeq*)o->V.module.typeIgnores,
		//	ast2obj_typeIgnore);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->type_ignores, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		break;
	case ModK_::InteractiveK:
		tp = (KafTypeObject*)state->Interactive_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.interactive.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ModK_::ExpressionK:
		tp = (KafTypeObject*)state->Expression_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.expression.body);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ModK_::FunctionTypeK:
		tp = (KafTypeObject*)state->FunctionType_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate,
			(ASDLSeq*)o->V.functionType.argTypes,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->argtypes, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.functionType.returns);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->returns, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	}
	vstate->recursionDepth--;
	return result;
failed:
	vstate->recursionDepth--;
	KAF_XDECREF(value);
	KAF_XDECREF(result);
	return nullptr;
}

KafObject* ast2obj_stmt(ASTState* state, Validator* vstate, void* _o) { // 8793
	StmtTy o = (StmtTy)_o;
	KafObject* result = nullptr, * value = nullptr;
	KafTypeObject* tp{};
	if (!o) {
		return KAF_NONE;
	}
	if (++vstate->recursionDepth > vstate->recursionLimit) {
		//kafErr_setString(_kafExcRecursionError_,
		//	"maximum recursion depth exceeded during ast construction");
		return nullptr;
	}
	switch (o->type) {
	case StmtK_::FunctionDefK:
		tp = (KafTypeObject*)state->FunctionDefType;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = AST2OBJ_IDENTIFIER(state, vstate, o->V.functionDef.name);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->name, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_arguments(state, vstate, o->V.functionDef.args);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->args, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.functionDef.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		//value = ast2obj_list(state, vstate,
		//	(ASDLSeq*)o->V.functionDef.decoratorList,
		//	ast2obj_expr);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->decorator_list, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.functionDef.returns);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->returns, value) == -1)
			goto failed;
		KAF_DECREF(value);
		//value = AST2OBJ_STRING(state, vstate, o->V.functionDef.typeComment);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->typeComment, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		value = ast2obj_list(state, vstate,
			(ASDLSeq*)o->V.functionDef.typeParams,
			ast2obj_typeParam);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->typeParams, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::AsyncFunctionDefK:
		tp = (KafTypeObject*)state->AsyncFunctionDef_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = AST2OBJ_IDENTIFIER(state, vstate, o->V.asyncFunctionDef.name);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->name, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_arguments(state, vstate, o->V.asyncFunctionDef.args);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->args, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate,
			(ASDLSeq*)o->V.asyncFunctionDef.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		//value = ast2obj_list(state, vstate,
		//	(ASDLSeq*)o->V.asyncFunctionDef.decoratorList,
		//	ast2obj_expr);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->decorator_list, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		//value = ast2obj_expr(state, vstate, o->V.asyncFunctionDef.returns);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->returns, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		//value = AST2OBJ_STRING(state, vstate, o->V.asyncFunctionDef.typeComment);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->typeComment, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		value = ast2obj_list(state, vstate,
			(ASDLSeq*)o->V.asyncFunctionDef.typeParams,
			ast2obj_typeParam);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->typeParams, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::ClassDefK:
		tp = (KafTypeObject*)state->ClassDef_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = AST2OBJ_IDENTIFIER(state, vstate, o->V.classDef.name);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->name, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.classDef.bases,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->bases, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.classDef.keywords,
			ast2obj_keyword);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->keywords, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.classDef.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		//value = ast2obj_list(state, vstate,
		//	(ASDLSeq*)o->V.classDef.decoratorlist,
		//	ast2obj_expr);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->decorator_list, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		value = ast2obj_list(state, vstate,
			(ASDLSeq*)o->V.classDef.typeParams,
			ast2obj_typeParam);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->typeParams, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::ReturnK:
		tp = (KafTypeObject*)state->ReturnType;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.return_.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::DeleteK:
		tp = (KafTypeObject*)state->DeleteType;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.delete_.targets,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->targets, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::AssignK:
		tp = (KafTypeObject*)state->AssignType;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.assign.targets,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->targets, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.assign.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		//value = AST2OBJ_STRING(state, vstate, o->V.assign.typeComment);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->typeComment, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		break;
		//case StmtK_::TypeAliasK:
		//	tp = (KafTypeObject*)state->TypeAlias_type;
		//	result = kafType_genericNew(tp, nullptr, nullptr);
		//	if (!result) goto failed;
		//	value = ast2obj_expr(state, vstate, o->V.typeAlias.name);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->name, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	value = ast2obj_list(state, vstate,
		//		(ASDLSeq*)o->V.typeAlias.type_params,
		//		ast2obj_type_param);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->typeParams, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	value = ast2obj_expr(state, vstate, o->V.typeAlias.value);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->value, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	break;
	case StmtK_::AugAssignK:
		tp = (KafTypeObject*)state->AugAssign_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.augAssign.target);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->target, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_operator(state, vstate, o->V.augAssign.op);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->op, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.augAssign.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
		//case StmtK_::AnnAssignK:
		//	tp = (KafTypeObject*)state->AnnAssign_type;
		//	result = kafType_genericNew(tp, nullptr, nullptr);
		//	if (!result) goto failed;
		//	value = ast2obj_expr(state, vstate, o->V.annAssign.target);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->target, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	value = ast2obj_expr(state, vstate, o->V.annAssign.annotation);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->annotation, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	value = ast2obj_expr(state, vstate, o->V.annAssign.value);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->value, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	value = ast2obj_int(state, vstate, o->V.annAssign.simple);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->simple, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	break;
	case StmtK_::ForK:
		tp = (KafTypeObject*)state->For_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.for_.target);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->target, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.for_.iter);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->iter, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.for_.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.for_.then,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->else_, value) == -1)
			goto failed;
		KAF_DECREF(value);
		//value = AST2OBJ_STRING(state, vstate, o->V.for_.typeComment);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->typeComment, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		break;
	case StmtK_::AsyncForK:
		tp = (KafTypeObject*)state->AsyncFor_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.asyncFor.target);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->target, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.asyncFor.iter);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->iter, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.asyncFor.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.asyncFor.then,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->else_, value) == -1)
			goto failed;
		KAF_DECREF(value);
		//value = AST2OBJ_STRING(state, vstate, o->V.asyncFor.typeComment);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->typeComment, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		break;
	case StmtK_::WhileK:
		tp = (KafTypeObject*)state->While_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.while_.condition);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->test, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.while_.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.while_.then,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->else_, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::IfK:
		tp = (KafTypeObject*)state->If_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.if_.condition);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->test, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.if_.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.if_.else_,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->else_, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::WithK:
		tp = (KafTypeObject*)state->With_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.with_.items,
			ast2obj_withItem);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->items, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.with_.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		//value = AST2OBJ_STRING(state, vstate, o->V.with_.typeComment);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->typeComment, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		break;
	case StmtK_::AsyncWithK:
		tp = (KafTypeObject*)state->AsyncWith_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.asyncWith.items,
			ast2obj_withItem);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->items, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.asyncWith.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		//value = AST2OBJ_STRING(state, vstate, o->V.asyncWith.typeComment);
		//if (!value) goto failed;
		//if (kafObject_setAttr(result, state->typeComment, value) == -1)
		//	goto failed;
		//KAF_DECREF(value);
		break;
		//case StmtK_::MatchK:
		//	tp = (KafTypeObject*)state->Match_type;
		//	result = kafType_genericNew(tp, nullptr, nullptr);
		//	if (!result) goto failed;
		//	value = ast2obj_expr(state, vstate, o->V.match.subject);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->subject, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.match.cases,
		//		ast2obj_matchCase);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->cases, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	break;
	case StmtK_::RaiseK:
		tp = (KafTypeObject*)state->Raise_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.raise.exc);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->exc, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.raise.cause);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->cause, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::TryK:
		tp = (KafTypeObject*)state->Try_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.try_.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.try_.handlers,
			ast2obj_exceptHandler);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->handlers, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.try_.else_,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->else_, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.try_.finalBody,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->finalbody, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::TryStarK:
		tp = (KafTypeObject*)state->TryStar_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.tryStar.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.tryStar.handlers,
			ast2obj_exceptHandler);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->handlers, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.tryStar.else_,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->else_, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.tryStar.finalBody,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->finalbody, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
		//case StmtK_::AssertK:
		//	tp = (KafTypeObject*)state->Assert_type;
		//	result = kafType_genericNew(tp, nullptr, nullptr);
		//	if (!result) goto failed;
		//	value = ast2obj_expr(state, vstate, o->V.assert.test);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->test, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	value = ast2obj_expr(state, vstate, o->V.assert.msg);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->msg, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	break;
	case StmtK_::ImportK:
		tp = (KafTypeObject*)state->Import_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.import.names,
			ast2obj_alias);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->names, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::ImportFromK:
		tp = (KafTypeObject*)state->ImportFrom_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = AST2OBJ_IDENTIFIER(state, vstate, o->V.importFrom.module);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->module, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.importFrom.names,
			ast2obj_alias);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->names, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_int(state, vstate, o->V.importFrom.level);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->level, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::GlobalK:
		tp = (KafTypeObject*)state->Global_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.global.names,
			AST2OBJ_IDENTIFIER);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->names, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::NonlocalK:
		tp = (KafTypeObject*)state->Nonlocal_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.nonlocal.names,
			AST2OBJ_IDENTIFIER);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->names, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::ExprK:
		tp = (KafTypeObject*)state->ExprType;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.expression.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case StmtK_::PassK:
		tp = (KafTypeObject*)state->Pass_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		break;
	case StmtK_::BreakK:
		tp = (KafTypeObject*)state->Break_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		break;
	case StmtK_::ContinueK:
		tp = (KafTypeObject*)state->Continue_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		break;
	}
	value = ast2obj_int(state, vstate, o->lineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->lineno, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->colOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->colOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endLineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endLineNo, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endColOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endColOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	vstate->recursionDepth--;
	return result;
failed:
	vstate->recursionDepth--;
	KAF_XDECREF(value);
	KAF_XDECREF(result);
	return nullptr;
}

KafObject* ast2obj_expr(ASTState* state, Validator* vstate, void* _o) { // 9415
	ExprTy o = (ExprTy)_o;
	KafObject* result = nullptr, * value = nullptr;
	KafTypeObject* tp;
	if (!o) {
		return KAF_NONE;
	}
	if (++vstate->recursionDepth > vstate->recursionLimit) {
		//kafErr_setString(_kafExcRecursionError_,
		//	"maximum recursion depth exceeded during ast construction");
		return nullptr;
	}
	switch (o->type) {
	case ExprK_::BoolOpK:
		tp = (KafTypeObject*)state->BoolOp_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_boolOp(state, vstate, o->V.boolOp.op);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->op, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.boolOp.vals,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->values, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::NamedExprK:
		tp = (KafTypeObject*)state->NamedExpr_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.namedExpr.target);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->target, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.namedExpr.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::BinOpK:
		tp = (KafTypeObject*)state->BinOp_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.binOp.left);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->left, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_operator(state, vstate, o->V.binOp.op);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->op, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.binOp.right);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->right, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::UnaryOpK:
		tp = (KafTypeObject*)state->UnaryOp_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_unaryOp(state, vstate, o->V.unaryOp.op);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->op, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.unaryOp.operand);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->operand, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
		//case ExprK_::LambdaK:
		//	tp = (KafTypeObject*)state->Lambda_type;
		//	result = kafType_genericNew(tp, nullptr, nullptr);
		//	if (!result) goto failed;
		//	value = ast2obj_arguments(state, vstate, o->V.lambda.args);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->args, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	value = ast2obj_expr(state, vstate, o->V.lambda.body);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->body, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	break;
	case ExprK_::IfExprK:
		tp = (KafTypeObject*)state->IfExp_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.ifExpr.condition);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->test, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.ifExpr.body);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.ifExpr.else_);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->else_, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::DictK:
		tp = (KafTypeObject*)state->Dict_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.dict.keys,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->keys, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.dict.vals,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->values, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::SetK:
		tp = (KafTypeObject*)state->Set_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.set.elts,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->elts, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::ListCompK:
		tp = (KafTypeObject*)state->ListComp_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.listComp.elt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->elt, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate,
			(ASDLSeq*)o->V.listComp.generators,
			ast2obj_comprehension);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->generators, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::SetCompK:
		tp = (KafTypeObject*)state->SetComp_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.setComp.elts);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->elt, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.setComp.generators,
			ast2obj_comprehension);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->generators, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::DictCompK:
		tp = (KafTypeObject*)state->DictComp_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.dictComp.key);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->key, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.dictComp.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate,
			(ASDLSeq*)o->V.dictComp.generators,
			ast2obj_comprehension);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->generators, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
		//case ExprK_::GeneratorExprK:
		//	tp = (KafTypeObject*)state->GeneratorExp_type;
		//	result = kafType_genericNew(tp, nullptr, nullptr);
		//	if (!result) goto failed;
		//	value = ast2obj_expr(state, vstate, o->V.generatorExp.elt);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->elt, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	value = ast2obj_list(state, vstate,
		//		(ASDLSeq*)o->V.generatorExp.generators,
		//		ast2obj_comprehension);
		//	if (!value) goto failed;
		//	if (kafObject_setAttr(result, state->generators, value) == -1)
		//		goto failed;
		//	KAF_DECREF(value);
		//	break;
	case ExprK_::AwaitK:
		tp = (KafTypeObject*)state->Await_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.await.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::YieldK:
		tp = (KafTypeObject*)state->Yield_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.yield.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::YieldFromK:
		tp = (KafTypeObject*)state->YieldFrom_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.yieldFrom.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::CompareK:
		tp = (KafTypeObject*)state->Compare_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.compare.left);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->left, value) == -1)
			goto failed;
		KAF_DECREF(value);
		{
			KafSizeT i, n = ASDL_SEQ_LEN(o->V.compare.ops);
			value = kafList_new(n);
			if (!value) goto failed;
			for (i = 0; i < n; i++)
				KAFLIST_SET_ITEM(value, i, ast2obj_cmpOp(state, vstate, (CmpOp_)ASDL_SEQ_GET(o->V.compare.ops, i)));
		}
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->ops, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate,
			(ASDLSeq*)o->V.compare.comparators, ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->comparators, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::CallK:
		tp = (KafTypeObject*)state->Call_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.call.func);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->func, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.call.args,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->args, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.call.keywords,
			ast2obj_keyword);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->keywords, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::FormattedValK:
		tp = (KafTypeObject*)state->FormattedValue_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.formattedValue.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_int(state, vstate, o->V.formattedValue.conversion);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->conversion, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.formattedValue.formatSpec);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->format_spec, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::JoinStrK:
		tp = (KafTypeObject*)state->JoinedStr_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.joinStr.vals,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->values, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::ConstantK:
		tp = (KafTypeObject*)state->Constant_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = AST2OBJ_CONSTANT(state, vstate, o->V.constant.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = AST2OBJ_STRING(state, vstate, o->V.constant.type);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->kind, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::AttributeK:
		tp = (KafTypeObject*)state->Attribute_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.attribute.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = AST2OBJ_IDENTIFIER(state, vstate, o->V.attribute.attr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->attr, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_exprContext(state, vstate, o->V.attribute.ctx);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->ctx, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::SubScriptK:
		tp = (KafTypeObject*)state->Subscript_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.subScript.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.subScript.slice);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->slice, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_exprContext(state, vstate, o->V.subScript.ctx);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->ctx, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::StarK:
		tp = (KafTypeObject*)state->Starred_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.star.val);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_exprContext(state, vstate, o->V.star.ctx);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->ctx, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::NameK:
		tp = (KafTypeObject*)state->Name_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = AST2OBJ_IDENTIFIER(state, vstate, o->V.name.name);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->id, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_exprContext(state, vstate, o->V.name.ctx);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->ctx, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::ListK:
		tp = (KafTypeObject*)state->List_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.list.elts,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->elts, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_exprContext(state, vstate, o->V.list.ctx);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->ctx, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::TupleK:
		tp = (KafTypeObject*)state->Tuple_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.tuple.elts,
			ast2obj_expr);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->elts, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_exprContext(state, vstate, o->V.tuple.ctx);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->ctx, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case ExprK_::SliceK:
		tp = (KafTypeObject*)state->Slice_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.slice.lower);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->lower, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.slice.upper);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->upper, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.slice.step);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->step, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	}
	value = ast2obj_int(state, vstate, o->lineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->lineno, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->colOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->colOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endLineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endLineNo, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endColOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endColOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	vstate->recursionDepth--;
	return result;
failed:
	vstate->recursionDepth--;
	KAF_XDECREF(value);
	KAF_XDECREF(result);
	return nullptr;
}

KafObject* ast2obj_exprContext(ASTState* _state, Validator
	* _vstate, ExprContext_ _o) { // 9908
	switch (_o) {
	case ExprContext_::Load:
		return KAF_NEWREF(_state->LoadSingleton);
	case ExprContext_::Store:
		return KAF_NEWREF(_state->StoreSingleton);
	case ExprContext_::Del:
		return KAF_NEWREF(_state->DelSingleton);
	}
	KAF_UNREACHABLE();
}
KafObject* ast2obj_boolOp(ASTState* _state, Validator* _vstate,
	BoolOp_ _o) { // 9921
	switch (_o) {
	case And:
		return KAF_NEWREF(_state->And_singleton);
	case Or:
		return KAF_NEWREF(_state->Or_singleton);
	}
	KAF_UNREACHABLE();
}
KafObject* ast2obj_operator(ASTState* _state, Validator* _vstate,
	Operator_ _o) { // 9921
	switch (_o) {
	case Operator_::Add:
		return KAF_NEWREF(_state->AddSingleton);
	case Operator_::Sub:
		return KAF_NEWREF(_state->SubSingleton);
	case Operator_::Mult:
		return KAF_NEWREF(_state->MultSingleton);
		//case Operator_::MatMult:
		//	return KAF_NEWREF(_state->MatMultSingleton);
	case Operator_::Div:
		return KAF_NEWREF(_state->DivSingleton);
	case Operator_::Mod:
		return KAF_NEWREF(_state->ModSingleton);
	case Operator_::Pow:
		return KAF_NEWREF(_state->PowSingleton);
	case Operator_::LShift:
		return KAF_NEWREF(_state->LShiftSingleton);
	case Operator_::RShift:
		return KAF_NEWREF(_state->RShiftSingleton);
	case Operator_::BitOr:
		return KAF_NEWREF(_state->BitOrSingleton);
	case Operator_::BitXor:
		return KAF_NEWREF(_state->BitXorSingleton);
	case Operator_::BitAnd:
		return KAF_NEWREF(_state->BitAndSingleton);
	case Operator_::FloorDiv:
		return KAF_NEWREF(_state->FloorDivSingleton);
	}
	KAF_UNREACHABLE();
}
KafObject* ast2obj_unaryOp(ASTState* _state, Validator* _vstate,
	UnaryOp_ _o) { // 9965
	switch (_o) {
	case UnaryOp_::Invert:
		return KAF_NEWREF(_state->InvertSingleton);
	case UnaryOp_::Not:
		return KAF_NEWREF(_state->NotSingleton);
	case UnaryOp_::UAdd:
		return KAF_NEWREF(_state->UAddSingleton);
	case UnaryOp_::USub:
		return KAF_NEWREF(_state->USubSingleton);
	}
	KAF_UNREACHABLE();
}
KafObject* ast2obj_cmpOp(ASTState* _state, Validator* _vstate,
	CmpOp_ _o) { // 9980
	switch (_o) {
	case CmpOp_::Equal:
		return KAF_NEWREF(_state->EqSingleton);
	case CmpOp_::NotEq:
		return KAF_NEWREF(_state->NotEqSingleton);
	case CmpOp_::LessThan:
		return KAF_NEWREF(_state->LtSingleton);
	case CmpOp_::LessThanEq:
		return KAF_NEWREF(_state->LtESingleton);
	case CmpOp_::GreaterThan:
		return KAF_NEWREF(_state->GtSingleton);
	case CmpOp_::GreaterThanEq:
		return KAF_NEWREF(_state->GtESingleton);
	case CmpOp_::Is:
		return KAF_NEWREF(_state->IsSingleton);
	case CmpOp_::IsNot:
		return KAF_NEWREF(_state->IsNotSingleton);
	case CmpOp_::In:
		return KAF_NEWREF(_state->InSingleton);
	case CmpOp_::NotIn:
		return KAF_NEWREF(_state->NotInSingleton);
	}
	KAF_UNREACHABLE();
}
KafObject* ast2obj_comprehension(ASTState* state,
	Validator* vstate, void* _o) { // 10007
	ComprehensionTy o = (ComprehensionTy)_o;
	KafObject* result = nullptr, * value = nullptr;
	KafTypeObject* tp;
	if (!o) {
		return KAF_NONE;
	}
	if (++vstate->recursionDepth > vstate->recursionLimit) {
		//kafErr_setString(_kafExcRecursionError_,
		//	"maximum recursion depth exceeded during ast construction");
		return nullptr;
	}
	tp = (KafTypeObject*)state->comprehension_type;
	result = kafType_genericNew(tp, nullptr, nullptr);
	if (!result) return nullptr;
	value = ast2obj_expr(state, vstate, o->target);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->target, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_expr(state, vstate, o->iter);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->iter, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_list(state, vstate, (ASDLSeq*)o->ifs, ast2obj_expr);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->ifs, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->isAsync);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->isAsync, value) == -1)
		goto failed;
	KAF_DECREF(value);
	vstate->recursionDepth--;
	return result;
failed:
	vstate->recursionDepth--;
	KAF_XDECREF(value);
	KAF_XDECREF(result);
	return nullptr;
}
KafObject* ast2obj_exceptHandler(ASTState* state,
	Validator* vstate, void* _o) { // 10054
	ExcepthandlerTy o = (ExcepthandlerTy)_o;
	KafObject* result = nullptr, * value = nullptr;
	KafTypeObject* tp;
	if (!o) {
		return KAF_NONE;
	}
	if (++vstate->recursionDepth > vstate->recursionLimit) {
		//kafErr_setString(_kafExcRecursionError_,
		//	"maximum recursion depth exceeded during ast construction");
		return nullptr;
	}
	switch (o->type) {
	case ExcepthandlerK_::ExceptHandlerK:
		tp = (KafTypeObject*)state->ExceptHandler_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = ast2obj_expr(state, vstate, o->V.exceptHandler.type);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->type, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = AST2OBJ_IDENTIFIER(state, vstate, o->V.exceptHandler.name);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->name, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_list(state, vstate, (ASDLSeq*)o->V.exceptHandler.body,
			ast2obj_stmt);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->body, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	}
	value = ast2obj_int(state, vstate, o->lineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->lineno, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->colOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->colOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endLineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endLineNo, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endColOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endColOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	vstate->recursionDepth--;
	return result;
failed:
	vstate->recursionDepth--;
	KAF_XDECREF(value);
	KAF_XDECREF(result);
	return nullptr;
}


KafObject* ast2obj_arguments(ASTState* state, Validator* vstate, void* _o) { // 10121
	ArgumentsTy o = (ArgumentsTy)_o;
	KafObject* result = nullptr, * value = nullptr;
	KafTypeObject* tp{};
	if (!o) {
		return KAF_NONE;
	}
	if (++vstate->recursionDepth > vstate->recursionLimit) {
		//kafErr_setString(_kafExcRecursionError_,
		//	"maximum recursion depth exceeded during ast construction");
		return nullptr;
	}
	tp = (KafTypeObject*)state->arguments_type;
	result = kafType_genericNew(tp, nullptr, nullptr);
	if (!result) return nullptr;
	value = ast2obj_list(state, vstate, (ASDLSeq*)o->posOnlyArgs, ast2obj_arg);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->posonlyargs, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_list(state, vstate, (ASDLSeq*)o->args, ast2obj_arg);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->args, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_arg(state, vstate, o->varArg);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->vararg, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_list(state, vstate, (ASDLSeq*)o->kwOnlyArgs, ast2obj_arg);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->kwonlyargs, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_list(state, vstate, (ASDLSeq*)o->kwDefaults,
		ast2obj_expr);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->kwDefaults, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_arg(state, vstate, o->kwArg);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->kwarg, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_list(state, vstate, (ASDLSeq*)o->defaults, ast2obj_expr);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->defaults, value) == -1)
		goto failed;
	KAF_DECREF(value);
	vstate->recursionDepth--;
	return result;
failed:
	vstate->recursionDepth--;
	KAF_XDECREF(value);
	KAF_XDECREF(result);
	return nullptr;
}
KafObject* ast2obj_arg(ASTState* state, Validator* vstate, void* _o) { // 10183
	ArgTy o = (ArgTy)_o;
	KafObject* result = nullptr, * value = nullptr;
	KafTypeObject* tp;
	if (!o) {
		return KAF_NONE;
	}
	if (++vstate->recursionDepth > vstate->recursionLimit) {
		//kafErr_setString(_kafExcRecursionError_,
		//	"maximum recursion depth exceeded during ast construction");
		return nullptr;
	}
	tp = (KafTypeObject*)state->arg_type;
	result = kafType_genericNew(tp, nullptr, nullptr);
	if (!result) return nullptr;
	value = AST2OBJ_IDENTIFIER(state, vstate, o->arg);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->arg, value) == -1)
		goto failed;
	KAF_DECREF(value);
	//value = ast2obj_expr(state, vstate, o->annotation);
	//if (!value) goto failed;
	//if (kafObject_setAttr(result, state->annotation, value) == -1)
	//	goto failed;
	//KAF_DECREF(value);
	//value = AST2OBJ_STRING(state, vstate, o->typeComment);
	//if (!value) goto failed;
	//if (kafObject_setAttr(result, state->typeComment, value) == -1)
	//	goto failed;
	//KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->lineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->lineno, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->colOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->colOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endLineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endLineNo, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endColOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endColOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	vstate->recursionDepth--;
	return result;
failed:
	vstate->recursionDepth--;
	KAF_XDECREF(value);
	KAF_XDECREF(result);
	return nullptr;
}


KafObject* ast2obj_keyword(ASTState* _state,
	Validator* _vstate, void* _o) { // 10244
	KeywordTy o = (KeywordTy)_o;
	KafObject* result = nullptr, * value = nullptr;
	KafTypeObject* tp{};
	if (!o) {
		return KAF_NONE;
	}
	if (++_vstate->recursionDepth > _vstate->recursionLimit) {
		//kafErr_setString(_kafExcRecursionError_,
		//	"maximum recursion depth exceeded during ast construction");
		return nullptr;
	}
	tp = (KafTypeObject*)_state->keywordType;
	result = kafType_genericNew(tp, nullptr, nullptr);
	if (!result) return nullptr;
	value = AST2OBJ_IDENTIFIER(_state, _vstate, o->arg);
	if (!value) goto failed;
	if (kafObject_setAttr(result, _state->arg, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_expr(_state, _vstate, o->val);
	if (!value) goto failed;
	if (kafObject_setAttr(result, _state->value, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(_state, _vstate, o->lineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, _state->lineno, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(_state, _vstate, o->colOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, _state->colOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(_state, _vstate, o->endLineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, _state->endLineNo, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(_state, _vstate, o->endColOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, _state->endColOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	_vstate->recursionDepth--;
	return result;
failed:
	_vstate->recursionDepth--;
	KAF_XDECREF(value);
	KAF_XDECREF(result);
	return nullptr;
}
KafObject* ast2obj_alias(ASTState* state, Validator* vstate, void* _o) { // 10300
	AliasTy o = (AliasTy)_o;
	KafObject* result = nullptr, * value = nullptr;
	KafTypeObject* tp;
	if (!o) {
		return KAF_NONE;
	}
	if (++vstate->recursionDepth > vstate->recursionLimit) {
		//kafErr_setString(_kafExcRecursionError_,
		//	"maximum recursion depth exceeded during ast construction");
		return nullptr;
	}
	tp = (KafTypeObject*)state->alias_type;
	result = kafType_genericNew(tp, nullptr, nullptr);
	if (!result) return nullptr;
	value = AST2OBJ_IDENTIFIER(state, vstate, o->name);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->name, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = AST2OBJ_IDENTIFIER(state, vstate, o->asName);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->asname, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->lineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->lineno, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->colOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->colOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endLineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endLineNo, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endColOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endColOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	vstate->recursionDepth--;
	return result;
failed:
	vstate->recursionDepth--;
	KAF_XDECREF(value);
	KAF_XDECREF(result);
	return nullptr;
}
KafObject* ast2obj_withItem(ASTState* state, Validator* vstate, void* _o) { // 10356
	WithItemTy o = (WithItemTy)_o;
	KafObject* result = nullptr, * value = nullptr;
	KafTypeObject* tp;
	if (!o) {
		return KAF_NONE;
	}
	if (++vstate->recursionDepth > vstate->recursionLimit) {
		//kafErr_setString(_kafExcRecursionError_,
		//	"maximum recursion depth exceeded during ast construction");
		return nullptr;
	}
	tp = (KafTypeObject*)state->withitem_type;
	result = kafType_genericNew(tp, nullptr, nullptr);
	if (!result) return nullptr;
	value = ast2obj_expr(state, vstate, o->contextExpr);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->context_expr, value) == -1)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_expr(state, vstate, o->optionalVars);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->optional_vars, value) == -1)
		goto failed;
	KAF_DECREF(value);
	vstate->recursionDepth--;
	return result;
failed:
	vstate->recursionDepth--;
	KAF_XDECREF(value);
	KAF_XDECREF(result);
	return nullptr;
}

KafObject* ast2obj_typeParam(ASTState* state, Validator* vstate, void* _o) { // 10640
	TypeParamTy o = (TypeParamTy)_o;
	KafObject* result = nullptr, * value = nullptr;
	KafTypeObject* tp;
	if (!o) {
		return KAF_NONE;
	}
	if (++vstate->recursionDepth > vstate->recursionLimit) {
		//kafErr_setString(_kafExcRecursionError_,
		//	"maximum recursion depth exceeded during ast construction");
		return nullptr;
	}
	switch (o->type) {
	case TypeParamK::TypeVarK:
		tp = (KafTypeObject*)state->TypeVar_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = AST2OBJ_IDENTIFIER(state, vstate, o->V.typeVar.name);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->name, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.typeVar.bound);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->bound, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.typeVar.defaultValue);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->default_value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case TypeParamK::ParamSpecK:
		tp = (KafTypeObject*)state->ParamSpecType;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = AST2OBJ_IDENTIFIER(state, vstate, o->V.paramSpec.name);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->name, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.paramSpec.defaultValue);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->default_value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	case TypeParamK::TypeVarTupleK:
		tp = (KafTypeObject*)state->TypeVarTuple_type;
		result = kafType_genericNew(tp, nullptr, nullptr);
		if (!result) goto failed;
		value = AST2OBJ_IDENTIFIER(state, vstate, o->V.typeVarTuple.name);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->name, value) == -1)
			goto failed;
		KAF_DECREF(value);
		value = ast2obj_expr(state, vstate, o->V.typeVarTuple.defaultValue);
		if (!value) goto failed;
		if (kafObject_setAttr(result, state->default_value, value) == -1)
			goto failed;
		KAF_DECREF(value);
		break;
	}
	value = ast2obj_int(state, vstate, o->lineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->lineno, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->colOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->colOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endLineNo);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endLineNo, value) < 0)
		goto failed;
	KAF_DECREF(value);
	value = ast2obj_int(state, vstate, o->endColOffset);
	if (!value) goto failed;
	if (kafObject_setAttr(result, state->endColOffset, value) < 0)
		goto failed;
	KAF_DECREF(value);
	vstate->recursionDepth--;
	return result;
failed:
	vstate->recursionDepth--;
	KAF_XDECREF(value);
	KAF_XDECREF(result);
	return nullptr;
}


//KafIntT obj2ast_mod(ASTState* _state, KafObject* _obj,
//	ModuleTy* _out, KafASTMem* _astMem) { // 10734
//	KafIntT isinstance{};
//
//	KafObject* tmp{};
//	KafObject* tp{};
//
//	if (_obj == KAF_NONE) {
//		*_out = nullptr;
//		return 0;
//	}
//	tp = _state->Module_type;
//	isinstance = kafObject_isInstance(_obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLStmtSeq* body{};
//		//ASDLTypeIgnoreSeq* typeIgnores{};
//
//		if (kafObject_getOptionalAttr(_obj, _state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "مجال الوحدة \"الجسم\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" أثناء اجتياز عقدة 'الوحدة'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(_state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "مجال الوحدة \"الجسم\" قام بتغيير الحجم اثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(_obj, _state->type_ignores, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "مجال الوحدة \"تجاهل_النوع\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			typeIgnores = kafNew_typeIgnoreSeq(len, _astMem);
//			if (typeIgnores == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				TypeIgnoreTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" أثناء اجتياز عقدة 'الوحدة'")) {
//					goto failed;
//				}
//				res = obj2ast_typeIgnore(_state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "مجال الوحدة \"تجاهل_النوع\" قام بتغيير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(typeIgnores, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*_out = kafAST_module(body, /*typeIgnores,*/ _astMem);
//		if (*_out == nullptr) goto failed;
//		return 0;
//	}
//	tp = _state->Interactive_type;
//	isinstance = kafObject_isInstance(_obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLStmtSeq* body{};
//
//		if (kafObject_getOptionalAttr(_obj, _state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "مجال التفاعلي \"الجسم\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" أثناء اجتياز عقدة 'تفاعلي'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(_state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "مجال التفاعلي \"الجسم\" تم تغيير حجمه اثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*_out = kafAST_interactive(body, _astMem);
//		if (*_out == nullptr) goto failed;
//		return 0;
//	}
//	tp = _state->Expression_type;
//	isinstance = kafObject_isInstance(_obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy body{};
//
//		if (kafObject_getOptionalAttr(_obj, _state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "المجال المطلوب \"الجسم\" مفقود في التعبير");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" أثناء اجتياز عقدة 'تعبير'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(_state, tmp, &body, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*_out = kafAST_expression(body, _astMem);
//		if (*_out == nullptr) goto failed;
//		return 0;
//	}
//	tp = _state->FunctionType_type;
//	isinstance = kafObject_isInstance(_obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLExprSeq* argtypes{};
//		ExprTy returns{};
//
//		if (kafObject_getOptionalAttr(_obj, _state->argtypes, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "مجال نوع_دالة \"انواع_الوسيطات\" يجب أن تكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			argtypes = kafNew_exprSeq(len, _astMem);
//			if (argtypes == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" أثناء اجتياز عقدة 'نوع_دالة'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(_state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "مجال نوع_الدالة \"انواع_الوسيطات\" تغير حجمها اثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(argtypes, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(_obj, _state->returns, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "المجال يتطلب \"ارجع\" مفقودة من نوع_الدالة");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" أثناء اجتياز عقدة 'نوع_دالة'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(_state, tmp, &returns, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*_out = kafAST_functionType(argtypes, returns, _astMem);
//		if (*_out == nullptr) goto failed;
//		return 0;
//	}
//
//	kafErr_format(_kafExcTypeError_, "متوقع احد انواع الوحدات, ولكن الممرر %R", _obj);
//failed:
//	KAF_XDECREF(tmp);
//	return -1;
//}


//KafIntT obj2ast_stmt(ASTState* state, KafObject* obj, StmtTy* out, KafASTMem* _astMem) { // 10989
//	KafIntT isinstance;
//
//	KafObject* tmp = nullptr;
//	KafObject* tp{};
//	KafIntT lineno{};
//	KafIntT colOffset{};
//	KafIntT endLineno{};
//	KafIntT endColOffset{};
//
//	if (obj == KAF_NONE) {
//		*out = nullptr;
//		return 0;
//	}
//	if (kafObject_getOptionalAttr(obj, state->lineno, &tmp) < 0) {
//		return -1;
//	}
//	if (tmp == nullptr) {
//		kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"lineno\" مفقود من stmt");
//		return -1;
//	}
//	else {
//		KafIntT res{};
//		if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'stmt'")) {
//			goto failed;
//		}
//		res = obj2ast_int(state, tmp, &lineno, _astMem);
//		_kaf_leaveRecursiveCall();
//		if (res != 0) goto failed;
//		KAF_CLEAR(tmp);
//	}
//	if (kafObject_getOptionalAttr(obj, state->colOffset, &tmp) < 0) {
//		return -1;
//	}
//	if (tmp == nullptr) {
//		kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"colOffset\" مفقود من stmt");
//		return -1;
//	}
//	else {
//		KafIntT res{};
//		if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'stmt'")) {
//			goto failed;
//		}
//		res = obj2ast_int(state, tmp, &colOffset, _astMem);
//		_kaf_leaveRecursiveCall();
//		if (res != 0) goto failed;
//		KAF_CLEAR(tmp);
//	}
//	if (kafObject_getOptionalAttr(obj, state->endLineNo, &tmp) < 0) {
//		return -1;
//	}
//	if (tmp == nullptr or tmp == KAF_NONE) {
//		KAF_CLEAR(tmp);
//		endLineno = lineno;
//	}
//	else {
//		KafIntT res{};
//		if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'stmt'")) {
//			goto failed;
//		}
//		res = obj2ast_int(state, tmp, &endLineno, _astMem);
//		_kaf_leaveRecursiveCall();
//		if (res != 0) goto failed;
//		KAF_CLEAR(tmp);
//	}
//	if (kafObject_getOptionalAttr(obj, state->endColOffset, &tmp) < 0) {
//		return -1;
//	}
//	if (tmp == nullptr or tmp == KAF_NONE) {
//		KAF_CLEAR(tmp);
//		endColOffset = colOffset;
//	}
//	else {
//		KafIntT res{};
//		if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'stmt'")) {
//			goto failed;
//		}
//		res = obj2ast_int(state, tmp, &endColOffset, _astMem);
//		_kaf_leaveRecursiveCall();
//		if (res != 0) goto failed;
//		KAF_CLEAR(tmp);
//	}
//	tp = state->FunctionDefType;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		Identifier name{};
//		ArgumentsTy args{};
//		ASDLStmtSeq* body{};
//		ASDLExprSeq* decoratorList{};
//		ExprTy returns{};
//		String type_comment;
//		ASDLTypeParamSeq* type_params{};
//
//		if (kafObject_getOptionalAttr(obj, state->name, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"name\" مفقود من FunctionDef");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'FunctionDef'")) {
//				goto failed;
//			}
//			res = obj2ast_identifier(state, tmp, &name, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->args, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"args\" مفقود من FunctionDef");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'FunctionDef'")) {
//				goto failed;
//			}
//			res = obj2ast_arguments(state, tmp, &args, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال FunctionDef \"body\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'FunctionDef'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال FunctionDef \"body\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->decorator_list, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "FunctionDef field \"decorator_list\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			decoratorList = kafNew_exprSeq(len, _astMem);
//			if (decoratorList == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'FunctionDef'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "FunctionDef field \"decorator_list\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(decoratorList, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->returns, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			returns = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'FunctionDef'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &returns, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->typeComment, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			type_comment = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'FunctionDef'")) {
//				goto failed;
//			}
//			res = obj2ast_string(state, tmp, &type_comment, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->typeParams, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "FunctionDef field \"type_params\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			type_params = kafNew_typeParamSeq(len, _astMem);
//			if (type_params == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				TypeParamTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'FunctionDef'")) {
//					goto failed;
//				}
//				res = obj2ast_typeParam(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "FunctionDef field \"type_params\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(type_params, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_functionDef(name, args, body, decoratorList, returns,
//			/*type_comment, type_params,*/ lineno,
//			colOffset, endLineno, endColOffset,
//			_astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->AsyncFunctionDef_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		Identifier name{};
//		ArgumentsTy args{};
//		ASDLStmtSeq* body{};
//		ASDLExprSeq* decoratorList{};
//		ExprTy returns{};
//		String type_comment{};
//		ASDLTypeParamSeq* type_params{};
//
//		if (kafObject_getOptionalAttr(obj, state->name, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"name\" مفقود من AsyncFunctionDef");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFunctionDef'")) {
//				goto failed;
//			}
//			res = obj2ast_identifier(state, tmp, &name, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->args, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"args\" مفقود من AsyncFunctionDef");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFunctionDef'")) {
//				goto failed;
//			}
//			res = obj2ast_arguments(state, tmp, &args, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "AsyncFunctionDef field \"body\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFunctionDef'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "AsyncFunctionDef field \"body\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->decorator_list, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "AsyncFunctionDef field \"decorator_list\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			decoratorList = kafNew_exprSeq(len, _astMem);
//			if (decoratorList == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFunctionDef'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "AsyncFunctionDef field \"decorator_list\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(decoratorList, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->returns, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			returns = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFunctionDef'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &returns, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->typeComment, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			type_comment = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFunctionDef'")) {
//				goto failed;
//			}
//			res = obj2ast_string(state, tmp, &type_comment, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->typeParams, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال AsyncFunctionDef \"type_params\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			type_params = kafNew_typeParamSeq(len, _astMem);
//			if (type_params == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				TypeParamTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFunctionDef'")) {
//					goto failed;
//				}
//				res = obj2ast_typeParam(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال AsyncFunctionDef \"type_params\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(type_params, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_asyncFunctionDef(name, args, body, decoratorList,
//			returns, /*type_comment, type_params,*/
//			lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->ClassDef_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		Identifier name{};
//		ASDLExprSeq* bases{};
//		ASDLKeywordSeq* keywords{};
//		ASDLStmtSeq* body{};
//		ASDLExprSeq* decorator_list{};
//		ASDLTypeParamSeq* type_params{};
//
//		if (kafObject_getOptionalAttr(obj, state->name, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"name\" مفقود من ClassDef");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'ClassDef'")) {
//				goto failed;
//			}
//			res = obj2ast_identifier(state, tmp, &name, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->bases, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال ClassDef \"bases\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			bases = kafNew_exprSeq(len, _astMem);
//			if (bases == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'ClassDef'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "ClassDef field \"bases\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(bases, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->keywords, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "ClassDef field \"keywords\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			keywords = kafNew_keywordSeq(len, _astMem);
//			if (keywords == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				KeywordTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'ClassDef'")) {
//					goto failed;
//				}
//				res = obj2ast_keyword(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال ClassDef \"keywords\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(keywords, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "ClassDef field \"body\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'ClassDef'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال ClassDef \"body\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->decorator_list, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال ClassDef \"decorator_list\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			decorator_list = kafNew_exprSeq(len, _astMem);
//			if (decorator_list == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'ClassDef'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال ClassDef \"decorator_list\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(decorator_list, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->typeParams, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "ClassDef field \"type_params\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			type_params = kafNew_typeParamSeq(len, _astMem);
//			if (type_params == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				TypeParamTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'ClassDef'")) {
//					goto failed;
//				}
//				res = obj2ast_typeParam(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "ClassDef field \"type_params\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(type_params, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_classDef(name, bases, keywords, body, decorator_list,
//			/*type_params,*/ lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->ReturnType;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy value;
//
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			value = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Return'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_return(value, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->DeleteType;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLExprSeq* targets;
//
//		if (kafObject_getOptionalAttr(obj, state->targets, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال Delete \"targets\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			targets = kafNew_exprSeq(len, _astMem);
//			if (targets == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Delete'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال Delete \"targets\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(targets, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_delete(targets, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->AssignType;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLExprSeq* targets{};
//		ExprTy value{};
//		String type_comment{};
//
//		if (kafObject_getOptionalAttr(obj, state->targets, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال Assign \"targets\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			targets = kafNew_exprSeq(len, _astMem);
//			if (targets == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Assign'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال Assign \"targets\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(targets, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من Assign");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Assign'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->typeComment, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			type_comment = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Assign'")) {
//				goto failed;
//			}
//			res = obj2ast_string(state, tmp, &type_comment, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_assign(targets, value, /*type_comment,*/ lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->TypeAlias_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy name{};
//		ASDLTypeParamSeq* type_params{};
//		ExprTy value{};
//
//		if (kafObject_getOptionalAttr(obj, state->name, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"name\" مفقود من TypeAlias");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'TypeAlias'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &name, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->typeParams, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال TypeAlias \"type_params\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			type_params = kafNew_typeParamSeq(len, _astMem);
//			if (type_params == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				TypeParamTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'TypeAlias'")) {
//					goto failed;
//				}
//				res = obj2ast_typeParam(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال TypeAlias \"type_params\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(type_params, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من TypeAlias");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'TypeAlias'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_typeAlias(name, type_params, value, lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->AugAssign_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy target{};
//		Operator_ op{};
//		ExprTy value{};
//
//		if (kafObject_getOptionalAttr(obj, state->target, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"target\" مفقود من AugAssign");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AugAssign'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &target, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->op, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"op\" مفقود من AugAssign");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AugAssign'")) {
//				goto failed;
//			}
//			res = obj2ast_operator(state, tmp, &op, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من AugAssign");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AugAssign'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_augAssign(target, op, value, lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->AnnAssign_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy target;
//		ExprTy annotation;
//		ExprTy value;
//		KafIntT simple;
//
//		if (kafObject_getOptionalAttr(obj, state->target, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"target\" مفقود من AnnAssign");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AnnAssign'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &target, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->annotation, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"annotation\" مفقود من AnnAssign");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AnnAssign'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &annotation, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			value = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AnnAssign'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->simple, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"simple\" مفقود من AnnAssign");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AnnAssign'")) {
//				goto failed;
//			}
//			res = obj2ast_int(state, tmp, &simple, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_annAssign(target, annotation, value, simple, lineno,
//			colOffset, endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->For_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy target;
//		ExprTy iter;
//		ASDLStmtSeq* body;
//		ASDLStmtSeq* else_;
//		String type_comment;
//
//		if (kafObject_getOptionalAttr(obj, state->target, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"target\" مفقود من For");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'For'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &target, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->iter, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"iter\" مفقود من For");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'For'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &iter, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "For field \"body\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'For'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال For \"body\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->else_, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال For \"else_\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			else_ = kafNew_stmtSeq(len, _astMem);
//			if (else_ == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'For'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال For \"else_\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(else_, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->typeComment, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			type_comment = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'For'")) {
//				goto failed;
//			}
//			res = obj2ast_string(state, tmp, &type_comment, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_for(target, iter, body, else_, /*type_comment,*/ lineno,
//			colOffset, endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->AsyncFor_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy target;
//		ExprTy iter;
//		ASDLStmtSeq* body;
//		ASDLStmtSeq* else_;
//		String type_comment;
//
//		if (kafObject_getOptionalAttr(obj, state->target, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"target\" مفقود من AsyncFor");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFor'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &target, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->iter, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"iter\" مفقود من AsyncFor");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFor'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &iter, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال AsyncFor \"body\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFor'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال AsyncFor \"body\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->else_, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال AsyncFor \"else_\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			else_ = kafNew_stmtSeq(len, _astMem);
//			if (else_ == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFor'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "AsyncFor field \"else_\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(else_, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->typeComment, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			type_comment = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncFor'")) {
//				goto failed;
//			}
//			res = obj2ast_string(state, tmp, &type_comment, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_asyncFor(target, iter, body, else_, /*type_comment,*/
//			lineno, colOffset, endLineno, endColOffset,
//			_astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->While_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy test;
//		ASDLStmtSeq* body;
//		ASDLStmtSeq* else_;
//
//		if (kafObject_getOptionalAttr(obj, state->test, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"test\" مفقود من While");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'While'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &test, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "While field \"body\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'While'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "While field \"body\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->else_, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال While \"else_\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			else_ = kafNew_stmtSeq(len, _astMem);
//			if (else_ == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'While'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "While field \"else_\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(else_, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_while(test, body, else_, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->If_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy test{};
//		ASDLStmtSeq* body{};
//		ASDLStmtSeq* else_{};
//
//		if (kafObject_getOptionalAttr(obj, state->test, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"test\" مفقود من If");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'If'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &test, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال If \"body\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'If'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال If \"body\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->else_, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "If field \"else_\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			else_ = kafNew_stmtSeq(len, _astMem);
//			if (else_ == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'If'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "If field \"else_\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(else_, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_if(test, body, else_, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->With_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLWithItemSeq* items{};
//		ASDLStmtSeq* body{};
//		String type_comment{};
//
//		if (kafObject_getOptionalAttr(obj, state->items, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال With \"items\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			items = kafNew_withItemSeq(len, _astMem);
//			if (items == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				WithItemTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'With'")) {
//					goto failed;
//				}
//				res = obj2ast_withitem(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال With \"items\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(items, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "المجال With \"body\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'With'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "المجال With \"body\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->typeComment, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			type_comment = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'With'")) {
//				goto failed;
//			}
//			res = obj2ast_string(state, tmp, &type_comment, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_with(items, body, /*type_comment,*/ lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->AsyncWith_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLWithItemSeq* items{};
//		ASDLStmtSeq* body{};
//		String type_comment{};
//
//		if (kafObject_getOptionalAttr(obj, state->items, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "AsyncWith field \"items\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			items = kafNew_withItemSeq(len, _astMem);
//			if (items == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				WithItemTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncWith'")) {
//					goto failed;
//				}
//				res = obj2ast_withitem(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "AsyncWith field \"items\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(items, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "AsyncWith field \"body\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncWith'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "AsyncWith field \"body\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->typeComment, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			type_comment = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'AsyncWith'")) {
//				goto failed;
//			}
//			res = obj2ast_string(state, tmp, &type_comment, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_asyncWith(items, body, /*type_comment,*/ lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Match_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy subject;
//		ASDLMatchCaseSeq* cases;
//
//		if (kafObject_getOptionalAttr(obj, state->subject, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"subject\" مفقود من Match");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Match'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &subject, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->cases, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Match field \"cases\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			cases = kafNew_matchCaseSeq(len, _astMem);
//			if (cases == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				MatchCaseTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Match'")) {
//					goto failed;
//				}
//				res = obj2ast_matchCase(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Match field \"cases\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(cases, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_match(subject, cases, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Raise_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy exc;
//		ExprTy cause;
//
//		if (kafObject_getOptionalAttr(obj, state->exc, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			exc = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Raise'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &exc, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->cause, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			cause = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Raise'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &cause, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = _PyAST_Raise(exc, cause, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Try_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLStmtSeq* body{};
//		ASDLExcepthandlerSeq* handlers{};
//		ASDLStmtSeq* else_{};
//		ASDLStmtSeq* finalbody{};
//
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Try field \"body\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Try'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Try field \"body\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->handlers, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Try field \"handlers\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			handlers = kafNew_excepthandlerSeq(len, _astMem);
//			if (handlers == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExcepthandlerTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Try'")) {
//					goto failed;
//				}
//				res = obj2ast_excepthandler(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Try field \"handlers\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(handlers, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->else_, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Try field \"else_\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			else_ = kafNew_stmtSeq(len, _astMem);
//			if (else_ == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Try'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Try field \"else_\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(else_, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->finalbody, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Try field \"finalbody\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			finalbody = kafNew_stmtSeq(len, _astMem);
//			if (finalbody == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Try'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Try field \"finalbody\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(finalbody, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_try(body, handlers, else_, finalbody, lineno,
//			colOffset, endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->TryStar_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLStmtSeq* body{};
//		ASDLExcepthandlerSeq* handlers{};
//		ASDLStmtSeq* else_{};
//		ASDLStmtSeq* finalbody{};
//
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "TryStar field \"body\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			body = kafNew_stmtSeq(len, _astMem);
//			if (body == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'TryStar'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "TryStar field \"body\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(body, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->handlers, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "TryStar field \"handlers\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			handlers = kafNew_excepthandlerSeq(len, _astMem);
//			if (handlers == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExcepthandlerTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'TryStar'")) {
//					goto failed;
//				}
//				res = obj2ast_excepthandler(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "TryStar field \"handlers\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(handlers, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->else_, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "TryStar field \"else_\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			else_ = kafNew_stmtSeq(len, _astMem);
//			if (else_ == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'TryStar'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "TryStar field \"else_\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(else_, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->finalbody, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "TryStar field \"finalbody\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			finalbody = kafNew_stmtSeq(len, _astMem);
//			if (finalbody == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				StmtTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'TryStar'")) {
//					goto failed;
//				}
//				res = obj2ast_stmt(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "TryStar field \"finalbody\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(finalbody, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_tryStar(body, handlers, else_, finalbody, lineno,
//			colOffset, endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Assert_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy test;
//		ExprTy msg;
//
//		if (kafObject_getOptionalAttr(obj, state->test, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"test\" مفقود من Assert");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Assert'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &test, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->msg, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			msg = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Assert'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &msg, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_assert(test, msg, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Import_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLAliasSeq* names{};
//
//		if (kafObject_getOptionalAttr(obj, state->names, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Import field \"names\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			names = kafNew_aliasSeq(len, _astMem);
//			if (names == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				AliasTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Import'")) {
//					goto failed;
//				}
//				res = obj2ast_alias(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Import field \"names\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(names, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_import(names, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->ImportFrom_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		Identifier module{};
//		ASDLAliasSeq* names{};
//		KafIntT level{};
//
//		if (kafObject_getOptionalAttr(obj, state->module, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			module = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'ImportFrom'")) {
//				goto failed;
//			}
//			res = obj2ast_identifier(state, tmp, &module, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->names, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "ImportFrom field \"names\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			names = kafNew_aliasSeq(len, _astMem);
//			if (names == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				AliasTy val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'ImportFrom'")) {
//					goto failed;
//				}
//				res = obj2ast_alias(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "ImportFrom field \"names\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(names, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->level, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			level = 0;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'ImportFrom'")) {
//				goto failed;
//			}
//			res = obj2ast_int(state, tmp, &level, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_importFrom(module, names, level, lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Global_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLIdentifierSeq* names{};
//
//		if (kafObject_getOptionalAttr(obj, state->names, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Global field \"names\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			names = kafNew_identifierSeq(len, _astMem);
//			if (names == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				Identifier val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Global'")) {
//					goto failed;
//				}
//				res = obj2ast_identifier(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Global field \"names\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(names, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_global(names, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Nonlocal_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLIdentifierSeq* names;
//
//		if (kafObject_getOptionalAttr(obj, state->names, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Nonlocal field \"names\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			names = kafNew_identifierSeq(len, _astMem);
//			if (names == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				Identifier val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Nonlocal'")) {
//					goto failed;
//				}
//				res = obj2ast_identifier(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Nonlocal field \"names\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(names, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_nonlocal(names, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->ExprType;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy value;
//
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من Expr");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Expr'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_expr(value, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Pass_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//
//		*out = kafAST_pass(lineno, colOffset, endLineno, endColOffset,
//			_astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Break_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//
//		*out = kafAST_break(lineno, colOffset, endLineno, endColOffset,
//			_astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Continue_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//
//		*out = kafAST_continue(lineno, colOffset, endLineno, endColOffset,
//			_astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//
//	kafErr_format(_kafExcTypeError_, "expected some sort of stmt, but got %R", obj);
//failed:
//	KAF_XDECREF(tmp);
//	return -1;
//}


//KafIntT obj2ast_expr(ASTState* state, KafObject* obj,
//	ExprTy* out, KafASTMem* _astMem) { // 13647
//	KafIntT isinstance{};
//
//	KafObject* tmp = nullptr;
//	KafObject* tp{};
//	KafIntT lineno{};
//	KafIntT colOffset{};
//	KafIntT endLineno{};
//	KafIntT endColOffset{};
//
//	if (obj == KAF_NONE) {
//		*out = nullptr;
//		return 0;
//	}
//	if (kafObject_getOptionalAttr(obj, state->lineno, &tmp) < 0) {
//		return -1;
//	}
//	if (tmp == nullptr) {
//		kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"lineno\" مفقود من expr");
//		return -1;
//	}
//	else {
//		KafIntT res{};
//		if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'expr'")) {
//			goto failed;
//		}
//		res = obj2ast_int(state, tmp, &lineno, _astMem);
//		_kaf_leaveRecursiveCall();
//		if (res != 0) goto failed;
//		KAF_CLEAR(tmp);
//	}
//	if (kafObject_getOptionalAttr(obj, state->colOffset, &tmp) < 0) {
//		return -1;
//	}
//	if (tmp == nullptr) {
//		kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"colOffset\" مفقود من expr");
//		return -1;
//	}
//	else {
//		KafIntT res{};
//		if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'expr'")) {
//			goto failed;
//		}
//		res = obj2ast_int(state, tmp, &colOffset, _astMem);
//		_kaf_leaveRecursiveCall();
//		if (res != 0) goto failed;
//		KAF_CLEAR(tmp);
//	}
//	if (kafObject_getOptionalAttr(obj, state->endLineNo, &tmp) < 0) {
//		return -1;
//	}
//	if (tmp == nullptr or tmp == KAF_NONE) {
//		KAF_CLEAR(tmp);
//		endLineno = lineno;
//	}
//	else {
//		KafIntT res{};
//		if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'expr'")) {
//			goto failed;
//		}
//		res = obj2ast_int(state, tmp, &endLineno, _astMem);
//		_kaf_leaveRecursiveCall();
//		if (res != 0) goto failed;
//		KAF_CLEAR(tmp);
//	}
//	if (kafObject_getOptionalAttr(obj, state->endColOffset, &tmp) < 0) {
//		return -1;
//	}
//	if (tmp == nullptr or tmp == KAF_NONE) {
//		KAF_CLEAR(tmp);
//		endColOffset = colOffset;
//	}
//	else {
//		KafIntT res{};
//		if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'expr'")) {
//			goto failed;
//		}
//		res = obj2ast_int(state, tmp, &endColOffset, _astMem);
//		_kaf_leaveRecursiveCall();
//		if (res != 0) goto failed;
//		KAF_CLEAR(tmp);
//	}
//	tp = state->BoolOp_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		BoolOp_ op{};
//		ASDLExprSeq* values{};
//
//		if (kafObject_getOptionalAttr(obj, state->op, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"op\" مفقود من BoolOp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'BoolOp'")) {
//				goto failed;
//			}
//			res = obj2ast_boolop(state, tmp, &op, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->values, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "BoolOp field \"values\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			values = kafNew_exprSeq(len, _astMem);
//			if (values == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'BoolOp'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "BoolOp field \"values\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(values, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_boolOp(op, values, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->NamedExpr_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy target;
//		ExprTy value;
//
//		if (kafObject_getOptionalAttr(obj, state->target, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"target\" مفقود من NamedExpr");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'NamedExpr'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &target, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من NamedExpr");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'NamedExpr'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_namedExpr(target, value, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->BinOp_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy left;
//		Operator_ op;
//		ExprTy right;
//
//		if (kafObject_getOptionalAttr(obj, state->left, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"left\" مفقود من BinOp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'BinOp'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &left, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->op, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"op\" مفقود من BinOp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'BinOp'")) {
//				goto failed;
//			}
//			res = obj2ast_operator(state, tmp, &op, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->right, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"right\" مفقود من BinOp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'BinOp'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &right, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_binOp(left, op, right, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->UnaryOp_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		UnaryOp_ op{};
//		ExprTy operand{};
//
//		if (kafObject_getOptionalAttr(obj, state->op, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"op\" مفقود من UnaryOp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'UnaryOp'")) {
//				goto failed;
//			}
//			res = obj2ast_unaryop(state, tmp, &op, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->operand, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"operand\" مفقود من UnaryOp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'UnaryOp'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &operand, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_unaryOp(op, operand, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Lambda_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ArgumentsTy args;
//		ExprTy body;
//
//		if (kafObject_getOptionalAttr(obj, state->args, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"args\" مفقود من Lambda");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Lambda'")) {
//				goto failed;
//			}
//			res = obj2ast_arguments(state, tmp, &args, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"body\" مفقود من Lambda");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Lambda'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &body, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_lambda(args, body, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->IfExp_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy test{};
//		ExprTy body{};
//		ExprTy else_{};
//
//		if (kafObject_getOptionalAttr(obj, state->test, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"test\" مفقود من IfExp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'IfExp'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &test, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->body, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"body\" مفقود من IfExp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'IfExp'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &body, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->else_, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"else_\" مفقود من IfExp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'IfExp'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &else_, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_ifExpr(test, body, else_, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Dict_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLExprSeq* keys{};
//		ASDLExprSeq* values{};
//
//		if (kafObject_getOptionalAttr(obj, state->keys, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Dict field \"keys\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			keys = kafNew_exprSeq(len, _astMem);
//			if (keys == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Dict'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Dict field \"keys\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(keys, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->values, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Dict field \"values\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			values = kafNew_exprSeq(len, _astMem);
//			if (values == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Dict'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Dict field \"values\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(values, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_dict(keys, values, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Set_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLExprSeq* elts;
//
//		if (kafObject_getOptionalAttr(obj, state->elts, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Set field \"elts\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			elts = kafNew_exprSeq(len, _astMem);
//			if (elts == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Set'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Set field \"elts\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(elts, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_set(elts, lineno, colOffset, endLineno, endColOffset,
//			_astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->ListComp_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy elt{};
//		ASDLComprehensionSeq* generators{};
//
//		if (kafObject_getOptionalAttr(obj, state->elt, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"elt\" مفقود من ListComp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'ListComp'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &elt, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->generators, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "ListComp field \"generators\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			generators = kafNew_ComprehensionSeq(len, _astMem);
//			if (generators == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ComprehensionTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'ListComp'")) {
//					goto failed;
//				}
//				res = obj2ast_comprehension(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "ListComp field \"generators\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(generators, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_listComp(elt, generators, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->SetComp_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy elt;
//		ASDLComprehensionSeq* generators;
//
//		if (kafObject_getOptionalAttr(obj, state->elt, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"elt\" مفقود من SetComp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'SetComp'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &elt, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->generators, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "SetComp field \"generators\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			generators = kafNew_ComprehensionSeq(len, _astMem);
//			if (generators == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ComprehensionTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'SetComp'")) {
//					goto failed;
//				}
//				res = obj2ast_comprehension(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "SetComp field \"generators\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(generators, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_setComp(elt, generators, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->DictComp_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy key{};
//		ExprTy value{};
//		ASDLComprehensionSeq* generators;
//
//		if (kafObject_getOptionalAttr(obj, state->key, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"key\" مفقود من DictComp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'DictComp'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &key, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من DictComp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'DictComp'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->generators, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "DictComp field \"generators\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			generators = kafNew_ComprehensionSeq(len, _astMem);
//			if (generators == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ComprehensionTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'DictComp'")) {
//					goto failed;
//				}
//				res = obj2ast_comprehension(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "DictComp field \"generators\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(generators, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_dictComp(key, value, generators, lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->GeneratorExp_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy elt;
//		ASDLComprehensionSeq* generators;
//
//		if (kafObject_getOptionalAttr(obj, state->elt, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"elt\" مفقود من GeneratorExp");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'GeneratorExp'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &elt, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->generators, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "GeneratorExp field \"generators\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			generators = kafNew_ComprehensionSeq(len, _astMem);
//			if (generators == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ComprehensionTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'GeneratorExp'")) {
//					goto failed;
//				}
//				res = obj2ast_comprehension(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "GeneratorExp field \"generators\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(generators, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_generatorExp(elt, generators, lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Await_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy value;
//
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من Await");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Await'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_await(value, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Yield_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy value;
//
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			value = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Yield'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_yield(value, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->YieldFrom_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy value;
//
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من YieldFrom");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'YieldFrom'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_yieldFrom(value, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Compare_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy left{};
//		ASDLIntSeq* ops{};
//		ASDLExprSeq* comparators{};
//
//		if (kafObject_getOptionalAttr(obj, state->left, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"left\" مفقود من Compare");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Compare'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &left, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->ops, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Compare field \"ops\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			ops = kafNew_intSeq(len, _astMem);
//			if (ops == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				CmpOp_ val{};
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Compare'")) {
//					goto failed;
//				}
//				res = obj2ast_cmpop(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Compare field \"ops\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(ops, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->comparators, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Compare field \"comparators\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			comparators = kafNew_exprSeq(len, _astMem);
//			if (comparators == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Compare'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Compare field \"comparators\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(comparators, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_compare(left, ops, comparators, lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Call_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy func;
//		ASDLExprSeq* args;
//		ASDLKeywordSeq* keywords;
//
//		if (kafObject_getOptionalAttr(obj, state->func, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"func\" مفقود من Call");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Call'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &func, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->args, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Call field \"args\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			args = kafNew_exprSeq(len, _astMem);
//			if (args == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Call'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Call field \"args\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(args, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->keywords, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Call field \"keywords\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			keywords = kafNew_keywordSeq(len, _astMem);
//			if (keywords == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				KeywordTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Call'")) {
//					goto failed;
//				}
//				res = obj2ast_keyword(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Call field \"keywords\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(keywords, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_call(func, args, keywords, lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->FormattedValue_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy value{};
//		KafIntT conversion{};
//		ExprTy format_spec{};
//
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من FormattedValue");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'FormattedValue'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->conversion, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"conversion\" مفقود من FormattedValue");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'FormattedValue'")) {
//				goto failed;
//			}
//			res = obj2ast_int(state, tmp, &conversion, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->format_spec, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			format_spec = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'FormattedValue'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &format_spec, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_formattedValue(value, conversion, format_spec, lineno,
//			colOffset, endLineno, endColOffset,
//			_astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->JoinedStr_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLExprSeq* values;
//
//		if (kafObject_getOptionalAttr(obj, state->values, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "JoinedStr field \"values\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			values = kafNew_exprSeq(len, _astMem);
//			if (values == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'JoinedStr'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "JoinedStr field \"values\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(values, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_joinedStr(values, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Constant_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		Constant value{};
//		String kind{};
//
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من Constant");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Constant'")) {
//				goto failed;
//			}
//			res = obj2ast_constant(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->kind, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			kind = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Constant'")) {
//				goto failed;
//			}
//			res = obj2ast_string(state, tmp, &kind, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_constant(value, kind, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Attribute_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy value{};
//		Identifier attr{};
//		ExprContext_ ctx{};
//
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من Attribute");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Attribute'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->attr, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"attr\" مفقود من Attribute");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Attribute'")) {
//				goto failed;
//			}
//			res = obj2ast_identifier(state, tmp, &attr, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->ctx, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"ctx\" مفقود من Attribute");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Attribute'")) {
//				goto failed;
//			}
//			res = obj2ast_exprContext(state, tmp, &ctx, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_attribute(value, attr, ctx, lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Subscript_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy value{};
//		ExprTy slice{};
//		ExprContext_ ctx{};
//
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من Subscript");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Subscript'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->slice, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"slice\" مفقود من Subscript");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Subscript'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &slice, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->ctx, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"ctx\" مفقود من Subscript");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Subscript'")) {
//				goto failed;
//			}
//			res = obj2ast_exprContext(state, tmp, &ctx, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_subScript(value, slice, ctx, lineno, colOffset,
//			endLineno, endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Starred_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy value{};
//		ExprContext_ ctx{};
//
//		if (kafObject_getOptionalAttr(obj, state->value, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"value\" مفقود من Starred");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Starred'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &value, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->ctx, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"ctx\" مفقود من Starred");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Starred'")) {
//				goto failed;
//			}
//			res = obj2ast_exprContext(state, tmp, &ctx, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_star(value, ctx, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Name_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		Identifier id{};
//		ExprContext_ ctx{};
//
//		if (kafObject_getOptionalAttr(obj, state->id, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"id\" مفقود من Name");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Name'")) {
//				goto failed;
//			}
//			res = obj2ast_identifier(state, tmp, &id, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->ctx, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"ctx\" مفقود من Name");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Name'")) {
//				goto failed;
//			}
//			res = obj2ast_exprContext(state, tmp, &ctx, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_name(id, ctx, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->List_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLExprSeq* elts{};
//		ExprContext_ ctx{};
//
//		if (kafObject_getOptionalAttr(obj, state->elts, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "List field \"elts\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			elts = kafNew_exprSeq(len, _astMem);
//			if (elts == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'List'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "List field \"elts\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(elts, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->ctx, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"ctx\" مفقود من List");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'List'")) {
//				goto failed;
//			}
//			res = obj2ast_exprContext(state, tmp, &ctx, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_list(elts, ctx, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Tuple_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ASDLExprSeq* elts{};
//		ExprContext_ ctx{};
//
//		if (kafObject_getOptionalAttr(obj, state->elts, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			tmp = kafList_new(0);
//			if (tmp == nullptr) {
//				return -1;
//			}
//		}
//		{
//			KafIntT res{};
//			KafSizeT len{};
//			KafSizeT i{};
//			if (!KAFLIST_CHECK(tmp)) {
//				kafErr_format(_kafExcTypeError_, "Tuple field \"elts\" يجب أن يكون مصفوفة, وليس %.200s", _kafType_name(KAF_TYPE(tmp)));
//				goto failed;
//			}
//			len = KAFLIST_GET_SIZE(tmp);
//			elts = kafNew_exprSeq(len, _astMem);
//			if (elts == nullptr) goto failed;
//			for (i = 0; i < len; i++) {
//				ExprTy val;
//				KafObject* tmp2 = KAF_NEWREF(KAFLIST_GET_ITEM(tmp, i));
//				if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Tuple'")) {
//					goto failed;
//				}
//				res = obj2ast_expr(state, tmp2, &val, _astMem);
//				_kaf_leaveRecursiveCall();
//				KAF_DECREF(tmp2);
//				if (res != 0) goto failed;
//				if (len != KAFLIST_GET_SIZE(tmp)) {
//					kafErr_setString(_kafExcRuntimeError_, "Tuple field \"elts\" تغير الحجم أثناء التكرار");
//					goto failed;
//				}
//				ASDL_SEQ_SET(elts, i, val);
//			}
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->ctx, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr) {
//			kafErr_setString(_kafExcTypeError_, "مجال مطلوب \"ctx\" مفقود من Tuple");
//			return -1;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Tuple'")) {
//				goto failed;
//			}
//			res = obj2ast_exprContext(state, tmp, &ctx, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_tuple(elts, ctx, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//	tp = state->Slice_type;
//	isinstance = kafObject_isInstance(obj, tp);
//	if (isinstance == -1) {
//		return -1;
//	}
//	if (isinstance) {
//		ExprTy lower{};
//		ExprTy upper{};
//		ExprTy step{};
//
//		if (kafObject_getOptionalAttr(obj, state->lower, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			lower = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Slice'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &lower, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->upper, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			upper = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Slice'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &upper, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		if (kafObject_getOptionalAttr(obj, state->step, &tmp) < 0) {
//			return -1;
//		}
//		if (tmp == nullptr or tmp == KAF_NONE) {
//			KAF_CLEAR(tmp);
//			step = nullptr;
//		}
//		else {
//			KafIntT res{};
//			if (_kaf_enterRecursiveCall(" بينما يجتاز عقدة 'Slice'")) {
//				goto failed;
//			}
//			res = obj2ast_expr(state, tmp, &step, _astMem);
//			_kaf_leaveRecursiveCall();
//			if (res != 0) goto failed;
//			KAF_CLEAR(tmp);
//		}
//		*out = kafAST_slice(lower, upper, step, lineno, colOffset, endLineno,
//			endColOffset, _astMem);
//		if (*out == nullptr) goto failed;
//		return 0;
//	}
//
//	kafErr_format(_kafExcTypeError_, "expected some sort of expr, but got %R", obj);
//failed:
//	KAF_XDECREF(tmp);
//	return -1;
//}
















KafObject* kafAST_mod2obj(ModuleTy _t) { // 18130
	class ASTState* state = get_astState();
	if (state == nullptr) {
		return nullptr;
	}

	KafIntT startingRecursionDepth{};
	/* Be careful here to prevent overflow. */
	KafThread* tstate = _kafThread_get();
	if (!tstate) {
		return nullptr;
	}
	class Validator vstate {};
	vstate.recursionLimit = KAFCPP_RECURSION_LIMIT;
	KafIntT recursionDepth = KAFCPP_RECURSION_LIMIT - tstate->cppRecursionRemaining;
	startingRecursionDepth = recursionDepth;
	vstate.recursionDepth = startingRecursionDepth;

	KafObject* result = ast2obj_mod(state, &vstate, _t);

	/* Check that the recursion depth counting balanced correctly */
	if (result and vstate.recursionDepth != startingRecursionDepth) {
		kafErr_format(_kafExcSystemError_,
			"يوجد عدم تطابق عمق التكرار في منشئ AST (قبل=%d, بعد=%d)",
			startingRecursionDepth, vstate.recursionDepth);
		return nullptr;
	}
	return result;
}

/* mode is 0 for "exec", 1 for "eval" and 2 for "single" input */
//ModuleTy kafAST_obj2mod(KafObject* _ast, KafASTMem* _astMem, KafIntT _mode) { // 18160
//	const char* const req_name[] = { "Module", "Expression", "Interactive" };
//	KafIntT isinstance{};
//
//	//if (kafSys_audit("ترجم", "OO", _ast, KAF_NONE) < 0) {
//	//	return nullptr;
//	//}
//
//	ASTState* state = get_astState();
//	if (state == nullptr) {
//		return nullptr;
//	}
//
//	KafObject* reqType[3];
//	reqType[0] = state->Module_type;
//	reqType[1] = state->Expression_type;
//	reqType[2] = state->Interactive_type;
//
//	isinstance = kafObject_isInstance(_ast, reqType[_mode]);
//	if (isinstance == -1)
//		return nullptr;
//	if (!isinstance) {
//		kafErr_format(_kafExcTypeError_, "المتوقع عقدة %s, ولكن النوع هو %.400s",
//			req_name[_mode], _kafType_name(KAF_TYPE(_ast)));
//		return nullptr;
//	}
//
//	ModuleTy res = nullptr;
//	if (obj2ast_mod(state, _ast, &res, _astMem) != 0)
//		return nullptr;
//	else
//		return res;
//}


KafIntT kafAST_check(KafObject* _obj) { // 18197
	ASTState* state = get_astState();
	if (state == nullptr) {
		return -1;
	}
	return kafObject_isInstance(_obj, state->astType);
}
