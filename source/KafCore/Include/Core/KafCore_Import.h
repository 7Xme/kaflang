#pragma once

#include "KafCore_HashTable.h"



extern KafIntT _kafImport_fixupBuiltin(KafThread*, KafObject*, const char*, KafObject*); // 26


KAFAPI_FUNC(KafObject*) _kafImport_getModuleAttr(KafObject*, KafObject*); // 34
KAFAPI_FUNC(KafObject*) _kafImport_getModuleAttrString(const char*, const char*); // 37

class ImportRuntimeState { // 40
public:
	class InitTable* initTable{};

	KafSizeT lastModuleIndex{};
	class {
	public:
		KafMutex mutex{};
		KafHashTableT* hashtable{};
	} extensions;
};


// 107
//* kaf
// we use cpp way to set value while initialize a new ImportState class
#ifdef HAVE_DLOPEN
#  include <dlfcn.h>              // RTLD_NOW, RTLD_LAZY
#  if HAVE_DECL_RTLD_NOW
#    define _KAF_DLOPEN_FLAGS RTLD_NOW
#  else
#    define _KAF_DLOPEN_FLAGS RTLD_LAZY
#  endif
#endif

class ImportState { // 63
public:
	KafObject* modules{};

	KafObject* modulesByIndex{};

	KafObject* importLib{};

	KafIntT overrideMultiInterpExtensionsCheck{};
#ifdef HAVE_DLOPEN
	KafIntT dlopenflags{_KAF_DLOPEN_FLAGS};
#endif
	KafObject* importFunc{};
	class {
	public:
		KafIntT importLevel{};
		KafTimeT accumulated{};
		KafIntT header{1};
	} findAndLoad;
};



//* kaf
//* delete
// 119
//#define IMPORTS_INIT \
//	{ \
//		DLOPENFLAGS_INIT \
//		.findAndLoad = { \
//			.header = 1, \
//		}, \
//	}



KafSizeT kafImport_getNextModuleIndex(); // 129
extern const char* kafImport_resolveNameWithPackageContext(const char*);
extern const char* _kafImport_swapPackageContext(const char* newcontext); // 131

extern KafIntT _kafImport_getDLOpenFlags(KafInterpreter*); // 134
extern void _kafImport_setDLOpenFlags(KafInterpreter*, KafIntT);

extern KafObject* kafImport_initModules(KafInterpreter*); // 136
extern KafObject* _kafImport_getModules(KafInterpreter*); // 137

extern KafIntT _kafImport_initDefaultImportFunc(KafInterpreter*); // 142
extern KafIntT _kafImport_isDefaultImportFunc(KafInterpreter*, KafObject*); // 143

extern KafStatus _kafImport_init(); // 161

extern KafStatus _kafImport_initCore(KafThread*, KafObject*, KafIntT); // 165

extern KafStatus _kafImport_initExternal(KafThread*); // 170

extern KafObject* _kafImport_getBuiltinModuleNames(void); // 174


class ModuleAlias { // 176
public:
	const char* name{};                 /* ASCII encoded string */
	const char* orig{};                 /* ASCII encoded string */
};


KAFAPI_DATA(const Frozen*) _kafImportFrozenBootstrap_; // 182


extern const ModuleAlias* _kafImportFrozenAliases_; // 186


extern KafIntT _kafImport_checkSubinterpIncompatibleExtensionAllowed(const char*); // 189
