#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_Eval.h"
#include "KafCore_Object.h"
#include "KafCore_Errors.h"
#include "KafCore_State.h"




static KafObject* cfunction_vectorCallFastCall(KafObject*,
	KafObject* const*, KafUSizeT, KafObject*); // 18

static KafObject* cfunction_vectorCallFastCallKeywords(KafObject*,
	KafObject* const*, KafUSizeT, KafObject*); // 20

static KafObject* cfunction_vectorCallFastCallKeyWordsMethod(KafObject*,
	KafObject* const*, KafUSizeT, KafObject*); // 22

static KafObject* cfunction_vectorCallNoArgs(KafObject*,
	KafObject* const*, KafUSizeT, KafObject*); // 24

static KafObject* cfunction_vectorCallO(KafObject*,
	KafObject* const*, KafUSizeT, KafObject*); // 26

static KafObject* cfunction_call(KafObject*,
	KafObject*, KafObject*); // 28





KafObject* kafCPPMethod_new(KafMethodDef* _ml,
	KafObject* _self, KafObject* _module, KafTypeObject* _cls) { // 44
	/* Figure out correct vectorcall function to use */
	VectorCallFunc vectorCall{};
	switch (_ml->flags & (METHOD_VARARGS | METHOD_FASTCALL | METHOD_NOARGS |
		METHOD_O | METHOD_KEYWORDS | METHOD_METHOD))
	{
	case METHOD_VARARGS:
	case METHOD_VARARGS | METHOD_KEYWORDS:
		vectorCall = nullptr;
		break;
	case METHOD_FASTCALL:
		vectorCall = cfunction_vectorCallFastCall;
		break;
	case METHOD_FASTCALL | METHOD_KEYWORDS:
		vectorCall = cfunction_vectorCallFastCallKeywords;
		break;
	case METHOD_NOARGS:
		vectorCall = cfunction_vectorCallNoArgs;
		break;
	case METHOD_O:
		vectorCall = cfunction_vectorCallO;
		break;
	case METHOD_METHOD | METHOD_FASTCALL | METHOD_KEYWORDS:
		vectorCall = cfunction_vectorCallFastCallKeyWordsMethod;
		break;
	default:
		kafErr_format(_kafExcSystemError_,
			"الدالة %s(): استدعاء أعلام غير مناسب", _ml->name);
		return nullptr;
	}

	KafCPPFunctionObject* op_ = nullptr;

	if (_ml->flags & METHOD_METHOD) {
		if (!_cls) {
			kafErr_setString(_kafExcSystemError_,
				"محاولة إنشاء KafCPPMethod مع METHOD_METHOD "
				"علم وليس صنف");
			return nullptr;
		}
		KafCPPMethodObject* om = KAFOBJECT_GC_NEW(KafCPPMethodObject, &_kafCPPMethodType_);
		if (om == nullptr) {
			return nullptr;
		}
		om->class_ = (KafTypeObject*)KAF_NEWREF(_cls);
		op_ = (KafCPPFunctionObject*)om;
	}
	else {
		if (_cls) {
			kafErr_setString(_kafExcSystemError_,
				"محاولة إنشاء KafCPPFunction مع صنف "
				"ولكن ليس علم METHOD_METHOD");
			return nullptr;
		}
		op_ = KAFOBJECT_GC_NEW(KafCPPFunctionObject, &_kafCPPFunctionType_);
		if (op_ == nullptr) {
			return nullptr;
		}
	}

	op_->weakRefList = nullptr;
	op_->ml_ = _ml;
	op_->self = KAF_XNEWREF(_self);
	op_->module_ = KAF_XNEWREF(_module);
	op_->vectorCall = vectorCall;
	KAFOBJECT_GC_TRACK(op_);
	return (KafObject*)op_;
}





static KafObject* meth_get_qualname__(KafObject* _self, void* _closure) { // 217
	KafCPPFunctionObject* m = KAFCPPFUNCTIONOBJECT_CAST(_self);
	if (m->self == nullptr or KAFMODULE_CHECK(m->self)) {
		return kafUStr_fromString(m->ml_->name);
	}

	KafObject* type = KAFTYPE_CHECK(m->self) ? m->self : (KafObject*)KAF_TYPE(m->self);

	KafObject* typeQualname = kafObject_getAttr(type, &KAF_STR(__qualname__));
	if (typeQualname == nullptr)
		return nullptr;

	if (!KAFUSTR_CHECK(typeQualname)) {
		kafErr_setString(_kafExcTypeError_, "<method>.__class__."
			"__اسم_مميز__ is not a unicode object");
		KAF_XDECREF(typeQualname);
		return nullptr;
	}

	KafObject* res = kafUStr_fromFormat("%S.%s", typeQualname, m->ml_->name);
	KAF_DECREF(typeQualname);
	return res;
}


static KafGetSetDef _methGetSets_[] = { // 273
	//{"__اسم__", meth_get_name__, nullptr, nullptr},
	{"__اسم_مميز__", meth_get_qualname__, nullptr, nullptr},
	//{"__self__", meth_get_self__, nullptr, nullptr},
	{0}
};



KafTypeObject _kafCPPFunctionType_ = { // 332
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "دالة_او_صفة_مضمنة",
	.basicSize = sizeof(KafCPPFunctionObject),
	.vectorCallOffset = offsetof(KafCPPFunctionObject, vectorCall),
	.call = cfunction_call,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	KAF_TPFLAGS_HAVE_VECTORCALL,
	.weakListOffset = offsetof(KafCPPFunctionObject, weakRefList),
	.getSet = _methGetSets_,
};



KafTypeObject _kafCPPMethodType_ = { // 368
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "صفة_مضمنة",
	.basicSize = sizeof(KafCPPMethodObject),
	.base = &_kafCPPFunctionType_,
};


static inline KafIntT cfunction_checkKWArgs(KafThread* tstate,
	KafObject* func, KafObject* kwnames) { // 382
	if (kwnames and KAFTUPLE_GET_SIZE(kwnames)) {
		KafObject* funcstr = _kafObject_functionStr(func);
		if (funcstr != nullptr) {
			//_kafErr_format(tstate, _kafExcTypeError_,
			//	"%U takes no keyword arguments", funcstr);
			KAF_DECREF(funcstr);
		}
		return -1;
	}
	return 0;
}



typedef void (*FuncPtr)(void);

static inline FuncPtr cfunction_enterCall(KafThread* _thread, KafObject* _func) { // 401
	if (_kaf_enterRecursiveCallThread(_thread, " while calling a Kaf object")) {
		return nullptr;
	}
	return (FuncPtr)KAFCPPFUNCTION_GET_FUNCTION(_func);
}


static KafObject* cfunction_vectorCallFastCall(KafObject* _func,
	KafObject* const* _args, KafUSizeT _nargsf, KafObject* _kwnames) { // 411
	KafThread* thread = _kafThread_get();
	if (cfunction_checkKWArgs(thread, _func, _kwnames)) {
		return nullptr;
	}
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	KafCPPFunctionFast meth = (KafCPPFunctionFast)
		cfunction_enterCall(thread, _func);
	if (meth == nullptr) {
		return nullptr;
	}
	KafObject* result = meth(KAFCPPFUNCTION_GET_SELF(_func), _args, nargs);
	_kaf_leaveRecursiveCallThread(thread);
	return result;
}



static KafObject* cfunction_vectorCallFastCallKeywords(KafObject* _func,
	KafObject* const* _args, KafUSizeT _nargsf, KafObject* _kwnames) { // 430
	KafThread* tstate = _kafThread_get();
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	KafCPPFunctionFastWithKeywords meth = (KafCPPFunctionFastWithKeywords)
		cfunction_enterCall(tstate, _func);
	if (meth == nullptr) {
		return nullptr;
	}
	KafObject* result = meth(KAFCPPFUNCTION_GET_SELF(_func), _args, nargs, _kwnames);
	_kaf_leaveRecursiveCallThread(tstate);
	return result;
}


static KafObject* cfunction_vectorCallFastCallKeyWordsMethod(KafObject* _func,
	KafObject* const* _args, KafUSizeT _nargsf, KafObject* _kwnames) { // 446
	KafThread* thread = _kafThread_get();
	KafTypeObject* cls = KAFCPPFUNCTION_GET_CLASS(_func);
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	KafCPPMethod meth = (KafCPPMethod)cfunction_enterCall(thread, _func);
	if (meth == nullptr) {
		return nullptr;
	}
	KafObject* result = meth(KAFCPPFUNCTION_GET_SELF(_func), cls, _args, nargs, _kwnames);
	_kaf_leaveRecursiveCallThread(thread);
	return result;
}


static KafObject* cfunction_vectorCallNoArgs(KafObject* _func,
	KafObject* const* _args, KafUSizeT _nargsf, KafObject* _kwnames) { // 462
	KafThread* thread = _kafThread_get();
	if (cfunction_checkKWArgs(thread, _func, _kwnames)) {
		return nullptr;
	}
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (nargs != 0) {
		KafObject* funcstr = _kafObject_functionStr(_func);
		if (funcstr != nullptr) {
			//_kafErr_format(thread, _kafExcTypeError_,
			//	"%U takes no arguments (%zd given)", funcstr, nargs);
			//KAF_DECREF(funcstr);
		}
		return nullptr;
	}
	KafCPPFunction meth = (KafCPPFunction)cfunction_enterCall(thread, _func);
	if (meth == nullptr) {
		return nullptr;
	}
	KafObject* result = KAFCPPFUNCTION_TRAMPOLINECALL(
		meth, KAFCPPFUNCTION_GET_SELF(_func), nullptr);
	_kaf_leaveRecursiveCallThread(thread);
	return result;
}




static KafObject* cfunction_vectorCallO(KafObject* _func, KafObject* const* _args,
	KafUSizeT _nargsf, KafObject* _kwnames) { // 490
	KafThread* thread = _kafThread_get();
	if (cfunction_checkKWArgs(thread, _func, _kwnames)) {
		return nullptr;
	}
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (nargs != 1) {
		KafObject* funcstr = _kafObject_functionStr(_func);
		if (funcstr != nullptr) {
			_kafErr_format(thread, _kafExcTypeError_,
				"%U تستهلك فقط معامل واحد (تم تمرير %zd)", funcstr, nargs);
			KAF_DECREF(funcstr);
		}
		return nullptr;
	}
	KafCPPFunction meth = (KafCPPFunction)cfunction_enterCall(thread, _func);
	if (meth == nullptr) {
		return nullptr;
	}
	KafObject* result = KAFCPPFUNCTION_TRAMPOLINECALL(
		meth, KAFCPPFUNCTION_GET_SELF(_func), _args[0]);
	_kaf_leaveRecursiveCallThread(thread);
	return result;
}





static KafObject* cfunction_call(KafObject* func,
	KafObject* args, KafObject* kwargs) { // 530
	KafThread* tstate = _kafThread_get();

	KafIntT flags = KAFCPPFUNCTION_GET_FLAGS(func);
	if (!(flags & METHOD_VARARGS)) {
		return kafVectorCall_call(func, args, kwargs);
	}

	KafCPPFunction meth = KAFCPPFUNCTION_GET_FUNCTION(func);
	KafObject* self = KAFCPPFUNCTION_GET_SELF(func);

	KafObject* result{};
	if (flags & METHOD_KEYWORDS) {
		result = KAFCPPFUNCTIONWITHKEYWORDS_TRAMPOLINECALL(
			(*(KafCPPFunctionWithKeywords)(void(*)(void))meth),
			self, args, kwargs);
	}
	else {
		if (kwargs != nullptr and KAFDICT_GET_SIZE(kwargs) != 0) {
			//_kafErr_format(tstate, _kafExcTypeError_,
			//	"%.200s() takes no keyword arguments",
			//	((KafCPPFunctionObject*)func)->ml_->name);
			return nullptr;
		}
		result = KAFCPPFUNCTION_TRAMPOLINECALL(meth, self, args);
	}
	return _kaf_checkFunctionResult(tstate, func, result, nullptr);
}
