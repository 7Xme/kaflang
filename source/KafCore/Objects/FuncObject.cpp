#include "kaf.h"

#include "KafCore_Dict.h"
#include "KafCore_Long.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"



static void notify_funcWatchers(KafInterpreter* _interp, KafFunctionWatchEvent _event,
	KafFunctionObject* _func, KafObject* _newValue) { // 25
	uint8_t bits = _interp->activeFuncWatchers;
	KafIntT i_ = 0;
	while (bits) {
		if (bits & 1) {
			KafFunctionWatchCallback cb_ = _interp->funcWatchers[i_];

			if (cb_(_event, _func, _newValue) < 0) {
				//kafErr_formatUnraisable(
					//"Exception ignored in %s watcher callback for function %U at %p",
					//func_eventName(event), func->funcQualname, func);
			}
		}
		i_++;
		bits >>= 1;
	}
}

static inline void handle_funcEvent(KafFunctionWatchEvent _event, KafFunctionObject* _func,
	KafObject* _newValue) { // 48
	KafInterpreter* interp = _kafInterpreter_get();
	if (interp->activeFuncWatchers) {
		notify_funcWatchers(interp, _event, _func, _newValue);
	}
	switch (_event) {
	case KafFunctionWatchEvent::KafFunction_Event_Modify_Code:
	case KafFunctionWatchEvent::KafFunction_Event_Modify_Defaults:
	case KafFunctionWatchEvent::KafFunction_Event_Modify_KWDefaults:
		RARE_EVENT_INTERP_INC(interp, funcModification);
		break;
	default:
		break;
	}
}


KafFunctionObject* _kafFunction_fromConstructor(KafFrameConstructor* _constr) { // 103
	KafObject* module{};
	if (kafDict_getItemRef(_constr->globals, &KAF_STR(__name__), &module) < 0) {
		return nullptr;
	}

	KafFunctionObject* op_ = KAFOBJECT_GC_NEW(KafFunctionObject, &_kafFunctionType_);
	if (op_ == nullptr) {
		KAF_XDECREF(module);
		return nullptr;
	}
	_kaf_increfDict(_constr->globals);
	op_->globals = _constr->globals;
	_kaf_increfBuiltins(_constr->builtins);
	op_->builtins = _constr->builtins;
	op_->name = KAF_NEWREF(_constr->name);
	op_->qualname = KAF_NEWREF(_constr->qualname);
	_kaf_incRefCode((KafCodeObject*)_constr->code);
	op_->code = _constr->code;
	op_->defaults = KAF_XNEWREF(_constr->defaults);
	op_->kwDefaults = KAF_XNEWREF(_constr->kwDefaults);
	op_->closure = KAF_XNEWREF(_constr->closure);
	op_->doc = KAF_NEWREF(KAF_NONE);
	op_->dict = nullptr;
	op_->weakRefList = nullptr;
	op_->module = module;
	op_->annotations = nullptr;
	op_->annotate = nullptr;
	op_->typeParams = nullptr;
	op_->vectorCall = kafFunction_vectorCall;
	op_->version = FUNC_VERSION_UNSET;

	KAFOBJECT_GC_TRACK(op_);
	handle_funcEvent(KafFunction_Event_Create, op_, nullptr);
	return op_;
}

KafObject* kafFunction_newWithQualName(KafObject* _code,
	KafObject* _globals, KafObject* _qualname) { // 140
	KAF_INCREF(_globals);

	KafFunctionObject* op{}; //* kaf
	_kaf_increfDict(_globals);

	KafCodeObject* codeObj = (KafCodeObject*)_code;
	_kaf_incRefCode(codeObj);

	KafObject* name = KAF_NEWREF(codeObj->name);

	if (!_qualname) {
		_qualname = codeObj->qualname;
	}
	KAF_INCREF(_qualname);

	KafObject* consts = codeObj->consts;
	KafObject* doc{};
	if (codeObj->flags & CO_HAS_DOCSTRING) {
		doc = kafTuple_getItem(consts, 0);
		if (!KAFUSTR_CHECK(doc)) {
			doc = KAF_NONE;
		}
	}
	else {
		doc = KAF_NONE;
	}
	KAF_INCREF(doc);

	// __وحدة__: Use globals['__اسم__'] if it exists, or nullptr.
	KafObject* module{};
	KafObject* builtins = nullptr;
	if (kafDict_getItemRef(_globals, &KAF_STR(__name__), &module) < 0) {
		goto error;
	}

	builtins = _kafDict_loadBuiltinsFromGlobals(_globals);
	if (builtins == nullptr) {
		goto error;
	}

	op = KAFOBJECT_GC_NEW(KafFunctionObject, &_kafFunctionType_);
	if (op == nullptr) {
		goto error;
	}
	/* Note: No failures from this point on, since func_dealloc() does not
	   expect a partially-created object. */

	op->globals = _globals;
	op->builtins = builtins;
	op->name = name;
	op->qualname = _qualname;
	op->code = (KafObject*)codeObj;
	op->defaults = nullptr;    // No default positional arguments
	op->kwDefaults = nullptr;  // No default keyword arguments
	op->closure = nullptr;
	op->doc = doc;
	op->dict = nullptr;
	op->weakRefList = nullptr;
	op->module = module;
	op->annotations = nullptr;
	op->annotate = nullptr;
	op->typeParams = nullptr;
	op->vectorCall = kafFunction_vectorCall;
	op->version = FUNC_VERSION_UNSET;
	if ((codeObj->flags & CO_NESTED) == 0) {
		kafObject_setDeferredRefcount((KafObject*)op);
	}
	KAFOBJECT_GC_TRACK(op);
	handle_funcEvent(KafFunctionWatchEvent::KafFunction_Event_Create, op, nullptr);
	return (KafObject*)op;

error:
	KAF_DECREF(_globals);
	KAF_DECREF(codeObj);
	KAF_DECREF(name);
	KAF_DECREF(_qualname);
	KAF_DECREF(doc);
	KAF_XDECREF(module);
	KAF_XDECREF(builtins);
	return nullptr;
}




void _kafFunction_setVersion(KafFunctionObject* _func,
	uint32_t _version) { // 297
	_func->version = _version;
}

static void func_clearVersion(KafInterpreter* interp, KafFunctionObject* func) { // 313
	if (func->version < FUNC_VERSION_FIRST_VALID) {
		// Version was never set or has already been cleared.
		return;
	}
	func->version = FUNC_VERSION_CLEARED;
}


KafObject* kafFunction_new(KafObject* _code, KafObject* _globals) { // 370
	return kafFunction_newWithQualName(_code, _globals, nullptr);
}



static KafIntT func_clear(KafObject* _self) { // 1053
	KafFunctionObject* op = KAFFUNCTION_CAST(_self);
	func_clearVersion(_kafInterpreter_get(), op);
	KafObject* globals = op->globals;
	op->globals = nullptr;
	if (globals != nullptr) {
		_kaf_decrefDict(globals);
	}
	KafObject* builtins = op->builtins;
	op->builtins = nullptr;
	if (builtins != nullptr) {
		_kaf_decrefBuiltins(builtins);
	}
	KAF_CLEAR(op->module);
	KAF_CLEAR(op->defaults);
	KAF_CLEAR(op->kwDefaults);
	KAF_CLEAR(op->doc);
	KAF_CLEAR(op->dict);
	KAF_CLEAR(op->closure);
	KAF_CLEAR(op->annotations);
	KAF_CLEAR(op->annotate);
	KAF_CLEAR(op->typeParams);
	KAF_SETREF(op->name, &KAF_STR(Empty));
	KAF_SETREF(op->qualname, &KAF_STR(Empty));
	return 0;
}

static void func_dealloc(KafObject* _self) { // 1079
	KafFunctionObject* op = KAFFUNCTION_CAST(_self);
	KAF_SET_REFCNT(op, 1);
	handle_funcEvent(KafFunctionWatchEvent::KafFunction_Event_Destroy, op, nullptr);
	if (KAF_REFCNT(op) > 1) {
		KAF_SET_REFCNT(op, KAF_REFCNT(op) - 1);
		return;
	}
	KAF_SET_REFCNT(op, 0);
	KAFOBJECT_GC_UNTRACK(op);
	if (op->weakRefList != nullptr) {
		kafObject_clearWeakRefs((KafObject*)op);
	}
	(void)func_clear((KafObject*)op);
	// These aren't cleared by func_clear().
	_kaf_decRefCode((KafCodeObject*)op->code);
	KAF_DECREF(op->name);
	KAF_DECREF(op->qualname);
	kafObject_gcDel(op);
}






static KafObject* func_descrGet(KafObject* _func,
	KafObject* _obj, KafObject* _type) { // 1133
	if (_obj == KAF_NONE or _obj == nullptr) {
		return KAF_NEWREF(_func);
	}
	return kafMethod_new(_func, _obj);
}

KafTypeObject _kafFunctionType_ = { // 1142
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "دالة",
	.basicSize = sizeof(KafFunctionObject),
	.dealloc = func_dealloc,
	.vectorCallOffset = offsetof(KafFunctionObject, vectorCall),
	.call = kafVectorCall_call,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	KAF_TPFLAGS_HAVE_VECTORCALL |
	KAF_TPFLAGS_METHOD_DESCRIPTOR,

	.weakListOffset = offsetof(KafFunctionObject, weakRefList),

	.descrGet = func_descrGet,
	.dictOffset = offsetof(KafFunctionObject, dict),
};


static KafIntT funcTools_copyAttr(KafObject* _wrapper,
	KafObject* _wrapped, KafObject* _name) { // 1196
	KafObject* value{};
	KafIntT res = kafObject_getOptionalAttr(_wrapped, _name, &value);
	if (value != nullptr) {
		res = kafObject_setAttr(_wrapper, _name, value);
		KAF_DECREF(value);
	}
	return res;
}

static KafIntT funcTools_wraps(KafObject* _wrapper,
	KafObject* _wrapped) { // 1209
#define COPY_ATTR(ATTR) \
    do { \
        if (funcTools_copyAttr(_wrapper, _wrapped, &KAF_STR(ATTR)) < 0) { \
            return -1; \
        } \
    } while (0) \

	COPY_ATTR(__module__);
	COPY_ATTR(__name__);
	COPY_ATTR(__qualname__);
	//COPY_ATTR(__doc__);
	return 0;

#undef COPY_ATTR
}


class ClassMethod { // 1248
public:
	KAFOBJECT_HEAD{};
	KafObject* callable{};
	KafObject* dict{};
};

// 1268
#define KAFCLASSMETHOD_CAST(_cm) \
     KAF_CAST(ClassMethod*, _cm))



static KafObject* cm_descrGet(KafObject* _self,
	KafObject* _obj, KafObject* _type) { // 1352
	ClassMethod* cm = (ClassMethod*)_self;

	if (cm->callable == nullptr) {
		kafErr_setString(_kafExcRuntimeError_,
			"كائن وظيفة_صنف غير مهيئ");
		return nullptr;
	}
	if (_type == nullptr)
		_type = (KafObject *)(KAF_TYPE(_obj));
	return kafMethod_new(cm->callable, _type);
}

static KafIntT cm_init(KafObject* _self,
	KafObject* _args, KafObject* _kwds) { // 1367
	ClassMethod* cm = (ClassMethod*)_self;
	KafObject* callable{};

	if (!_KAFARG_NOKEYWORDS("وظيفة_صنف", _kwds))
		return -1;
	if (!kafArg_unpackTuple(_args, "وظيفة_صنف", 1, 1, &callable))
		return -1;
	KAF_XSETREF(cm->callable, KAF_NEWREF(callable));

	if (funcTools_wraps((KafObject *)cm, cm->callable) < 0) {
		return -1;
	}
	return 0;
}

static KafMemberDef _cmMemberList_[] = { // 1385
	{"__func__", KAF_T_OBJECT, offsetof(ClassMethod, callable), KAF_READONLY},
	{"__wrapped__", KAF_T_OBJECT, offsetof(ClassMethod, callable), KAF_READONLY},
	{nullptr}  /* Sentinel */
};

static KafGetSetDef _cmGetSetList_[] = { // 1432
	{"__فهرس__", kafObject_genericGetDict, kafObject_genericSetDict, nullptr, nullptr},
	{nullptr} /* Sentinel */
};

KafTypeObject _kafClassMethodType_ = { // 1395
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "وظيفة_صنف",
	.basicSize = sizeof(ClassMethod),
	//.dealloc = cm_dealloc,
	//.repr = cm_repr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC,
	//.traverse = cm_traverse,
	//.clear = cm_clear,                   
	.members = _cmMemberList_, 
	.getSet = _cmGetSetList_,
	.descrGet = cm_descrGet,
	.dictOffset = offsetof(ClassMethod, dict),
	.init = cm_init,
	.alloc = kafType_genericAlloc,
	.new_ = kafType_genericNew,
	.free = kafObject_gcDel,
};


KafObject* kafClassMethod_new(KafObject* _callable) { // 1437
	ClassMethod* cm = (ClassMethod*)
		kafType_genericAlloc(&_kafClassMethodType_, 0);
	if (cm != nullptr) {
		cm->callable = KAF_NEWREF(_callable);
	}
	return (KafObject*)cm;
}



class StaticMethod { // 1542
public:
	KAFOBJECT_HEAD{};
	KafObject* callable{};
	KafObject* dict{};
};



static KafObject* sm_descrGet(KafObject* _self,
	KafObject* _obj, KafObject* _type) { // 1580
	StaticMethod* sm = (StaticMethod*)_self;

	if (sm->callable == nullptr) {
		kafErr_setString(_kafExcRuntimeError_,
			"وظيفة_ساكنة غير مهيئ");
		return nullptr;
	}
	return KAF_NEWREF(sm->callable);
}

static KafIntT sm_init(KafObject* _self,
	KafObject* _args, KafObject* _kwds) {
	StaticMethod* sm = (StaticMethod*)_self;
	KafObject* callable{};

	if (!_KAFARG_NOKEYWORDS("وظيفة_ساكنة", _kwds))
		return -1;
	if (!kafArg_unpackTuple(_args, "وظيفة_ساكنة", 1, 1, &callable))
		return -1;
	KAF_XSETREF(sm->callable, KAF_NEWREF(callable));

	if (funcTools_wraps((KafObject*)sm, sm->callable) < 0) {
		return -1;
	}
	return 0;
}

static KafMemberDef _smMemberList_[] = { // 1618
	{"__func__", KAF_T_OBJECT, offsetof(StaticMethod, callable), KAF_READONLY},
	{"__wrapped__", KAF_T_OBJECT, offsetof(StaticMethod, callable), KAF_READONLY},
	{nullptr}  /* Sentinel */
};


KafTypeObject _kafStaticMethodType_ = { // 1700
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "وظيفة_ساكنة",
	.basicSize = sizeof(StaticMethod),
	//sm_dealloc,
	//sm_repr,
	//sm_call,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC,
	//sm_traverse,
    //.clear = sm_clear,
	.members = _smMemberList_,
	//sm_getsetlist,
	.descrGet = sm_descrGet,
	.dictOffset = offsetof(StaticMethod, dict),
	.init = sm_init,
	.alloc = kafType_genericAlloc,
	.new_ = kafType_genericNew,
	.free = kafObject_gcDel,
};



KafObject* kafStaticMethod_new(KafObject* callable) { // 1657
	StaticMethod* sm = (StaticMethod*)
		kafType_genericAlloc(&_kafStaticMethodType_, 0);
	if (sm != nullptr) {
		sm->callable = KAF_NEWREF(callable);
	}
	return (KafObject*)sm;
}
