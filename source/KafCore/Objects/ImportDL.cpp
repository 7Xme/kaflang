#include "kaf.h"

#include "KafCore_Call.h"


#include "KafCore_ImportDL.h"


#ifdef HAVE_DYNAMIC_LOADING // 18

#ifdef _WINDOWS
extern DLFuncPtr _kafImport_findSharedFuncptrWindows(const char*, const char*, KafObject*, FILE*);
#else
extern DLFuncPtr _kafImport_findSharedFuncptr(const char*,
	const char*, const char*, FILE*);
#endif

#endif /* HAVE_DYNAMIC_LOADING */
// 31


static const char* const _asciiOnlyPrefix_ = "kafInit"; // 38
static const char* const _nonasciiPrefix_ = "kafInitU"; // 39


static KafObject* get_encodedName(KafObject* _name,
	const char** _hookPrefix) { // 47
	KafObject* tmp;
	KafObject* encoded = nullptr;
	KafObject* modname = nullptr;
	KafSizeT nameLen{}, lastdot{};

	/* Get the short name (substring after last dot) */
	nameLen = kafUStr_getLength(_name);
	if (nameLen < 0) {
		return nullptr;
	}
	lastdot = kafUStr_findChar(_name, '.', 0, nameLen, -1);
	if (lastdot < -1) {
		return nullptr;
	}
	else if (lastdot >= 0) {
		tmp = kafUStr_subString(_name, lastdot + 1, nameLen);
		if (tmp == nullptr)
			return nullptr;
		_name = tmp;
		/* "name" now holds a new reference to the substring */
	}
	else {
		KAF_INCREF(_name);
	}

	/* Encode to ASCII or Punycode, as needed */
	encoded = kafUStr_asEncodedString(_name, "ترميز_بدائي", nullptr); // == ascii
	if (encoded != nullptr) {
		*_hookPrefix = _asciiOnlyPrefix_;
	}
	else {
		if (kafErr_exceptionMatches(_kafExcUnicodeEncodeError_)) {
			kafErr_clear();
			encoded = kafUStr_asEncodedString(_name, "ترميز_سقيم", nullptr); // == punycode
			if (encoded == nullptr) {
				goto error;
			}
			*_hookPrefix = _nonasciiPrefix_;
		}
		else {
			goto error;
		}
	}

	/* Replace '-' by '_' */
	modname = _kafObject_callMethod(encoded, &KAF_STR(Replace), "cc", '-', '_');
	if (modname == nullptr)
		goto error;

	KAF_DECREF(_name);
	KAF_DECREF(encoded);
	return encoded;
error:
	KAF_DECREF(_name);
	KAF_XDECREF(encoded);
	return nullptr;
}




void _kafExtModule_loaderInfoClear(KafExtModuleLoaderInfo* info) { // 103
	KAF_CLEAR(info->filename);
#ifndef _WINDOWS
	KAF_CLEAR(info->filenameEncoded);
#endif
	KAF_CLEAR(info->name);
	KAF_CLEAR(info->nameEncoded);
}


KafIntT _kafExtModule_loaderInfoInit(class KafExtModuleLoaderInfo* _pInfo,
	KafObject* _name, KafObject* _filename, KafExtModuleOrigin _origin) { // 114
	class KafExtModuleLoaderInfo info = {
		.origin = _origin,
	};

	if (!KAFUSTR_CHECK(_name)) {
		kafErr_setString(_kafExcTypeError_,
			"اسم الوحدة يجب أن يكون نص");
		_kafExtModule_loaderInfoClear(&info);
		return -1;
	}
	info.name = KAF_NEWREF(_name);

	info.nameEncoded = get_encodedName(info.name, &info.hookPrefix);
	if (info.nameEncoded == nullptr) {
		_kafExtModule_loaderInfoClear(&info);
		return -1;
	}

	info.newcontext = kafUStr_asUTF8(info.name);
	if (info.newcontext == nullptr) {
		_kafExtModule_loaderInfoClear(&info);
		return -1;
	}

	if (_filename != nullptr) {
		if (!KAFUSTR_CHECK(_filename)) {
			kafErr_setString(_kafExcTypeError_,
				"اسم ملف الوحدة يجب أن يكون نص");
			_kafExtModule_loaderInfoClear(&info);
			return -1;
		}
		info.filename = KAF_NEWREF(_filename);

	#ifndef _WINDOWS
		info.filenameEncoded = kafUStr_encodeFSDefault(info.filename);
		if (info.filenameEncoded == nullptr) {
			_kafExtModule_loaderInfoClear(&info);
			return -1;
		}
	#endif

		info.path = info.filename;
	}
	else {
		info.path = info.name;
	}

	*_pInfo = info;
	return 0;
}


KafIntT _kafExtModule_loaderInfoInitForBuiltin(KafExtModuleLoaderInfo* _info,
	KafObject* _name) { // 172
	KafObject* name_encoded = kafUStr_asEncodedString(_name, "utf8", nullptr); //* kaf
	if (name_encoded == nullptr) {
		return -1;
	}

	*_info = {
		.name = KAF_NEWREF(_name),
		.nameEncoded = name_encoded,
		/* We won't need filename. */
		.path = _name,
		.origin = KafExtModuleOrigin::Kaf_Ext_Module_Origin_BUILTIN,
		.hookPrefix = _asciiOnlyPrefix_,
		.newcontext = nullptr,
	};
	return 0;
}



#ifdef HAVE_DYNAMIC_LOADING
KafIntT _kafExtModule_loaderInfoInitFromSpec(
	class KafExtModuleLoaderInfo* _pInfo,
	KafObject* _spec) { // 210
	KafObject* name = kafObject_getAttrString(_spec, "اسم");
	if (name == nullptr) {
		return -1;
	}
	KafObject* filename = kafObject_getAttrString(_spec, "اساس");
	if (filename == nullptr) {
		KAF_DECREF(name);
		return -1;
	}
	/* We could also accommodate builtin modules here without much trouble. */
	KafExtModuleOrigin origin = KafExtModuleOrigin::Kaf_Ext_Module_Origin_DYNAMIC;
	KafIntT err = _kafExtModule_loaderInfoInit(_pInfo, name, filename, origin);
	KAF_DECREF(name);
	KAF_DECREF(filename);
	return err;
}
#endif /* HAVE_DYNAMIC_LOADING */



void _kafExtModule_loaderResultClear(KafExtModuleLoaderResult* res) { // 239
	*res = {0};
}




#ifdef HAVE_DYNAMIC_LOADING
KafModInitFunction _kafImport_getModInitFunc(class KafExtModuleLoaderInfo* _info,
	FILE* _fp) { // 380
	const char* name_buf = KAFBYTES_AS_STRING(_info->nameEncoded);
	DLFuncPtr exportfunc{};
#ifdef _WINDOWS
	exportfunc = _kafImport_findSharedFuncptrWindows(
		_info->hookPrefix, name_buf, _info->filename, _fp);
#else
	{
		const char* path_buf = KAFBYTES_AS_STRING(_info->filenameEncoded);
		exportfunc = _kafImport_findSharedFuncptr(
			_info->hookPrefix, name_buf, path_buf, _fp);
	}
#endif

	if (exportfunc == nullptr) {
		if (!kafErr_occurred()) {
			KafObject* msg{};
			msg = kafUStr_fromFormat(
				"الوحدة الحيوية لا تعرف  "
				"دالة استخراج الوحدة (%s_%s)",
				_info->hookPrefix, name_buf);
			if (msg != nullptr) {
				kafErr_setImportError(msg, _info->name, _info->filename);
				KAF_DECREF(msg);
			}
		}
		return nullptr;
	}

	return (KafModInitFunction)exportfunc;
}
#endif /* HAVE_DYNAMIC_LOADING */






KafIntT _kafImport_runModInitFunc(KafModInitFunction p0,
	KafExtModuleLoaderInfo* info, KafExtModuleLoaderResult* p_res) { // 416
	KafExtModuleLoaderResult res = {
		.kind = KafExtModuleKind::Kaf_Ext_Module_Kind_UNKNOWN,
	};

	/* Call the module init function. */

	const char* oldcontext = _kafImport_swapPackageContext(info->newcontext);
	KafObject* m = p0();
	_kafImport_swapPackageContext(oldcontext);

	/* Validate the result (and populate "res". */

	if (m == nullptr) {
		res.kind = KafExtModuleKind::Kaf_Ext_Module_Kind_SINGLEPHASE;
		if (kafErr_occurred()) {
			//kafExtModuleLoader_resultSetError(
			//	&res, Kaf_Ext_Module_Loader_Result_EXCEPTION);
		}
		else {
			//kafExtModuleLoader_resultSetError(
			//	&res, Kaf_Ext_Module_Loader_Result_ERR_MISSING);
		}
		goto error;
	}
	else if (kafErr_occurred()) {
		res.kind = KafExtModuleKind::Kaf_Ext_Module_Kind_SINGLEPHASE;
		//kafExtModuleLoader_resultSetError(
		//	&res, Kaf_Ext_Module_Loader_Result_ERR_UNREPORTED_EXC);
		m = nullptr;
		goto error;
	}

	if (KAF_IS_TYPE(m, nullptr)) {
		//kafExtModuleLoader_resultSetError(
		//	&res, Kaf_Ext_Module_Loader_Result_ERR_UNINITIALIZED);
		m = nullptr; /* prevent segfault in DECREF */
		goto error;
	}

	if (KAFOBJECT_TYPECHECK(m, &_kafModuleDefType_)) {
		res.kind = KafExtModuleKind::Kaf_Ext_Module_Kind_MULTIPHASE;
		res.def = (KafModuleDef*)m;
	}
	else if (info->hookPrefix == _nonasciiPrefix_) {
		res.kind = KafExtModuleKind::Kaf_Ext_Module_Kind_MULTIPHASE;
		//kafExtModuleLoader_resultSetError(
		//	&res, Kaf_Ext_Module_Loader_Result_ERR_NONASCII_NOT_MULTIPHASE);
		goto error;
	}
	else {
		res.kind = KafExtModuleKind::Kaf_Ext_Module_Kind_SINGLEPHASE;
		res.module = m;

		if (!KAFMODULE_CHECK(m)) {
			//kafExtModuleLoader_resultSetError(
			//	&res, Kaf_Ext_Module_Loader_Result_ERR_NOT_MODULE);
			goto error;
		}

		res.def = _kafModule_getDef(m);
		if (res.def == nullptr) {
			kafErr_clear();
			//kafExtModuleLoader_resultSetError(
			//	&res, Kaf_Ext_Module_Loader_Result_ERR_MISSING_DEF);
			goto error;
		}
	}

	*p_res = res;
	return 0;

error:
	KAF_CLEAR(res.module);
	res.def = nullptr;
	*p_res = res;
	p_res->err = &p_res->err_;
	return -1;
}
