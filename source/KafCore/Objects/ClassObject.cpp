#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_Eval.h"
#include "KafCore_Object.h"
#include "KafCore_State.h"








static KafObject* method_vectorCall(KafObject* method, KafObject* const* args,
	KafUSizeT nargsf, KafObject* kwnames) { // 43

	KafThread* tstate = _kafThread_get();
	KafObject* self = KAFMETHOD_GET_SELF(method);
	KafObject* func = KAFMETHOD_GET_FUNCTION(method);
	KafSizeT nargs = KAFVECTORCALL_NARGS(nargsf);

	KafObject* result{};
	if (nargsf & KAF_VECTORCALL_ARGUMENTS_OFFSET) {
		KafObject** newargs = (KafObject**)args - 1;
		nargs += 1;
		KafObject* tmp = newargs[0];
		newargs[0] = self;
		result = _kafObject_vectorCallThread(tstate, func, newargs,
			nargs, kwnames);
		newargs[0] = tmp;
	}
	else {
		KafSizeT nkwargs = (kwnames == nullptr) ? 0 : KAFTUPLE_GET_SIZE(kwnames);
		KafSizeT totalargs = nargs + nkwargs;
		if (totalargs == 0) {
			return _kafObject_vectorCallThread(tstate, func, &self, 1, nullptr);
		}

		KafObject* newargs_stack[KAF_FASTCALL_SMALL_STACK];
		KafObject** newargs;
		if (totalargs <= (KafSizeT)KAF_ARRAY_LENGTH(newargs_stack) - 1) {
			newargs = newargs_stack;
		}
		else {
			newargs = (KafObject**)kafMem_dataAlloc((totalargs + 1) * sizeof(KafObject*));
			if (newargs == nullptr) {
				//_kafErr_noMemory(tstate);
				return nullptr;
			}
		}
		newargs[0] = self;
		memcpy(newargs + 1, args, totalargs * sizeof(KafObject*));
		result = _kafObject_vectorCallThread(tstate, func,
			newargs, nargs + 1, kwnames);
		if (newargs != newargs_stack) {
			kafMem_dataFree(newargs);
		}
	}
	return result;
}






KafObject* kafMethod_new(KafObject* _func, KafObject* _self) { // 108
	if (_self == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	KafMethodObject* im = KAFOBJECT_GC_NEW(KafMethodObject, &_kafMethodType_);
	if (im == nullptr) {
		return nullptr;
	}
	im->weakRefList = nullptr;
	im->func = KAF_NEWREF(_func);
	im->self = KAF_NEWREF(_self);
	im->vectorCall = method_vectorCall;
	KAFOBJECT_GC_TRACK(im);
	return (KafObject*)im;
}






KafTypeObject _kafMethodType_ = { // 340
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "صفة",
	.basicSize = sizeof(KafMethodObject),
	//.dealloc = (Destructor)method_dealloc,
	.vectorCallOffset = offsetof(KafMethodObject, vectorCall),
	//.repr = (ReprFunc)method_repr,
	//.hash = (HashFunc)method_hash,
	.call = kafVectorCall_call,
	//.getAttro = method_getAttro,
	.setAttro = kafObject_genericSetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
				KAF_TPFLAGS_HAVE_VECTORCALL,
	//.traverse = (TraverseProc)method_traverse,
	//.richCompare = method_richCompare,
	.weakListOffset = offsetof(KafMethodObject, weakRefList),
	//.methods = method_methods,
	//.members = method_memberlist,
	//.getSet = method_getSet,
	//.descrGet = method_descrGet,
	//.new_ = method_new,
};
