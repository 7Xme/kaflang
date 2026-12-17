#include "kaf.h"

#include "KafCore_State.h"
#include "KafCore_Call.h"



const char* _kafHexDigits_ = "0123456789abcdef"; // 19 //* todo



KafIntT kafCodec_register(KafObject* _searchFunction) { // 29
	KafInterpreter* interp = _kafInterpreter_get();
	if (_searchFunction == nullptr) {
		//kafErr_badArgument();
		goto onError;
	}
	if (!kafCallable_check(_searchFunction)) {
		kafErr_setString(_kafExcTypeError_, "الوسيط يجب أن يكون قابل للاستدعاء");
		goto onError;
	}
	kafMutex_lock(&interp->codecs.searchPathMutex);
	KafIntT ret; ret = kafList_append(interp->codecs.searchPath, _searchFunction);
	kafMutex_unlock(&interp->codecs.searchPathMutex);
	return ret;

onError:
	return -1;
}


extern KafIntT _kaf_normalizeEncoding(const char*, char*, KafUSizeT); // 85

static KafObject* normalize_string(const char* string) { // 90
	KafUSizeT len = strlen(string);
	char* encoding;
	KafObject* v{};

	if (len > KAF_SIZET_MAX) {
		kafErr_setString(_kafExcOverflowError_, "النص كبير جداً");
		return nullptr;
	}

	encoding = (char*)kafMem_dataAlloc(len + 1);
	if (encoding == nullptr) {
		//return kafErr_noMemory();
		return nullptr; //* kaf
	}

	if (!_kaf_normalizeEncoding(string, encoding, len + 1)) {
		kafErr_setString(_kafExcRuntimeError_, "_kaf_normalizeEncoding() فشل");
		kafMem_dataFree(encoding);
		return nullptr;
	}

	v = kafUStr_fromString(encoding);
	kafMem_dataFree(encoding);
	return v;
}




KafObject* _kafCodec_lookup(const char* _encoding) { // 133

	KafSizeT len{}; //* kaf

	if (_encoding == nullptr) {
		//KAFERR_BADARGUMENT();
		return nullptr;
	}

	KafInterpreter* interp = _kafInterpreter_get();
	KafObject* v = normalize_string(_encoding);
	if (v == nullptr) {
		return nullptr;
	}

	_kafUStr_internMortal(interp, &v);

	/* First, try to lookup the name in the registry dictionary */
	KafObject* result;
	if (kafDict_getItemRef(interp->codecs.searchCache, v, &result) < 0) {
		goto onError;
	}
	if (result != nullptr) {
		KAF_DECREF(v);
		return result;
	}

	/* Next, scan the search functions in order of registration */
	len = kafList_size(interp->codecs.searchPath);
	if (len < 0)
		goto onError;
	if (len == 0) {
		//kafErr_setString(_kafExcLookupError_,
		//	"no codec search functions registered: "
		//	"can't find encoding");
		goto onError;
	}

	KafSizeT i;
	for (i = 0; i < len; i++) {
		KafObject* func;

		func = kafList_getItemRef(interp->codecs.searchPath, i);
		if (func == nullptr)
			goto onError;
		result = kafObject_callOneArg(func, v);
		KAF_DECREF(func);
		if (result == nullptr)
			goto onError;
		if (result == KAF_NONE) {
			KAF_CLEAR(result);
			continue;
		}
		if (!KAFTUPLE_CHECK(result) or KAFTUPLE_GET_SIZE(result) != 4) {
			kafErr_setString(_kafExcTypeError_,
				"دوال البحث في codec يجب أن ترجع 4 مترابطات");
			KAF_DECREF(result);
			goto onError;
		}
		break;
	}
	if (result == nullptr) {
		//kafErr_format(_kafExcLookupError_,
		//	"unknown encoding: %s", encoding);
		goto onError;
	}

	_kafUStr_internImmortal(interp, &v);

	/* Cache and return the result */
	if (kafDict_setItem(interp->codecs.searchCache, v, result) < 0) {
		KAF_DECREF(result);
		goto onError;
	}
	KAF_DECREF(v);
	return result;

onError:
	KAF_DECREF(v);
	return nullptr;
}

static KafObject* args_tuple(KafObject* object,
	const char* errors) { // 237
	KafObject* args{};

	args = kafTuple_new(1 + (errors != nullptr));
	if (args == nullptr)
		return nullptr;
	KAFTUPLE_SET_ITEM(args, 0, KAF_NEWREF(object));
	if (errors) {
		KafObject* v{};

		v = kafUStr_fromString(errors);
		if (v == nullptr) {
			KAF_DECREF(args);
			return nullptr;
		}
		KAFTUPLE_SET_ITEM(args, 1, v);
	}
	return args;
}


static KafObject* codec_makeIncrementalCodec(KafObject* _codecInfo,
	const char* _errors, const char* _attrName) { // 283
	KafObject* ret{}, * inccodec{};

	inccodec = kafObject_getAttrString(_codecInfo, _attrName);
	if (inccodec == nullptr)
		return nullptr;
	if (_errors)
		ret = kafObject_callFunction(inccodec, "s", _errors);
	else
		ret = _kafObject_callNoArgs(inccodec);
	KAF_DECREF(inccodec);
	return ret;
}

KafObject* _kafCodecInfo_getIncrementalEncoder(KafObject* _codecInfo,
	const char* _errors) { // 349
	return codec_makeIncrementalCodec(_codecInfo, _errors,
		"incrementalencoder");
}



static KafObject* _kafCodec_encodeInternal(KafObject* object,
	KafObject* encoder, const char* encoding, const char* errors) { // 398
	KafObject* args = nullptr, * result = nullptr;
	KafObject* v = nullptr;

	args = args_tuple(object, errors);
	if (args == nullptr)
		goto onError;

	result = kafObject_call(encoder, args, nullptr);
	if (result == nullptr) {
		//_kafErr_formatNote("%s with '%s' codec failed", "encoding", encoding);
		goto onError;
	}

	if (!KAFTUPLE_CHECK(result) or
		KAFTUPLE_GET_SIZE(result) != 2) {
		//kafErr_setString(_kafExcTypeError_,
		//	"encoder must return a tuple (object, integer)");
		goto onError;
	}
	v = KAF_NEWREF(KAFTUPLE_GET_ITEM(result, 0));
	/* We don't check or use the second (integer) entry. */

	KAF_DECREF(args);
	KAF_DECREF(encoder);
	KAF_DECREF(result);
	return v;

onError:
	KAF_XDECREF(result);
	KAF_XDECREF(args);
	KAF_XDECREF(encoder);
	return nullptr;
}



static KafObject* _kafCodec_decodeInternal(KafObject* object, KafObject* decoder,
	const char* encoding, const char* errors) { // 443
	KafObject* args = nullptr, * result = nullptr;
	KafObject* v{};

	args = args_tuple(object, errors);
	if (args == nullptr)
		goto onError;

	result = kafObject_call(decoder, args, nullptr);
	if (result == nullptr) {
		//_kafErr_formatNote("%s with '%s' codec failed", "decoding", encoding);
		goto onError;
	}
	if (!KAFTUPLE_CHECK(result) ||
		KAFTUPLE_GET_SIZE(result) != 2) {
		//kafErr_setString(_kafExcTypeError_,
		//	"decoder must return a tuple (object,integer)");
		goto onError;
	}
	v = KAF_NEWREF(KAFTUPLE_GET_ITEM(result, 0));
	/* We don't check or use the second (integer) entry. */

	KAF_DECREF(args);
	KAF_DECREF(decoder);
	KAF_DECREF(result);
	return v;

onError:
	KAF_XDECREF(args);
	KAF_XDECREF(decoder);
	KAF_XDECREF(result);
	return nullptr;
}




KafObject* _kafCodec_lookupTextEncoding(const char* _encoding,
	const char* _alternateCommand) { // 510
	KafObject* codec{};
	KafObject* attr{};
	KafIntT isTextCodec{};

	codec = _kafCodec_lookup(_encoding);
	if (codec == nullptr)
		return nullptr;

	if (!KAFTUPLE_CHECKEXACT(codec)) {
		if (kafObject_getOptionalAttr(codec, &KAF_ID(_isTextEncoding), &attr) < 0) {
			KAF_DECREF(codec);
			return nullptr;
		}
		if (attr != nullptr) {
			isTextCodec = kafObject_isTrue(attr);
			KAF_DECREF(attr);
			if (isTextCodec <= 0) {
				KAF_DECREF(codec);
				if (!isTextCodec)
					//kafErr_format(_kafExcLookupError_,
						//"'%.400s' is not a text encoding; "
						//"use %s to handle arbitrary codecs",
						//_encoding, _alternateCommand);
					return nullptr;
			}
		}
	}

	return codec;
}


static KafObject* codec_getItemChecked(const char* _encoding,
	const char* _alternateCommand, KafIntT _index) { // 550
	KafObject* codec{};
	KafObject* v_{};

	codec = _kafCodec_lookupTextEncoding(_encoding, _alternateCommand);
	if (codec == nullptr)
		return nullptr;

	v_ = KAF_NEWREF(KAFTUPLE_GET_ITEM(codec, _index));
	KAF_DECREF(codec);
	return v_;
}


static KafObject* _kafCodec_textEncoder(const char* encoding) { // 567
	return codec_getItemChecked(encoding, "codecs.encode()", 0);
}


static KafObject* _kafCodec_textDecoder(const char* _encoding) {
	return codec_getItemChecked(_encoding, "codecs.decode()", 1);
}

KafObject* _kafCodec_encodeText(KafObject* object,
	const char* encoding, const char* errors) { // 577
	KafObject* encoder{};

	encoder = _kafCodec_textEncoder(encoding);
	if (encoder == nullptr)
		return nullptr;

	return _kafCodec_encodeInternal(object, encoder, encoding, errors);
}


KafObject* _kafCodec_decodeText(KafObject* _object,
	const char* _encoding, const char* _errors) { // 590
	KafObject* decoder{};

	decoder = _kafCodec_textDecoder(_encoding);
	if (decoder == nullptr)
		return nullptr;

	return _kafCodec_decodeInternal(_object, decoder, _encoding, _errors);
}




KafObject* kafCodec_strictErrors(KafObject* _exc) { // 669
	if (KAFEXCEPTIONINSTANCE_CHECK(_exc))
		kafErr_setObject(KAFEXCEPTIONINSTANCE_CLASS(_exc), _exc);
	else
		kafErr_setString(_kafExcTypeError_, "codec must pass exception instance");
	return nullptr;
}

KafObject* kafCodec_ignoreErrors(KafObject* _exc) {
	KafSizeT end{};

	//if (KAFOBJECT_TYPECHECK(_exc, (KafTypeObject*)_kafExcUnicodeEncodeError_)) {
	//	if (kafUnicodeEncodeError_getEnd(_exc, &end))
	//		return nullptr;
	//}
	//else if (KAFOBJECT_TYPECHECK(_exc, (KafTypeObject*)_kafExcUnicodeDecodeError_)) {
	//	if (kafUnicodeDecodeError_getEnd(_exc, &end))
	//		return nullptr;
	//}
	//else if (KAFOBJECT_TYPECHECK(_exc, (KafTypeObject*)kafExc_unicodeTranslateError)) {
	//	if (kafUnicodeTranslateError_getEnd(_exc, &end))
	//		return nullptr;
	//}
	//else {
	//	wrong_exceptionType(_exc);
	//	return nullptr;
	//}
	//return kaf_buildValue("(Nn)", kaf_getConstant(KAF_CONSTANT_EMPTY_STR), end);
	return nullptr; //* kaf
}



static KafObject* strict_errors(KafObject* _self, KafObject* _exc) { // 1316
	return kafCodec_strictErrors(_exc);
}

static KafObject* ignore_errors(KafObject* _self, KafObject* _exc) {
	return kafCodec_ignoreErrors(_exc);
}

static KafObject* replace_errors(KafObject* _self, KafObject* _exc) {
	//return kafCodec_replaceErrors(_exc);
	return nullptr;
}

static KafObject* nameReplace_errors(KafObject* _self, KafObject* _exc) {
	//return kafCodec_nameReplaceErrors(_exc);
	return nullptr; //* kaf
}

static KafObject* surrogatePass_errors(KafObject* _self, KafObject* _exc) {
	//return kafCodec_surrogatePassErrors(_exc);
	return nullptr; //* kaf
}

static KafObject* surrogateEscape_errors(KafObject* _self, KafObject* _exc) { // 1400
	//return kafCodec_surrogateEscapeErrors(_exc);
	return nullptr; //* kaf
}

KafStatus _kafCodec_initRegistry(KafInterpreter* _interp) { // 1405
	static struct {
		const char* name;
		KafMethodDef def;
	} methods[] =
	{
		{
			"strict",
			{
				"strict_errors",
				strict_errors,
				METHOD_O,
				//KAFDOC_STR("Implements the 'strict' error handling, which "
				//		  "raises a UnicodeError on coding errors.")
			}
		},
		{
			"ignore",
			{
				"ignore_errors",
				ignore_errors,
				METHOD_O,
				//KAFDOC_STR("Implements the 'ignore' error handling, which "
				//		  "ignores malformed data and continues.")
			}
		},
		{
			"replace",
			{
				"replace_errors",
				replace_errors,
				METHOD_O,
				//KAFDOC_STR("Implements the 'replace' error handling, which "
				//		  "replaces malformed data with a replacement marker.")
			}
		},
		//{
		//	"xmlcharrefreplace",
		//	{
		//		"xmlcharrefreplace_errors",
		//		xmlcharrefreplace_errors,
		//		METHOD_O,
		//		KAFDOC_STR("Implements the 'xmlcharrefreplace' error handling, "
		//				  "which replaces an unencodable character with the "
		//				  "appropriate XML character reference.")
		//	}
		//},
		//{
		//	"backslashreplace",
		//	{
		//		"backslashreplace_errors",
		//		backslashreplace_errors,
		//		METHOD_O,
		//		KAFDOC_STR("Implements the 'backslashreplace' error handling, "
		//				  "which replaces malformed data with a backslashed "
		//				  "escape sequence.")
		//	}
		//},
		{
			"namereplace",
			{
				"namereplace_errors",
				nameReplace_errors,
				METHOD_O,
				//KAFDOC_STR("Implements the 'namereplace' error handling, "
				//		  "which replaces an unencodable character with a "
				//		  "\\N{...} escape sequence.")
			}
		},
		{
			"surrogatepass",
			{
				"surrogatepass",
				surrogatePass_errors,
				METHOD_O
			}
		},
		{
			"surrogateescape",
			{
				"surrogateescape",
				surrogateEscape_errors,
				METHOD_O
			}
		}
	};

	_interp->codecs.searchPath = kafList_new(0);
	if (_interp->codecs.searchPath == nullptr) {
		return kafStatus_noMemory();
	}
	_interp->codecs.searchCache = kafDict_new();
	if (_interp->codecs.searchCache == nullptr) {
		return kafStatus_noMemory();
	}
	_interp->codecs.errorRegistry = kafDict_new();
	if (_interp->codecs.errorRegistry == nullptr) {
		return kafStatus_noMemory();
	}
	for (KafUSizeT i = 0; i < KAF_ARRAY_LENGTH(methods); ++i) {
		KafObject* func = KAFCPPFUNCTION_NEWEX(&methods[i].def, nullptr, nullptr);
		if (func == nullptr) {
			return kafStatus_noMemory();
		}

		KafIntT res = kafDict_setItemString(_interp->codecs.errorRegistry,
			methods[i].name, func);
		KAF_DECREF(func);
		if (res < 0) {
			return kafStatus_error("Failed to insert into codec error registry");
		}
	}

	_interp->codecs.initialized = 1;

	KafObject* mod = kafImport_importModule("الترميزات");
	if (mod == nullptr) {
		return kafStatus_error("فشل استيراد مكتبة الترميزات");
	}
	KAF_DECREF(mod);

	return kafStatus_ok();
}
