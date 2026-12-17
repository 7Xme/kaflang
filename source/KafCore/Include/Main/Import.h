#pragma once






KAFAPI_FUNC(KafObject*) kafImport_getModule(KafObject*); // 36


KAFAPI_FUNC(KafObject*) kafImport_addModuleRef(const char*); // 47

KAFAPI_FUNC(KafObject*) kafImport_importModule(const char*); // 51

KAFAPI_FUNC(KafObject*) kafImport_importModuleLevelObject(KafObject*, KafObject*,
	KafObject*, KafObject*, KafIntT); // 65


KAFAPI_FUNC(KafObject*) kafImport_import(KafObject*); // 78

/* --------------------------------------------------------------------------------------- */


KAFMODINIT_FUNC kafInit__imp(void); // 5

class InitTable { // 7
public:
	const char* name{};
	KafObject* (*initFunc)(void);
};


KAFAPI_DATA(class InitTable*) _kafImportInitTable_; // 12


class Frozen { // 15
public:
	const char* name{};                 /* ASCII encoded string */
	const unsigned char* code{};
	KafIntT size{};
	KafIntT isPackage{};
};
