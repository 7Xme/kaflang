#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Call.h"
#include "KafCore_Eval.h"
#include "KafCore_DescrObject.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"
#include "KafCore_State.h"
#include "KafCore_Tuple.h"


// 73 // kafCore_EmscriptenTrampoline
#define DESCR_SET_TRAMPOLINE_CALL(set, obj, value, closure) \
    (set)((obj), (value), (closure))

#define DESCR_GET_TRAMPOLINE_CALL(get, obj, closure) \
    (get)((obj), (closure))



static KafObject* descr_name(KafDescrObject *descr) { // 32
	if (descr->name != nullptr and KAFUSTR_CHECK(descr->name))
		return descr->name;
	return nullptr;
}


static KafIntT descr_check(KafDescrObject* descr, KafObject* obj) { // 78
	if (!KAFOBJECT_TYPECHECK(obj, descr->type)) {
		//kafErr_format(_kafExcTypeError_,
		//	"descriptor '%V' for '%.100s' objects "
		//	"doesn't apply to a '%.100s' object",
		//	descr_name((KafDescrObject*)descr), "?",
		//	descr->type->name,
		//	KAF_TYPE(obj)->name);
		return -1;
	}
	return 0;
}

static KafObject* classMethod_get(KafObject* self, KafObject* obj, KafObject* type) { // 93
	KafMethodDescrObject* descr = (KafMethodDescrObject*)self;
	/* Ensure a valid type.  Class methods ignore obj. */
	if (type == nullptr) {
		if (obj != nullptr)
			type = (KafObject*)KAF_TYPE(obj);
		else {
			/* Wot - no type?! */
			//kafErr_format(_kafExcTypeError_,
			//	"descriptor '%V' for type '%.100s' "
			//	"needs either an object or a type",
			//	descr_name((KafDescrObject*)descr), "?",
			//	KAFDESCR_TYPE(descr)->name);
			return nullptr;
		}
	}
	if (!KAFTYPE_CHECK(type)) {
		//kafErr_format(_kafExcTypeError_,
		//	"descriptor '%V' for type '%.100s' "
		//	"needs a type, not a '%.100s' as arg 2",
		//	descr_name((KafDescrObject*)descr), "?",
		//	KAFDESCR_TYPE(descr)->name,
		//	KAF_TYPE(type)->name);
		return nullptr;
	}
	if (!kafType_isSubType((KafTypeObject*)type, KAFDESCR_TYPE(descr))) {
		//kafErr_format(_kafExcTypeError_,
		//	"descriptor '%V' requires a subtype of '%.100s' "
		//	"but received '%.100s'",
		//	descr_name((KafDescrObject*)descr), "?",
		//	KAFDESCR_TYPE(descr)->name,
		//	((KafTypeObject*)type)->name);
		return nullptr;
	}
	KafTypeObject* cls = nullptr;
	if (descr->method->flags & METHOD_METHOD) {
		cls = descr->common.type;
	}
	return kafCPPMethod_new(descr->method, type, nullptr, cls);
}

static KafObject* method_get(KafObject* self, KafObject* obj, KafObject* type) { // 136
	KafMethodDescrObject* descr = (KafMethodDescrObject*)self;
	if (obj == nullptr) {
		return KAF_NEWREF(descr);
	}
	if (descr_check((KafDescrObject*)descr, obj) < 0) {
		return nullptr;
	}
	if (descr->method->flags & METHOD_METHOD) {
		if (KAFTYPE_CHECK(type)) {
			return kafCPPMethod_new(descr->method, obj, nullptr, descr->common.type);
		}
		else {
			//kafErr_format(_kafExcTypeError_,
			//	"descriptor '%V' needs a type, not '%s', as arg 2",
			//	descr_name((KafDescrObject*)descr),
			//	KAF_TYPE(type)->name);
			return nullptr;
		}
	}
	else {
		return KAFCPPFUNCTION_NEWEX(descr->method, obj, nullptr);
	}
}


static KafObject* member_get(KafObject* self, KafObject* obj, KafObject* type) { // 161
	KafMemberDescrObject* descr = (KafMemberDescrObject*)self;
	if (obj == nullptr) {
		return KAF_NEWREF(descr);
	}
	if (descr_check((KafDescrObject*)descr, obj) < 0) {
		return nullptr;
	}

	if (descr->member->flags & KAF_AUDIT_READ) {
		//if (kafSys_audit("object.__getattr__", "Os",
		//	obj ? obj : KAF_NONE, descr->member->name) < 0) {
		//	return nullptr;
		//}
	}

	return kafMember_getOne((char*)obj, descr->member);
}


static KafObject* getset_get(KafObject* self, KafObject* obj, KafObject* type) { // 182
	KafGetSetDescrObject* descr = (KafGetSetDescrObject*)self;
	if (obj == nullptr) {
		return KAF_NEWREF(descr);
	}
	if (descr_check((KafDescrObject*)descr, obj) < 0) {
		return nullptr;
	}
	if (descr->getSet->get != nullptr)
		return DESCR_GET_TRAMPOLINE_CALL(
			descr->getSet->get, obj, descr->getSet->closure);
	kafErr_format(_kafExcAttributeError_,
		"الصفة '%V' للكائن '%.100s' غير قابلة للقراءة",
		descr_name((KafDescrObject*)descr), "?",
		KAFDESCR_TYPE(descr)->name);
	return nullptr;
}


static KafIntT descr_setCheck(KafDescrObject* descr,
	KafObject* obj, KafObject* value) { // 215
	if (!KAFOBJECT_TYPECHECK(obj, descr->type)) {
		kafErr_format(_kafExcTypeError_,
			"الواصف '%V' للكائنات '%.100s' "
			"لا يمكن تطبيقه على الكائن '%.100s'",
			descr_name(descr), "?",
			descr->type->name,
			KAF_TYPE(obj)->name);
		return -1;
	}
	return 0;
}

static KafIntT member_set(KafObject* self, KafObject* obj, KafObject* value) { // 231
	KafMemberDescrObject* descr = (KafMemberDescrObject*)self;
	if (descr_setCheck((KafDescrObject*)descr, obj, value) < 0) {
		return -1;
	}
	return kafMember_setOne((char*)obj, descr->member, value);
}


static KafIntT getset_set(KafObject* self, KafObject* obj, KafObject* value) { // 241
	KafGetSetDescrObject* descr = (KafGetSetDescrObject*)self;
	if (descr_setCheck((KafDescrObject*)descr, obj, value) < 0) {
		return -1;
	}
	if (descr->getSet->set != nullptr) {
		return DESCR_SET_TRAMPOLINE_CALL(
			descr->getSet->set, obj, value,
			descr->getSet->closure);
	}
	kafErr_format(_kafExcAttributeError_,
		"الصفة '%V' للكائن '%.100s' غير قابلة للكتابة",
		descr_name((KafDescrObject*)descr), "?",
		KAFDESCR_TYPE(descr)->name);
	return -1;
}

static inline KafIntT method_checkArgs(KafObject* func,
	KafObject* const* args, KafSizeT nargs, KafObject* kwnames) { // 265
	if (nargs < 1) {
		KafObject* funcstr = _kafObject_functionStr(func);
		if (funcstr != nullptr) {
			//kafErr_format(_kafExcTypeError_,
			//	"unbound method %U needs an argument", funcstr);
			KAF_DECREF(funcstr);
		}
		return -1;
	}
	KafObject* self = args[0];
	if (descr_check((KafDescrObject*)func, self) < 0) {
		return -1;
	}
	if (kwnames and KAFTUPLE_GET_SIZE(kwnames)) {
		KafObject* funcstr = _kafObject_functionStr(func);
		if (funcstr != nullptr) {
			//kafErr_format(_kafExcTypeError_,
			//	"%U takes no keyword arguments", funcstr);
			KAF_DECREF(funcstr);
		}
		return -1;
	}
	return 0;
}


typedef void (*FuncPtr)(void); // 294

static inline FuncPtr method_enterCall(KafThread* _thread, KafObject* _func) { // 296
	if (_kaf_enterRecursiveCallThread(_thread, " while calling a Kaf object")) {
		return nullptr;
	}
	return (FuncPtr)((KafMethodDescrObject*)_func)->method->method;
}


static KafObject* method_vectorCallVarArgs(KafObject* func,
	KafObject* const* args, KafUSizeT nargsf, KafObject* kwnames) { // 306
	KafThread* thread = _kafThread_get();
	KafSizeT nargs = KAFVECTORCALL_NARGS(nargsf);
	if (method_checkArgs(func, args, nargs, kwnames)) {
		return nullptr;
	}
	KafObject* argstuple = _kafTuple_fromArray(args + 1, nargs - 1);
	if (argstuple == nullptr) {
		return nullptr;
	}
	KafCPPFunction meth = (KafCPPFunction)method_enterCall(thread, func);
	if (meth == nullptr) {
		KAF_DECREF(argstuple);
		return nullptr;
	}
	KafObject* result = KAFCPPFUNCTION_TRAMPOLINECALL(
		meth, args[0], argstuple);
	KAF_DECREF(argstuple);
	_kaf_leaveRecursiveCallThread(thread);
	return result;
}


static KafObject* method_vectorCallVarArgsKeywords(KafObject* func,
	KafObject* const* args, KafUSizeT nargsf, KafObject* kwnames) { // 331
	KafThread* tstate = _kafThread_get();
	KafSizeT nargs = KAFVECTORCALL_NARGS(nargsf);

	KafCPPFunctionWithKeywords meth{}; //* kaf

	if (method_checkArgs(func, args, nargs, nullptr)) {
		return nullptr;
	}
	KafObject* argstuple = _kafTuple_fromArray(args + 1, nargs - 1);
	if (argstuple == nullptr) {
		return nullptr;
	}
	KafObject* result = nullptr;
	KafObject* kwdict = nullptr;
	if (kwnames != nullptr and KAFTUPLE_GET_SIZE(kwnames) > 0) {
		kwdict = _kafStack_asDict(args + nargs, kwnames);
		if (kwdict == nullptr) {
			goto exit;
		}
	}
	meth = (KafCPPFunctionWithKeywords)
		method_enterCall(tstate, func);
	if (meth == nullptr) {
		goto exit;
	}
	result = KAFCPPFUNCTIONWITHKEYWORDS_TRAMPOLINECALL(
		meth, args[0], argstuple, kwdict);
	_kaf_leaveRecursiveCallThread(tstate);
exit:
	KAF_DECREF(argstuple);
	KAF_XDECREF(kwdict);
	return result;
}


static KafObject* method_vectorCallFastCallKeywordsMethod(KafObject* _func,
	KafObject* const* _args, KafUSizeT _nargsf, KafObject* _kwnames) { // 367
	KafThread* thread = _kafThread_get();
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (method_checkArgs(_func, _args, nargs, nullptr)) {
		return nullptr;
	}
	KafCPPMethod meth = (KafCPPMethod)method_enterCall(thread, _func);
	if (meth == nullptr) {
		return nullptr;
	}
	KafObject* result = meth(_args[0],
		((KafMethodDescrObject*)_func)->common.type,
		_args + 1, nargs - 1, _kwnames);
	_kaf_leaveRecursiveCall();
	return result;
}


static KafObject* method_vectorCallFastCall(KafObject* _func,
	KafObject* const* _args, KafUSizeT _nargsf, KafObject* _kwnames) { // 387
	KafThread* thread = _kafThread_get();
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (method_checkArgs(_func, _args, nargs, _kwnames)) {
		return nullptr;
	}
	KafCPPFunctionFast meth = (KafCPPFunctionFast)
		method_enterCall(thread, _func);
	if (meth == nullptr) {
		return nullptr;
	}
	KafObject* result = meth(_args[0], _args + 1, nargs - 1);
	_kaf_leaveRecursiveCallThread(thread);
	return result;
}


static KafObject* method_vectorCallFastCallKeywords(KafObject* _func,
	KafObject* const* _args, KafUSizeT _nargsf, KafObject* _kwnames) { // 406
	KafThread* thread = _kafThread_get();
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (method_checkArgs(_func, _args, nargs, nullptr)) {
		return nullptr;
	}
	KafCPPFunctionFastWithKeywords meth = (KafCPPFunctionFastWithKeywords)
		method_enterCall(thread, _func);
	if (meth == nullptr) {
		return nullptr;
	}
	KafObject* result = meth(_args[0], _args + 1, nargs - 1, _kwnames);
	_kaf_leaveRecursiveCallThread(thread);
	return result;
}


static KafObject* method_vectorCallNoArgs(KafObject* _func,
	KafObject* const* _args, KafUSizeT _nargsf, KafObject* _kwnames) { // 425
	KafThread* thread = _kafThread_get();
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (method_checkArgs(_func, _args, nargs, _kwnames)) {
		return nullptr;
	}
	if (nargs != 1) {
		KafObject* funcstr = _kafObject_functionStr(_func);
		if (funcstr != nullptr) {
			//kafErr_format(_kafExcTypeError_,
			//	"%U takes no arguments (%zd given)", funcstr, nargs - 1);
			KAF_DECREF(funcstr);
		}
		return nullptr;
	}
	KafCPPFunction meth = (KafCPPFunction)method_enterCall(thread, _func);
	if (meth == nullptr) {
		return nullptr;
	}
	KafObject* result = KAFCPPFUNCTION_TRAMPOLINECALL(meth, _args[0], nullptr);
	_kaf_leaveRecursiveCallThread(thread);
	return result;
}


static KafObject* method_vectorCallO(KafObject* _func, KafObject* const* _args,
	KafUSizeT _nargsf, KafObject* _kwnames) { // 452
	KafThread* _thread = _kafThread_get();
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (method_checkArgs(_func, _args, nargs, _kwnames)) {
		return nullptr;
	}
	if (nargs != 2) {
		KafObject* funcstr = _kafObject_functionStr(_func);
		if (funcstr != nullptr) {
			//kafErr_format(_kafExcTypeError_,
			//	"%U takes exactly one argument (%zd given)",
			//	funcstr, nargs - 1);
			KAF_DECREF(funcstr);
		}
		return nullptr;
	}
	KafCPPFunction meth = (KafCPPFunction)method_enterCall(_thread, _func);
	if (meth == nullptr) {
		return nullptr;
	}
	KafObject* result = KAFCPPFUNCTION_TRAMPOLINECALL(meth, _args[0], _args[1]);
	_kaf_leaveRecursiveCallThread(_thread);
	return result;
}





KafTypeObject _kafMethodDescrType_ = { // 716
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "معرف_وظيفة",
	.basicSize = sizeof(KafMethodDescrObject),
	//.dealloc = descr_dealloc,
	.vectorCallOffset = offsetof(KafMethodDescrObject, vectorCall),
	.call = kafVectorCall_call,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	KAF_TPFLAGS_HAVE_VECTORCALL |
	KAF_TPFLAGS_METHOD_DESCRIPTOR,
	.descrGet = method_get,
};


KafTypeObject _kafClassMethodDescrType_ = { // 756
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "معرف_وظيفة_صنف",
	.basicSize = sizeof(KafMethodDescrObject),
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	.descrGet = classMethod_get,
};

KafTypeObject _kafMemberDescrType_ = { // 793
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "واصف_عنصر",
	.basicSize = sizeof(KafMemberDescrObject),
	//.dealloc = descr_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,

	.descrGet = member_get,
	.descrSet = member_set,
};

KafTypeObject _kafGetSetDescrType_ = { // 830
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "واصف_جلب_ضبط",
	.basicSize = sizeof(KafGetSetDescrObject),
	//.dealloc = descr_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	.descrGet = getset_get,
	.descrSet = getset_set,                                
};

KafTypeObject _kafWrapperDescrType_ = { // 867
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "واصف_الغلاف",
	.basicSize = sizeof(KafWrapperDescrObject),
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	KAF_TPFLAGS_METHOD_DESCRIPTOR,
};




static KafDescrObject* descr_new(KafTypeObject* descrtype,
	KafTypeObject* type, const char* name) { // 905
	KafDescrObject* descr{};

	descr = (KafDescrObject*)kafType_genericAlloc(descrtype, 0);
	if (descr != nullptr) {
		kafObject_setDeferredRefcount((KafObject*)descr);
		descr->type = (KafTypeObject*)KAF_XNEWREF(type);
		descr->name = kafUStr_internFromString(name);
		if (descr->name == nullptr) {
			KAF_SETREF(descr, nullptr);
		}
		else {
			descr->qualname = nullptr;
		}
	}
	return descr;
}


KafObject* kafDescr_newMethod(KafTypeObject* type, KafMethodDef* method) { // 925
	VectorCallFunc vectorcall{};
	switch (method->flags & (METHOD_VARARGS | METHOD_FASTCALL | METHOD_NOARGS |
		METHOD_O | METHOD_KEYWORDS | METHOD_METHOD))
	{
	case METHOD_VARARGS:
		vectorcall = method_vectorCallVarArgs;
		break;
	case METHOD_VARARGS | METHOD_KEYWORDS:
		vectorcall = method_vectorCallVarArgsKeywords;
		break;
	case METHOD_FASTCALL:
		vectorcall = method_vectorCallFastCall;
		break;
	case METHOD_FASTCALL | METHOD_KEYWORDS:
		vectorcall = method_vectorCallFastCallKeywords;
		break;
	case METHOD_NOARGS:
		vectorcall = method_vectorCallNoArgs;
		break;
	case METHOD_O:
		vectorcall = method_vectorCallO;
		break;
	case METHOD_METHOD | METHOD_FASTCALL | METHOD_KEYWORDS:
		vectorcall = method_vectorCallFastCallKeywordsMethod;
		break;
	default:
		kafErr_format(_kafExcSystemError_,
			"الدالة %s(): استدعاء أعلام غير صحيحة", method->name);
		return nullptr;
	}

	KafMethodDescrObject* descr{};

	descr = (KafMethodDescrObject*)descr_new(&_kafMethodDescrType_,
		type, method->name);
	if (descr != nullptr) {
		descr->method = method;
		descr->vectorCall = vectorcall;
	}
	return (KafObject*)descr;
}



KafObject* kafDescr_newClassMethod(KafTypeObject* _type, KafMethodDef* _method) { // 971
	KafMethodDescrObject* descr{};

	descr = (KafMethodDescrObject*)descr_new(&_kafClassMethodDescrType_,
		_type, _method->name);
	if (descr != nullptr)
		descr->method = _method;
	return (KafObject*)descr;
}


KafObject* kafDescr_newMember(KafTypeObject* _type, KafMemberDef* _member) { // 983
	KafMemberDescrObject* descr{};

	if (_member->flags & KAF_RELATIVE_OFFSET) {
		kafErr_setString(
			_kafExcSystemError_,
			"kafDescr_newMember مستخدم مع KAF_RELATIVE_OFFSET");
		return nullptr;
	}
	descr = (KafMemberDescrObject*)descr_new(&_kafMemberDescrType_,
		_type, _member->name);
	if (descr != nullptr)
		descr->member = _member;
	return (KafObject*)descr;
}

KafObject* kafDescr_newGetSet(KafTypeObject* _type, KafGetSetDef* _getset) { // 1001
	KafGetSetDescrObject* descr{};

	descr = (KafGetSetDescrObject*)descr_new(&_kafGetSetDescrType_,
		_type, _getset->name);
	if (descr != nullptr)
		descr->getSet = _getset;
	return (KafObject*)descr;
}

KafObject* kafDescr_newWrapper(KafTypeObject* type,
	WrapperBase* base, void* wrapped) { // 1013
	KafWrapperDescrObject* descr{};

	descr = (KafWrapperDescrObject*)descr_new(&_kafWrapperDescrType_,
		type, base->name);
	if (descr != nullptr) {
		descr->base = base;
		descr->wrapped = wrapped;
	}
	return (KafObject*)descr;
}


KafIntT kafDescr_isData(KafObject* _ob) { // 1028
	return KAF_TYPE(_ob)->descrSet != nullptr;
}














static KafObject* property_copy(KafObject*, KafObject*, KafObject*, KafObject*); // 1556


static KafMemberDef _propertyMembers_[] = { // 1559
	{"fget", KAF_T_OBJECT, offsetof(PropertyObject, propGet), KAF_READONLY},
	{"fset", KAF_T_OBJECT, offsetof(PropertyObject, propSet), KAF_READONLY},
	{"fdel", KAF_T_OBJECT, offsetof(PropertyObject, propDel), KAF_READONLY},
	{"__doc__",  KAF_T_OBJECT, offsetof(PropertyObject, propDoc), 0},
	{0}
};



static KafObject* property_getter(KafObject* _self,
	KafObject* _getter) { // 1571
	return property_copy(_self, _getter, nullptr, nullptr);
}


static KafMethodDef _propertyMethods_[] = { // 1622
	{"getter", property_getter, METHOD_O},
	//{"setter", property_setter, METHOD_O},
	//{"deleter", property_deleter, METHOD_O},
	//{"__set_name__", property_setName, METHOD_VARARGS},
	{0}
};



static KafIntT property_name(PropertyObject* _prop, KafObject** _name) { // 1645
	if (_prop->propName != nullptr) {
		*_name = KAF_NEWREF(_prop->propName);
		return 1;
	}
	if (_prop->propGet == nullptr) {
		*_name = nullptr;
		return 0;
	}
	return kafObject_getOptionalAttr(_prop->propGet, &KAF_STR(__name__), _name);
}

static KafObject* property_descrGet(KafObject* _self,
	KafObject* _obj, KafObject* _type) { // 1659
	if (_obj == nullptr or _obj == KAF_NONE) {
		return KAF_NEWREF(_self);
	}

	PropertyObject* gs = (PropertyObject*)_self;
	if (gs->propGet == nullptr) {
		KafObject* propname{};
		if (property_name(gs, &propname) < 0) {
			return nullptr;
		}
		KafObject* qualname = kafType_getQualName(KAF_TYPE(_obj));
		if (propname != nullptr and qualname != nullptr) {
			kafErr_format(_kafExcAttributeError_,
				"الخاصية %R من الكائن %R لا تملك (جالب)",
				propname,
				qualname);
		}
		else if (qualname != nullptr) {
			kafErr_format(_kafExcAttributeError_,
				"خاصية الكائن %R لا تملك (جالب)",
				qualname);
		}
		else {
			kafErr_setString(_kafExcAttributeError_,
				"الخاصية لا تملك (جالب)");
		}
		KAF_XDECREF(propname);
		KAF_XDECREF(qualname);
		return nullptr;
	}

	return kafObject_callOneArg(gs->propGet, _obj);
}



static KafObject* property_copy(KafObject* _old,
	KafObject* _get, KafObject* _set, KafObject* _del) { // 1761
	PropertyObject* pold = (PropertyObject*)_old;
	KafObject* new_{}, * type{}, * doc{};

	type = kafObject_type(_old);
	if (type == nullptr)
		return nullptr;

	if (_get == nullptr or _get == KAF_NONE) {
		_get = pold->propGet ? pold->propGet : KAF_NONE;
	}
	if (_set == nullptr or _set == KAF_NONE) {
		_set = pold->propSet ? pold->propSet : KAF_NONE;
	}
	if (_del == nullptr or _del == KAF_NONE) {
		_del = pold->propDel ? pold->propDel : KAF_NONE;
	}
	if (pold->getterDoc and _get != KAF_NONE) {
		/* make _init use __doc__ from getter */
		doc = KAF_NONE;
	}
	else {
		doc = pold->propDoc ? pold->propDoc : KAF_NONE;
	}

	new_ = kafObject_callFunctionObjArgs(type, _get, _set, _del, doc, nullptr);
	KAF_DECREF(type);
	if (new_ == nullptr)
		return nullptr;

	if (kafObject_typeCheck((new_), &_kafPropertyType_)) {
		KAF_XSETREF(((PropertyObject*)new_)->propName, KAF_XNEWREF(pold->propName));
	}
	return new_;
}


static KafIntT property_initImpl(PropertyObject* self, KafObject* fget,
	KafObject* fset, KafObject* fdel, KafObject* doc) { // 1835
	if (fget == KAF_NONE)
		fget = nullptr;
	if (fset == KAF_NONE)
		fset = nullptr;
	if (fdel == KAF_NONE)
		fdel = nullptr;

	KAF_XSETREF(self->propGet, KAF_XNEWREF(fget));
	KAF_XSETREF(self->propSet, KAF_XNEWREF(fset));
	KAF_XSETREF(self->propDel, KAF_XNEWREF(fdel));
	KAF_XSETREF(self->propDoc, nullptr);
	KAF_XSETREF(self->propName, nullptr);

	self->getterDoc = 0;
	KafObject* propDoc = nullptr;

	if (doc != nullptr and doc != KAF_NONE) {
		propDoc = KAF_XNEWREF(doc);
	}
	/* if no docstring given and the getter has one, use that one */
	else if (fget != nullptr) {
		int rc = kafObject_getOptionalAttr(fget, &KAF_ID(__doc__), &propDoc);
		if (rc < 0) {
			return rc;
		}
		if (propDoc == KAF_NONE) {
			propDoc = nullptr;
			KAF_DECREF(KAF_NONE);
		}
		if (propDoc != nullptr) {
			self->getterDoc = 1;
		}
	}

	if (KAF_IS_TYPE(self, &_kafPropertyType_)) {
		KAF_XSETREF(self->propDoc, propDoc);
	}
	else {

		if (propDoc == nullptr) {
			propDoc = KAF_NEWREF(KAF_NONE);
		}
		KafIntT err = kafObject_setAttr(
			(KafObject*)self, &KAF_ID(__doc__), propDoc);
		KAF_DECREF(propDoc);
		if (err < 0) {
			if (!self->getterDoc and
				kafErr_exceptionMatches(_kafExcAttributeError_)) {
				kafErr_clear();
				return 0;
			}
			else {
				return -1;
			}
		}
	}

	return 0;
}



#include "clinic/DescrObject.cpp.h" // 1993



KafTypeObject _kafPropertyType_ = { // 2038
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "خاصية",
	.basicSize = sizeof(PropertyObject),
	/* methods */
	//.dealloc = property_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	KAF_TPFLAGS_BASETYPE,
	//.traverse = property_traverse,
	//.clear = property_clear,
	.methods = _propertyMethods_,
	.members = _propertyMembers_,
	//.getSet = property_getSetList,
	.descrGet = property_descrGet,
	//.descrSet = property_descrSet,
	.init = property_init,
	.alloc = kafType_genericAlloc,
	.new_ = kafType_genericNew,
	.free = kafObject_gcDel,
};










