#pragma once




KAFAPI_DATA(KafTypeObject) _kafModuleType_; // 10

// 12
#define KAFMODULE_CHECK(_op) KAFOBJECT_TYPECHECK((_op), &_kafModuleType_)
#define KAFMODULE_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafModuleType_)

KAFAPI_FUNC(KafObject*) kafModule_newObject(KafObject*); // 16


KAFAPI_FUNC(KafObject*) kafModule_new(const char*); // 20

KAFAPI_FUNC(KafObject*) kafModule_getDict(KafObject*); // 23

KAFAPI_FUNC(KafObject*) kafModule_getNameObject(KafObject*); // 25

KAFAPI_FUNC(const char*) kafModule_getName(KafObject*); // 27

KAFAPI_FUNC(KafObject*) kafModule_getFilenameObject(KafObject*); // 29
KAFAPI_FUNC(KafModuleDef*) kafModule_getDef(KafObject*); // 30
KAFAPI_FUNC(void*) kafModule_getState(KafObject*); // 31

KAFAPI_FUNC(KafObject*) kafModuleDef_init(KafModuleDef*); // 35
KAFAPI_DATA(KafTypeObject) _kafModuleDefType_; // 36



class KafModuleDefBase { // 39
public:
	KAFOBJECT_HEAD;
	KafObject* (*init)(void);
	KafSizeT index;
	KafObject* copy;
};

// 60
#define KAFMODULEDEF_HEAD_INIT {	\
    KAFOBJECT_HEAD_INIT(nullptr),	\
    nullptr,						\
    0,								\
    nullptr,						\
  }


class KafModuleDefSlot { // 69
public:
	KafIntT slot{};
	void* value{};
};


// 74
#define KAF_MOD_CREATE 1
#define KAF_MOD_EXEC 2
#define KAF_MOD_MULTIPLE_INTERPRETERS 3
#define KAF_MOD_GIL 4

// 92
#define KAF_MOD_MULTIPLE_INTERPRETERS_NOT_SUPPORTED ((void *)0)
#define KAF_MOD_MULTIPLE_INTERPRETERS_SUPPORTED ((void *)1)
#define KAF_MOD_PER_INTERPRETER_GIL_SUPPORTED ((void *)2)

#define KAF_MOD_GIL_USED ((void *)0) // 99
#define KAF_MOD_GIL_NOT_USED ((void *)1)

KAFAPI_FUNC(KafIntT) kafUnstable_moduleSetGIL(KafObject*, void*); // 104

class KafModuleDef { // 107
public:
	KafModuleDefBase base{};
	const char* name{};
	const char* doc{};
	KafSizeT size{};
	KafMethodDef* methods{};
	KafModuleDefSlot* slots{};
	TraverseProc traverse{};
	Inquiry clear{};
	FreeFunc free{};
};
