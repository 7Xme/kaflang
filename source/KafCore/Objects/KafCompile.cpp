#include "kaf.h"

#include "KafCore_AST.h"
#include "KafCore_Compile.h"
#include "KafCore_FlowGraph.h"
#include "KafCore_State.h"
#include "KafCore_SetObject.h"
#include "KafCore_Errors.h"

#include "Code.h"

















#undef SUCCESS
#undef ERROR
#define SUCCESS 0
#define ERROR -1

#define RETURN_IF_ERROR(_x)     \
    do {                        \
		if ((_x) == -1) {       \
			return ERROR;       \
		}                       \
	} while (0)

typedef KafSourceLocation Location;
typedef KafJumpTargetLabel JumpTargetLabel;
typedef KafInstructionSequence InstrSequence;
typedef KafCFGBuilder CFGBuilder;
typedef KafCompileFBlockInfo FBlockInfo;
typedef KafCompileFBlockType FBlockType;




class CompilerUnit {
public:
	KafSTEntryObject* ste{};

	KafIntT scopeType{};

	KafObject* private_{};            /* for private name mangling */
	KafObject* staticAttributes{};  /* for class: attributes accessed via self.X */
	KafObject* deferredAnnotations{}; /* AnnAssign nodes deferred to the end of compilation */

	InstrSequence* instrSequence{}; /* codegen output */

	KafIntT nfBlocks{};
	KafIntT inInlinedComp{};

	FBlockInfo fBlock[MAXBLOCKS]{};

	KafCompileCodeUnitMetadata metadata{};
};












class KafCompiler {
public:
	KafObject* filename{};
	KafSymTable* st{};
	KafFutureFeatures future{};
	KafCompilerFlags flags{};

	KafIntT optimize{};
	KafIntT interactive{};
	KafObject* constCache{};
	CompilerUnit* u_{};
	KafObject* stack{};

	bool saveNestedSeqs{};
};



static KafIntT compiler_setup(KafCompiler* _c, ModuleTy _mod, KafObject* _filename,
	KafCompilerFlags* _flags, KafIntT _optimize, KafASTMem* _astMem) { // 6445
	KafCompilerFlags localFlags = KAFCOMPILERFLAGS_INIT;

	_c->constCache = kafDict_new();
	if (!_c->constCache) {
		return ERROR;
	}

	_c->stack = kafList_new(0);
	if (!_c->stack) {
		return ERROR;
	}

	_c->filename = KAF_NEWREF(_filename);
	if (!kafFuture_fromAST(_mod, _filename, &_c->future)) {
		return ERROR;
	}
	if (!_flags) {
		_flags = &localFlags;
	}
	KafIntT merged = _c->future.features | _flags->flags;
	_c->future.features = merged;
	_flags->flags = merged;
	_c->flags = *_flags;
	_c->optimize = (_optimize == -1) ? _kaf_getConfig()->optimizationLevel : _optimize;
	_c->saveNestedSeqs = false;

	if (!kafAST_optimize(_mod, _astMem, _c->optimize, merged)) {
		return ERROR;
	}
	_c->st = kafSymtable_build(_mod, _filename, &_c->future);
	if (_c->st == nullptr) {
		if (!kafErr_occurred()) {
			kafErr_setString(_kafExcSystemError_, "لا يوجد جدول اسماء");
		}
		return ERROR;
	}
	return SUCCESS;
}



static void compiler_free(KafCompiler* _c) {
	if (_c->st) {
		kafSymtable_free(_c->st);
	}
	KAF_XDECREF(_c->filename);
	KAF_XDECREF(_c->constCache);
	KAF_XDECREF(_c->stack);
	kafMem_dataFree(_c);
}



static KafCompiler* new_compiler(ModuleTy _mod, KafObject* _filename,
	KafCompilerFlags* _pflags, KafIntT _optimize, KafASTMem* _astMem) {
	KafCompiler* compiler = (KafCompiler*)kafMem_dataAlloc(sizeof(KafCompiler));
	if (compiler == nullptr) {
		return nullptr;
	}
	if (compiler_setup(compiler, _mod, _filename, _pflags, _optimize, _astMem) < 0) {
		compiler_free(compiler);
		return nullptr;
	}
	return compiler;
}



static void compiler_unitFree(CompilerUnit* _u) {
	KAF_CLEAR(_u->instrSequence);
	KAF_CLEAR(_u->ste);
	KAF_CLEAR(_u->metadata.name);
	KAF_CLEAR(_u->metadata.qualname);
	KAF_CLEAR(_u->metadata.consts);
	KAF_CLEAR(_u->metadata.names);
	KAF_CLEAR(_u->metadata.varnames);
	KAF_CLEAR(_u->metadata.freevars);
	KAF_CLEAR(_u->metadata.cellvars);
	KAF_CLEAR(_u->metadata.fasthidden);
	KAF_CLEAR(_u->private_);
	KAF_CLEAR(_u->staticAttributes);
	KAF_CLEAR(_u->deferredAnnotations);
	kafMem_dataFree(_u);
}



#define CAPSULE_NAME "KafCompile.cpp KafCompiler unit"

KafIntT _kafCompiler_maybeAddStaticAttributeToClass(KafCompiler* _c, ExprTy _e) { // 6572
	ExprTy attr_value = _e->V.attribute.val;
	if (attr_value->type != ExprK_::NameK or
		_e->V.attribute.ctx != ExprContext_::Store or
		!kafUStr_equalToUTF8(attr_value->V.name.name, "هذا")) {
		return SUCCESS;
	}
	KafSizeT stackSize = KAFLIST_GET_SIZE(_c->stack);
	for (KafSizeT i = stackSize - 1; i >= 0; i--) {
		KafObject* capsule = KAFLIST_GET_ITEM(_c->stack, i);
		CompilerUnit* u = (CompilerUnit*)kafCapsule_getPointer(
			capsule, CAPSULE_NAME);
		if (u->scopeType == ScopeType_::Compiler_Scope_Class) {
			RETURN_IF_ERROR(kafSet_add(u->staticAttributes, _e->V.attribute.attr));
			break;
		}
	}
	return SUCCESS;
}






static KafIntT compiler_setQualname(KafCompiler* _c) {
	KafSizeT stackSize{};
	CompilerUnit* u = _c->u_;
	KafObject* name{}, * base{};

	base = nullptr;
	stackSize = KAFLIST_GET_SIZE(_c->stack);
	if (stackSize > 1) {
		KafIntT scope, forceGlobal = 0;
		CompilerUnit* parent{};
		KafObject* mangled{}, * capsule{};

		capsule = KAFLIST_GET_ITEM(_c->stack, stackSize - 1);
		parent = (CompilerUnit*)kafCapsule_getPointer(capsule, CAPSULE_NAME);
		if (parent->scopeType == ScopeType_::Compiler_Scope_Annotations) {
			if (stackSize == 2) {
				u->metadata.qualname = KAF_NEWREF(u->metadata.name);
				return SUCCESS;
			}
			capsule = KAFLIST_GET_ITEM(_c->stack, stackSize - 2);
			parent = (CompilerUnit*)kafCapsule_getPointer(capsule, CAPSULE_NAME);
		}

		if (u->scopeType == ScopeType_::Compiler_Scope_Function
			or u->scopeType == ScopeType_::Compiler_Scope_Async_Function
			or u->scopeType == ScopeType_::Compiler_Scope_Class) {
			mangled = kaf_mangle(parent->private_, u->metadata.name);
			if (!mangled) {
				return ERROR;
			}

			scope = kafST_getScope(parent->ste, mangled);
			KAF_DECREF(mangled);
			RETURN_IF_ERROR(scope);
			if (scope == GLOBAL_EXPLICIT) forceGlobal = 1;
		}

		if (!forceGlobal) {
			if (parent->scopeType == ScopeType_::Compiler_Scope_Function
				or parent->scopeType == ScopeType_::Compiler_Scope_Async_Function
				or parent->scopeType == ScopeType_::Compiler_Scope_Lambda) {
				base = kafUStr_concat(parent->metadata.qualname,
					&KAF_STR(DotLocals));
				if (base == nullptr) {
					return ERROR;
				}
			}
			else {
				base = KAF_NEWREF(parent->metadata.qualname);
			}
		}
	}

	if (base != nullptr) {
		name = kafUStr_concat(base, KAF_LATIN1_CHR('.'));
		KAF_DECREF(base);
		if (name == nullptr) {
			return ERROR;
		}
		kafUStr_append(&name, u->metadata.name);
		if (name == nullptr) {
			return ERROR;
		}
	}
	else {
		name = KAF_NEWREF(u->metadata.name);
	}
	u->metadata.qualname = name;

	return SUCCESS;
}

















static KafObject* const_cacheInsert(KafObject* _constCache,
	KafObject* _o, bool _recursive) {
	if (_o == KAF_NONE or _o == KAF_ELLIPSIS) {
		return _o;
	}

	KafObject* key_ = _kafCode_constantKey(_o);
	if (key_ == nullptr) {
		return nullptr;
	}

	KafObject* t_{};
	KafIntT res = kafDict_setDefaultRef(_constCache, key_, key_, &t_);
	if (res != 0) {
		KAF_DECREF(key_);
		return t_;
	}
	KAF_DECREF(t_);

	if (!_recursive) {
		return key_;
	}

	if (KAFTUPLE_CHECKEXACT(_o)) {
		KafSizeT len_ = KAFTUPLE_GET_SIZE(_o);
		for (KafSizeT i = 0; i < len_; i++) {
			KafObject* item = KAFTUPLE_GET_ITEM(_o, i);
			KafObject* u_ = const_cacheInsert(_constCache, item, _recursive);
			if (u_ == nullptr) {
				KAF_DECREF(key_);
				return nullptr;
			}

			KafObject* v_{};
			if (KAFTUPLE_CHECKEXACT(u_)) {
				v_ = KAFTUPLE_GET_ITEM(u_, 1);
			}
			else {
				v_ = u_;
			}
			if (v_ != item) {
				KAFTUPLE_SET_ITEM(_o, i, KAF_NEWREF(v_));
				KAF_DECREF(item);
			}

			KAF_DECREF(u_);
		}
	}
	else if (KAFFROZENSET_CHECKEXACT(_o)) {

		KafSizeT len_ = KAFSET_GET_SIZE(_o);
		if (len_ == 0) {
			return key_;
		}
		KafObject* tuple = kafTuple_new(len_);
		if (tuple == nullptr) {
			KAF_DECREF(key_);
			return nullptr;
		}
		KafSizeT i_ = 0, pos_ = 0;
		KafObject* item{};
		KafHashT hash{};
		while (_kafSet_nextEntry(_o, &pos_, &item, &hash)) {
			KafObject* k_ = const_cacheInsert(_constCache, item, _recursive);
			if (k_ == nullptr) {
				KAF_DECREF(tuple);
				KAF_DECREF(key_);
				return nullptr;
			}
			KafObject* u_{};
			if (KAFTUPLE_CHECKEXACT(k_)) {
				u_ = KAF_NEWREF(KAFTUPLE_GET_ITEM(k_, 1));
				KAF_DECREF(k_);
			}
			else {
				u_ = k_;
			}
			KAFTUPLE_SET_ITEM(tuple, i_, u_);  // Steals reference of u.
			i_++;
		}
		KafObject* new_ = kafFrozenSet_new(tuple);
		KAF_DECREF(tuple);
		if (new_ == nullptr) {
			KAF_DECREF(key_);
			return nullptr;
		}
		KAF_DECREF(_o);
		KAFTUPLE_SET_ITEM(key_, 1, new_);
	}

	return key_;
}




















static KafObject* merge_constsRecursive(KafObject* _constCache, KafObject* _o) {
	return const_cacheInsert(_constCache, _o, true);
}



KafSizeT _kafCompiler_dictAddObj(KafObject* _dict, KafObject* _o) {
	KafObject* v{};
	KafSizeT arg{};

	if (kafDict_getItemRef(_dict, _o, &v) < 0) {
		return ERROR;
	}
	if (!v) {
		arg = KAFDICT_GET_SIZE(_dict);
		v = kafLong_fromSizeT(arg);
		if (!v) {
			return ERROR;
		}
		if (kafDict_setItem(_dict, _o, v) < 0) {
			KAF_DECREF(v);
			return ERROR;
		}
	}
	else {
		arg = kafLong_asLong(v);
	}
	KAF_DECREF(v);
	return arg;
}


KafSizeT _kafCompiler_addConst(KafCompiler* _c, KafObject* _o) {
	KafObject* key = merge_constsRecursive(_c->constCache, _o);
	if (key == nullptr) {
		return ERROR;
	}

	KafSizeT arg = _kafCompiler_dictAddObj(_c->u_->metadata.consts, key);
	KAF_DECREF(key);
	return arg;
}



static KafObject* list2dict(KafObject* _list) {
	KafSizeT i{}, n{};
	KafObject* v{}, * k{};
	KafObject* dict = kafDict_new();
	if (!dict) return nullptr;

	n = kafList_size(_list);
	for (i = 0; i < n; i++) {
		v = kafLong_fromSizeT(i);
		if (!v) {
			KAF_DECREF(dict);
			return nullptr;
		}
		k = KAFLIST_GET_ITEM(_list, i);
		if (kafDict_setItem(dict, k, v) < 0) {
			KAF_DECREF(v);
			KAF_DECREF(dict);
			return nullptr;
		}
		KAF_DECREF(v);
	}
	return dict;
}











static KafObject* dict_byType(KafObject* _src, KafIntT _scopeType,
	KafIntT _flag, KafSizeT _offset) {
	KafSizeT i = _offset, numKeys, keyI;
	KafObject* k, * v, * dest = kafDict_new();
	KafObject* sortedKeys;

	if (dest == nullptr) return nullptr;

	sortedKeys = kafDict_keys(_src);
	if (sortedKeys == nullptr) {
		KAF_DECREF(dest);
		return nullptr;
	}
	if (kafList_sort(sortedKeys) != 0) {
		KAF_DECREF(sortedKeys);
		KAF_DECREF(dest);
		return nullptr;
	}
	numKeys = KAFLIST_GET_SIZE(sortedKeys);

	for (keyI = 0; keyI < numKeys; keyI++) {
		k = KAFLIST_GET_ITEM(sortedKeys, keyI);
		v = kafDict_getItemWithError(_src, k);
		if (!v) {
			if (!kafErr_occurred()) {
				kafErr_setObject(_kafExcKeyError_, k);
			}
			KAF_DECREF(sortedKeys);
			KAF_DECREF(dest);
			return nullptr;
		}
		long vi = kafLong_asLong(v);
		if (vi == -1 and kafErr_occurred()) {
			KAF_DECREF(sortedKeys);
			KAF_DECREF(dest);
			return nullptr;
		}
		if (SYMBOL_TO_SCOPE(vi) == _scopeType or vi & _flag) {
			KafObject* item = kafLong_fromSizeT(i);
			if (item == nullptr) {
				KAF_DECREF(sortedKeys);
				KAF_DECREF(dest);
				return nullptr;
			}
			i++;
			if (kafDict_setItem(dest, k, item) < 0) {
				KAF_DECREF(sortedKeys);
				KAF_DECREF(item);
				KAF_DECREF(dest);
				return nullptr;
			}
			KAF_DECREF(item);
		}
	}
	KAF_DECREF(sortedKeys);
	return dest;
}









KafIntT _kafCompiler_enterScope(KafCompiler* _c, Identifier _name,
	KafIntT _scopeType, void* _key, KafIntT _lineno,
	KafObject* _private, KafCompileCodeUnitMetadata* _umd) { // 6797

	CompilerUnit* u{};

	u = (CompilerUnit*)kafMem_dataAlloc(sizeof(CompilerUnit));
	if (!u) {
		//kafErr_noMemory();
		return ERROR;
	}
	u->scopeType = _scopeType;
	if (_umd != nullptr) {
		u->metadata = *_umd;
	}
	else {
		u->metadata.argCount = 0;
		u->metadata.posOnlyArgCount = 0;
		u->metadata.kwOnlyArgCount = 0;
	}
	u->ste = _kafSymtable_lookup(_c->st, _key);
	if (!u->ste) {
		compiler_unitFree(u);
		return ERROR;
	}
	u->metadata.name = KAF_NEWREF(_name);
	u->metadata.varnames = list2dict(u->ste->varNames);
	if (!u->metadata.varnames) {
		compiler_unitFree(u);
		return ERROR;
	}
	u->metadata.cellvars = dict_byType(u->ste->symbols, CELL, DEF_COMP_CELL, 0);
	if (!u->metadata.cellvars) {
		compiler_unitFree(u);
		return ERROR;
	}
	if (u->ste->needsClassClosure) {
		KafSizeT res{};
		res = _kafCompiler_dictAddObj(u->metadata.cellvars, &KAF_ID(__class__));
		if (res < 0) {
			compiler_unitFree(u);
			return ERROR;
		}
	}
	if (u->ste->needsClassDict) {
		KafSizeT res{};
		res = _kafCompiler_dictAddObj(u->metadata.cellvars, &KAF_ID(__classDict__));
		if (res < 0) {
			compiler_unitFree(u);
			return ERROR;
		}
	}

	u->metadata.freevars = dict_byType(u->ste->symbols, FREE, DEF_FREE_CLASS,
		KAFDICT_GET_SIZE(u->metadata.cellvars));
	if (!u->metadata.freevars) {
		compiler_unitFree(u);
		return ERROR;
	}

	u->metadata.fasthidden = kafDict_new();
	if (!u->metadata.fasthidden) {
		compiler_unitFree(u);
		return ERROR;
	}

	u->nfBlocks = 0;
	u->inInlinedComp = 0;
	u->metadata.firstLineno = _lineno;
	u->metadata.consts = kafDict_new();
	if (!u->metadata.consts) {
		compiler_unitFree(u);
		return ERROR;
	}
	u->metadata.names = kafDict_new();
	if (!u->metadata.names) {
		compiler_unitFree(u);
		return ERROR;
	}

	u->deferredAnnotations = nullptr;
	if (_scopeType == ScopeType_::Compiler_Scope_Class) {
		u->staticAttributes = kafSet_new(0);
		if (!u->staticAttributes) {
			compiler_unitFree(u);
			return ERROR;
		}
	}
	else {
		u->staticAttributes = nullptr;
	}

	u->instrSequence = (InstrSequence*)_kafInstructionSequence_new();
	if (!u->instrSequence) {
		compiler_unitFree(u);
		return ERROR;
	}

	/* Push the old compiler_unit on the stack. */
	if (_c->u_) {
		KafObject* capsule = kafCapsule_new(_c->u_, CAPSULE_NAME, nullptr);
		if (!capsule or kafList_append(_c->stack, capsule) < 0) {
			KAF_XDECREF(capsule);
			compiler_unitFree(u);
			return ERROR;
		}
		KAF_DECREF(capsule);
		if (_private == nullptr) {
			_private = _c->u_->private_;
		}
	}

	u->private_ = KAF_XNEWREF(_private);

	_c->u_ = u;

	if (_scopeType != ScopeType_::Compiler_Scope_Module) {
		RETURN_IF_ERROR(compiler_setQualname(_c));
	}

	return SUCCESS;
}



void _kafCompiler_exitScope(KafCompiler* _c) { // 6931
	KafObject* exc = kafErr_getRaisedException();

	InstrSequence* nestedSeq = nullptr;
	if (_c->saveNestedSeqs) {
		nestedSeq = _c->u_->instrSequence;
		KAF_INCREF(nestedSeq);
	}
	compiler_unitFree(_c->u_);
	KafSizeT n = KAFLIST_GET_SIZE(_c->stack) - 1;
	if (n >= 0) {
		KafObject* capsule = KAFLIST_GET_ITEM(_c->stack, n);
		_c->u_ = (CompilerUnit*)kafCapsule_getPointer(capsule, CAPSULE_NAME);
		if (kafSequence_delItem(_c->stack, n) < 0) {
			//kafErr_formatUnraisable("Exception ignored on removing "
			//	"the last compiler stack item");
		}
		if (nestedSeq != nullptr) {
			if (_kafInstructionSequence_addNested(_c->u_->instrSequence, nestedSeq) < 0) {
				//kafErr_formatUnraisable("Exception ignored on appending "
				//	"nested instruction sequence");
			}
		}
	}
	else {
		_c->u_ = nullptr;
	}
	KAF_XDECREF(nestedSeq);

	kafErr_setRaisedException(exc);
}








/*
 * Frame block handling functions
 */
KafIntT _kafCompiler_pushFBlock(KafCompiler* _c, Location _loc,
	FBlockType _t, JumpTargetLabel _blockLabel,
	JumpTargetLabel _exit, void* _datum) {
	FBlockInfo* f{};
	if (_c->u_->nfBlocks >= MAXBLOCKS) {
		//return _kafCompiler_error(_c, _loc, "too many statically nested blocks");
	}
	f = &_c->u_->fBlock[_c->u_->nfBlocks++];
	f->type = _t;
	f->block = _blockLabel;
	f->loc = _loc;
	f->exit = _exit;
	f->datum = _datum;
	return SUCCESS;
}



void _kafCompiler_popFBlock(KafCompiler* _c,
	FBlockType _t, JumpTargetLabel _blockLabel) {
	CompilerUnit* u = _c->u_;
	u->nfBlocks--;
}





FBlockInfo* _kafCompiler_topFBlock(KafCompiler* _c) {
	if (_c->u_->nfBlocks == 0) {
		return nullptr;
	}
	return &_c->u_->fBlock[_c->u_->nfBlocks - 1];
}









static Location start_location(ASDLStmtSeq* _stmts) {
	if (ASDL_SEQ_LEN(_stmts) > 0) {
		StmtTy st = (StmtTy)ASDL_SEQ_GET(_stmts, 0);
		return SRC_LOCATION_FROM_AST(st);
	}
	return KafSourceLocation({ 1, 1, 0, 0 });
}








static KafIntT compiler_codegen(KafCompiler* _c, ModuleTy _mod) {
	RETURN_IF_ERROR(_kafCodegen_enterAnonymousScope(_c, _mod));
	switch (_mod->type) {
	case ModK_::ModuleK: {
		ASDLStmtSeq* stmts = _mod->V.module.body;
		RETURN_IF_ERROR(_kafCodegen_body(_c, start_location(stmts), stmts, false));
		break;
	}
	case ModK_::InteractiveK: {
		_c->interactive = 1;
		ASDLStmtSeq* stmts = _mod->V.interactive.body;
		RETURN_IF_ERROR(_kafCodegen_body(_c, start_location(stmts), stmts, true));
		break;
	}
	case ModK_::ExpressionK: {
		RETURN_IF_ERROR(_kafCodegen_expression(_c, _mod->V.expression.body));
		break;
	}
	default: {
		kafErr_format(_kafExcSystemError_,
			"نوع الوحدة %d غير صحيح",
			_mod->type);
		return ERROR;
	}
	}
	return SUCCESS;
}



static KafCodeObject* compiler_mod(KafCompiler* _c, ModuleTy _mod) {
	KafCodeObject* co = nullptr;
	KafIntT addNone = _mod->type != ModK_::ExpressionK;
	if (compiler_codegen(_c, _mod) < 0) {
		goto finally;
	}
	co = _kafCompiler_optimizeAndAssemble(_c, addNone);
	finally:
	_kafCompiler_exitScope(_c);
	return co;
}



KafIntT _kafCompiler_getRefType(KafCompiler* _c, KafObject* _name) {
	if (_c->u_->scopeType == ScopeType_::Compiler_Scope_Class and
		(_kafUStr_equalToASCIIString(_name, "__class__") or
			_kafUStr_equalToASCIIString(_name, "__classDict__"))) {
		return CELL;
	}
	KafSTEntryObject* ste = _c->u_->ste;
	KafIntT scope = kafST_getScope(ste, _name);
	if (scope == 0) {
		kafErr_format(_kafExcSystemError_,
			"kafST_getScope(الاسم=%R) فشل: "
			"نطاق غير معروف في الوحدة %S (%R); "
			"الاسماء: %R; الاسماء-المحلية: %R; "
			"الاسماء-العامة: %R",
			_name, _c->u_->metadata.name, ste->id,
			ste->symbols, _c->u_->metadata.varnames,
			_c->u_->metadata.names);
		return ERROR;
	}
	return scope;
}




static KafIntT dict_lookupArg(KafObject* _dict, KafObject* _name) {
	KafObject* v = kafDict_getItemWithError(_dict, _name);
	if (v == nullptr) {
		return ERROR;
	}
	return kafLong_asLong(v);
}

KafIntT _kafCompiler_lookupCellVar(KafCompiler* _c, KafObject* _name) {
	return dict_lookupArg(_c->u_->metadata.cellvars, _name);
}






KafIntT _kafCompiler_lookupArg(KafCompiler* _c,
	KafCodeObject* _co, KafObject* _name) {
	KafIntT reftype = _kafCompiler_getRefType(_c, _name);
	if (reftype == -1) {
		return ERROR;
	}
	KafIntT arg{};
	if (reftype == CELL) {
		arg = dict_lookupArg(_c->u_->metadata.cellvars, _name);
	}
	else {
		arg = dict_lookupArg(_c->u_->metadata.freevars, _name);
	}
	if (arg == -1 and !kafErr_occurred()) {
		//KafObject* freevars = _kafCode_getFreeVars(_co);
		//if (freevars == nullptr) {
		//	kafErr_clear();
		//}
		//kafErr_format(_kafExcSystemError_,
		//	"compiler_lookupArg(name=%R) with reftype=%d failed in %S; "
		//	"freevars of code %S: %R",
		//	_name, reftype, _c->u_->metadata.name, _co->name, freevars);
		//KAF_XDECREF(freevars);
		return ERROR;
	}
	return arg;
}












KafObject* _kafCompiler_staticAttributesTuple(KafCompiler* _c) {
	KafObject* staticAttributesUnsorted = kafSequence_list(_c->u_->staticAttributes);
	if (staticAttributesUnsorted == nullptr) {
		return nullptr;
	}
	if (kafList_sort(staticAttributesUnsorted) != 0) {
		KAF_DECREF(staticAttributesUnsorted);
		return nullptr;
	}
	KafObject* static_attributes = kafSequence_tuple(staticAttributesUnsorted);
	KAF_DECREF(staticAttributesUnsorted);
	return static_attributes;
}




KafIntT _kafCompiler_resolveNameOp(KafCompiler* _c, KafObject* _mangled,
	KafIntT _scope, KafCompilerOpType* _optype, KafSizeT* _arg) {
	KafObject* dict = _c->u_->metadata.names;
	*_optype = KafCompilerOpType::Compiler_Op_Name;

	switch (_scope) {
	case FREE:
		dict = _c->u_->metadata.freevars;
		*_optype = KafCompilerOpType::Compiler_Op_DeRef;
		break;
	case CELL:
		dict = _c->u_->metadata.cellvars;
		*_optype = KafCompilerOpType::Compiler_Op_DeRef;
		break;
	case LOCAL:
		if (kafST_isFunctionLike(_c->u_->ste)) {
			*_optype = KafCompilerOpType::Compiler_Op_Fast;
		}
		else {
			KafObject* item{};
			RETURN_IF_ERROR(kafDict_getItemRef(_c->u_->metadata.fasthidden, _mangled,
				&item));
			if (item == KAF_TRUE) {
				*_optype = KafCompilerOpType::Compiler_Op_Fast;
			}
			KAF_XDECREF(item);
		}
		break;
	case GLOBAL_IMPLICIT:
		if (kafST_isFunctionLike(_c->u_->ste)) {
			*_optype = KafCompilerOpType::Compiler_Op_Global;
		}
		break;
	case GLOBAL_EXPLICIT:
		*_optype = KafCompilerOpType::Compiler_Op_Global;
		break;
	default:
		/* scope can be 0 */
		break;
	}
	if (*_optype != KafCompilerOpType::Compiler_Op_Fast) {
		*_arg = _kafCompiler_dictAddObj(dict, _mangled);
		RETURN_IF_ERROR(*_arg);
	}
	return SUCCESS;
}




KafIntT _kafCompiler_tweakInlinedComprehensionScopes(KafCompiler* _c, Location _loc,
	KafSTEntryObject* _entry, KafCompilerInlinedComprehensionState* _state) {
	KafIntT in_class_block = (_c->u_->ste->type == BlockType_::Class_Block)
		and !_c->u_->inInlinedComp;
	_c->u_->inInlinedComp++;

	KafObject* k{}, * v{};
	KafSizeT pos = 0;
	while (kafDict_next(_entry->symbols, &pos, &k, &v)) {
		long symbol = kafLong_asLong(v);
		RETURN_IF_ERROR(symbol);
		long scope = SYMBOL_TO_SCOPE(symbol);

		long outsymbol = _kafST_getSymbol(_c->u_->ste, k);
		RETURN_IF_ERROR(outsymbol);
		long outsc = SYMBOL_TO_SCOPE(outsymbol);

		if ((scope != outsc && scope != FREE && !(scope == CELL && outsc == FREE))
			|| in_class_block) {
			if (_state->tempSymbols == nullptr) {
				_state->tempSymbols = kafDict_new();
				if (_state->tempSymbols == nullptr) {
					return ERROR;
				}
			}

			if (kafDict_setItem(_c->u_->ste->symbols, k, v) < 0) {
				return ERROR;
			}
			KafObject* outv = kafLong_fromLong(outsymbol);
			if (outv == nullptr) {
				return ERROR;
			}
			KafIntT res = kafDict_setItem(_state->tempSymbols, k, outv);
			KAF_DECREF(outv);
			RETURN_IF_ERROR(res);
		}
		if ((symbol & DEF_LOCAL and !(symbol & DEF_NONLOCAL)) or in_class_block) {
			if (!kafST_isFunctionLike(_c->u_->ste)) {
				KafObject* orig{};
				if (kafDict_getItemRef(_c->u_->metadata.fasthidden, k, &orig) < 0) {
					return ERROR;
				}
				if (orig != KAF_TRUE) {
					if (kafDict_setItem(_c->u_->metadata.fasthidden, k, KAF_TRUE) < 0) {
						return ERROR;
					}
					if (_state->fastHidden == nullptr) {
						_state->fastHidden = kafSet_new(nullptr);
						if (_state->fastHidden == nullptr) {
							return ERROR;
						}
					}
					if (kafSet_add(_state->fastHidden, k) < 0) {
						return ERROR;
					}
				}
			}
		}
	}
	return SUCCESS;
}


















KafIntT _kafCompiler_revertInlinedComprehensionScopes(KafCompiler* _c, Location _loc,
	KafCompilerInlinedComprehensionState* _state) {
	_c->u_->inInlinedComp--;
	if (_state->tempSymbols) {
		KafObject* k{}, * v{};
		KafSizeT pos = 0;
		while (kafDict_next(_state->tempSymbols, &pos, &k, &v)) {
			if (kafDict_setItem(_c->u_->ste->symbols, k, v)) {
				return ERROR;
			}
		}
		KAF_CLEAR(_state->tempSymbols);
	}
	if (_state->fastHidden) {
		while (kafSet_size(_state->fastHidden) > 0) {
			KafObject* k = kafSet_pop(_state->fastHidden);
			if (k == nullptr) {
				return ERROR;
			}
			if (kafDict_setItem(_c->u_->metadata.fasthidden, k, KAF_FALSE)) {
				KAF_DECREF(k);
				return ERROR;
			}
			KAF_DECREF(k);
		}
		KAF_CLEAR(_state->fastHidden);
	}
	return SUCCESS;
}































KafIntT _kafCompiler_error(KafCompiler* c, Location loc, const char* format, ...) {
	va_list vargs;
	va_start(vargs, format);
	KafObject* msg = kafUStr_fromFormatV(format, vargs);
	va_end(vargs);
	if (msg == nullptr) {
		return ERROR;
	}
	_kafErr_raiseSyntaxError(msg, c->filename, loc.lineNo, loc.colOffset + 1,
		loc.endLineNo, loc.endColOffset + 1);
	KAF_DECREF(msg);
	return ERROR;
}



























KafObject* _kafCompiler_maybeMangle(KafCompiler* _c, KafObject* _name) {
	return kaf_maybeMangle(_c->u_->private_, _c->u_->ste, _name);
}



InstrSequence* _kafCompiler_instrSequence(KafCompiler* _c) {
	return _c->u_->instrSequence;
}









KafSymTable* _kafCompiler_symTable(KafCompiler* _c) {
	return _c->st;
}



KafSTEntryObject* _kafCompiler_symTableEntry(KafCompiler* _c) {
	return _c->u_->ste;
}



KafIntT _kafCompiler_optimizationLevel(KafCompiler* _c) {
	return _c->optimize;
}












KafIntT _kafCompile_scopeType(KafCompiler* _c) {
	return _c->u_->scopeType;
}








KafIntT _kafCompiler_isInInlinedComp(KafCompiler* _c) {
	return _c->u_->inInlinedComp;
}



KafObject* _kafCompiler_qualname(KafCompiler* _c) {
	return _c->u_->metadata.qualname;
}




KafCompileCodeUnitMetadata* _kafCompiler_metadata(KafCompiler* _c) {
	return &_c->u_->metadata;
}













KafIntT _kafCompiler_constCacheMergeOne(KafObject* _constCache,
	KafObject** _obj) {

	KafObject* key = const_cacheInsert(_constCache, *_obj, false);
	if (key == nullptr) {
		return ERROR;
	}
	if (KAFTUPLE_CHECKEXACT(key)) {
		KafObject* item = KAFTUPLE_GET_ITEM(key, 1);
		KAF_SETREF(*_obj, KAF_NEWREF(item));
		KAF_DECREF(key);
	}
	else {
		KAF_SETREF(*_obj, key);
	}
	return SUCCESS;
}

static KafObject* constsDict_keysInorder(KafObject* _dict) {
	KafObject* consts{}, * k{}, * v{};
	KafSizeT i{}, pos = 0, size = KAFDICT_GET_SIZE(_dict);

	consts = kafList_new(size);
	if (consts == nullptr) return nullptr;
	while (kafDict_next(_dict, &pos, &k, &v)) {
		i = kafLong_asLong(v);
		if (KAFTUPLE_CHECKEXACT(k)) {
			k = KAFTUPLE_GET_ITEM(k, 1);
		}
		KAFLIST_SET_ITEM(consts, i, KAF_NEWREF(k));
	}
	return consts;
}










static KafIntT compute_codeFlags(KafCompiler* _c) {
	KafSTEntryObject* ste = _c->u_->ste;
	KafIntT flags = 0;
	if (kafST_isFunctionLike(ste)) {
		flags |= CO_NEWLOCALS | CO_OPTIMIZED;
		if (ste->nested)
			flags |= CO_NESTED;
		if (ste->generator and !ste->coroutine)
			flags |= CO_GENERATOR;
		if (ste->generator and ste->coroutine)
			flags |= CO_ASYNC_GENERATOR;
		if (ste->varArgs)
			flags |= CO_VARARGS;
		if (ste->varKeywords)
			flags |= CO_VARKEYWORDS;
		if (ste->hasDocstring)
			flags |= CO_HAS_DOCSTRING;
	}

	if (ste->coroutine and !ste->generator) {
		flags |= CO_COROUTINE;
	}

	flags |= (_c->flags.flags & KAFCF_MASK);

	return flags;
}




static KafCodeObject* optimizeAndAssemble_codeUnit(CompilerUnit* u, KafObject* const_cache,
	KafIntT _codeFlags, KafObject* filename) {
	CFGBuilder* g = nullptr;
	InstrSequence optimizedInstrs{};
	memset(&optimizedInstrs, 0, sizeof(InstrSequence)); //* review //* delete

	KafIntT nlocals{};
	KafIntT nparams{};

	KafIntT stackDepth{};
	KafIntT nLocalsPlus{};

	KafCodeObject* co = nullptr;
	KafObject* consts = constsDict_keysInorder(u->metadata.consts);
	if (consts == nullptr) {
		goto error;
	}
	g = kafCFG_fromInstructionSequence(u->instrSequence);
	if (g == nullptr) {
		goto error;
	}
	nlocals = (KafIntT)KAFDICT_GET_SIZE(u->metadata.varnames);
	nparams = (KafIntT)KAFLIST_GET_SIZE(u->ste->varNames);

	if (kafCFG_optimizeCodeUnit(g, consts, const_cache, nlocals,
		nparams, u->metadata.firstLineno) < 0) {
		goto error;
	}

	if (kafCFG_optimizedCFGToInstructionSequence(g, &u->metadata, _codeFlags,
		&stackDepth, &nLocalsPlus, &optimizedInstrs) < 0) {
		goto error;
	}

	/** Assembly **/
	co = kafAssemble_makeCodeObject(&u->metadata, const_cache, consts,
		stackDepth, &optimizedInstrs, nLocalsPlus, _codeFlags, filename);

error:
	KAF_XDECREF(consts);
	kafInstructionSequence_fini(&optimizedInstrs);
	kafCFGBuilder_free(g);
	return co;
}



KafCodeObject* _kafCompiler_optimizeAndAssemble(KafCompiler* _c, KafIntT _addNone) {
	CompilerUnit* u = _c->u_;
	KafObject* constCache = _c->constCache;
	KafObject* filename = _c->filename;

	KafIntT codeFlags = compute_codeFlags(_c);
	if (codeFlags < 0) {
		return nullptr;
	}

	if (_kafCodegen_addReturnAtEnd(_c, _addNone) < 0) {
		return nullptr;
	}

	return optimizeAndAssemble_codeUnit(u, constCache, codeFlags, filename);
}



KafCodeObject* _kafAST_compile(ModuleTy _mod, KafObject* _filename,
	KafCompilerFlags* _pFlags, KafIntT _optimize, KafASTMem* _astMem) {

	KafCompiler* compiler = new_compiler(_mod, _filename, _pFlags, _optimize, _astMem);
	if (compiler == nullptr) {
		return nullptr;
	}

	KafCodeObject* co = compiler_mod(compiler, _mod);
	compiler_free(compiler);
	return co;
}




KafIntT _kafCompile_astOptimize(ModuleTy _mod, KafObject* _filename,
	KafCompilerFlags* _cf, KafIntT _optimize, KafASTMem* _astMem) {
	KafFutureFeatures future{};
	if (!kafFuture_fromAST(_mod, _filename, &future)) {
		return -1;
	}
	KafIntT flags = future.features | _cf->flags;
	if (_optimize == -1) {
		_optimize = _kaf_getConfig()->optimizationLevel;
	}
	if (!kafAST_optimize(_mod, _astMem, _optimize, flags)) {
		return -1;
	}
	return 0;
}
