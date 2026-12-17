#pragma once




extern const char* _kafImportDynLoadFiletab_[]; // 15


enum KafExtModuleKind { // 18
	Kaf_Ext_Module_Kind_UNKNOWN = 0,
	Kaf_Ext_Module_Kind_SINGLEPHASE = 1,
	Kaf_Ext_Module_Kind_MULTIPHASE = 2,
	Kaf_Ext_Module_Kind_INVALID = 3,
};

enum KafExtModuleOrigin { // 25
	Kaf_Ext_Module_Origin_CORE = 1,
	Kaf_Ext_Module_Origin_BUILTIN = 2,
	Kaf_Ext_Module_Origin_DYNAMIC = 3,
};


class KafExtModuleLoaderInfo { // 32
public:
	KafObject* filename{};
#ifndef _WINDOWS
	KafObject* filenameEncoded{};
#endif
	KafObject* name{};
	KafObject* nameEncoded{};
	KafObject* path{};
	KafExtModuleOrigin origin{};
	const char* hookPrefix{};
	const char* newcontext{};
};



extern void _kafExtModule_loaderInfoClear(KafExtModuleLoaderInfo*); // 46


extern KafIntT
_kafExtModule_loaderInfoInitForBuiltin(KafExtModuleLoaderInfo*, KafObject*); // 56

#ifdef HAVE_DYNAMIC_LOADING
extern KafIntT _kafExtModule_loaderInfoInitFromSpec(
	class KafExtModuleLoaderInfo*,
	KafObject*); // 60
#endif

class KafExtModuleLoaderResult { // 66
public:
	KafModuleDef* def{};
	KafObject* module{};
	KafExtModuleKind kind{};
	class KafExtModuleLoaderResultError {
	public:
		enum KafExtModuleLoaderResultErrorKind {
			Kaf_Ext_Module_Loader_Result_EXCEPTION = 0,
			Kaf_Ext_Module_Loader_Result_ERR_MISSING = 1,
			Kaf_Ext_Module_Loader_Result_ERR_UNREPORTED_EXC = 2,
			Kaf_Ext_Module_Loader_Result_ERR_UNINITIALIZED = 3,
			Kaf_Ext_Module_Loader_Result_ERR_NONASCII_NOT_MULTIPHASE = 4,
			Kaf_Ext_Module_Loader_Result_ERR_NOT_MODULE = 5,
			Kaf_Ext_Module_Loader_Result_ERR_MISSING_DEF = 6,
		} kind{};
		KafObject* exc{};
	} err_{};
	KafExtModuleLoaderResultError* err{};
};


extern void _kafExtModule_loaderResultClear(KafExtModuleLoaderResult*); // 84

typedef KafObject* (*KafModInitFunction)(void); // 91
#ifdef HAVE_DYNAMIC_LOADING
extern KafModInitFunction _kafImport_getModInitFunc(
	class KafExtModuleLoaderInfo*, FILE*); // 92
#endif

extern KafIntT _kafImport_runModInitFunc(KafModInitFunction,
	KafExtModuleLoaderInfo*, KafExtModuleLoaderResult*); // 97



// 106
#ifdef _WINDOWS
#include <windows.h>
typedef FARPROC DLFuncPtr;


#else
typedef void (*DLFuncPtr)(void);
#endif
// 133


//#define KAFD_TAGGED_SUFFIX KAFD_DEBUG_SUFFIX "." KAFD_SOABI ".lkafd"
//#define KAFD_UNTAGGED_SUFFIX KAFD_DEBUG_SUFFIX ".lkafd"
#define KAFD_UNTAGGED_SUFFIX ".lkafd" //* kaf
