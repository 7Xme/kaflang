#include "kaf.h"

#include "KafCore_Frame.h"
#include "KafCore_Function.h"
#include "KafCore_GlobalObjects.h"
#include "KafCore_Compile.h"
#include "KafCore_Intrinsics.h"
#include "KafCore_Errors.h"
#include "KafCore_Runtime.h"
#include "KafCore_SysModule.h"






static KafObject* no_intrinsic1(KafThread* _thread, KafObject* _unused) { // 18
	_kafErr_setString(_thread, _kafExcSystemError_, "خطأ في وظيفة جوهرية");
	return nullptr;
}


static KafIntT import_allFrom(KafThread* _thread,
	KafObject* _locals, KafObject* _v) { // 38
	KafObject* all{}, * dict{}, * name{}, * value{};
	KafIntT skip_leading_underscores = 0;
	KafIntT pos{}, err{};

	if (kafObject_getOptionalAttr(_v, &KAF_STR(__all__), &all) < 0) {
		return -1; /* Unexpected error */
	}
	if (all == nullptr) {
		if (kafObject_getOptionalAttr(_v, &KAF_STR(__dict__), &dict) < 0) {
			return -1;
		}
		if (dict == nullptr) {
			_kafErr_setString(_thread, _kafExcImportError_,
				"الكائن من-استورد-* لا يملك __فهرس__ ولا __كل__");
			return -1;
		}
		all = kafMapping_keys(dict);
		KAF_DECREF(dict);
		if (all == nullptr)
			return -1;
		skip_leading_underscores = 1;
	}

	for (pos = 0, err = 0; ; pos++) {
		name = kafSequence_getItem(all, pos);
		if (name == nullptr) {
			if (!_kafErr_exceptionMatches(_thread, _kafExcIndexError_)) {
				err = -1;
			}
			else {
				_kafErr_clear(_thread);
			}
			break;
		}
		if (!KAFUSTR_CHECK(name)) {
			KafObject* modname = kafObject_getAttr(_v, &KAF_STR(__name__));
			if (modname == nullptr) {
				KAF_DECREF(name);
				err = -1;
				break;
			}
			if (!KAFUSTR_CHECK(modname)) {
				_kafErr_format(_thread, _kafExcTypeError_,
					"الوحدة __اسم__ يجب أن تكون نص, وليس %.100s",
					KAF_TYPE(modname)->name);
			}
			else {
				_kafErr_format(_thread, _kafExcTypeError_,
					"%s في %U.%s يجب أن تكون نص, وليس %.100s",
					skip_leading_underscores ? "مفتاح" : "عنصر",
					modname,
					skip_leading_underscores ? "__فهرس__" : "__كل__",
					KAF_TYPE(name)->name);
			}
			KAF_DECREF(modname);
			KAF_DECREF(name);
			err = -1;
			break;
		}
		if (skip_leading_underscores) {
			if (KAFUSTR_READ_CHAR(name, 0) == '_') {
				KAF_DECREF(name);
				continue;
			}
		}
		value = kafObject_getAttr(_v, name);
		if (value == nullptr)
			err = -1;
		else if (KAFDICT_CHECKEXACT(_locals))
			err = kafDict_setItem(_locals, name, value);
		else
			err = kafObject_setItem(_locals, name, value);
		KAF_DECREF(name);
		KAF_XDECREF(value);
		if (err < 0)
			break;
	}
	KAF_DECREF(all);
	return err;
}

static KafObject* import_star(KafThread* _thread,
	KafObject* _from) { // 122
	KafInterpreterFrame* frame = _thread->currentFrame;

	KafObject* locals = _kafFrame_getLocals(frame);
	if (locals == nullptr) {
		_kafErr_setString(_thread, _kafExcSystemError_,
			"لم يتم العثور على اسماء محلية اثناء 'استورد *'");
		return nullptr;
	}
	KafIntT err = import_allFrom(_thread, locals, _from);
	KAF_DECREF(locals);
	if (err < 0) {
		return nullptr;
	}
	return KAF_NONE;
}


static KafObject* stopIteration_error(KafThread* tstate, KafObject* exc) { // 141
	KafInterpreterFrame* frame = tstate->currentFrame;
	const char* msg = nullptr;
	if (kafErr_givenExceptionMatches(exc, _kafExcStopIteration_)) {
		msg = "المولد اطلق خطأ_توقف_التكرار";
		if (_kafFrame_getCode(frame)->flags & CO_ASYNC_GENERATOR) {
			msg = "المولد المتزامن اطلق خطأ_توقف_التكرار";
		}
		else if (_kafFrame_getCode(frame)->flags & CO_COROUTINE) {
			msg = "الإجراء الفرعي اطلق خطأ_توقف_التكرار";
		}
	}
	else if ((_kafFrame_getCode(frame)->flags & CO_ASYNC_GENERATOR) and
		kafErr_givenExceptionMatches(exc, _kafExcStopAsyncIteration_)) {
		/* code in `gen` raised a StopAsyncIteration error:
		raise a RuntimeError.
		*/
		msg = "المولد المتزامن اطلق خطأ_توقف_التكرار_المتزامن";
	}
	if (msg != nullptr) {
		KafObject* message = _kafUStr_fromASCII(msg, strlen(msg));
		if (message == nullptr) {
			return nullptr;
		}
		KafObject* error = kafObject_callOneArg(_kafExcRuntimeError_, message);
		if (error == nullptr) {
			KAF_DECREF(message);
			return nullptr;
		}
		kafException_setCause(error, KAF_NEWREF(exc));
		kafException_setContext(error, KAF_NEWREF(exc));
		KAF_DECREF(message);
		return error;
	}
	return KAF_NEWREF(exc);
}



static KafObject* list_toTuple(KafThread* unused, KafObject* v) { // 191
	return _kafTuple_fromArray(((KafListObject*)v)->item, KAF_SIZE(v));
}






const IntrinsicFunc1Info _kafIntrinsicsUnaryFunctions_[] = { // 209
	{ no_intrinsic1, "INTRINSIC_1_INVALID" },
	{nullptr},//{print_expr, "INTRINSIC_PRINT"},
	{import_star, "INTRINSIC_IMPORT_STAR"},
	{stopIteration_error, "INTRINSIC_STOPITERATION_ERROR"},
	{nullptr},//{_kaf_asyncGenValueWrapperNew, "INTRINSIC_ASYNC_GEN_WRAP"},
	{nullptr},//{unary_pos, "INTRINSIC_UNARY_POSITIVE"},
	{list_toTuple, "INTRINSIC_LIST_TO_TUPLE"},
	//{make_typeVar, "INTRINSIC_TYPEVAR"},
	//{_kaf_makeParamSpec, "INTRINSIC_PARAMSPEC"},
	//{_kaf_makeTypeVarTuple, "INTRINSIC_TYPEVARTUPLE"},
	//{_kaf_subScriptGeneric, "INTRINSIC_SUBSCRIPT_GENERIC"},
	//{ _kaf_makeTypeAlias, "INTRINSIC_TYPEALIAS" },
};
