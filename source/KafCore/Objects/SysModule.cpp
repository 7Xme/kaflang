#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_Eval.h"
#include "KafCore_Dict.h"
#include "KafCore_InitConfig.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"
#include "KafCore_Errors.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_State.h"
#include "KafCore_StructSeq.h"
#include "KafCore_SysModule.h"



#include "clinic/SysModule.cpp.h"

KafObject* _kafSys_getAttr(KafThread* _thread, KafObject* _name) { // 73
	KafObject* sd = _thread->interpreter->sysDict;
	if (sd == nullptr) {
		return nullptr;
	}
	KafObject* exc = _kafErr_getRaisedException(_thread);
	KafObject* value = _kafDict_getItemWithError(sd, _name);
	_kafErr_setRaisedException(_thread, exc);
	return value;
}


static KafObject* _kafSys_getObject(KafInterpreter* _interp, const char* _name) { // 89
	KafObject* sysDict = _interp->sysDict;
	if (sysDict == nullptr) {
		return nullptr;
	}
	KafObject* value;
	if (kafDict_getItemStringRef(sysDict, _name, &value) != 1) {
		return nullptr;
	}
	KAF_DECREF(value);  // return a borrowed reference
	return value;
}


KafObject* kafSys_getObject(const char* _name) { // 104
	KafThread* thread = _kafThread_get();

	KafObject* exc_ = _kafErr_getRaisedException(thread);
	KafObject* value = _kafSys_getObject(thread->interpreter, _name);

	if (_kafErr_occurred(thread)) {
		//kafErr_formatUnraisable("Exception ignored in kafSys_getObject()");
	}
	_kafErr_setRaisedException(thread, exc_);
	return value;
}


static KafIntT sys_setObject(KafInterpreter* _interp,
	KafObject* _key, KafObject* _v) { // 120
	if (_key == nullptr) {
		return -1;
	}
	KafObject* sd = _interp->sysDict;
	if (_v == nullptr) {
		if (kafDict_pop(sd, _key, nullptr) < 0) {
			return -1;
		}
		return 0;
	}
	else {
		return kafDict_setItem(sd, _key, _v);
	}
}

KafIntT _kafSys_setAttr(KafObject* _key, KafObject* _v) { // 137
	KafInterpreter* interp = _kafInterpreter_get();
	return sys_setObject(interp, _key, _v);
}

static KafIntT sys_setObjectStr(KafInterpreter* _interp,
	const char* _name, KafObject* _v) { // 144
	KafObject* key = _v ? kafUStr_internFromString(_name)
		: kafUStr_fromString(_name);
	KafIntT r = sys_setObject(_interp, key, _v);
	KAF_XDECREF(key);
	return r;
}

KafIntT kafSys_setObject(const char* _name, KafObject* _v) { // 154
	KafInterpreter* interp = _kafInterpreter_get();
	return sys_setObjectStr(interp, _name, _v);
}



static KafObject* sys_excepthookImpl(KafObject* module, KafObject* exctype,
	KafObject* value, KafObject* traceback) { // 791
	kafErr_display(nullptr, value, traceback);
	return KAF_NONE;
}

static KafObject* sys_exitImpl(KafObject* _module,
	KafObject* _status) { // 852
	/* Raise SystemExit so callers may catch it or clean up. */
	kafErr_setObject(_kafExcSystemExit_, _status);
	return nullptr;
}



static KafMethodDef _sysMethods_[] = { // 2536
	SYS_EXCEPTHOOK_METHODDEF,
	SYS_EXIT_METHODDEF,
	{nullptr, nullptr}  // sentinel
};



static KafObject* listBuiltin_moduleNames(void) { // 2628
	KafObject* tuple{};

	KafObject* list = _kafImport_getBuiltinModuleNames();
	if (list == nullptr) {
		return nullptr;
	}
	if (kafList_sort(list) != 0) {
		goto error;
	}
	tuple = kafList_asTuple(list);
	KAF_DECREF(list);
	return tuple;

error:
	KAF_DECREF(list);
	return nullptr;
}



static KafTypeObject _flagsType_; // 3094

static KafStructSequenceField _flagsFields_[] = {
	{"debug",                   "-d"},
	{"inspect",                 "-i"},
	{"interactive",             "-i"},
	{"optimize",                "-O or -OO"},
	{"dontWriteBytecode",     "-B"},
	{"noUserSite",            "-s"},
	{"noSite",                 "-S"},
	{"ignoreEnvironment",      "-E"},
	{"verbose",                 "-v"},
	{"bytesWarning",           "-b"},
	{"quiet",                   "-q"},
	{"hashRandomization",      "-R"},
	{"isolated",                "-I"},
	{"devMode",                "-X dev"},
	{"utf8Mode",               "-X utf8"},
	{"warnDefaultEncoding",   "-X warnDefaultEncoding"},
	{"safePath", "-P"},
	{"intMaxStrDigits",      "-X intMaxStrDigits"},
	{"gil",                     "-X gil"},
	{0}
};

#define SYS_FLAGS_INT_MAX_STR_DIGITS 17

static KafStructSequenceDesc _flagsDesc_ = {
	.name = "النظام.اعلام",        /* name */
	.fields = _flagsFields_,       /* fields */
	.nInSequence = 4,
};


static void sys_setFlag(KafObject* _flags, KafSizeT _pos, KafObject* _value) { // 3128
	KafObject* oldValue = KAFTUPLE_GET_ITEM(_flags, _pos); //* kaf
	KAFSTRUCTSEQUENCE_SET_ITEM(_flags, _pos, KAF_NEWREF(_value));
	KAF_XDECREF(oldValue);
}



static KafIntT setFlags_fromConfig(KafInterpreter* _interp, KafObject* _flags) { // 3170
	const KafPreConfig* preconfig = &_interp->runtime->preConfig;
	const KafConfig* config = _kafInterpreterState_getConfig(_interp);

	KafSizeT pos = 0;
#define SetFlagObj(expr) \
    do { \
        KafObject *value = (expr); \
        if (value == nullptr) { \
            return -1; \
        } \
        sys_setFlag(_flags, pos, value); \
        KAF_DECREF(value); \
        pos++; \
    } while (0)
#define SetFlag(expr) SetFlagObj(kafLong_fromLong(expr))

	SetFlag(config->inspect);
	SetFlag(config->interactive);
	SetFlag(config->optimizationLevel);
	SetFlag(!config->writeBytecode);
	//SetFlag(!config->userSiteDirectory);
	//SetFlag(!config->siteImport);
	SetFlag(!config->useEnvironment);
	//SetFlag(config->useHashSeed == 0 or config->hashSeed != 0);
	//SetFlag(config->isolated);
	SetFlag(preconfig->utf8Mode);
	SetFlagObj(kafBool_fromLong(config->safePath));
	SetFlag(config->intMaxStrDigits);

#undef SetFlagObj
#undef SetFlag
	return 0;
}

static KafObject* make_flags(KafInterpreter* interp) { // 3225
	KafObject* flags = kafStructSequence_new(&_flagsType_);
	if (flags == nullptr) {
		return nullptr;
	}

	if (setFlags_fromConfig(interp, flags) < 0) {
		KAF_DECREF(flags);
		return nullptr;
	}
	return flags;
}






static KafModuleDef _sysModule_ = { // 3447
	KAFMODULEDEF_HEAD_INIT,
	"النظام",
	0, //_sysDoc_
	-1, /* multiple "initialization" just copies the module dict. */
	_sysMethods_,
	nullptr,
	nullptr,
	nullptr,
	nullptr
};


// 3460
#define SET_SYS(key, value)                                \
    do {                                                   \
        KafObject *v = (value);                             \
        if (v == nullptr) {                                   \
            goto err_occurred;                             \
        }                                                  \
        res = kafDict_setItemString(sysdict, key, v);       \
        KAF_DECREF(v);                                      \
        if (res < 0) {                                     \
            goto err_occurred;                             \
        }                                                  \
    } while (0)

#define SET_SYS_FROM_STRING(_key, _value) \
        SET_SYS(_key, kafUStr_fromString(_value))

static KafStatus _kafSys_initCore(KafThread* tstate, KafObject* sysdict) { // 3476
	KafObject* version_info{};
	KafIntT res{};
	KafInterpreter* interp = tstate->interpreter;

#undef COPY_SYS_ATTR

	SET_SYS_FROM_STRING("version", kaf_getVersion());
	SET_SYS_FROM_STRING("منصة", kaf_getPlatform());
	/* initialize hash_info */

	SET_SYS("اسماء_الوحدات_الضمنية", listBuiltin_moduleNames()); //* review
	//SET_SYS("stdlib_module_names", listStdlib_moduleNames());
#if KAF_BIG_ENDIAN
	SET_SYS_FROM_STRING("byteorder", "big");
#else
	SET_SYS_FROM_STRING("byteorder", "little");
#endif


#define ENSURE_INFO_TYPE(_type, _desc) \
    do { \
        if (_kafStructSequence_initBuiltinWithFlags( \
                interp, &_type, &_desc, KAF_TPFLAGS_DISALLOW_INSTANTIATION) < 0) { \
            goto type_init_failed; \
        } \
    } while (0)

	ENSURE_INFO_TYPE(_flagsType_, _flagsDesc_);
	SET_SYS("flags", make_flags(tstate->interpreter));


	/* adding النظام.خطافات_المسار and النظام.مخبأ_مستورد_المسار */
	SET_SYS("مسار_التعريف", kafList_new(0)); // meta_path
	SET_SYS("مخبأ_مستورد_المسار", kafDict_new()); // path_importer_cache
	SET_SYS("خطافات_المسار", kafList_new(0)); // path_hooks

	if (_kafErr_occurred(tstate)) {
		goto err_occurred;
	}
	return KAFSTATUS_OK();

type_init_failed:
	return KAFSTATUS_ERR("failed to initialize a type");

err_occurred:
	return KAFSTATUS_ERR("can't initialize sys module");
}



KafIntT _kafSys_updateConfig(KafThread* _thread) { // 3645
	KafInterpreter* interp = _thread->interpreter;
	KafObject* sysdict = interp->sysDict;

	KafObject* flags{}; //* kaf
	const wchar_t* stdlibdir{}; //* kaf

	const KafConfig* config = _kafInterpreterState_getConfig(interp);
	KafIntT res{};

#define COPY_LIST(_key, _value) \
        SET_SYS(_key, _kafWStringList_asList(&(_value)));

#define SET_SYS_FROM_WSTR(_key, _value) \
        SET_SYS(_key, kafUStr_fromWideChar(_value, -1));

#define COPY_WSTR(_sysAttr, _wstr) \
    if (_wstr != nullptr) { \
        SET_SYS_FROM_WSTR(_sysAttr, _wstr); \
    }

	if (config->moduleSearchPathsSet) {
		COPY_LIST("مسار", config->moduleSearchPaths);
	}

	//COPY_WSTR("executable", config->executable);
	//COPY_WSTR("_base_executable", config->baseExecutable);
	//COPY_WSTR("prefix", config->prefix);
	//COPY_WSTR("base_prefix", config->basePrefix);
	//COPY_WSTR("exec_prefix", config->execPrefix);
	//COPY_WSTR("base_exec_prefix", config->baseExecPrefix);
	//COPY_WSTR("platlibdir", config->platlibdir);

	//if (config->kafCachePrefix != nullptr) {
	//	SET_SYS_FROM_WSTR("kafCachePrefix", config->kafCachePrefix);
	//}
	//else {
	//	if (kafDict_setItemString(sysdict, "kafCachePrefix", KAF_NONE) < 0) {
	//		return -1;
	//	}
	//}

	COPY_LIST("مدخلات_التشغيل", config->argv); // argv
	COPY_LIST("origArgv", config->origArgv);
	//COPY_LIST("warnoptions", config->warnOptions);


	//stdlibdir = _kaf_getStdLibDir();
	if (stdlibdir != nullptr) {
		SET_SYS_FROM_WSTR("_stdlibDir", stdlibdir);
	}
	else {
		if (kafDict_setItemString(sysdict, "_stdlibDir", KAF_NONE) < 0) {
			return -1;
		}
	}

#undef SET_SYS_FROM_WSTR
#undef COPY_LIST
#undef COPY_WSTR

	// sys.flags
	flags = _kafSys_getObject(interp, "flags"); // borrowed ref
	if (flags == nullptr) {
		if (!_kafErr_occurred(_thread)) {
			_kafErr_setString(_thread, _kafExcRuntimeError_, "النظام.أعلام مفقود");
		}
		return -1;
	}
	if (setFlags_fromConfig(interp, flags) < 0) {
		return -1;
	}

	if (_kafErr_occurred(_thread)) {
		goto err_occurred;
	}

	return 0;

err_occurred:
	return -1;
}

#undef SET_SYS
#undef SET_SYS_FROM_STRING

/* Set up a preliminary stderr printer until we have enough
infrastructure for the io module in place.

ضرورية لطباعة الأخطاء وذلك قبل تهيئة نظام التبادل
*/
static KafStatus _kafSys_setPreliminaryStderr(KafObject* _sysDict) { // 3722
	KafObject* pstderr = kafFile_newStdPrinter(fileno(stderr));
	if (pstderr == nullptr) {
		goto error;
	}
	if (kafDict_setItem(_sysDict, &KAF_ID(Stderr), pstderr) < 0) {
		goto error;
	}
	if (kafDict_setItemString(_sysDict, "__stderr__", pstderr) < 0) {
		goto error;
	}
	KAF_DECREF(pstderr);
	return KAFSTATUS_OK();

error:
	KAF_XDECREF(pstderr);
	return KAFSTATUS_ERR("can't set preliminary stderr");
}

KafStatus kafSys_create(KafThread* _thread, KafObject** _sysModP) { // 3779

	KafStatus status{};
	KafIntT err{};
	KafObject* sysmod{};
	KafObject* sysdict{};
	KafObject* monitoring{};
	KafInterpreter* interp = _thread->interpreter;

	KafObject* modules = kafImport_initModules(interp);
	if (modules == nullptr) {
		goto error;
	}

	sysmod = kafModule_createInitialized(&_sysModule_/*, KAF_API_VERSION*/); //* kaf
	if (sysmod == nullptr) {
		return KAFSTATUS_ERR("failed to create a module object");
	}
	//kafUnstableModule_setGIL(sysmod, KAF_MOD_GIL_NOT_USED);

	sysdict = kafModule_getDict(sysmod);
	if (sysdict == nullptr) {
		goto error;
	}
	interp->sysDict = KAF_NEWREF(sysdict);

	//interp->sysDictCopy = kafDict_copy(sysdict);
	//if (interp->sysDictCopy == nullptr) {
	//	goto error;
	//}

	if (kafDict_setItemString(sysdict, "وحدات", modules) < 0) {
		goto error;
	}

	status = _kafSys_setPreliminaryStderr(sysdict);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	status = _kafSys_initCore(_thread, sysdict);
	if (KAFSTATUS_EXCEPTION(status)) {
		return status;
	}

	if (_kafImport_fixupBuiltin(_thread, sysmod, "النظام", modules) < 0) {
		goto error;
	}

	//	monitoring = _kaf_createMonitoringObject();
	//	if (monitoring == nullptr) {
	//		goto error;
	//	}
	//	err = kafDict_setItemString(sysdict, "monitoring", monitoring);
	//	KAF_DECREF(monitoring);
	//	if (err < 0) {
	//		goto error;
	//	}


	*_sysModP = sysmod;
	return KAFSTATUS_OK();

error:
	return KAFSTATUS_ERR("can't initialize sys module");
}
