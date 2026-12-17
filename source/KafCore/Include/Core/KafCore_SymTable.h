#pragma once


class Module; // 11

enum BlockType_ { // 13
	Function_Block,
	Class_Block,
	Module_Block,
	Annotation_Block,
	Type_Alias_Block,
	Type_Parameters_Block,
	Type_Variable_Block,
};

enum KafComprehensionType { // 38
	No_Comprehension = 0,
	List_Comprehension = 1,
	Dict_Comprehension = 2,
	Set_Comprehension = 3,
	Generator_Expression = 4
};


class KafSourceLocation { // 46
public:
	KafIntT lineNo{};
	KafIntT endLineNo{};
	KafIntT colOffset{};
	KafIntT endColOffset{};
};


// 53
#define SRC_LOCATION_FROM_AST(_n) KafSourceLocation({(_n)->lineNo, (_n)->endLineNo, (_n)->colOffset, (_n)->endColOffset })


static const KafSourceLocation _noLocation_ = { -1, -1, -1, -1 }; // 60

class KafFutureFeatures { // 63
public:
	KafIntT features{};
	KafSourceLocation location{};
};

class KafSTEntryObject; // 68

class KafSymTable { // 70
public:
	KafObject* fileName{};
	KafSTEntryObject* cur{}; 
	KafSTEntryObject* top{};
	KafObject* blocks{};
	KafObject* stack{};
	KafObject* global{};
	KafIntT nBlocks{};
	KafObject* private_{};
	KafFutureFeatures* future{};
	KafIntT recursionDepth{};
	KafIntT recursionLimit{};
};

class KafSTEntryObject { // 89
public:
	KAFOBJECT_HEAD;
	KafObject* id{};
	KafObject* symbols{};
	KafObject* name{};
	KafObject* varNames{};
	KafObject* children{};
	KafObject* directives{};
	KafObject* mangledNames{};

	BlockType_ type{};

	const char* scopeInfo{};

	KafIntT nested{};
	unsigned generator : 1;   
	unsigned coroutine : 1;  
	unsigned annotationsUsed : 1;  
	KafComprehensionType comprehension{};
	unsigned varArgs : 1;     
	unsigned varKeywords : 1;
	unsigned returnsValue : 1;
	unsigned needsClassClosure : 1;

	unsigned needsClassDict : 1; 
	unsigned compInlined : 1; 
	unsigned compIterTarget : 1; 
	unsigned canSeeClassScope : 1;
	unsigned hasDocstring : 1;

	KafIntT compIterExpr{};
	KafSourceLocation loc{};
	KafSTEntryObject* annotationBlock{};
	KafSymTable* table{};
};

extern KafTypeObject _kafSTEntryType_; // 132

extern long _kafST_getSymbol(KafSTEntryObject*, KafObject*); // 136
extern KafIntT kafST_getScope(KafSTEntryObject*, KafObject*); // 137
extern KafIntT kafST_isFunctionLike(KafSTEntryObject* ); // 138
extern KafSymTable* kafSymtable_build(Module*, KafObject*, KafFutureFeatures*); // 140

extern KafSTEntryObject* _kafSymtable_lookup(KafSymTable*, void*); // 144

extern void kafSymtable_free(KafSymTable*); // 147

extern KafObject* kaf_maybeMangle(KafObject*, KafSTEntryObject*, KafObject*); // 149
extern KafObject* kaf_mangle(KafObject*, KafObject*); // 150
// 154
#define DEF_GLOBAL 1            
#define DEF_LOCAL 2           
#define DEF_PARAM (2<<1)       
#define DEF_NONLOCAL (2<<2)      
#define USE (2<<3)              
#define DEF_FREE_CLASS (2<<5)  
#define DEF_IMPORT (2<<6)        
#define DEF_ANNOT (2<<7)        
#define DEF_COMP_ITER (2<<8)    
#define DEF_TYPE_PARAM (2<<9)    
#define DEF_COMP_CELL (2<<10)    

#define DEF_BOUND (DEF_LOCAL | DEF_PARAM | DEF_IMPORT)

#define SCOPE_OFFSET 12
#define SCOPE_MASK (DEF_GLOBAL | DEF_LOCAL | DEF_PARAM | DEF_NONLOCAL)
#define SYMBOL_TO_SCOPE(S) (((S) >> SCOPE_OFFSET) & SCOPE_MASK)

#define LOCAL 1
#define GLOBAL_EXPLICIT 2
#define GLOBAL_IMPLICIT 3
#define FREE 4
#define CELL 5
// 181




KafIntT kafFuture_fromAST(Module*, KafObject*, KafFutureFeatures*); // 189
