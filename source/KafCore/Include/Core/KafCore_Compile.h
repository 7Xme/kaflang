#pragma once

#include "KafCore_AST.h"
#include "KafCore_SymTable.h"
#include "KafCore_InstructionSequence.h"
#include "KafCore_Memory.h"












KAFAPI_FUNC(KafCodeObject*) _kafAST_compile(Module*, KafObject*,
	KafCompilerFlags*, KafIntT, KafASTMem*);






extern KafIntT kafAST_optimize(Module*, KafASTMem*, KafIntT, KafIntT);

extern KafIntT _kafCompile_astOptimize(ModuleTy, KafObject*,
	KafCompilerFlags*, KafIntT, KafASTMem*);












class KafCompileCodeUnitMetadata {
public:
	KafObject* name{};
	KafObject* qualname{};

	KafObject* consts{};
	KafObject* names{};
	KafObject* varnames{};
	KafObject* cellvars{};
	KafObject* freevars{};
	KafObject* fasthidden{};

	KafSizeT argCount{};
	KafSizeT posOnlyArgCount{};
	KafSizeT kwOnlyArgCount{};

	KafIntT firstLineno;
};






class KafCompiler;

enum KafCompilerOpType {
	Compiler_Op_Fast,
	Compiler_Op_Global,
	Compiler_Op_DeRef,
	Compiler_Op_Name,
};








enum KafCompileFBlockType {
	Compiler_FBlock_While_Loop,
	Compiler_FBlock_For_Loop,
	Compiler_FBlock_Try_Except,
	Compiler_FBlock_Finally_Try,
	Compiler_FBlock_Finally_End,
	Compiler_FBlock_With,
	Compiler_FBlock_Async_With,
	Compiler_FBlock_Handler_Cleanup,
	Compiler_FBlock_Pop_Value,
	Compiler_FBlock_Exception_Handler,
	Compiler_FBlock_Exception_Group_Handler,
	Compiler_FBlock_Async_Comprehension_Generator,
	Compiler_FBlock_Stop_Iteration,
};

class KafCompileFBlockInfo {
public:
	KafCompileFBlockType type{};
	KafJumpTargetLabel block{};
	KafSourceLocation loc{};
	KafJumpTargetLabel exit{};
	void* datum{};
};



KafIntT _kafCompiler_pushFBlock(KafCompiler*, Location,
	KafCompileFBlockType, KafJumpTargetLabel, KafJumpTargetLabel, void*);


void _kafCompiler_popFBlock(KafCompiler*, KafCompileFBlockType, KafJumpTargetLabel);

class KafCompileFBlockInfo* _kafCompiler_topFBlock(KafCompiler*);

KafIntT _kafCompiler_enterScope(KafCompiler*, Identifier, KafIntT,
	void*, KafIntT, KafObject*, KafCompileCodeUnitMetadata*);

void _kafCompiler_exitScope(KafCompiler*);
KafSizeT _kafCompiler_addConst(KafCompiler*, KafObject*);
KafInstructionSequence* _kafCompiler_instrSequence(KafCompiler*);



KafObject* _kafCompiler_maybeMangle(KafCompiler*, KafObject*);
KafIntT _kafCompiler_maybeAddStaticAttributeToClass(KafCompiler*, ExprTy);
KafIntT _kafCompiler_getRefType(KafCompiler*, KafObject*);
KafIntT _kafCompiler_lookupCellVar(KafCompiler*, KafObject*);
KafIntT _kafCompiler_resolveNameOp(KafCompiler*, KafObject*, KafIntT,
	KafCompilerOpType*, KafSizeT*);



KafIntT _kafCompile_scopeType(KafCompiler*);
KafIntT _kafCompiler_isInInlinedComp(KafCompiler*);

KafIntT _kafCompiler_optimizationLevel(KafCompiler*);
KafIntT _kafCompiler_lookupArg(KafCompiler*, KafCodeObject*, KafObject*);
KafObject* _kafCompiler_qualname(KafCompiler*);
KafCompileCodeUnitMetadata* _kafCompiler_metadata(KafCompiler*);
KafObject* _kafCompiler_staticAttributesTuple(KafCompiler*);

KafSymTable* _kafCompiler_symTable(KafCompiler*);
KafSTEntryObject* _kafCompiler_symTableEntry(KafCompiler*);

enum ScopeType_ {
	Compiler_Scope_Module,
	Compiler_Scope_Class,
	Compiler_Scope_Function,
	Compiler_Scope_Async_Function,
	Compiler_Scope_Lambda,
	Compiler_Scope_Comprehension,
	Compiler_Scope_Annotations,
};


class KafCompilerInlinedComprehensionState {
public:
	KafObject* pushedLocals{};
	KafObject* tempSymbols{};
	KafObject* fastHidden{};
	KafJumpTargetLabel cleanup{};
};
KafIntT _kafCompiler_tweakInlinedComprehensionScopes(KafCompiler*,
	KafSourceLocation, KafSTEntryObject*, KafCompilerInlinedComprehensionState*);

KafIntT _kafCompiler_revertInlinedComprehensionScopes(KafCompiler*,
	KafSourceLocation, KafCompilerInlinedComprehensionState*);


KafIntT _kafCodegen_addReturnAtEnd(KafCompiler*, KafIntT);
KafIntT _kafCodegen_enterAnonymousScope(KafCompiler*, ModuleTy);
KafIntT _kafCodegen_expression(KafCompiler*, ExprTy);
KafIntT _kafCodegen_body(KafCompiler*, KafSourceLocation, ASDLStmtSeq*, bool);



KafIntT _kafCompiler_ensureArrayLargeEnough(KafIntT,
	void**, KafIntT*, KafIntT, KafUSizeT);




KafIntT _kafCompiler_constCacheMergeOne(KafObject*, KafObject**);

KafCodeObject* _kafCompiler_optimizeAndAssemble(KafCompiler*, KafIntT);
KafSizeT _kafCompiler_dictAddObj(KafObject*, KafObject*);
KafIntT _kafCompiler_error(KafCompiler*, Location, const char*, ...);
