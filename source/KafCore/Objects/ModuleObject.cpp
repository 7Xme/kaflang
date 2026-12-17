#include "kaf.h"

#include "KafCore_Dict.h"
#include "KafCore_Interpreter.h"
#include "KafCore_Import.h"
#include "KafCore_ModSupport.h"
#include "KafCore_ModuleObject.h"
#include "KafCore_Object.h"
#include "KafCore_ObjectDeferred.h" // هذا التضمين غير ضروري ويجب حذفه مع التقدم في البرنامج

#include "OSDefs.h"


// 18
#define KAFMODULE_CAST(_op) \
    (KAF_CAST(KafModuleObject*, _op))

static KafMemberDef _moduleMembers_[] = {
	{"__فهرس__", KAF_T_OBJECT, offsetof(KafModuleObject, dict), KAF_READONLY},
	{0}
};


KafTypeObject _kafModuleDefType_ = { // 24
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "تعريف-الوحدة",
	.basicSize = sizeof(KafModuleDef),
	.itemSize = 0,
};








KafObject* kafModuleDef_init(KafModuleDef* _def) { // 45
	if (_def->base.index == 0) {
		KAF_SET_REFCNT(_def, 1);
		KAF_SET_TYPE(_def, &_kafModuleDefType_);
		_def->base.index = kafImport_getNextModuleIndex();
	}
	return (KafObject*)_def;
}


static KafIntT module_initDict(KafModuleObject* mod, KafObject* md_dict,
	KafObject* name, KafObject* doc) { // 57
	if (doc == nullptr)
		doc = KAF_NONE;

	if (kafDict_setItem(md_dict, &KAF_STR(__name__), name) != 0)
		return -1;
	if (kafDict_setItem(md_dict, &KAF_ID(__doc__), doc) != 0)
		return -1;
	if (kafDict_setItem(md_dict, &KAF_STR(__package__), KAF_NONE) != 0)
		return -1;
	if (kafDict_setItem(md_dict, &KAF_STR(__loader__), KAF_NONE) != 0)
		return -1;
	if (kafDict_setItem(md_dict, &KAF_STR(__spec__), KAF_NONE) != 0)
		return -1;
	if (KAFUSTR_CHECKEXACT(name)) {
		KAF_XSETREF(mod->name, KAF_NEWREF(name));
	}

	return 0;
}


static KafModuleObject* newModule_noTrack(KafTypeObject* mt) { // 82
	KafModuleObject* m{};
	m = (KafModuleObject*)kafType_allocNoTrack(mt, 0);
	if (m == nullptr) return nullptr;

	m->def = nullptr;
	m->state = nullptr;
	m->weaklist = nullptr;
	m->name = nullptr;
	m->dict = kafDict_new();
	if (m->dict == nullptr) {
		KAF_DECREF(m);
		return nullptr;
	}
	return m;
}


static void track_module(KafModuleObject* _m) { // 107
	_kafDict_enablePerThreadRefcounting(_m->dict);

	kafObject_setDeferredRefcount((KafObject*)_m);
	kafObject_gcTrack(_m);
}

static KafObject* new_module(KafTypeObject* _mt,
	KafObject* _args, KafObject* _kws) { // 116
	KafModuleObject* m = newModule_noTrack(_mt);
	if (m != nullptr) {
		track_module(m);
	}
	return (KafObject*)m;
}

KafObject* kafModule_newObject(KafObject* _name) { // 121
	KafModuleObject* m = newModule_noTrack(&_kafModuleType_);
	if (m == nullptr) return nullptr;

	if (module_initDict(m, m->dict, _name, nullptr) != 0)
		goto fail;
	track_module(m);
	return (KafObject*)m;

fail:
	KAF_DECREF(m);
	return nullptr;
}




KafObject* kafModule_new(const char* name) { // 137
	KafObject* nameObj{}, * module{};
	nameObj = kafUStr_fromString(name);
	if (nameObj == nullptr)
		return nullptr;
	module = kafModule_newObject(nameObj);
	KAF_DECREF(nameObj);
	return module;
}



static KafIntT addMethods_toObject(KafObject* _module,
	KafObject* _name, KafMethodDef* _functions) { // 169
	KafObject* func{};
	KafMethodDef* fdef{};

	for (fdef = _functions; fdef->name != nullptr; fdef++) {
		if ((fdef->flags & METHOD_CLASS) or
			(fdef->flags & METHOD_STATIC)) {
			//kafErr_setString(_kafExcValueError_,
			//	"module functions cannot set"
			//	" METH_CLASS or METH_STATIC");
			return -1;
		}
		func = KAFCPPFUNCTION_NEWEX(fdef, (KafObject*)_module, _name);
		if (func == nullptr) {
			return -1;
		}
		kafObject_setDeferredRefcount(func);
		if (kafObject_setAttrString(_module, fdef->name, func) != 0) {
			KAF_DECREF(func);
			return -1;
		}
		KAF_DECREF(func);
	}

	return 0;
}


KafObject* kafModule_createInitialized(KafModuleDef* _module) { // 209

	const char* name{};
	KafModuleObject* m{};

	if (!kafModuleDef_init(_module)) return nullptr;

	name = _module->name;
	if (_module->slots) {
		// error
		return nullptr;
	}
	name = kafImport_resolveNameWithPackageContext(name);

	m = (KafModuleObject*)kafModule_new(name);
	if (m == nullptr) return nullptr;

	if (_module->size > 0) {
		m->state = kafMem_dataAlloc(_module->size);
		if (!m->state) {
			//kafErr_noMemory();
			KAF_DECREF(m);
			return nullptr;
		}
		memset(m->state, 0, _module->size);
	}

	if (_module->methods != nullptr) {
		if (kafModule_addFunctions((KafObject*)m, _module->methods) != 0) {
			KAF_DECREF(m);
			return nullptr;
		}
	}
	m->def = _module;
	m->gil = KAF_MOD_GIL_USED;

	return (KafObject*)m;
}







KafObject* kafModule_fromDefAndSpec2(KafModuleDef* _def,
	KafObject* _spec, KafIntT _moduleApiVersion) { // 266
	KafModuleDefSlot* curSlot{};
	KafObject* (*create)(KafObject*, KafModuleDef*) = nullptr;
	KafObject* nameobj{};
	KafObject* m = nullptr;
	KafIntT has_multiple_interpreters_slot = 0;
	void* multiple_interpreters = (void*)0;
	KafIntT has_gil_slot = 0;
	void* gil_slot = KAF_MOD_GIL_USED;
	KafIntT has_execution_slots = 0;
	const char* name{};
	KafIntT ret{};
	KafInterpreter* interp = _kafInterpreter_get();

	kafModuleDef_init(_def);

	nameobj = kafObject_getAttrString(_spec, "اسم");
	if (nameobj == nullptr) {
		return nullptr;
	}
	name = kafUStr_asUTF8(nameobj);
	if (name == nullptr) {
		goto error;
	}

	//if (!check_apiVersion(name, module_api_version)) {
	//	goto error;
	//}

	if (_def->size < 0) {
		kafErr_format(
			_kafExcSystemError_,
			"الوحدة %s: الحجم يجب أن لا يكون ذو قيمة سالبة للتهيئة متعددة المراحل",
			name);
		goto error;
	}

	for (curSlot = _def->slots; curSlot and curSlot->slot; curSlot++) {
		switch (curSlot->slot) {
		case KAF_MOD_CREATE:
			if (create) {
				kafErr_format(
					_kafExcSystemError_,
					"الوحدة %s لديها عدة خانات إنشاء",
					name);
				goto error;
			}
			create = (KafObject * (*)(KafObject*, KafModuleDef*))curSlot->value; //* kaf

			break;
		case KAF_MOD_EXEC:
			has_execution_slots = 1;
			break;
		case KAF_MOD_MULTIPLE_INTERPRETERS:
			if (has_multiple_interpreters_slot) {
				kafErr_format(
					_kafExcSystemError_,
					"الوحدة %s تمتلك أكثر من خانة 'مفسرات متعددة'",
					name);
				goto error;
			}
			multiple_interpreters = curSlot->value;
			has_multiple_interpreters_slot = 1;
			break;
		case KAF_MOD_GIL:
			if (has_gil_slot) {
				kafErr_format(
					_kafExcSystemError_,
					"الوحدة %s تمتلك أكثر من خانة 'قفل عام'"
					"(ميزة ملغاة - راجع فريق كاف)",
					name);
				goto error;
			}
			gil_slot = curSlot->value;
			has_gil_slot = 1;
			break;
		default:
			kafErr_format(
				_kafExcSystemError_,
				"الوحدة %s تستخدم رقم تعريف خانة غير معروفة %i",
				name, curSlot->slot);
			goto error;
		}
	}

	if (!has_multiple_interpreters_slot) {
		multiple_interpreters = KAF_MOD_MULTIPLE_INTERPRETERS_SUPPORTED;
	}
	//if (multiple_interpreters == KAF_MOD_MULTIPLE_INTERPRETERS_NOT_SUPPORTED) {
	//	if (!kaf_isMainInterpreter(interp)
	//		and _kafImport_checkSubinterpIncompatibleExtensionAllowed(name) < 0)
	//	{
	//		goto error;
	//	}
	//}
	//else if (multiple_interpreters != KAF_MOD_PER_INTERPRETER_GIL_SUPPORTED
	//	and interp->eval.ownGil
	//	and !kaf_isMainInterpreter(interp)
	//	and _kafImport_checkSubinterpIncompatibleExtensionAllowed(name) < 0)
	//{
	//	goto error;
	//}

	if (create) {
		m = create(_spec, _def);
		if (m == nullptr) {
			if (!kafErr_occurred()) {
				kafErr_format(
					_kafExcSystemError_,
					"فشل إنشاء الوحدة %s بدون ضبط خطأ",
					name);
			}
			goto error;
		}
		else {
			if (kafErr_occurred()) {
				//_kafErr_formatFromCause(
				//	_kafExcSystemError_,
				//	"creation of module %s raised unreported exception",
				//	name);
				goto error;
			}
		}
	}
	else {
		m = kafModule_newObject(nameobj);
		if (m == nullptr) {
			goto error;
		}
	}

	if (KAFMODULE_CHECK(m)) {
		((KafModuleObject*)m)->state = nullptr;
		((KafModuleObject*)m)->def = _def;
		((KafModuleObject*)m)->gil = gil_slot;
	}
	else {
		if (_def->size > 0 or _def->traverse or _def->clear or _def->free) {
			kafErr_format(
				_kafExcSystemError_,
				"الوحدة %s ليست كائن وحدة, ولكن تقوم بطلب حالة الوحدة",
				name);
			goto error;
		}
		if (has_execution_slots) {
			kafErr_format(
				_kafExcSystemError_,
				"الوحدة %s تحدد خانات التنفيذ, ولكنها لم تنشئ "
				"نسخة لـ ModuleType",
				name);
			goto error;
		}
	}

	if (_def->methods != nullptr) {
		ret = addMethods_toObject(m, nameobj, _def->methods);
		if (ret != 0) {
			goto error;
		}
	}

	//if (def->doc != nullptr) {
	//	ret = kafModule_setDocString(m, def->doc);
	//	if (ret != 0) {
	//		goto error;
	//	}
	//}

	KAF_DECREF(nameobj);
	return m;

error:
	KAF_DECREF(nameobj);
	KAF_XDECREF(m);
	return nullptr;
}










KafIntT kafUnstable_moduleSetGIL(KafObject* _module, void* _gil) { // 442
	if (!KAFMODULE_CHECK(_module)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	((KafModuleObject*)_module)->gil = _gil;
	return 0;
}


KafIntT kafModule_execDef(KafObject* _module, KafModuleDef* _def) { // 460
	KafModuleDefSlot* curSlot{};
	const char* name{};
	KafIntT ret{};

	name = kafModule_getName(_module);
	if (name == nullptr) {
		return -1;
	}

	if (_def->size >= 0) {
		KafModuleObject* md = (KafModuleObject*)_module;
		if (md->state == nullptr) {
			md->state = kafMem_dataAlloc(_def->size ? _def->size : 1); //* kaf
			if (!md->state) {
				//kafErr_noMemory();
				return -1;
			}
			memset(md->state, 0, _def->size);
		}
	}

	if (_def->slots == nullptr) {
		return 0;
	}

	for (curSlot = _def->slots; curSlot and curSlot->slot; curSlot++) {
		switch (curSlot->slot) {
		case KAF_MOD_CREATE:
			/* handled in kafModule_fromDefAndSpec2 */
			break;
		case KAF_MOD_EXEC:
			ret = ((KafIntT(*)(KafObject*))curSlot->value)(_module);
			if (ret != 0) {
				if (!kafErr_occurred()) {
					kafErr_format(
						_kafExcSystemError_,
						"فشل تنفيذ الوحدة %s بدون ضبط خطأ",
						name);
				}
				return -1;
			}
			if (kafErr_occurred()) {
				//_kafErr_formatFromCause(
				//	_kafExcSystemError_,
				//	"execution of module %s raised unreported exception",
				//	name);
				return -1;
			}
			break;
		case KAF_MOD_MULTIPLE_INTERPRETERS:
		case KAF_MOD_GIL:
			/* handled in kafModule_fromDefAndSpec2 */
			break;
		default:
			kafErr_format(
				_kafExcSystemError_,
				"الوحدة %s تمت تهيئتها بخانة غير معروفة %i",
				name, curSlot->slot);
			return -1;
		}
	}
	return 0;
}




KafIntT kafModule_addFunctions(KafObject* _m,
	KafMethodDef* _functions) { // 523
	KafIntT res{};
	KafObject* name = kafModule_getNameObject(_m);
	if (name == nullptr) {
		return -1;
	}

	res = addMethods_toObject(_m, name, _functions);
	KAF_DECREF(name);
	return res;
}


KafObject* kafModule_getDict(KafObject* _m) { // 551
	if (!KAFMODULE_CHECK(_m)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	return _kafModule_getDict(_m);  // borrowed reference
}


KafObject* kafModule_getNameObject(KafObject* _mod) { // 561
	KafObject* name{};

	if (!KAFMODULE_CHECK(_mod)) {
		//kafErr_badArgument();
		return nullptr;
	}
	KafObject* dict = ((KafModuleObject*)_mod)->dict;  // borrowed reference
	if (dict == nullptr or !KAFDICT_CHECK(dict)) {
		goto error;
	}
	// name
	if (kafDict_getItemRef(dict, &KAF_STR(__name__), &name) <= 0) {
		// error or not found
		goto error;
	}
	if (!KAFUSTR_CHECK(name)) {
		KAF_DECREF(name);
		goto error;
	}
	return name;

error:
	if (!kafErr_occurred()) {
		kafErr_setString(_kafExcSystemError_, "وحدة بدون اسم");
	}
	return nullptr;
}


const char* kafModule_getName(KafObject* _m) { // 596
	KafObject* name = kafModule_getNameObject(_m);
	if (name == nullptr) {
		return nullptr;
	}
	KAF_DECREF(name);   /* module dict has still a reference */
	return kafUStr_asUTF8(name);
}


KafObject* kafModule_getFilenameObject(KafObject* _mod) { // 602
	KafObject* fileobj{};

	if (!KAFMODULE_CHECK(_mod)) {
		//KAFERR_BADARGUMENT();
		return nullptr;
	}
	KafObject* dict = ((KafModuleObject*)_mod)->dict;  // borrowed reference
	if (dict == nullptr) {
		goto error;
	}
	if (kafDict_getItemRef(dict, &KAF_ID(__file__), &fileobj) <= 0) {
		// error or not found
		goto error;
	}
	if (!KAFUSTR_CHECK(fileobj)) {
		KAF_DECREF(fileobj);
		goto error;
	}
	return fileobj;

error:
	if (!kafErr_occurred()) {
		kafErr_setString(_kafExcSystemError_, "اسم ملف الوحدة مفقود");
	}
	return nullptr;
}



#include "clinic/ModuleObject.cpp.h"



KafModuleDef* kafModule_getDef(KafObject* m) { // 650
	if (!KAFMODULE_CHECK(m)) {
		//KAFERR_BADARGUMENT();
		return nullptr;
	}
	return _kafModule_getDef(m);
}

void* kafModule_getState(KafObject* m) { // 660
	if (!KAFMODULE_CHECK(m)) {
		//KAFERR_BADARGUMENT();
		return nullptr;
	}
	return _kafModule_getState(m);
}



static KafIntT module___init__Impl(KafModuleObject* _self,
	KafObject* _name, KafObject* _doc) { // 760
	return module_initDict(_self, _self->dict, _name, _doc);
}


static void module_dealloc(KafObject* self) { // 767
	KafModuleObject* m = KAFMODULE_CAST(self);

	kafObject_gcUnTrack(m);

	KafIntT verbose = _kaf_getConfig()->verbose;
	if (verbose and m->name) {
		//kafSys_formatStderr("# destroy %U\n", m->name);
	}
	if (m->weaklist != nullptr)
		kafObject_clearWeakRefs((KafObject*)m);

	if (m->def and m->def->free
		and (m->def->size <= 0 or m->state != nullptr)) {
		m->def->free(m);
	}

	KAF_XDECREF(m->dict);
	KAF_XDECREF(m->name);
	if (m->state != nullptr)
		kafMem_dataFree(m->state);
	KAF_TYPE(m)->free((KafObject*)m);
}


static KafObject* module_repr(KafObject* self) {
	KafModuleObject* m = KAFMODULE_CAST(self);
	KafInterpreter* interp = _kafInterpreter_get();
	//return _kafImport_importLibModuleRepr(interp, (KafObject*)m);
}


KafIntT _kafModuleSpec_isInitializing(KafObject* _spec) { // 793
	if (_spec == nullptr) {
		return 0;
	}
	KafObject* value{};
	KafIntT rc = kafObject_getOptionalAttr(_spec, &KAF_STR(_initializing), &value);
	if (rc > 0) {
		rc = kafObject_isTrue(value);
		KAF_DECREF(value);
	}
	return rc;
}



KafIntT _kafModuleSpec_getFileOrigin(KafObject* _spec, KafObject** _pOrigin) { // 839
	KafObject* hasLocation = nullptr;
	KafIntT rc_ = kafObject_getOptionalAttr(_spec, &KAF_ID(HasLocation), &hasLocation);
	if (rc_ <= 0) {
		return rc_;
	}
	rc_ = kafObject_isTrue(hasLocation);
	KAF_DECREF(hasLocation);
	if (rc_ <= 0) {
		return rc_;
	}
	KafObject* origin = nullptr;
	rc_ = kafObject_getOptionalAttr(_spec, &KAF_ID(Origin), &origin);
	if (rc_ <= 0) {
		return rc_;
	}
	if (!KAFUSTR_CHECK(origin)) {
		KAF_DECREF(origin);
		return 0;
	}
	*_pOrigin = origin;
	return 1;
}

KafIntT _kafModule_isPossiblyShadowing(KafObject* _origin) { // 870
	if (_origin == nullptr) {
		return 0;
	}

	const KafConfig* config = _kaf_getConfig();
	if (config->safePath) {
		return 0;
	}

	wchar_t root[MAXPATHLEN + 1];
	KafSizeT size = kafUStr_asWideChar(_origin, root, MAXPATHLEN);
	if (size < 0) {
		return -1;
	}
	root[size] = L'\0';

	wchar_t* sep_ = wcsrchr(root, SEP);
	if (sep_ == nullptr) {
		return 0;
	}

	if (wcscmp(sep_ + 1, L"__init__.lkaf") == 0) {
		*sep_ = L'\0';
		sep_ = wcsrchr(root, SEP);
		if (sep_ == nullptr) {
			return 0;
		}
	}
	*sep_ = L'\0';

	wchar_t* sysPath0 = config->sysPath0;
	if (!sysPath0) {
		return 0;
	}

	wchar_t sysPath0Buf[MAXPATHLEN];
	if (sysPath0[0] == L'\0') {
		if (!_kaf_wGetCWD(sysPath0Buf, MAXPATHLEN)) {
			return -1;
		}
		sysPath0 = sysPath0Buf;
	}

	KafIntT result = wcscmp(sysPath0, root) == 0;
	return result;
}

KafObject* kafModule_getAttroImpl(KafModuleObject* _m,
	KafObject* _name, KafIntT _suppress) { // 921
	KafObject* attr{}, * modName{}, * getAttr{};
	KafIntT isPossiblyShadowing{};
	KafIntT isPossiblyShadowingStdLib = 0;

	attr = _kafObject_genericGetAttrWithDict((KafObject*)_m, _name, nullptr, _suppress);
	if (attr) {
		return attr;
	}
	if (_suppress == 1) {
		if (kafErr_occurred()) {
			// pass up non-AttributeError exception
			return nullptr;
		}
	}
	else {
		if (!kafErr_exceptionMatches(_kafExcAttributeError_)) {
			// pass up non-AttributeError exception
			return nullptr;
		}
		kafErr_clear();
	}
	if (kafDict_getItemRef(_m->dict, &KAF_ID(__getAttr__), &getAttr) < 0) {
		return nullptr;
	}
	if (getAttr) {
		KafObject* result = kafObject_callOneArg(getAttr, _name);
		//if (result == nullptr and _suppress == 1
		//	and kafErr_exceptionMatches(exception)
		//	) {
		//	kafErr_clear();
		//	return nullptr;
		//}
		KAF_DECREF(getAttr);
		return result;
	}
	if (_suppress == 1) {
		return nullptr;
	}
	if (kafDict_getItemRef(_m->dict, &KAF_STR(__name__), &modName) < 0) {
		return nullptr;
	}
	if (!modName or !KAFUSTR_CHECK(modName)) {
		KAF_XDECREF(modName);
		kafErr_format(_kafExcAttributeError_,
			"الوحدة لا تملك الصفة '%U'", _name);
		return nullptr;
	}
	KafObject* spec{};
	if (kafDict_getItemRef(_m->dict, &KAF_STR(__spec__), &spec) < 0) {
		KAF_DECREF(modName);
		return nullptr;
	}
	if (spec == nullptr) {
		kafErr_format(_kafExcAttributeError_,
			"الوحدة '%U' لا تملك هذه الصفة '%U'",
			modName, _name);
		KAF_DECREF(modName);
		return nullptr;
	}

	KafObject* origin = nullptr;
	if (_kafModuleSpec_getFileOrigin(spec, &origin) < 0) {
		goto done;
	}

	isPossiblyShadowing = _kafModule_isPossiblyShadowing(origin);
	if (isPossiblyShadowing < 0) {
		goto done;
	}
	isPossiblyShadowingStdLib = 0;
	if (isPossiblyShadowing) {
		KafObject* stdlibModules = kafSys_getObject("stdlib_module_names");
		if (stdlibModules and KAFANYSET_CHECK(stdlibModules)) {
			isPossiblyShadowingStdLib = kafSet_contains(stdlibModules, modName);
			if (isPossiblyShadowingStdLib < 0) {
				goto done;
			}
		}
	}

	if (isPossiblyShadowingStdLib) {
		kafErr_format(_kafExcAttributeError_,
			"الوحدة '%U' لا تحتوي على الصفة '%U' "
			"(يُنصح بإعادة تسمية '%U' لأنها تحمل نفس "
			"اسم الوحدة النمطية للمكتبة القياسية المسماة '%U' "
		  "وتمنع استيراد تلك المكتبة القياسية)",
			modName, _name, origin, modName);
	}
	else {
		KafIntT rc_ = _kafModuleSpec_isInitializing(spec);
		if (rc_ < 0) {
			goto done;
		}
		else if (rc_ > 0) {
			if (isPossiblyShadowing) {
				kafErr_format(_kafExcAttributeError_,
						"الوحدة '%U' لا تحتوي على الصفة '%U' "
							"(يُنصح بإعادة تسمية '%U' إذا كانت تحمل نفس الاسم "
							"المكتبة التي تحاول استيرادها)",
							modName, _name, origin);
			}
			else if (origin) {
				kafErr_format(_kafExcAttributeError_,
				"مهيئ بشكل جزئي "
					"الوحدة '%U' من '%U' لا تملك الصفة '%U' "
					"(على الأرجح بسبب استيراد دائري)",
					modName, origin, _name);
			}
			else {
					kafErr_format(_kafExcAttributeError_,
					"مهيئ بشكل جزئي "
						"الوحدة '%U' لا تملك الصفة '%U' "
						"(على الأرجح بسبب استيراد دائري)",
						modName, _name);
			}
		}
		else {
			//rc_ = _kafModuleSpec_isUninitializedSubModule(spec, _name);
			if (rc_ > 0) {
				kafErr_format(_kafExcAttributeError_,
				"لا يمكن الوصول إلى الوحدة الفرعية '%U' من الوحدة '%U' "
					"(على الأرجح بسبب استيراد دائري)",
					_name, modName);
			}
			else if (rc_ == 0) {
				kafErr_format(_kafExcAttributeError_,
				"الوحدة '%U' لا تملك الصفة '%U'",
					modName, _name);
			}
		}
	}

done:
	KAF_XDECREF(origin);
	KAF_DECREF(spec);
	KAF_DECREF(modName);
	return nullptr;
}


KafObject* kafModule_getAttro(KafObject* _self, KafObject* _name) { // 1065
	KafModuleObject* m = KAFMODULE_CAST(_self);
	return kafModule_getAttroImpl(m, _name, 0);
}


static KafIntT module_traverse(KafObject* _self,
	VisitProc visit, void* arg) { // 1070
	KafModuleObject* m = KAFMODULE_CAST(_self);
	if (m->def and m->def->traverse
		and (m->def->size <= 0 or m->state != nullptr)) {
		KafIntT res = m->def->traverse((KafObject*)m, visit, arg);
		if (res)
			return res;
	}
	KAF_VISIT(m->dict);
	return 0;
}



KafTypeObject _kafModuleType_ = { // 1320
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "وحدة",
	.basicSize = sizeof(KafModuleObject),
	.dealloc = (Destructor)module_dealloc,
	//.repr = module_repr,
	.getAttro = (GetAttroFunc)kafModule_getAttro,
	.setAttro = kafObject_genericSetAttr,

	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
		KAF_TPFLAGS_BASETYPE,
	.traverse = (TraverseProc)module_traverse,
	.weakListOffset = offsetof(KafModuleObject, weaklist),

	.members = _moduleMembers_,

	.dictOffset = offsetof(KafModuleObject, dict),
	.init = module___init__,
	.new_ = new_module,
	.free = kafObject_gcDel,
};
