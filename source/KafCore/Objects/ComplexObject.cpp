#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_Object.h"







static KafObject* tryComplex_specialMethod(KafObject* _op) { // 328
	KafObject* f_{};

	f_ = _kafObject_lookupSpecial(_op, &KAF_ID(__complex__));
	if (f_) {
		//KafObject* res_ = _kafObject_callNoArgs(f_);
		//KAF_DECREF(f_);
		//if (!res_ or KAFCOMPLEX_CHECKEXACT(res_)) {
		//	return res_;
		//}
		//if (!KAFCOMPLEX_CHECK(res_)) {
		//	//kafErr_format(_kafExcTypeError_,
		//		//"__complex__ returned non-complex (type %.200s)",
		//		//KAF_TYPE(res)->name);
		//	KAF_DECREF(res_);
		//	return nullptr;
		//}
		
		//if (kafErr_warnFormat(_kafExcDeprecationWarning_, 1,
			//"__complex__ returned non-complex (type %.200s).  "
			//"The ability to return an instance of a strict subclass of complex "
			//"is deprecated, and may be removed in a future version of Kaf.",
			//KAF_TYPE(res)->name)) {
			//KAF_DECREF(res);
			//return nullptr;
		//}
		
		//return res_;
	}
	return nullptr;
}

KafComplex kafComplex_asCComplex(KafObject* _op) { // 361
	KafComplex cv_{};
	KafObject* newOp = nullptr;

	if (KAFCOMPLEX_CHECK(_op)) {
		return ((KafComplexObject*)_op)->cVal;
	}
	
	cv_.real = -1.;
	cv_.imag = 0.;

	newOp = tryComplex_specialMethod(_op);

	if (newOp) {
		cv_ = ((KafComplexObject*)newOp)->cVal;
		KAF_DECREF(newOp);
		return cv_;
	}
	//else if (kafErr_occurred()) {
		//return cv;
	//}
	else {
		cv_.real = kafFloat_asDouble(_op);
		return cv_;
	}
}













KafTypeObject _kafComplexType_ = { // 1211
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "عدد_مركب",
	.basicSize = sizeof(KafComplexObject),

	.getAttro = kafObject_genericGetAttr,

	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE,

	.alloc = kafType_genericAlloc,

	.free = kafMem_objFree,
	.versionTag = _KAF_TYPE_VERSION_COMPLEX,
};
