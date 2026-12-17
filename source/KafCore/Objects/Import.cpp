#include "kaf.h"

#include "KafCore_Eval.h"
#include "KafCore_Import.h"
#include "KafCore_Interpreter.h"
#include "KafCore_State.h"
#include "KafCore_Errors.h"
#include "KafCore_Namespace.h"
#include "KafCore_Object.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_InitConfig.h"
#include "KafCore_SysModule.h"


#include "Marshal.h"
#include "KafCore_ImportDL.h"





#include "clinic/Import.cpp.h"


extern InitTable _kafImportInitTab_[]; // 55

InitTable* _kafImportInitTable_ = _kafImportInitTab_; // 59

#define INITTABLE _kafRuntime_.imports.initTable // 69
#define LAST_MODULE_INDEX _kafRuntime_.imports.lastModuleIndex // 70
#define EXTENSIONS _kafRuntime_.imports.extensions // 71

// 80
#define MODULES(_interp) \
    (_interp)->imports.modules
#define MODULES_BY_INDEX(interp) \
    (interp)->imports.modulesByIndex
#define IMPORTLIB(_interp) \
    (_interp)->imports.importLib
#define OVERRIDE_MULTI_INTERP_EXTENSIONS_CHECK(_interp) \
    (_interp)->imports.overrideMultiInterpExtensionsCheck
#ifdef HAVE_DLOPEN
#  define DLOPENFLAGS(interp) \
        (interp)->imports.dlopenflags
#endif
#define IMPORT_FUNC(_interp) \
    (_interp)->imports.importFunc
// 94




KafObject* kafImport_initModules(KafInterpreter* _interp) { // 129
	MODULES(_interp) = kafDict_new();
	if (MODULES(_interp) == nullptr) {
		return nullptr;
	}
	return MODULES(_interp);
}


KafObject* _kafImport_getModules(KafInterpreter* _interp) { // 140
	return MODULES(_interp);
}


static inline KafObject* get_modulesDict(KafThread* tstate, bool fatal) { // 152
	KafObject* modules = MODULES(tstate->interpreter);
	if (modules == nullptr) {
		if (fatal) {
			kaf_fatalError("المفسر لا يحتوي على فهرس مكتبات");
		}
		_kafErr_setString(tstate, _kafExcRuntimeError_, "لم يتمكن من الحصول على النظام.مكتبات");
		return nullptr;
	}
	return modules;
}


KafIntT _kafImport_setModuleString(const char* name, KafObject* m) { // 187
	KafThread* thread = _kafThread_get();
	KafObject* modules = get_modulesDict(thread, true);
	return kafMapping_setItemString(modules, name, m);
}

static KafObject* import_getModule(KafThread* _thread, KafObject* _name) { // 195
	KafObject* modules = get_modulesDict(_thread, false);
	if (modules == nullptr) {
		return nullptr;
	}

	KafObject* m{};
	KAF_INCREF(modules);
	(void)kafMapping_getOptionalItem(modules, _name, &m);
	KAF_DECREF(modules);
	return m;
}


KafObject* kafImport_getModule(KafObject* _name) { // 248
	KafThread* thread = _kafThread_get();
	KafObject* mod{};

	mod = import_getModule(thread, _name);
	if (mod != nullptr and mod != KAF_NONE) {
		//if (import_ensureInitialized(thread->interpreter, mod, _name) < 0) {
		//	KAF_DECREF(mod);
		//	remove_importLibFrames(thread);
		//	return nullptr;
		//}
	}
	return mod;
}


static KafObject* import_addModule(KafThread* _thread,
	KafObject* _name) { // 261

	KafObject* modules_ = get_modulesDict(_thread, false);
	if (modules_ == nullptr) {
		return nullptr;
	}

	KafObject* m_{};
	if (kafMapping_getOptionalItem(modules_, _name, &m_) < 0) {
		return nullptr;
	}
	if (m_ != nullptr and KAFMODULE_CHECK(m_)) {
		return m_;
	}
	KAF_XDECREF(m_);
	m_ = kafModule_newObject(_name);
	if (m_ == nullptr) return nullptr;

	if (kafObject_setItem(modules_, _name, m_) != 0) {
		KAF_DECREF(m_);
		return nullptr;
	}

	return m_;
}


KafObject* kafImport_addModuleRef(const char* _name) { // 288
	KafObject* nameObj = kafUStr_fromString(_name);
	if (nameObj == nullptr) {
		return nullptr;
	}
	KafThread* thread = _kafThread_get();
	KafObject* module = import_addModule(thread, nameObj);
	KAF_DECREF(nameObj);
	return module;
}

static void remove_module(KafThread* _thread, KafObject* _name) { // 357
	KafObject* exc = _kafErr_getRaisedException(_thread);

	KafObject* modules = get_modulesDict(_thread, true);
	if (KAFDICT_CHECKEXACT(modules)) {
		// Error is reported to the caller
		(void)kafDict_pop(modules, _name, nullptr);
	}
	else if (KAFMAPPING_DELITEM(modules, _name) < 0) {
		if (_kafErr_exceptionMatches(_thread, _kafExcKeyError_)) {
			_kafErr_clear(_thread);
		}
	}

	_kafErr_chainExceptions1(exc);
}


KafSizeT kafImport_getNextModuleIndex() { // 381
	return kafAtomic_addSize(&LAST_MODULE_INDEX, 1) + 1;
}

static void _set_moduleIndex(KafModuleDef* def, KafSizeT index) { // 404
	if (index == def->base.index) {
		/* There's nothing to do. */
	}
	else if (def->base.index == 0) {
		def->base.index = index;
	}
	else {
		def->base.index = index;
	}
}

static KafIntT _modulesByIndex_set(KafInterpreter* interp,
	KafSizeT index, KafObject* module) { // 450
	if (MODULES_BY_INDEX(interp) == nullptr) {
		MODULES_BY_INDEX(interp) = kafList_new(0);
		if (MODULES_BY_INDEX(interp) == nullptr) {
			return -1;
		}
	}

	while (KAFLIST_GET_SIZE(MODULES_BY_INDEX(interp)) <= index) {
		if (kafList_append(MODULES_BY_INDEX(interp), KAF_NONE) < 0) {
			return -1;
		}
	}

	return kafList_setItem(MODULES_BY_INDEX(interp), index, KAF_NEWREF(module));
}





#ifdef HAVE_LOCAL_THREAD
KAF_LOCAL_THREAD const char* _pkgcontext_ = nullptr;
# undef PKGCONTEXT
# define PKGCONTEXT _pkgcontext_
#endif

const char* kafImport_resolveNameWithPackageContext(const char* name) { // 740
#ifndef HAVE_LOCAL_THREAD
	kafThread_acquireLock(EXTENSIONS.mutex, WAIT_LOCK);
#endif
	if (PKGCONTEXT != nullptr) {
		const char* p = strrchr(PKGCONTEXT, '.');
		if (p != nullptr and strcmp(name, p + 1) == 0) {
			name = PKGCONTEXT;
			PKGCONTEXT = nullptr;
		}
	}
#ifndef HAVE_LOCAL_THREAD
	kafThread_releaseLock(EXTENSIONS.mutex);
#endif
	return name;
}

const char* _kafImport_swapPackageContext(const char* newcontext) { // 759
#ifndef HAVE_LOCAL_THREAD
	kafThread_acquireLock(EXTENSIONS.mutex, WAIT_LOCK);
#endif
	const char* oldcontext = PKGCONTEXT;
	PKGCONTEXT = newcontext;
#ifndef HAVE_LOCAL_THREAD
	kafThread_releaseLock(EXTENSIONS.mutex);
#endif
	return oldcontext;
}

// 781
#ifdef HAVE_DLOPEN
KafIntT _kafImport_getDLOpenFlags(KafInterpreter* _interp) {
	return DLOPENFLAGS(_interp);
}

void _kafImport_setDLOpenFlags(KafInterpreter* _interp,
	KafIntT _newVal) {
	DLOPENFLAGS(_interp) = _newVal;
}
#endif  // HAVE_DLOPEN

static KafIntT exec_builtinOrDynamic(KafObject* mod) { // 790
	KafModuleDef* def{};
	void* state{};

	if (!KAFMODULE_CHECK(mod)) {
		return 0;
	}

	def = kafModule_getDef(mod);
	if (def == nullptr) {
		return 0;
	}

	state = kafModule_getState(mod);
	if (state) {
		/* Already initialized; skip reload */
		return 0;
	}

	return kafModule_execDef(mod, def);
}



static inline void extensions_lockAcquire(void) { // 914
	KAFMUTEX_LOCK(&_kafRuntime_.imports.extensions.mutex);
}

static inline void extensions_lockRelease(void) { // 920
	KAFMUTEX_UNLOCK(&_kafRuntime_.imports.extensions.mutex);
}



typedef class CachedMDict { // 935
public:
	KafObject* copied{};
	int64_t interpid{};
} *CachedMDictT;

class ExtensionsCacheValue { // 942
public:
	KafModuleDef* def{};
	KafModInitFunction init{};
	KafSizeT index{};
	CachedMDictT dict{};
	CachedMDict mDict{};
	KafExtModuleOrigin origin{};
	void* gil{};
};



static ExtensionsCacheValue* allocExtensions_cacheValue(void) { // 973
	ExtensionsCacheValue* value
		= (ExtensionsCacheValue*)kafMem_dataAlloc(sizeof(ExtensionsCacheValue));
	if (value == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	*value = { 0 };
	return value;
}


static void freeExtensions_cacheValue(ExtensionsCacheValue* _value) { // 986
	kafMem_dataFree(_value);
}

static KafSizeT _getCached_moduleIndex(ExtensionsCacheValue* _cached) { // 992
	return _cached->index;
}


static void fixup_cachedDef(ExtensionsCacheValue* value) { // 999
	KafModuleDef* def = value->def;

	_kaf_setImmortalUntracked((KafObject*)def);

	def->base.init = value->init;

	_set_moduleIndex(def, value->index);

	if (value->dict != nullptr) {
		def->base.copy = KAF_NEWREF(value->dict->copied);
	}
}


static void restore_oldCachedDef(KafModuleDef* def, KafModuleDefBase* oldbase) { // 1035
	def->base = *oldbase;
}

static void cleanup_oldCachedDef(KafModuleDefBase* oldbase) { // 1041
	KAF_XDECREF(oldbase->copy);
}

static void del_cachedDef(ExtensionsCacheValue* _value) { // 1047
	KAF_XDECREF(_value->def->base.copy);
	_value->def->base.copy = nullptr;
}

static KafIntT init_cachedMDict(ExtensionsCacheValue* value, KafObject* m_dict) { // 1060
	if (m_dict == nullptr) {
		return 0;
	}
	KafInterpreter* interp = _kafInterpreter_get();

	KafObject* copied = kafDict_copy(m_dict);
	if (copied == nullptr) {
		return -1;
	}

	value->mDict = {
		.copied = copied,
		.interpid = kafInterpreter_getID(interp),
	};

	value->dict = &value->mDict;
	return 0;
}

static void del_cachedMDict(ExtensionsCacheValue* _value) { // 1105
	if (_value->dict != nullptr) {
		KAF_XDECREF(_value->dict->copied);
		_value->dict = nullptr;
	}
}

static KafObject* getCore_moduleDict(KafInterpreter*, KafObject*, KafObject*); // 1126

static KafObject* get_cachedMDict(ExtensionsCacheValue* value,
	KafObject* name, KafObject* path) { // 1129
	KafInterpreter* interp = _kafInterpreter_get();
	if (value->origin == KafExtModuleOrigin::Kaf_Ext_Module_Origin_CORE) {
		return getCore_moduleDict(interp, name, path);
	}
	KafObject* dict = value->def->base.copy;
	KAF_XINCREF(dict);
	return dict;
}

static void delExtensions_cacheValue(ExtensionsCacheValue* _value) { // 1139
	if (_value != nullptr) {
		del_cachedMDict(_value);
		del_cachedDef(_value);
		freeExtensions_cacheValue(_value);
	}
}

static void* hashtableKey_from2Strings(KafObject* _str1, KafObject* _str2, const char _sep) { // 1149
	KafSizeT str1_len{}, str2_len{};
	const char* str1_data = kafUStr_asUTF8AndSize(_str1, &str1_len);
	const char* str2_data = kafUStr_asUTF8AndSize(_str2, &str2_len);
	if (str1_data == nullptr or str2_data == nullptr) {
		return nullptr;
	}
	/* Make sure sep and the nullptr byte won't cause an overflow. */
	KafUSizeT size = str1_len + 1 + str2_len + 1;

	// XXX Use a buffer if it's a temp value (every case but "set").
	char* key = (char*)kafMem_dataAlloc(size);
	if (key == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}

	strncpy(key, str1_data, str1_len);
	key[str1_len] = _sep;
	strncpy(key + str1_len + 1, str2_data, str2_len + 1);
	return key;
}


static KafUHashT hashtable_hashStr(const void* _key) { // 1176
	return kaf_hashBuffer(_key, strlen((const char*)_key));
}

static KafIntT hashtable_compareStr(const void* _key1, const void* _key2) { // 1182
	return strcmp((const char*)_key1, (const char*)_key2) == 0;
}

static void hashtable_destroyStr(void* _ptr) { // 1188
	kafMem_dataFree(_ptr);
}


#define HTSEP ':' // 1229

static KafIntT _extensions_cacheInit(void) { // 1231
	KafHashTableAllocatorT alloc = { kafMem_dataAlloc, kafMem_dataFree };
	EXTENSIONS.hashtable = _kafHashTable_newFull(
		hashtable_hashStr,
		hashtable_compareStr,
		hashtable_destroyStr,  // key
		(KafHashTableDestroyFunc)delExtensions_cacheValue,  // value
		&alloc
	);
	if (EXTENSIONS.hashtable == nullptr) {
		//kafErr_noMemory();
		return -1;
	}
	return 0;
}

static KafHashTableEntryT* _extensionsCache_findUnlocked(KafObject* _path,
	KafObject* _name, void** _pKey) { // 1249
	if (EXTENSIONS.hashtable == nullptr) {
		return nullptr;
	}
	void* key = hashtableKey_from2Strings(_path, _name, HTSEP);
	if (key == nullptr) {
		return nullptr;
	}
	KafHashTableEntryT* entry = _kafHashTable_getEntry(EXTENSIONS.hashtable, key);
	if (_pKey != nullptr) {
		*_pKey = key;
	}
	else {
		hashtable_destroyStr(key);
	}
	return entry;
}

static ExtensionsCacheValue* _extensions_cacheGet(KafObject* _path, KafObject* _name) { // 1272
	ExtensionsCacheValue* value = nullptr;
	extensions_lockAcquire();

	KafHashTableEntryT* entry =
		_extensionsCache_findUnlocked(_path, _name, nullptr);
	if (entry == nullptr) {
		/* It was never added. */
		goto finally;
	}
	value = (ExtensionsCacheValue*)entry->value;

	finally:
	extensions_lockRelease();
	return value;
}

static ExtensionsCacheValue* _extensions_cacheSet(KafObject* path,
	KafObject* name, KafModuleDef* def, KafModInitFunction m_init, KafSizeT m_index,
	KafObject* m_dict, KafExtModuleOrigin origin, void* md_gil) { // 1292
	ExtensionsCacheValue* value = nullptr;
	void* key = nullptr;
	ExtensionsCacheValue* newvalue = nullptr;
	KafModuleDefBase olddefbase = def->base;

	extensions_lockAcquire();

	if (EXTENSIONS.hashtable == nullptr) {
		if (_extensions_cacheInit() < 0) {
			goto finally;
		}
	}

	/* Create a cached value to populate for the module. */
	KafHashTableEntryT* entry;
	entry = _extensionsCache_findUnlocked(path, name, &key);
	value = entry == nullptr
		? nullptr
		: (ExtensionsCacheValue*)entry->value;
	if (value != nullptr) {
		goto finally_oldvalue;
	}
	newvalue = allocExtensions_cacheValue();
	if (newvalue == nullptr) {
		goto finally;
	}

	/* Populate the new cache value data. */
	*newvalue = {
		.def = def,
		.init = m_init,
		.index = m_index,
		.origin = origin,
		.gil = md_gil,
	};

	if (init_cachedMDict(newvalue, m_dict) < 0) {
		goto finally;
	}
	fixup_cachedDef(newvalue);

	if (entry == nullptr) {
		/* It was never added. */
		if (_kafHashTable_set(EXTENSIONS.hashtable, key, newvalue) < 0) {
			//kafErr_noMemory();
			goto finally;
		}
		/* The hashtable owns the key now. */
		key = nullptr;
	}
	else if (value == nullptr) {
		/* It was previously deleted. */
		entry->value = newvalue;
	}
	else {
		/* This shouldn't ever happen. */
		KAF_UNREACHABLE();
	}

	value = newvalue;

	finally:
	if (value == nullptr) {
		restore_oldCachedDef(def, &olddefbase);
		if (newvalue != nullptr) {
			delExtensions_cacheValue(newvalue);
		}
	}
	else {
		cleanup_oldCachedDef(&olddefbase);
	}

finally_oldvalue:
	extensions_lockRelease();
	if (key != nullptr) {
		hashtable_destroyStr(key);
	}

	return value;
}



static void _extensions_cacheDelete(KafObject* path, KafObject* name) { // 1418
	extensions_lockAcquire();

	if (EXTENSIONS.hashtable == nullptr) {
		goto finally;
	}

	KafHashTableEntryT* entry;
	entry = _extensionsCache_findUnlocked(path, name, nullptr);
	if (entry == nullptr) {
		/* It was never added. */
		goto finally;
	}
	if (entry->value == nullptr) {
		/* It was already removed. */
		goto finally;
	}
	ExtensionsCacheValue* value;
	value = (ExtensionsCacheValue*)entry->value;
	entry->value = nullptr;

	delExtensions_cacheValue(value);

	finally:
	extensions_lockRelease();
}


static bool check_multiInterpExtensions(KafInterpreter* interp) { // 1459
	KafIntT override = OVERRIDE_MULTI_INTERP_EXTENSIONS_CHECK(interp);
	if (override < 0) {
		return false;
	}
	else if (override > 0) {
		return true;
	}
	else if (_kafInterpreterState_hasFeature(
		interp, KAF_RTFLAGS_MULTI_INTERP_EXTENSIONS)) {
		return true;
	}
	return false;
}

KafIntT _kafImport_checkSubinterpIncompatibleExtensionAllowed(const char* _name) { // 1476
	KafInterpreter* interp = _kafInterpreter_get();
	if (check_multiInterpExtensions(interp)) {
		kafErr_format(_kafExcImportError_,
			"الوحدة %s لا تدعم التحميل ضمن مفسرات فرعية",
			_name);
		return -1;
	}
	return 0;
}



static KafThread* switchTo_mainInterpreter(KafThread* _thread) { // 1523
	if (kaf_isMainInterpreter(_thread->interpreter)) {
		return _thread;
	}

	KafThread* mainThread = _kafThreadState_newBound(
		_kafInterpreterState_main()/*, _KAFTHREADSTATE_WHENCE_EXEC*/);
	if (mainThread == nullptr) {
		return nullptr;
	}
	(void)kafThreadState_swap(mainThread);
	return mainThread;
}


static KafObject* getCore_moduleDict(KafInterpreter* _interp,
	KafObject* _name, KafObject* _path) { // 1580
	/* Only builtin modules are core. */
	if (_path == _name) {
		if (kafUStr_compareWithASCIIString(_name, "النظام") == 0) {
			return KAF_NEWREF(_interp->sysdictCopy);
		}
		if (kafUStr_compareWithASCIIString(_name, "الضمنيات") == 0) {
			return KAF_NEWREF(_interp->builtinsCopy);
		}
	}
	return nullptr;
}

static void switchBackFrom_mainInterpreter(KafThread* _thread,
	KafThread* _mainThread, KafObject* _tempObj) { // 1551
	if (kafErr_occurred()) {
		//if (kafErr_exceptionMatches(_kafExcMemoryError_)) {
		//	kafErr_clear();
		//}
		//else {
		//	kafErr_printEx(0);
		//}
		printf("حالة غير مكتملة");
	}

	KAF_XDECREF(_tempObj);

	kafThreadState_clear(_mainThread);
	(void)kafThreadState_swap(_thread);
	kafThreadState_delete(_mainThread);
}

class SinglephaseGlobalUpdate { // 1666
public:
	KafModInitFunction init{};
	KafSizeT index{};
	KafObject* dict{};
	KafExtModuleOrigin origin{};
	void* gil{};
};

static ExtensionsCacheValue* updateGlobalState_forExtension(KafThread* tstate,
	KafObject* path, KafObject* name, KafModuleDef* def,
	SinglephaseGlobalUpdate* singlephase) { // 1674
	ExtensionsCacheValue* cached = nullptr;
	KafModInitFunction m_init = nullptr;
	KafObject* m_dict = nullptr;

	/* Set up for _extensions_cacheSet(). */
	if (singlephase == nullptr) {
		// nothing for now
	}
	else {
		if (singlephase->init != nullptr) {
			m_init = singlephase->init;
		}
		else if (singlephase->dict == nullptr) {
			/* It must be a core builtin module. */
		}
		else {
			m_dict = singlephase->dict;
		}
	}

	if (kaf_isMainInterpreter(tstate->interpreter) or def->size == -1) {
		cached = _extensions_cacheSet(
			path, name, def, m_init, singlephase->index, m_dict,
			singlephase->origin, singlephase->gil);
		if (cached == nullptr) {
			return nullptr;
		}
	}

	return cached;
}



static KafIntT finish_singlephaseExtension(KafThread* tstate,
	KafObject* mod, ExtensionsCacheValue* cached,
	KafObject* name, KafObject* modules) { // 1743
	KafSizeT index = _getCached_moduleIndex(cached);
	if (_modulesByIndex_set(tstate->interpreter, index, mod) < 0) {
		return -1;
	}

	if (modules != nullptr) {
		if (kafObject_setItem(modules, name, mod) < 0) {
			return -1;
		}
	}

	return 0;
}



static KafObject* reload_singlephaseExtension(KafThread* _thread,
	ExtensionsCacheValue* cached, KafExtModuleLoaderInfo* info) { // 1774
	KafModuleDef* def = cached->def;
	KafObject* mod = nullptr;

	const char* name_buf = kafUStr_asUTF8(info->name);
	if (_kafImport_checkSubinterpIncompatibleExtensionAllowed(name_buf) < 0) {
		return nullptr;
	}

	KafObject* modules = get_modulesDict(_thread, true);
	if (def->size == -1) {
		KafObject* m_copy = get_cachedMDict(cached, info->name, info->path);
		if (m_copy == nullptr) {
			return nullptr;
		}
		mod = import_addModule(_thread, info->name);
		if (mod == nullptr) {
			KAF_DECREF(m_copy);
			return nullptr;
		}
		KafObject* mdict = kafModule_getDict(mod);
		if (mdict == nullptr) {
			KAF_DECREF(m_copy);
			KAF_DECREF(mod);
			return nullptr;
		}
		KafIntT rc = kafDict_update(mdict, m_copy);
		KAF_DECREF(m_copy);
		if (rc < 0) {
			KAF_DECREF(mod);
			return nullptr;
		}
		if (def->base.copy != nullptr) {
			((KafModuleObject*)mod)->gil = cached->gil;
		}
	}
	else {
		KafModInitFunction p0 = def->base.init;
		if (p0 == nullptr) {
			return nullptr;
		}
		KafExtModuleLoaderResult res{};
		if (_kafImport_runModInitFunc(p0, info, &res) < 0) {
			//_kafExtModule_loaderResultApplyError(&res, name_buf);
			return nullptr;
		}
		mod = res.module;
		_kafExtModule_loaderResultClear(&res);

		if (info->filename != nullptr) {
			if (kafModule_addObjectRef(mod, "__ملف__", info->filename) < 0) {
				kafErr_clear(); /* Not important enough to report */
			}
		}

		if (kafObject_setItem(modules, info->name, mod) == -1) {
			KAF_DECREF(mod);
			return nullptr;
		}
	}

	KafSizeT index = _getCached_moduleIndex(cached);
	if (_modulesByIndex_set(_thread->interpreter, index, mod) < 0) {
		KAFMAPPING_DELITEM(modules, info->name);
		KAF_DECREF(mod);
		return nullptr;
	}

	return mod;
}



static KafObject* import_findExtension(KafThread* tstate,
	KafExtModuleLoaderInfo* info, ExtensionsCacheValue** p_cached) { // 1885
	/* Only single-phase init modules will be in the cache. */
	ExtensionsCacheValue* cached
		= _extensions_cacheGet(info->path, info->name);
	if (cached == nullptr) {
		return nullptr;
	}

	*p_cached = cached;

	const char* name_buf = kafUStr_asUTF8(info->name);
	if (_kafImport_checkSubinterpIncompatibleExtensionAllowed(name_buf) < 0) {
		return nullptr;
	}

	KafObject* mod = reload_singlephaseExtension(tstate, cached, info);
	if (mod == nullptr) {
		return nullptr;
	}

	//KafIntT verbose = _kafInterpreterState_getConfig(tstate->interpreter)->verbose;
	//if (verbose) {
	//	kafSys_formatStderr("import %U # previously loaded (%R)\n",
	//		info->name, info->path);
	//}

	return mod;
}


static KafObject* import_runExtension(KafThread* tstate, KafModInitFunction p0,
	KafExtModuleLoaderInfo* info, KafObject* spec, KafObject* modules) { // 1919

	KafObject* mod = nullptr;
	KafModuleDef* def = nullptr;
	ExtensionsCacheValue* cached = nullptr;
	const char* name_buf = KAFBYTES_AS_STRING(info->nameEncoded);

	bool switched = false;

	KafThread* main_tstate = switchTo_mainInterpreter(tstate);
	if (main_tstate == nullptr) {
		return nullptr;
	}
	else if (main_tstate != tstate) {
		switched = true;
	}

	KafExtModuleLoaderResult res{};
	KafIntT rc = _kafImport_runModInitFunc(p0, info, &res);
	if (rc < 0) {
		/* We discard res.def. */
	}
	else {
		mod = res.module;
		res.module = nullptr;
		def = res.def;

		if (res.kind == KafExtModuleKind::Kaf_Ext_Module_Kind_SINGLEPHASE) {
			if (info->filename != nullptr) {
				KafObject* filename = nullptr;
				if (switched) {
					filename = _kafUStr_copy(info->filename);
					if (filename == nullptr) {
						return nullptr;
					}
				}
				else {
					filename = KAF_NEWREF(info->filename);
				}
				KafInterpreter* interp = _kafInterpreter_get();
				_kafUStr_internImmortal(interp, &filename);

				if (kafModule_addObjectRef(mod, "__file__", filename) < 0) {
					kafErr_clear(); /* Not important enough to report */
				}
			}

			SinglephaseGlobalUpdate singlephase = {
				.index = def->base.index,
				.origin = info->origin,
				.gil = ((KafModuleObject*)mod)->gil,
			};
			if (def->size == -1) {
				singlephase.dict = kafModule_getDict(mod);
			}
			else {
				singlephase.init = p0;
			}
			cached = updateGlobalState_forExtension(
				main_tstate, info->path, info->name, def, &singlephase);
			if (cached == nullptr) {
				goto main_finally;
			}
		}
	}

main_finally:
	if (switched) {
		switchBackFrom_mainInterpreter(tstate, main_tstate, mod);
		mod = nullptr;
	}

	/*****************************************************************/
	/* At this point we are back to the interpreter we started with. */
	/*****************************************************************/

	if (rc < 0) {
		//kafExtModule_loaderResultApplyError(&res, name_buf);
		goto error;
	}

	if (res.kind == KafExtModuleKind::Kaf_Ext_Module_Kind_MULTIPHASE) {
		mod = KAFMODULE_FROMDEFANDSPEC(def, spec);
		if (mod == nullptr) {
			goto error;
		}
	}
	else {
		//if (_kafImport_checkSubinterpIncompatibleExtensionAllowed(name_buf) < 0) {
		//	goto error;
		//}

		if (switched) {
			mod = reload_singlephaseExtension(tstate, cached, info);
			if (mod == nullptr) {
				goto error;
			}
		}
		else {
			KafObject* modules = get_modulesDict(tstate, true);
			if (finish_singlephaseExtension(
				tstate, mod, cached, info->name, modules) < 0) {
				goto error;
			}
		}
	}

	_kafExtModule_loaderResultClear(&res);
	return mod;

error:
	KAF_XDECREF(mod);
	_kafExtModule_loaderResultClear(&res);
	return nullptr;
}



KafIntT _kafImport_fixupBuiltin(KafThread* _thread, KafObject* _mod,
	const char* _name, KafObject* _modules) { // 2188
	KafIntT res = -1;

	KafObject* nameobj{};
	nameobj = kafUStr_internFromString(_name);
	if (nameobj == nullptr) {
		return -1;
	}

	KafModuleDef* def = kafModule_getDef(_mod);
	if (def == nullptr) {
		//KAFERR_BADINTERNALCALL();
		goto finally;
	}

	ExtensionsCacheValue* cached;
	cached = _extensions_cacheGet(nameobj, nameobj);
	if (cached == nullptr) {
		SinglephaseGlobalUpdate singlephase = {
			.index = def->base.index,
			.dict = nullptr,
			.origin = KafExtModuleOrigin::Kaf_Ext_Module_Origin_CORE,
			.gil = nullptr,
		};
		cached = updateGlobalState_forExtension(
			_thread, nameobj, nameobj, def, &singlephase);
		if (cached == nullptr) {
			goto finally;
		}
	}

	if (finish_singlephaseExtension(_thread, _mod, cached, nameobj, _modules) < 0) {
		goto finally;
	}

	res = 0;

	finally:
	KAF_DECREF(nameobj);
	return res;
}


static KafIntT is_builtin(KafObject* _name) { // 2254
	KafIntT i{};
	InitTable* inittab = INITTABLE;
	for (i = 0; inittab[i].name != nullptr; i++) {
		//if (_kafUStr_equalToASCIIString(_name, inittab[i].name)) {
		if (kafUStr_equalToUTF8(_name, inittab[i].name)) { //* kaf
			if (inittab[i].initFunc == nullptr)
				return -1;
			else
				return 1;
		}
	}
	return 0;
}


static KafObject* create_builtin(KafThread* _thread,
	KafObject* _name, KafObject* _spec) { // 2270
	KafExtModuleLoaderInfo info{};
	InitTable* found = nullptr; //* kaf
	KafModInitFunction p0{}; //* kaf


	if (_kafExtModule_loaderInfoInitForBuiltin(&info, _name) < 0) {
		return nullptr;
	}

	ExtensionsCacheValue* cached = nullptr;
	KafObject* mod = import_findExtension(_thread, &info, &cached);
	if (mod != nullptr) {
		goto finally;
	}
	else if (_kafErr_occurred(_thread)) {
		goto finally;
	}

	if (cached != nullptr) {
		_extensions_cacheDelete(info.path, info.name);
	}


	for (InitTable* p = INITTABLE; p->name != nullptr; p++) {
		//if (_kafUStr_equalToASCIIString(info.name, p->name)) {
		if (kafUStr_equalToUTF8(info.name, p->name)) { //* kaf
			found = p;
		}
	}
	if (found == nullptr) {
		// not found
		mod = KAF_NEWREF(KAF_NONE);
		goto finally;
	}

	p0 = (KafModInitFunction)found->initFunc;
	if (p0 == nullptr) {
		mod = import_addModule(_thread, info.name);
		goto finally;
	}

	//_kafEval_enableGILTransient(_thread);

	/* Now load it. */
	mod = import_runExtension(
		_thread, p0, &info, _spec, get_modulesDict(_thread, true));

	//if (_kafImport_checkGILForModule(mod, info.name) < 0) {
	//	KAF_CLEAR(mod);
	//	goto finally;
	//}

	finally:
	_kafExtModule_loaderInfoClear(&info);
	return mod;
}



static KafIntT initBuildin_modulesTable() { // 2419

	KafUSizeT size_{};
	for (size_ = 0; _kafImportInitTable_[size_].name != nullptr; size_++)
		;
	size_++;

	InitTable* tableCopy = (InitTable*)kafMem_dataAlloc(size_ * sizeof(InitTable));
	if (tableCopy == nullptr) return -1;

	memcpy(tableCopy, _kafImportInitTable_, size_ * sizeof(InitTable));
	INITTABLE = tableCopy;
	return 0;
}

KafObject* _kafImport_getBuiltinModuleNames(void) { // 2445
	KafObject* list = kafList_new(0);
	if (list == nullptr) {
		return nullptr;
	}
	InitTable* inittab = INITTABLE;
	for (KafSizeT i = 0; inittab[i].name != nullptr; i++) {
		KafObject* name = kafUStr_fromString(inittab[i].name);
		if (name == nullptr) {
			KAF_DECREF(list);
			return nullptr;
		}
		if (kafList_append(list, name) < 0) {
			KAF_DECREF(name);
			KAF_DECREF(list);
			return nullptr;
		}
		KAF_DECREF(name);
	}
	return list;
}


static KafObject* moduleDict_forExec(KafThread* _thread, KafObject* _name) { // 2580
	KafObject* m{}, * d{};

	m = import_addModule(_thread, _name);
	if (m == nullptr)
		return nullptr;
	/* If the module is being reloaded, we get the old module back
	   and re-use its dict to exec the new code. */
	d = kafModule_getDict(m);
	KafIntT r = kafDict_contains(d, &KAF_ID(__builtins__));
	if (r == 0) {
		r = kafDict_setItem(d, &KAF_ID(__builtins__), kafEval_getBuiltins());
	}
	if (r < 0) {
		remove_module(_thread, _name);
		KAF_DECREF(m);
		return nullptr;
	}

	KAF_INCREF(d);
	KAF_DECREF(m);
	return d;
}

static KafObject* execCode_inModule(KafThread* _thread, KafObject* _name,
	KafObject* _moduleDict, KafObject* _codeObject) { // 2606
	KafObject* v{}, * m{};

	v = kafEval_evalCode(_codeObject, _moduleDict, _moduleDict);
	if (v == nullptr) {
		remove_module(_thread, _name);
		return nullptr;
	}
	KAF_DECREF(v);

	m = import_getModule(_thread, _name);
	if (m == nullptr and !_kafErr_occurred(_thread)) {
		_kafErr_format(_thread, _kafExcImportError_,
			"تحميل مكتبة %R غير موجودة في النظام.الوحدات",
			_name);
	}

	return m;
}


static bool resolve_moduleAlias(const char* _name,
	const ModuleAlias* _aliases, const char** _alias) { // 2713
	const ModuleAlias* entry{};
	for (entry = _aliases; ; entry++) {
		if (entry->name == nullptr) {
			/* It isn't an alias. */
			return false;
		}
		if (strcmp(_name, entry->name) == 0) {
			if (_alias != nullptr) {
				*_alias = entry->orig;
			}
			return true;
		}
	}
}



enum FrozenStatus { // 2820
	Frozen_Okay,
	Frozen_Bad_Name,
	Frozen_Not_Found,
	Frozen_Disabled,
	Frozen_Excluded,

	Frozen_Invalid,
};


static const Frozen* lookup_frozen(const char* name) { // 2865
	const Frozen* p{};
	for (p = _kafImportFrozenBootstrap_; ; p++) {
		if (p->name == nullptr) {
			// We hit the end-of-list sentinel value.
			break;
		}
		if (strcmp(name, p->name) == 0) {
			return p;
		}
	}

	// Prefer custom modules, if any.  Frozen stdlib modules can be
	// disabled here by setting "code" to nullptr in the array entry.
	//if (_kafImportFrozenModules_ != nullptr) { 
	//	for (p = _kafImportFrozenModules_; ; p++) {
	//		if (p->name == nullptr) {
	//			break;
	//		}
	//		if (strcmp(name, p->name) == 0) {
	//			return p;
	//		}
	//	}
	//}
	//// Frozen stdlib modules may be disabled.
	//if (use_frozen()) {
	//	for (p = _kafImportFrozenStdlib_; ; p++) {
	//		if (p->name == nullptr) {
	//			break;
	//		}
	//		if (strcmp(name, p->name) == 0) {
	//			return p;
	//		}
	//	}
	//	for (p = _kafImportFrozenTest_; ; p++) {
	//		if (p->name == nullptr) {
	//			break;
	//		}
	//		if (strcmp(name, p->name) == 0) {
	//			return p;
	//		}
	//	}
	//}
	return nullptr;
}


class FrozenInfo { // 2913
public:
	KafObject* nameobj{};
	const char* data{};
	KafSizeT size{};
	bool isPackage{};
	bool isAlias{};
	const char* origname{};
};


static FrozenStatus find_frozen(KafObject* nameobj, FrozenInfo* info) { // 2922
	if (info != nullptr) {
		memset(info, 0, sizeof(*info));
	}

	if (nameobj == nullptr or nameobj == KAF_NONE) {
		return FrozenStatus::Frozen_Bad_Name;
	}
	const char* name = kafUStr_asUTF8(nameobj);
	if (name == nullptr) {
		kafErr_clear();
		return FrozenStatus::Frozen_Bad_Name;
	}

	const Frozen* p = lookup_frozen(name);
	if (p == nullptr) {
		return FrozenStatus::Frozen_Not_Found;
	}
	if (info != nullptr) {
		info->nameobj = nameobj;  // borrowed
		info->data = (const char*)p->code;
		info->size = p->size;
		info->isPackage = p->isPackage;
		if (p->size < 0) {
			// backward compatibility with negative size values
			info->size = -(p->size);
			info->isPackage = true;
		}
		info->origname = name;
		info->isAlias = resolve_moduleAlias(name, _kafImportFrozenAliases_,
			&info->origname);
	}
	if (p->code == nullptr) {
		/* It is frozen but marked as un-importable. */
		return FrozenStatus::Frozen_Excluded;
	}
	if (p->code[0] == '\0' or p->size == 0) {
		/* Does not contain executable code. */
		return FrozenStatus::Frozen_Invalid;
	}
	return FrozenStatus::Frozen_Okay;
}

static KafObject* unmarshal_frozenCode(KafInterpreter* _interp,
	FrozenInfo* _info) { // 2971
	KafObject* co = kafMarshal_readObjectFromString(_info->data, _info->size);
	if (co == nullptr) {
		/* Does not contain executable code. */
		kafErr_clear();
		//set_frozenError(FROZEN_INVALID, _info->nameobj);
		return nullptr;
	}
	if (!KAFCODE_CHECK(co)) {
		// We stick with TypeError for backward compatibility.
		//kafErr_format(_kafExcTypeError_,
		//	"frozen object %R is not a code object",
		//	_info->nameobj);
		KAF_DECREF(co);
		return nullptr;
	}
	return co;
}

KafIntT kafImport_importFrozenModuleObject(KafObject* name) { // 2998
	KafThread* tstate = _kafThread_get();
	KafObject* co{}, * m{}, * d = nullptr;
	KafIntT err{};

	FrozenInfo info{};
	FrozenStatus status = find_frozen(name, &info);
	if (status == FrozenStatus::Frozen_Not_Found or status == FrozenStatus::Frozen_Disabled) {
		return 0;
	}
	else if (status == FrozenStatus::Frozen_Bad_Name) {
		return 0;
	}
	else if (status != FrozenStatus::Frozen_Okay) {
		//set_frozenError(status, name);
		return -1;
	}
	co = unmarshal_frozenCode(tstate->interpreter, &info);
	if (co == nullptr) {
		return -1;
	}
	if (info.isPackage) {
		/* Set __path__ to the empty list */
		KafObject* l{};
		m = import_addModule(tstate, name);
		if (m == nullptr)
			goto err_return;
		d = kafModule_getDict(m);
		l = kafList_new(0);
		if (l == nullptr) {
			KAF_DECREF(m);
			goto err_return;
		}
		err = kafDict_setItemString(d, "__مسار__", l);
		KAF_DECREF(l);
		KAF_DECREF(m);
		if (err != 0)
			goto err_return;
	}
	d = moduleDict_forExec(tstate, name);
	if (d == nullptr) {
		goto err_return;
	}
	m = execCode_inModule(tstate, name, d, co);
	if (m == nullptr) {
		goto err_return;
	}
	KAF_DECREF(m);
	/* Set __origname__ . */
	KafObject* origname;
	if (info.origname) {
		origname = kafUStr_fromString(info.origname);
		if (origname == nullptr) {
			goto err_return;
		}
	}
	else {
		origname = KAF_NEWREF(KAF_NONE);
	}
	err = kafDict_setItemString(d, "__الاسم_الاصل__", origname); // __origname__
	KAF_DECREF(origname);
	if (err != 0) {
		goto err_return;
	}
	KAF_DECREF(d);
	KAF_DECREF(co);
	return 1;

err_return:
	KAF_XDECREF(d);
	KAF_DECREF(co);
	return -1;
}


KafIntT kafImport_importFrozenModule(const char* _name) { // 3074
	KafObject* nameobj{};
	KafIntT ret{};
	nameobj = kafUStr_internFromString(_name);
	if (nameobj == nullptr)
		return -1;
	ret = kafImport_importFrozenModuleObject(nameobj);
	KAF_DECREF(nameobj);
	return ret;
}


static KafObject* bootstrap_imp(KafThread* _thread) { // 3096
	KafObject* spec{}; //* kaf
	KafObject* mod{}; //* kaf

	KafObject* name = kafUStr_fromString("_ورد");
	if (name == nullptr) {
		return nullptr;
	}

	KafObject* attrs = kaf_buildValue("{sO}", "اسم", name);
	if (attrs == nullptr) {
		goto error;
	}
	spec = kafNamespace_new(attrs);
	KAF_DECREF(attrs);
	if (spec == nullptr) {
		goto error;
	}

	// Create the _imp module from its definition.
	mod = create_builtin(_thread, name, spec);
	KAF_CLEAR(name);
	KAF_DECREF(spec);
	if (mod == nullptr) {
		goto error;
	}

	// Execute the _imp module: call imp_module_exec().
	if (exec_builtinOrDynamic(mod) < 0) {
		KAF_DECREF(mod);
		goto error;
	}
	return mod;

error:
	KAF_XDECREF(name);
	return nullptr;
}


static KafIntT init_importLib(KafThread* tstate, KafObject* sysmod) { // 3150

	KafInterpreter* interp = tstate->interpreter;
	KafIntT verbose = _kafInterpreterState_getConfig(interp)->verbose;

	// استورد مكتبة_الاستيراد بنسختها المصرفة, _مكتبة_استيراد_مصرفة.
	//if (verbose) {
	//	kafSys_formatStderr("استورد _مكتبة_استيراد_مصرفة # مصرفة\n");
	//}
	if (kafImport_importFrozenModule("_مكتبة_استيراد_مصرفة") <= 0) { // _frozen_importlib
		return -1;
	}

	KafObject* importlib = kafImport_addModuleRef("_مكتبة_استيراد_مصرفة");
	if (importlib == nullptr) {
		return -1;
	}
	IMPORTLIB(interp) = importlib;

	// Import the _imp module

	KafObject* impMod = bootstrap_imp(tstate);
	if (impMod == nullptr) {
		return -1;
	}
	if (_kafImport_setModuleString("_ورد", impMod) < 0) {
		KAF_DECREF(impMod);
		return -1;
	}

	// Install importlib as the implementation of import
	KafObject* value = kafObject_callMethod(importlib, "_ثبت",
		"OO", sysmod, impMod);
	KAF_DECREF(impMod);
	if (value == nullptr) {
		return -1;
	}
	KAF_DECREF(value);

	return 0;
}

static KafIntT init_importlibExternal(KafInterpreter* _interp) { // 3207
	KafObject* value{};
	value = kafObject_callMethod(IMPORTLIB(_interp),
		"_ثبت_مستوردات_الخارج", "");
	if (value == nullptr) {
		return -1;
	}
	KAF_DECREF(value);
	return 0;
}

KafIntT _kafImport_initDefaultImportFunc(KafInterpreter* _interp) { // 3338
	// Get the __import__ function
	KafObject* importFunc{};
	if (kafDict_getItemStringRef(_interp->builtins, "__استورد__", &importFunc) <= 0) {
		return -1;
	}
	IMPORT_FUNC(_interp) = importFunc;
	return 0;
}

KafIntT _kafImport_isDefaultImportFunc(KafInterpreter* _interp,
	KafObject* _func) { // 3350
	return _func == IMPORT_FUNC(_interp);
}

/* Import a module, either built-in, frozen, or external, and return
its module object WITH INCREMENTED REFERENCE COUNT */

KafObject* kafImport_importModule(const char* _name) { // 3376
	KafObject* pname{};
	KafObject* result{};

	pname = kafUStr_fromString(_name);
	if (pname == nullptr)
		return nullptr;
	result = kafImport_import(pname);
	KAF_DECREF(pname);
	return result;
}


static void remove_importLibFrames(KafThread* _thread) { // 3415
	const char *importlibFilename = "<مصرف Importlib._bootstrap>";
	const char *externalFilename = "<مصرف Importlib._bootstrap_external>";
	const char *removeFrames = "_استدعي_بدون_إطار";
	KafIntT alwaysTrim = 0;
	KafIntT inImportlib = 0;
	KafObject** prevLink, **outerLink = nullptr;
	KafObject* baseTB = nullptr;

	/* Synopsis: if it's an ImportError, we trim all importlib chunks
	from the traceback. We always trim chunks
	which end with a call to "_استدعي_بدون_إطار". */

	KafObject *exc = _kafErr_getRaisedException(_thread);
	if (exc == nullptr or _kafInterpreterState_getConfig(_thread->interpreter)->verbose) {
		goto done;
	}

	if (kafType_isSubType(KAF_TYPE(exc), (KafTypeObject*)_kafExcImportError_)) {
		alwaysTrim = 1;
	}

	baseTB = kafException_getTraceback(exc);
	prevLink = &baseTB;
	KafObject* tb; tb = baseTB;
	while (tb != nullptr) {
		KafTracebackObject *traceback = (KafTracebackObject*)tb;
		KafObject *next = (KafObject*)traceback->next;
		KafFrameObject *frame = traceback->frame;
		KafCodeObject *code = kafFrame_getCode(frame);
		KafIntT nowInImportlib{};

		//* kaf
		// here we use kafUStr_equalToUTF8 instade of _kafUStr_equalToASCIIString
		// because the name contains unicode "Arabic" letters
		nowInImportlib = kafUStr_equalToUTF8(code->filename, importlibFilename)
			or
			kafUStr_equalToUTF8(code->filename, externalFilename);
		if (nowInImportlib and !inImportlib) {
			/* This is the link to this chunk of importlib tracebacks */
			outerLink = prevLink;
		}
		inImportlib = nowInImportlib;

		if (inImportlib and
			(alwaysTrim or
				kafUStr_equalToUTF8(code->name, removeFrames))) {
			KAF_XSETREF(*outerLink, KAF_XNEWREF(next));
			prevLink = outerLink;
		}
		else {
			prevLink = (KafObject**) &traceback->next;
		}
		KAF_DECREF(code);
		tb = next;
	}
	if (baseTB == nullptr) {
		baseTB = KAF_NONE;
		KAF_INCREF(KAF_NONE);
	}
	kafException_setTraceback(exc, baseTB);
done:
	KAF_XDECREF(baseTB);
	_kafErr_setRaisedException(_thread, exc);
}


static KafObject* resolve_name(KafThread* _thread,
	KafObject* _name, KafObject* _globals, KafIntT _level) { // 3482
	KafObject* absName{};
	KafObject* package{};
	KafObject* spec{};
	KafSizeT last_dot{};
	KafObject* base{};
	KafIntT level_up{};

	if (_globals == nullptr) {
		_kafErr_setString(_thread, _kafExcKeyError_, "'__اسم__' ليس في اسماء_عامة");
		goto error;
	}
	if (!KAFDICT_CHECK(_globals)) {
		_kafErr_setString(_thread, _kafExcTypeError_, "اسماء_عامة يجب أن تكون فهرس");
		goto error;
	}
	if (kafDict_getItemRef(_globals, &KAF_STR(__package__), &package) < 0) {
		goto error;
	}
	if (package == KAF_NONE) {
		KAF_DECREF(package);
		package = nullptr;
	}
	if (kafDict_getItemRef(_globals, &KAF_STR(__spec__), &spec) < 0) {
		goto error;
	}

	if (package != nullptr) {
		if (!KAFUSTR_CHECK(package)) {
			_kafErr_setString(_thread, _kafExcTypeError_,
				"متغير الحزمة يجب أن يكون نص");
			goto error;
		}
		else if (spec != nullptr and spec != KAF_NONE) {
			KafIntT equal{};
			KafObject* parent = kafObject_getAttr(spec, &KAF_STR(Parent));
			if (parent == nullptr) {
				goto error;
			}

			equal = kafObject_richCompareBool(package, parent, KAF_EQ);
			KAF_DECREF(parent);
			if (equal < 0) {
				goto error;
			}
			else if (equal == 0) {
				//if (kafErr_warnEx(_kafExcDeprecationWarning_,
				//	"__package__ != __spec__.parent", 1) < 0) {
				//	goto error;
				//}
			}
		}
	}
	else if (spec != nullptr and spec != KAF_NONE) {
		package = kafObject_getAttr(spec, &KAF_STR(Parent));
		if (package == nullptr) {
			goto error;
		}
		else if (!KAFUSTR_CHECK(package)) {
			_kafErr_setString(_thread, _kafExcTypeError_,
				"__خصائص__.الوالد يجب أن تكون نص");
			goto error;
		}
	}
	else {
		//if (kafErr_warnEx(_kafExcImportWarning_,
		//	"can't resolve package from __spec__ or __package__, "
		//	"falling back on __name__ and __path__", 1) < 0) {
		//	goto error;
		//}

		if (kafDict_getItemRef(_globals, &KAF_STR(__name__), &package) < 0) {
			goto error;
		}
		if (package == nullptr) {
			_kafErr_setString(_thread, _kafExcKeyError_,
				"'__اسم__' ليس في الاسماء العامة");
			goto error;
		}

		if (!KAFUSTR_CHECK(package)) {
			_kafErr_setString(_thread, _kafExcTypeError_,
				"__اسم__ يجب أن يكون نص");
			goto error;
		}

		KafIntT haspath = kafDict_contains(_globals, &KAF_STR(__path__));
		if (haspath < 0) {
			goto error;
		}
		if (!haspath) {
			KafSizeT dot{};

			dot = kafUStr_findChar(package, '.',
				0, KAFUSTR_GET_LENGTH(package), -1);
			if (dot == -2) {
				goto error;
			}
			else if (dot == -1) {
				goto no_parent_error;
			}
			KafObject* substr = kafUStr_subString(package, 0, dot);
			if (substr == nullptr) {
				goto error;
			}
			KAF_SETREF(package, substr);
		}
	}

	last_dot = KAFUSTR_GET_LENGTH(package);
	if (last_dot == 0) {
		goto no_parent_error;
	}

	for (level_up = 1; level_up < _level; level_up += 1) {
		last_dot = kafUStr_findChar(package, '.', 0, last_dot, -1);
		if (last_dot == -2) {
			goto error;
		}
		else if (last_dot == -1) {
			_kafErr_setString(_thread, _kafExcImportError_,
				"تمت محاولة استيراد نسبي يتجاوز أعلى مستوى "
				"للحزمة");
			goto error;
		}
	}

	KAF_XDECREF(spec);
	base = kafUStr_subString(package, 0, last_dot);
	KAF_DECREF(package);
	if (base == nullptr or KAFUSTR_GET_LENGTH(_name) == 0) {
		return base;
	}

	absName = kafUStr_fromFormat("%U.%U", base, _name);
	KAF_DECREF(base);
	return absName;

no_parent_error:
	_kafErr_setString(_thread, _kafExcImportError_,
		"محاولة استيراد نسبي "
		"ضمن والد حزمة غير معروف");

error:
	KAF_XDECREF(spec);
	KAF_XDECREF(package);
	return nullptr;
}


static KafObject* import_findAndLoad(KafThread* tstate, KafObject* abs_name) { // 3633
	KafObject* mod = nullptr;
	KafInterpreter* interp = tstate->interpreter;
	//KafIntT import_time = _kafInterpreterState_getConfig(interp)->importTime;
//#define import_level FIND_AND_LOAD(interp).importLevel
//#define accumulated FIND_AND_LOAD(interp).accumulated

	//KafTimeT t1 = 0, accumulated_copy = accumulated;

	KafObject* sysPath = kafSys_getObject("مسار"); // Path
	KafObject* sysMetaPath = kafSys_getObject("مسار_التعريف"); // meta_path
	KafObject* sysPathHooks = kafSys_getObject("خطافات_المسار"); // path_hooks
	//if (_kafSys_audit(tstate, "import", "OOOOO",
	//	abs_name, KAF_NONE, sysPath ? sysPath : KAF_NONE,
	//	sysMetaPath ? sysMetaPath : KAF_NONE,
	//	sysPathHooks ? sysPathHooks : KAF_NONE) < 0) {
	//	return nullptr;
	//}


//	if (import_time) {
//#define header FIND_AND_LOAD(interp).header
//		if (header) {
//			fputs("import time: self [us] | cumulative | imported package\n",
//				stderr);
//			header = 0;
//		}
//#undef header
//
//		import_level++;
//		// ignore error: don't block import if reading the clock fails
//		(void)kafTime_perfCounterRaw(&t1);
//		accumulated = 0;
//	}

	mod = kafObject_callMethodObjArgs(IMPORTLIB(interp), &KAF_STR(_findAndLoad),
		abs_name, IMPORT_FUNC(interp), nullptr);

	//if (import_time) {
	//	KafTimeT t2;
	//	(void)kafTime_perfCounterRaw(&t2);
	//	KafTimeT cum = t2 - t1;

	//	import_level--;
	//	fprintf(stderr, "import time: %9ld | %10ld | %*s%s\n",
	//		(long)_kafTime_asMicroseconds(cum - accumulated, KafTime_Round_Ceiling),
	//		(long)_kafTime_asMicroseconds(cum, KafTime_Round_Ceiling),
	//		import_level * 2, "", kafUStr_asUTF8(abs_name));

	//	accumulated = accumulated_copy + cum;
	//}

	return mod;
#undef import_level
#undef accumulated
}


KafObject* kafImport_importModuleLevelObject(KafObject* name, KafObject* globals,
	KafObject* locals, KafObject* fromlist, KafIntT level) { // 3688
 
	KafThread* thread = _kafThread_get();
	KafObject* absName = nullptr;
	KafObject* finalMod = nullptr;
	KafObject* mod = nullptr;
	KafObject* package = nullptr;
	KafInterpreter* interp = thread->interpreter;
	KafIntT hasFrom{};

	if (name == nullptr) {
		_kafErr_setString(thread, _kafExcValueError_, "اسم الوحدة فارغ");
		goto error;
	}

	if (!KAFUSTR_CHECK(name)) {
		//_kafErr_setString(tstate, _kafExcTypeError_,
		//	"module name must be a string");
		goto error;
	}
	if (level < 0) {
		//_kafErr_setString(tstate, _kafExcValueError_, "level must be >= 0");
		goto error;
	}

	if (level > 0) {
		absName = resolve_name(thread, name, globals, level);
		if (absName == nullptr)
			goto error;
	}
	else {  /* level == 0 */
		if (KAFUSTR_GET_LENGTH(name) == 0) {
			_kafErr_setString(thread, _kafExcValueError_, "اسم وحدة فارغ");
			goto error;
		}
		absName = KAF_NEWREF(name);
	}

	mod = import_getModule(thread, absName);
	if (mod == nullptr and _kafErr_occurred(thread)) {
		goto error;
	}

	if (mod != nullptr and mod != KAF_NONE) {
		//if (import_ensureInitialized(thread->interpreter, mod, absName) < 0) {
		//	goto error;
		//}
	}
	else {
		KAF_XDECREF(mod);
		mod = import_findAndLoad(thread, absName);

		if (mod == nullptr) {
			goto error;
		}
	}

	hasFrom = 0;
	if (fromlist != nullptr and fromlist != KAF_NONE) {
		hasFrom = kafObject_isTrue(fromlist);
		if (hasFrom < 0)
			goto error;
	}
	if (!hasFrom) {
		KafSizeT len = KAFUSTR_GET_LENGTH(name);
		if (level == 0 or len > 0) {
			KafSizeT dot{};

			dot = kafUStr_findChar(name, '.', 0, len, 1);
			if (dot == -2) {
				goto error;
			}

			if (dot == -1) {
				/* No dot in module name, simple exit */
				finalMod = KAF_NEWREF(mod);
				goto error;
			}

			if (level == 0) {
				KafObject* front = kafUStr_subString(name, 0, dot);
				if (front == nullptr) {
					goto error;
				}

				finalMod = kafImport_importModuleLevelObject(front, nullptr, nullptr, nullptr, 0);
				KAF_DECREF(front);
			}
			else {
				KafSizeT cut_off = len - dot;
				KafSizeT abs_name_len = KAFUSTR_GET_LENGTH(absName);
				KafObject* to_return = kafUStr_subString(absName, 0,
					abs_name_len - cut_off);
				if (to_return == nullptr) {
					goto error;
				}

				finalMod = import_getModule(thread, to_return);
				KAF_DECREF(to_return);
				if (finalMod == nullptr) {
					if (!_kafErr_occurred(thread)) {
						_kafErr_format(thread, _kafExcKeyError_,
							"%R ليس في النظام.وحدات كما يجب أن يكون",
							to_return);
					}
					goto error;
				}
			}
		}
		else {
			finalMod = KAF_NEWREF(mod);
		}
	}
	else {
		KafIntT hasPath = kafObject_hasAttrWithError(mod, &KAF_STR(__path__));
		if (hasPath < 0) {
			goto error;
		}
		if (hasPath) {
			finalMod = kafObject_callMethodObjArgs(
				IMPORTLIB(interp), &KAF_STR(_handleFromList),
				mod, fromlist, IMPORT_FUNC(interp), nullptr);
		}
		else {
			finalMod = KAF_NEWREF(mod);
		}
	}

error:
	KAF_XDECREF(absName);
	KAF_XDECREF(mod);
	KAF_XDECREF(package);
	if (finalMod == nullptr) {
		remove_importLibFrames(thread);
	}
	return finalMod;
}



KafObject* kafImport_importModuleLevel(const char* name, KafObject* globals,
	KafObject* locals, KafObject* fromlist, KafIntT level) { // 3847
	KafObject* nameobj{}, * mod{};
	nameobj = kafUStr_fromString(name);
	if (nameobj == nullptr)
		return nullptr;
	mod = kafImport_importModuleLevelObject(nameobj, globals, locals,
		fromlist, level);
	KAF_DECREF(nameobj);
	return mod;
}



KafObject* kafImport_import(KafObject* _moduleName) { // 3888
	KafThread* thread = _kafThread_get();
	KafObject* globals = nullptr;
	KafObject* import = nullptr;
	KafObject* builtins = nullptr;
	KafObject* r = nullptr;

	KafObject* fromList = kafList_new(0);
	if (fromList == nullptr) {
		goto err;
	}

	/* Get the builtins from current globals */
	globals = kafEval_getGlobals();
	if (globals != nullptr) {
		KAF_INCREF(globals);
		builtins = kafObject_getItem(globals, &KAF_ID(__builtins__));
		if (builtins == nullptr)
			goto err;
	}
	else {
		/* No globals -- use standard builtins, and fake globals */
		builtins = kafImport_importModuleLevel("الضمنيات",
			nullptr, nullptr, nullptr, 0);
		if (builtins == nullptr) {
			goto err;
		}
		globals = kaf_buildValue("{OO}", &KAF_ID(__builtins__), builtins);
		if (globals == nullptr)
			goto err;
	}

	/* Get the __import__ function from the builtins */
	if (KAFDICT_CHECK(builtins)) {
	import = kafObject_getItem(builtins, &KAF_STR(__import__));
		if (import == nullptr) {
			_kafErr_setObject(thread, _kafExcKeyError_, &KAF_STR(__import__));
		}
	}
	else {
	import = kafObject_getAttr(builtins, &KAF_STR(__import__));
	}
	if (import == nullptr)
		goto err;

	/* Call the __import__ function with the proper argument list
	   Always use absolute import here.
	   Calling for side-effect of import. */
	r = kafObject_callFunction(import, "OOOOi", _moduleName, globals,
		globals, fromList, 0, nullptr);
	if (r == nullptr)
		goto err;
	KAF_DECREF(r);

	r = import_getModule(thread, _moduleName);
	if (r == nullptr and !_kafErr_occurred(thread)) {
		_kafErr_setObject(thread, _kafExcKeyError_, _moduleName);
	}

err:
	KAF_XDECREF(globals);
	KAF_XDECREF(builtins);
	KAF_XDECREF(import);
	KAF_XDECREF(fromList);

	return r;
}



// kaf
KafStatus _kafImport_init() { // 3954

	if (INITTABLE != nullptr) {
		return KAFSTATUS_ERR("تمت تهيئة حالة الاستيراد العامة بالفعل"); //* kaf
	}

	KafStatus status = KAFSTATUS_OK();

	if (initBuildin_modulesTable() != 0) {
		status = kafStatus_noMemory();
	}


	return status;
}









KafStatus _kafImport_initCore(KafThread* _thread,
	KafObject* _sysmod, KafIntT _importLib) { // 4026
	// XXX Initialize here: interp->modules and interp->importFunc.
	// XXX Initialize here: sys.modules and sys.مسار_التعريف.

	if (_importLib) {
		if (init_importLib(_thread, _sysmod) < 0) {
			return KAFSTATUS_ERR("failed to initialize importlib");
		}
	}

	return KAFSTATUS_OK();
}



KafStatus _kafImport_initExternal(KafThread* _thread) { // 4133
	KafIntT verbose = _kafInterpreterState_getConfig(_thread->interpreter)->verbose;

	// XXX Initialize here: النظام.خطافات_المسار and النظام.مخبأ_مستورد_المسار.

	if (init_importlibExternal(_thread->interpreter) != 0) {
		_kafErr_print(_thread);
		return KAFSTATUS_ERR("external importer setup failed");
	}

	//if (init_zipImport(_thread, verbose) != 0) {
	//	kafErr_print();
	//	return KAFSTATUS_ERR("initializing zipimport failed");
	//}

	return KAFSTATUS_OK();
}


KafObject* _kafImport_getModuleAttr(KafObject* _modName,
	KafObject* _attrName) { // 4173
	KafObject* mod = kafImport_import(_modName);
	if (mod == nullptr) {
		return nullptr;
	}
	KafObject* result = kafObject_getAttr(mod, _attrName);
	KAF_DECREF(mod);
	return result;
}

KafObject* _kafImport_getModuleAttrString(const char* _modName,
	const char* _attrName) { // 4177
	KafObject* pmodname = kafUStr_fromString(_modName);
	if (pmodname == nullptr) {
		return nullptr;
	}
	KafObject* pattrname = kafUStr_fromString(_attrName);
	if (pattrname == nullptr) {
		KAF_DECREF(pmodname);
		return nullptr;
	}
	KafObject* result = _kafImport_getModuleAttr(pmodname, pattrname);
	KAF_DECREF(pattrname);
	KAF_DECREF(pmodname);
	return result;
}




static KafObject* _imp_createBuiltin(KafObject* _module,
	KafObject* _spec) { // 4299
	KafThread* thread = _kafThread_get();

	KafObject* name = kafObject_getAttrString(_spec, "اسم");
	if (name == nullptr) {
		return nullptr;
	}

	if (!KAFUSTR_CHECK(name)) {
		kafErr_format(_kafExcTypeError_,
			"الاسم يجب أن يكون من نوع نص, وليس %.200s",
			KAF_TYPE(name)->name);
		KAF_DECREF(name);
		return nullptr;
	}

	KafObject* mod = create_builtin(thread, name, _spec);
	KAF_DECREF(name);
	return mod;
}


static KafObject* _imp_extensionSuffixesImpl(KafObject* _module) { // 4330
	KafObject* list{};

	list = kafList_new(0);
	if (list == nullptr)
		return nullptr;
#ifdef HAVE_DYNAMIC_LOADING
	const char* suffix;
	unsigned int index = 0;

	while ((suffix = _kafImportDynLoadFiletab_[index])) {
		KafObject* item = kafUStr_fromString(suffix);
		if (item == nullptr) {
			KAF_DECREF(list);
			return nullptr;
		}
		if (kafList_append(list, item) < 0) {
			KAF_DECREF(list);
			KAF_DECREF(item);
			return nullptr;
		}
		KAF_DECREF(item);
		index += 1;
	}
#endif
	return list;
}


static KafObject* _imp_findFrozenImpl(KafObject* _module,
	KafObject* _name, KafIntT _withdata) { // 4405
	FrozenInfo info{};
	FrozenStatus status = find_frozen(_name, &info);
	if (status == FrozenStatus::Frozen_Not_Found or status == FrozenStatus::Frozen_Disabled) {
		return KAF_NONE;
	}
	else if (status == FrozenStatus::Frozen_Bad_Name) {
		return KAF_NONE;
	}
	else if (status != FrozenStatus::Frozen_Okay) {
		//set_frozenError(status, _name);
		return nullptr;
	}

	KafObject* data = nullptr;
	if (_withdata) {
		data = kafMemoryView_fromMemory((char *)info.data, info.size, KAFBUF_READ);
		if (data == nullptr) {
			return nullptr;
		}
	}

	KafObject* origname = nullptr;
	if (info.origname != nullptr and info.origname[0] != '\0') {
		origname = kafUStr_fromString(info.origname);
		if (origname == nullptr) {
			KAF_XDECREF(data);
			return nullptr;
		}
	}

	KafObject* result = kafTuple_pack(3, data ? data : KAF_NONE,
		info.isPackage ? KAF_TRUE : KAF_FALSE,
		origname ? origname : KAF_NONE);
	KAF_XDECREF(origname);
	KAF_XDECREF(data);
	return result;
}

static KafObject* _imp_getFrozenObjectImpl(KafObject* _module,
	KafObject* _name, KafObject* _dataObj) { // 4457
	FrozenInfo info = { 0 };
	KafBuffer buf = { 0 };
	if (kafObject_checkBuffer(_dataObj)) {
		if (kafObject_getBuffer(_dataObj, &buf, KAFBUF_SIMPLE) != 0) {
			return nullptr;
		}
		info.data = (const char*)buf.buf;
		info.size = buf.len;
	}
	else if (_dataObj != KAF_NONE) {
		//_kafArg_badArgument("اجلب_كائن_مصرف", "argument 2", "bytes", _dataObj);
		return nullptr;
	}
	else {
		FrozenStatus status = find_frozen(_name, &info);
		if (status != FrozenStatus::Frozen_Okay) {
			//set_frozenError(status, _name);
			return nullptr;
		}
	}

	if (info.nameobj == nullptr) {
		info.nameobj = _name;
	}
	if (info.size == 0) {
		/* Does not contain executable code. */
		//set_frozenError(FrozenStatus::Frozen_Invalid, _name);
		return nullptr;
	}

	KafInterpreter* interp = _kafInterpreter_get();
	KafObject* codeobj = unmarshal_frozenCode(interp, &info);
	if (_dataObj != KAF_NONE) {
		kafBuffer_release(&buf);
	}
	return codeobj;
}

static KafObject* _imp_isBuiltinImpl(KafObject* _module,
	KafObject* _name) { // 4531
	return kafLong_fromLong(is_builtin(_name));
}

static KafObject* _imp_isFrozenImpl(KafObject* _module,
	KafObject* _name) { // 4547
	FrozenInfo info{};
	FrozenStatus status = find_frozen(_name, &info);
	if (status != FrozenStatus::Frozen_Okay) {
		KAF_RETURN_FALSE;
	}
	KAF_RETURN_TRUE;
}



#ifdef HAVE_DYNAMIC_LOADING // 4628

static KafObject* _imp_createDynamicImpl(KafObject* module,
	KafObject* spec, KafObject* file) { // 4640
	KafObject* mod{};
	KafThread* tstate = _kafThread_get();

	class KafExtModuleLoaderInfo info{};
	if (_kafExtModule_loaderInfoInitFromSpec(&info, spec) < 0) {
		return nullptr;
	}

	class ExtensionsCacheValue* cached = nullptr;
	mod = import_findExtension(tstate, &info, &cached);
	if (mod != nullptr) {
		goto finally;
	}
	else if (_kafErr_occurred(tstate)) {
		goto finally;
	}
	/* Otherwise it must be multi-phase init or the first time it's loaded. */

	if (cached != nullptr) {
		/* For now we clear the cache and move on. */
		_extensions_cacheDelete(info.path, info.name);
	}

	//if (kafSys_audit("استورد", "OOOOO", info.name, info.filename,
	//	KAF_NONE, KAF_NONE, KAF_NONE) < 0) {
	//	goto finally;
	//}

	FILE* fp;
	if (file != nullptr) {
		fp = _kaf_fOpenObj(info.filename, "r");
		if (fp == nullptr) {
			goto finally;
		}
	}
	else {
		fp = nullptr;
	}

	KafModInitFunction p0; p0 = _kafImport_getModInitFunc(&info, fp);
	if (p0 == nullptr) {
		goto finally;
	}

	//_kafEval_enableGILTransient(tstate);

	mod = import_runExtension(
		tstate, p0, &info, spec, get_modulesDict(tstate, true));

	//if (_kafImport_checkGILForModule(mod, info.name) < 0) {
	//	KAF_CLEAR(mod);
	//	goto finally;
	//}

	// XXX Shouldn't this happen in the error cases too (i.e. in "finally")?
	if (fp) {
		fclose(fp);
	}

	finally:
	_kafExtModule_loaderInfoClear(&info);
	return mod;
}



static KafIntT _imp_execDynamicImpl(KafObject* _module,
	KafObject* _mod) { // 4738
	return exec_builtinOrDynamic(_mod);
}

#endif // 4746

static KafIntT _imp_execBuiltinImpl(KafObject* _module,
	KafObject* _mod) { // 4757
	return exec_builtinOrDynamic(_mod);
}


static KafObject* _imp_printImpl(KafObject* module, KafObject* msg) { //* kaf //* todo //* delete
	KafThread* thread = _kafThread_get();
	KafObject* file = _kafSys_getAttr(thread, &KAF_ID(Stderr));
	if (file == nullptr) {
		kafErr_setString(_kafExcRuntimeError_, "مفقود النظام.الإخراج");
		return nullptr;
	}

	KafIntT err = 0;

	err = kafFile_writeString(" ", file);
	if (err) {
		return nullptr;
	}
	err = kafFile_writeObject(msg, file, KAF_PRINT_RAW);
	if (err) {
		return nullptr;
	}

	kafFile_writeString("\n", file);
	return KAF_NONE;
}

static KafMethodDef _impMethods_[] = { // 4788
	_IMP_EXTENSION_SUFFIXES_METHODDEF
	//_IMP_LOCK_HELD_METHODDEF
	//_IMP_ACQUIRE_LOCK_METHODDEF
	//_IMP_RELEASE_LOCK_METHODDEF
	_IMP_FIND_FROZEN_METHODDEF
	_IMP_GET_FROZEN_OBJECT_METHODDEF
	//_IMP_IS_FROZEN_PACKAGE_METHODDEF
	_IMP_CREATE_BUILTIN_METHODDEF
	//_IMP_INIT_FROZEN_METHODDEF
	_IMP_IS_BUILTIN_METHODDEF
	_IMP_IS_FROZEN_METHODDEF
	//_IMP__FROZEN_MODULE_NAMES_METHODDEF
	//_IMP__OVERRIDE_FROZEN_MODULES_FOR_TESTS_METHODDEF
	//_IMP__OVERRIDE_MULTI_INTERP_EXTENSIONS_CHECK_METHODDEF
	_IMP_CREATE_DYNAMIC_METHODDEF
	_IMP_EXEC_DYNAMIC_METHODDEF
	_IMP_EXEC_BUILTIN_METHODDEF
	//_IMP__FIX_CO_FILENAME_METHODDEF
	//_IMP_SOURCE_HASH_METHODDEF
	_IMP_PRINT //* kaf //* delete //* todo
	{nullptr, nullptr}  /* sentinel */
};


/*
 _ورد
 تعني وررِد
 اي أصل كلمة استورد
*/
static KafModuleDef _impModule_ = { // 4838
	.base = KAFMODULEDEF_HEAD_INIT,
	.name = "_ورد", // _imp
	.size = 0,
	.methods = _impMethods_,
	//.slots = _impSlots_,
};


//* kaf
KafObject* kafInit__imp(void) { // 4847
	return kafModuleDef_init(&_impModule_);
}


