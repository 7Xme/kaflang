#include "kaf.h"

#include "KafCore_BiaseRefCount.h"
#include "KafCore_Call.h"
#include "KafCore_Eval.h"
#include "KafCore_CriticalSection.h"
#include "KafCore_Dict.h"
#include "KafCore_FloatObject.h"
#include "KafCore_FreeList.h"
#include "KafCore_InitConfig.h"
#include "KafCore_HashTable.h"
#include "KafCore_Object.h"
#include "KafCore_ObjectState.h"
#include "KafCore_Long.h"
#include "KafCore_Optimizer.h"
#include "KafCore_Memory.h"
#include "KafCore_State.h"
#include "KafCore_TypeObject.h"
#include "KafCore_UStrObject.h"
#include "KafCore_Errors.h" //* delete




void kaf_decRefSharedDebug(KafObject* _obj,
	const char* _filename, KafIntT _lineno) { // 322
	KafIntT shouldQueue;

	KafSizeT newShared;
	KafSizeT shared = kafAtomic_loadSizeRelaxed(&_obj->refShared);
	do {
		shouldQueue = (shared == 0 or shared == KAF_REF_MAYBE_WEAKREF);

		if (shouldQueue) {
			newShared = KAF_REF_QUEUED;
		}
		else {
			newShared = shared - (1 << KAF_REF_SHARED_SHIFT);
		}

	}
	while (!kafAtomic_compareExchangeSize(&_obj->refShared,
		&shared, newShared));

	if (shouldQueue) {
		kafBRC_queueObject(_obj);
	}
	else if (newShared == KAF_REF_MERGED) {
		// refcount is zero AND merged
		kaf_dealloc(_obj);
	}
}



void kaf_decRefShared(KafObject* _o) { // 368
	kaf_decRefSharedDebug(_o, nullptr, 0);
}


void kaf_mergeZeroLocalRefcount(KafObject* _op) { // 374

	KafSizeT shared = kafAtomic_loadSizeAcquire(&_op->refShared);
	if (shared == 0) {
		kaf_dealloc(_op);
		return;
	}

	kafAtomic_storeUintptrRelaxed(&_op->threadID, 0);

	KafSizeT newShared{};
	do {
		newShared = (shared & ~KAFREF_SHARED_FLAG_MASK) | KAF_REF_MERGED;
	}
	while (!kafAtomic_compareExchangeSize(&_op->refShared,
		&shared, newShared));

	if (newShared == KAF_REF_MERGED) {
		kaf_dealloc(_op);
	}
}

KafObject* kafObject_init(KafObject* _op, KafTypeObject* _tp) { // 437
	if (_op == nullptr) {
		//return kafErr_noMemory();
		return nullptr;
	}

	_kafObject_init(_op, _tp);
	return _op;
}

KafVarObject* kafObject_initVar(KafVarObject* _op,
	KafTypeObject* _tp, KafSizeT _size) { // 448
	if (_op == nullptr) {
		//return (KafVarObject*)kafErr_noMemory();
		return nullptr;
	}

	_kafObject_initVar(_op, _tp, _size);
	return _op;
}


KafObject* kafObject_new(KafTypeObject* _tp) { // 459
	KafObject* op = (KafObject*)kafMem_objAlloc(_kafObject_size(_tp));
	if (op == nullptr) {
		//return kafErr_noMemory();
		return nullptr; // temp
	}
	_kafObject_init(op, _tp);
	return op;
}


void kafObject_callFinalizer(KafObject* _self) { // 483
	KafTypeObject* tp = KAF_TYPE(_self);

	if (tp->finalize == nullptr)
		return;
	if (KAFTYPE_IS_GC(tp) and _kafGC_finalized(_self))
		return;

	tp->finalize(_self);
	if (KAFTYPE_IS_GC(tp)) {
		_kafGC_setFinalized(_self);
	}
}


KafIntT kafObject_callFinalizerFromDealloc(KafObject* _self) { // 500
	if (KAF_REFCNT(_self) != 0) {
	}

	KAF_SET_REFCNT(_self, 1);

	kafObject_callFinalizer(_self);


	KAF_SET_REFCNT(_self, KAF_REFCNT(_self) - 1);
	if (KAF_REFCNT(_self) == 0) {
		return 0;         /* this is the normal path out */
	}

	//_kaf_resurrectReference(self);

	return -1;
}

KafIntT kafObject_print(KafObject* op, FILE* fp, KafIntT flags) { // 535
	KafIntT ret = 0;
	KafIntT write_error = 0;
	//if (kafErr_checkSignals())
	//	return -1;
#ifdef USE_STACKCHECK
	if (kafOS_checkStack()) {
		kafErr_setString(_kafExcMemoryError_, "stack overflow");
		return -1;
	}
#endif
	clearerr(fp); /* Clear any previous error condition */
	if (op == nullptr) {
		KAF_BEGIN_ALLOW_THREADS
			fprintf(fp, "<nil>");
		KAF_END_ALLOW_THREADS
	}
	else {
		if (KAF_REFCNT(op) <= 0) {
			KAF_BEGIN_ALLOW_THREADS
				fprintf(fp, "<مرجع_رقم %zd في %p>", KAF_REFCNT(op), (void*)op);
			KAF_END_ALLOW_THREADS
		}
		else {
			KafObject* s{};
			if (flags & KAF_PRINT_RAW)
				s = kafObject_str(op);
			else
				s = kafObject_repr(op);
			if (s == nullptr) {
				ret = -1;
			}
			else {
				const char* t{};
				KafSizeT len{};
				t = kafUStr_asUTF8AndSize(s, &len);
				if (t == nullptr) {
					ret = -1;
				}
				else {
					if (fwrite(t, 1, len, fp) != (KafUSizeT)len) {
						write_error = 1;
					}
				}
				KAF_DECREF(s);
			}
		}
	}
	if (ret == 0) {
		if (write_error or ferror(fp)) {
			//kafErr_setFromErrno(_kafExcOSError_);
			clearerr(fp);
			ret = -1;
		}
	}
	return ret;
}


KafObject* kafObject_repr(KafObject* _v) { // 662
	KafObject* res{};
	//if (kafErr_checkSignals())
	//	return nullptr;
#ifdef USE_STACKCHECK
	if (kafOS_checkStack()) {
		kafErr_setString(_kafExcMemoryError_, "stack overflow");
		return nullptr;
	}
#endif
	if (_v == nullptr)
		return kafUStr_fromString("<nullptr>"); //* kaf
	if (KAF_TYPE(_v)->repr == nullptr)
		return kafUStr_fromFormat("<كائن %s في %p>",
			KAF_TYPE(_v)->name, _v);

	KafThread* thread = _kafThread_get();

	if (_kaf_enterRecursiveCallThread(thread,
		" بينما يقوم بجلب دالة العرض التابعة للكائن")) {
		return nullptr;
	}
	res = (*KAF_TYPE(_v)->repr)(_v);


	_kaf_leaveRecursiveCallThread(thread);

	if (res == nullptr) {
		return nullptr;
	}
	if (!KAFUSTR_CHECK(res)) {
		_kafErr_format(thread, _kafExcTypeError_,
			"__عرض__ يجب أن ترجع نوع نص (النوع %.200s)",
			KAF_TYPE(res)->name);
		KAF_DECREF(res);
		return nullptr;
	}

	return res;
}

KafObject* kafObject_str(KafObject* _v) { // 711
	KafObject* res_{};
	//if (kafErr_checkSignals())
	//	return nullptr;
#ifdef USE_STACKCHECK
	if (kafOS_checkStack()) {
		//kafErr_setString(_kafExcMemoryError_, "stack overflow");
		return nullptr;
	}
#endif
	if (_v == nullptr)
		return kafUStr_fromString("<nullptr>"); //* kaf
	if (KAFUSTR_CHECKEXACT(_v)) {
		return KAF_NEWREF(_v);
	}
	if (KAF_TYPE(_v)->str == nullptr)
		return kafObject_repr(_v);

	KafThread* thread = _kafThread_get();

	if (_kaf_enterRecursiveCallThread(thread, " أثناء الحصول على نص الكائن")) {
		return nullptr;
	}
	res_ = (*KAF_TYPE(_v)->str)(_v);
	_kaf_leaveRecursiveCallThread(thread);

	if (res_ == nullptr) {
		return nullptr;
	}
	if (!KAFUSTR_CHECK(res_)) {
		_kafErr_format(thread, _kafExcTypeError_,
			"__نص__ يجب أن يرجع نوع نص (النوع %.200s)",
			KAF_TYPE(res_)->name);
		KAF_DECREF(res_);
		return nullptr;
	}
	return res_;
}

KafObject* _kafObject_functionStr(KafObject* _x) { // 886
	KafObject* qualname{};
	KafIntT ret = kafObject_getOptionalAttr(_x, &KAF_STR(__qualname__), &qualname);
	if (qualname == nullptr) {
		if (ret < 0) {
			return nullptr;
		}
		return kafObject_str(_x);
	}
	KafObject* module{};
	KafObject* result = nullptr;
	ret = kafObject_getOptionalAttr(_x, &KAF_STR(__module__), &module);
	if (module != nullptr and module != KAF_NONE) {
		ret = kafObject_richCompareBool(module, &KAF_STR(Builtins), KAF_NE);
		if (ret < 0) {
			// error
			goto done;
		}
		if (ret > 0) {
			result = kafUStr_fromFormat("%S.%S()", module, qualname);
			goto done;
		}
	}
	else if (ret < 0) {
		goto done;
	}
	result = kafUStr_fromFormat("%S()", qualname);
done:
	KAF_DECREF(qualname);
	KAF_XDECREF(module);
	return result;
}




KafIntT _kafSwappedOp_[] = { KAF_GT, KAF_GE, KAF_EQ, KAF_NE, KAF_LT, KAF_LE }; // 953

static const char* const _opStrings_[] = { "<", "<=", "==", "!=", ">", ">=" }; // 955

static KafObject* do_richCompare(KafThread* _thread,
	KafObject* _v, KafObject* _w, KafIntT _op) { // 959
	RichCmpFunc f_{};
	KafObject* res_{};
	KafIntT checkedReverseOp = 0;

	if (!KAF_IS_TYPE(_v, KAF_TYPE(_w)) and
		kafType_isSubType(KAF_TYPE(_w), KAF_TYPE(_v)) and
		(f_ = KAF_TYPE(_w)->richCompare) != nullptr) {
		checkedReverseOp = 1;
		res_ = (*f_)(_w, _v, _kafSwappedOp_[_op]);
		if (res_ != KAF_NOTIMPLEMENTED)
			return res_;
		KAF_DECREF(res_);
	}
	if ((f_ = KAF_TYPE(_v)->richCompare) != nullptr) {
		res_ = (*f_)(_v, _w, _op);
		if (res_ != KAF_NOTIMPLEMENTED)
			return res_;
		KAF_DECREF(res_);
	}
	if (!checkedReverseOp and (f_ = KAF_TYPE(_w)->richCompare) != nullptr) {
		res_ = (*f_)(_w, _v, _kafSwappedOp_[_op]);
		if (res_ != KAF_NOTIMPLEMENTED)
			return res_;
		KAF_DECREF(res_);
	}

	switch (_op) {
	case KAF_EQ:
		res_ = (_v == _w) ? KAF_TRUE : KAF_FALSE;
		break;
	case KAF_NE:
		res_ = (_v != _w) ? KAF_TRUE : KAF_FALSE;
		break;
	default:
		_kafErr_format(_thread, _kafExcTypeError_,
			"'%s' ليس مدعوم بين حالات من '%.100s' و '%.100s'",
			_opStrings_[_op],
			KAF_TYPE(_v)->name, KAF_TYPE(_w)->name);
		return nullptr;
	}
	return KAF_NEWREF(res_);
}

KafObject* kafObject_richCompare(KafObject* _v, KafObject* _w, KafIntT _op) { // 1011
	KafThread* thread = _kafThread_get();

	if (_v == nullptr or _w == nullptr) {
		//if (!kafErr_occurred(thread)) {
		//	KAFERR_BADINTERNALCALLl();
		//}
		return nullptr;
	}
	if (_kaf_enterRecursiveCallThread(thread, " في المقارنة")) {
		return nullptr;
	}
	KafObject* res_ = do_richCompare(thread, _v, _w, _op);

	_kaf_leaveRecursiveCallThread(thread);
	return res_;
}


KafIntT kafObject_richCompareBool(KafObject* _v,
	KafObject* _w, KafIntT _op) { // 1033
	KafObject* res_{};
	KafIntT ok_{};
	if (_v == _w) {
		if (_op == KAF_EQ)
			return 1;
		else if (_op == KAF_NE)
			return 0;
	}

	res_ = kafObject_richCompare(_v, _w, _op);
	if (res_ == nullptr)
		return -1;
	if (KAFBOOL_CHECK(res_))
		ok_ = (res_ == KAF_TRUE);
	else
		ok_ = kafObject_isTrue(res_);
	KAF_DECREF(res_);
	return ok_;
}

KafHashT kafObject_hashNotImplemented(KafObject* _v) { // 1059
	kafErr_format(_kafExcTypeError_, "نوع غير قابل للترميز التجزيئي: '%.200s'",
		KAF_TYPE(_v)->name);
	return -1;
}

KafHashT kafObject_hash(KafObject* _v) { // 1067
	KafTypeObject* tp_ = KAF_TYPE(_v);
	if (tp_->hash != nullptr)
		return (*tp_->hash)(_v);
	if (!kafType_isReady(tp_)) {
		if (kafType_ready(tp_) < 0)
			return -1;
		if (tp_->hash != nullptr)
			return (*tp_->hash)(_v);
	}
	return kafObject_hashNotImplemented(_v);
}

KafObject* kafObject_getAttrString(KafObject* _v, const char* _name) { // 1088
	KafObject* w_{}, * res_{};

	if (KAF_TYPE(_v)->getAttr != nullptr)
		return (*KAF_TYPE(_v)->getAttr)(_v, (char*)_name);
	w_ = kafUStr_fromString(_name);
	if (w_ == nullptr)
		return nullptr;
	res_ = kafObject_getAttr(_v, w_);
	KAF_DECREF(w_);
	return res_;
}


KafIntT kafObject_setAttrString(KafObject* _v,
	const char* _name, KafObject* _w) { // 1126
	KafObject* s_{};
	KafIntT res_{};

	if (KAF_TYPE(_v)->setAttr != nullptr)
		return (*KAF_TYPE(_v)->setAttr)(_v, (char*)_name, _w);
	s_ = kafUStr_internFromString(_name);
	if (s_ == nullptr) return -1;
	res_ = kafObject_setAttr(_v, s_, _w);
	KAF_XDECREF(s_);
	return res_;
}

KafIntT _kafObject_setAttributeErrorContext(KafObject* _v, KafObject* _name) { // 1177
	if (!kafErr_exceptionMatches(_kafExcAttributeError_)) {
		return 0;
	}
	KafObject* exc = kafErr_getRaisedException();
	if (!kafErr_givenExceptionMatches(exc, _kafExcAttributeError_)) {
		goto restore;
	}
	KafAttributeErrorObject* theExc; theExc = (KafAttributeErrorObject*)exc;
	if (theExc->name or theExc->obj) {
		goto restore;
	}
	if (kafObject_setAttr(exc, &KAF_STR(Name), _name) or
		kafObject_setAttr(exc, &KAF_STR(Obj), _v)) {
		return 1;
	}
restore:
	kafErr_setRaisedException(exc);
	return 0;
}

KafObject* kafObject_getAttr(KafObject* _v, KafObject* _name) { // 1204
	KafTypeObject* tp_ = KAF_TYPE(_v);
	if (!KAFUSTR_CHECK(_name)) {
		kafErr_format(_kafExcTypeError_,
			"اسم الصفة يجب أن يكون نص, وليس '%.200s'",
			KAF_TYPE(_name)->name);
		return nullptr;
	}

	KafObject* result = nullptr;
	if (tp_->getAttro != nullptr) {
		result = (*tp_->getAttro)(_v, _name);
	}
	else if (tp_->getAttr != nullptr) {
		const char* nameStr = kafUStr_asUTF8(_name);
		if (nameStr == nullptr) {
			return nullptr;
		}
		result = (*tp_->getAttr)(_v, (char*)nameStr);
	}
	else {
		kafErr_format(_kafExcAttributeError_,
			"الكائن '%.100s' لا يملك هذه الصفة '%U'",
			tp_->name, _name);
	}

	if (result == nullptr) {
		_kafObject_setAttributeErrorContext(_v, _name);
	}
	return result;
}

KafIntT kafObject_getOptionalAttr(KafObject* _v,
	KafObject* _name, KafObject** _result) { // 1238
	KafTypeObject* tp_ = KAF_TYPE(_v);

	if (!KAFUSTR_CHECK(_name)) {
		kafErr_format(_kafExcTypeError_,
			"اسم الصفة يجب أن يكون نص, وليس '%.200s'",
			KAF_TYPE(_name)->name);
		*_result = nullptr;
		return -1;
	}

	if (tp_->getAttro == kafObject_genericGetAttr) {
		*_result = _kafObject_genericGetAttrWithDict(_v, _name, nullptr, 1);
		if (*_result != nullptr) {
			return 1;
		}
		if (kafErr_occurred()) {
			return -1;
		}
		return 0;
	}
	if (tp_->getAttro == _kafType_getAttro) {
		KafIntT suppressMissingAttributeException = 0;
		*_result = _kafType_getAttroImpl((KafTypeObject*)_v, _name, &suppressMissingAttributeException);
		if (suppressMissingAttributeException) {
			return 0;
		}
	}
	else if (tp_->getAttro == (GetAttroFunc)kafModule_getAttro) {
		*_result = kafModule_getAttroImpl((KafModuleObject*)_v, _name, 1);
		if (*_result != nullptr) {
			return 1;
		}
		if (kafErr_occurred()) {
			return -1;
		}
		return 0;
	}
	else if (tp_->getAttro != nullptr) {
		*_result = (*tp_->getAttro)(_v, _name);
	}
	else if (tp_->getAttr != nullptr) {
		const char* nameStr = kafUStr_asUTF8(_name);
		if (nameStr == nullptr) {
			*_result = nullptr;
			return -1;
		}
		*_result = (*tp_->getAttr)(_v, (char*)nameStr);
	}
	else {
		*_result = nullptr;
		return 0;
	}

	if (*_result != nullptr) {
		return 1;
	}
	if (!kafErr_exceptionMatches(_kafExcAttributeError_)) {
		return -1;
	}
	kafErr_clear();
	return 0;
}


KafIntT kafObject_hasAttrWithError(KafObject* _obj, KafObject* _name) { // 1330
	KafObject* res{};
	KafIntT rc = kafObject_getOptionalAttr(_obj, _name, &res);
	KAF_XDECREF(res);
	return rc;
}


KafIntT kafObject_setAttr(KafObject* _v,
	KafObject* _name, KafObject* _value) { // 1354
	KafTypeObject* tp_ = KAF_TYPE(_v);
	KafIntT err{};

	if (!KAFUSTR_CHECK(_name)) {
		kafErr_format(_kafExcTypeError_,
			"اسم الصفة يجب أن يكون نص, وليس '%.200s'",
			KAF_TYPE(_name)->name);
		return -1;
	}
	KAF_INCREF(_name);

	KafInterpreter* interp = _kafInterpreter_get();
	_kafUStr_internMortal(interp, &_name);
	if (tp_->setAttro != nullptr) {
		err = (*tp_->setAttro)(_v, _name, _value);
		KAF_DECREF(_name);
		return err;
	}
	if (tp_->setAttr != nullptr) {
		const char* nameStr = kafUStr_asUTF8(_name);
		if (nameStr == nullptr) {
			KAF_DECREF(_name);
			return -1;
		}
		err = (*tp_->setAttr)(_v, (char*)nameStr, _value);
		KAF_DECREF(_name);
		return err;
	}
	KAF_DECREF(_name);
	if (tp_->getAttr == nullptr and tp_->getAttro == nullptr) {
		kafErr_format(_kafExcTypeError_,
			"'%.100s' كائن لا يملك الخواص "
			"(%s .%U)", tp_->name,
			_value == nullptr ? "احذف" : "اسناد إلى", _name);
	}
	else {
		kafErr_format(_kafExcTypeError_,
			"'%.100s' كائن يملك خواص للقراءة فقط "
			"(%s .%U)", tp_->name,
			_value == nullptr ? "احذف" : "اسناد إلى", _name);
	}
	return -1;
}

KafIntT kafObject_delAttr(KafObject* _v, KafObject* _name) { // 1404
	return kafObject_setAttr(_v, _name, nullptr);
}


KafObject** _kafObject_computedDictPointer(KafObject* _obj) { // 1409
	KafTypeObject* tp = KAF_TYPE(_obj);

	KafSizeT dictOffset = tp->dictOffset;
	if (dictOffset == 0) {
		return nullptr;
	}

	if (dictOffset < 0) {
		KafSizeT tsize = KAF_SIZE(_obj);
		if (tsize < 0) {
			tsize = -tsize;
		}
		KafUSizeT size = kafObject_varSize(tp, tsize);
		dictOffset += (KafSizeT)size;
	}
	return (KafObject**)((char*)_obj + dictOffset);
}

KafObject** _kafObject_getDictPtr(KafObject* _obj) { // 1483
	if ((KAF_TYPE(_obj)->flags & KAF_TPFLAGS_MANAGED_DICT) == 0) {
		return _kafObject_computedDictPointer(_obj);
	}
	KafDictObject* dict = _kafObject_getManagedDict(_obj);
	if (dict == nullptr and KAF_TYPE(_obj)->flags & KAF_TPFLAGS_INLINE_VALUES) {
		dict = _kafObject_materializeManagedDict(_obj);
		if (dict == nullptr) {
			kafErr_clear();
			return nullptr;
		}
	}
	return (KafObject**)&_kafObject_managedDictPointer(_obj)->dict;
}

KafObject* kafObject_selfIter(KafObject* _obj) { // 1461
	return KAF_NEWREF(_obj);
}

KafObject* _kafObject_nextNotImplemented(KafObject* _self) { // 1472
	kafErr_format(_kafExcTypeError_,
		"الكائن '%.200s' غير قابل للتكرار",
		KAF_TYPE(_self)->name);
	return nullptr;
}


KafIntT _kafObject_getMethod(KafObject* _obj,
	KafObject* _name, KafObject** _method) { // 1492
	KafIntT meth_found = 0;

	KafTypeObject* tp = KAF_TYPE(_obj);
	if (!kafType_isReady(tp)) {
		if (kafType_ready(tp) < 0) {
			return 0;
		}
	}

	if (tp->getAttro != kafObject_genericGetAttr or !KAFUSTR_CHECKEXACT(_name)) {
		*_method = kafObject_getAttr(_obj, _name);
		return 0;
	}

	KafObject* descr = _kafType_lookupRef(tp, _name);
	DescrGetFunc f = nullptr;
	if (descr != nullptr) {
		if (_kafType_hasFeature(KAF_TYPE(descr), KAF_TPFLAGS_METHOD_DESCRIPTOR)) {
			meth_found = 1;
		}
		else {
			f = KAF_TYPE(descr)->descrGet;
			if (f != nullptr and kafDescr_isData(descr)) {
				*_method = f(descr, _obj, (KafObject*)KAF_TYPE(_obj));
				KAF_DECREF(descr);
				return 0;
			}
		}
	}
	KafObject* dict{}, * attr{};
	if ((tp->flags & KAF_TPFLAGS_INLINE_VALUES) and
		kafObject_tryGetInstanceAttribute(_obj, _name, &attr)) {
		if (attr != nullptr) {
			*_method = attr;
			KAF_XDECREF(descr);
			return 0;
		}
		dict = nullptr;
	}
	else if ((tp->flags & KAF_TPFLAGS_MANAGED_DICT)) {
		dict = (KafObject*)_kafObject_getManagedDict(_obj);
	}
	else {
		KafObject** dictptr = _kafObject_computedDictPointer(_obj);
		if (dictptr != nullptr) {
			dict = *dictptr;
		}
		else {
			dict = nullptr;
		}
	}
	if (dict != nullptr) {
		KAF_INCREF(dict);
		if (kafDict_getItemRef(dict, _name, _method) != 0) {
			// found or error
			KAF_DECREF(dict);
			KAF_XDECREF(descr);
			return 0;
		}
		// not found
		KAF_DECREF(dict);
	}

	if (meth_found) {
		*_method = descr;
		return 1;
	}

	if (f != nullptr) {
		*_method = f(descr, _obj, (KafObject*)KAF_TYPE(_obj));
		KAF_DECREF(descr);
		return 0;
	}

	if (descr != nullptr) {
		*_method = descr;
		return 0;
	}

	kafErr_format(_kafExcAttributeError_,
		"الكائن '%.100s' لا يملك هذه الصفة '%U'",
		tp->name, _name);

	_kafObject_setAttributeErrorContext(_obj, _name);
	return 0;
}


KafObject* _kafObject_genericGetAttrWithDict(KafObject* _obj, KafObject* _name,
	KafObject* _dict, KafIntT _suppress) { // 1587

	KafTypeObject* tp = KAF_TYPE(_obj);
	KafObject* descr = nullptr;
	KafObject* res = nullptr;
	DescrGetFunc f_{};

	if (!KAFUSTR_CHECK(_name)) {
		kafErr_format(_kafExcTypeError_,
			"اسم الصفة يجب أن يكون نص, وليس '%.200s'",
			KAF_TYPE(_name)->name);
		return nullptr;
	}
	KAF_INCREF(_name);

	if (!kafType_isReady(tp)) {
		if (kafType_ready(tp) < 0)
			goto done;
	}

	descr = _kafType_lookupRef(tp, _name);

	f_ = nullptr;
	if (descr != nullptr) {
		f_ = KAF_TYPE(descr)->descrGet;
		if (f_ != nullptr and kafDescr_isData(descr)) {
			res = f_(descr, _obj, (KafObject*)KAF_TYPE(_obj));
			if (res == nullptr and _suppress
				and kafErr_exceptionMatches(_kafExcAttributeError_)
				) {
				kafErr_clear();
			}
			goto done;
		}
	}
	if (_dict == nullptr) {
		if ((tp->flags & KAF_TPFLAGS_INLINE_VALUES)) {
			if (KAFUSTR_CHECKEXACT(_name) and
				kafObject_tryGetInstanceAttribute(_obj, _name, &res)) {
				if (res != nullptr) {
					goto done;
				}
			}
			else {
				_dict = (KafObject*)_kafObject_materializeManagedDict(_obj);
				if (_dict == nullptr) {
					res = nullptr;
					goto done;
				}
			}
		}
		else if ((tp->flags & KAF_TPFLAGS_MANAGED_DICT)) {
			_dict = (KafObject*)_kafObject_getManagedDict(_obj);
		}
		else {
			KafObject** dictPtr = _kafObject_computedDictPointer(_obj);
			if (dictPtr) {
				_dict = *dictPtr;
			}
		}
	}
	if (_dict != nullptr) {
		KAF_INCREF(_dict);
		KafIntT rc = kafDict_getItemRef(_dict, _name, &res);
		KAF_DECREF(_dict);
		if (res != nullptr) {
			goto done;
		}
		else if (rc < 0) {
			if (_suppress
				and kafErr_exceptionMatches(_kafExcAttributeError_)
				) {
				kafErr_clear();
			}
			else {
				goto done;
			}
		}
	}

	if (f_ != nullptr) {
		res = f_(descr, _obj, (KafObject*)KAF_TYPE(_obj));
		if (res == nullptr and _suppress
			/*and kafErr_exceptionMatches(kafExAttributeError)*/
			) {
			kafErr_clear();
		}
		goto done;
	}

	if (descr != nullptr) {
		res = descr;
		descr = nullptr;
		goto done;
	}

	if (!_suppress) {
		kafErr_format(_kafExcAttributeError_,
			"الكائن '%.100s' لا يملك هذه الصفة '%U'",
			tp->name, _name);

		_kafObject_setAttributeErrorContext(_obj, _name);
	}
done:
	KAF_XDECREF(descr);
	KAF_DECREF(_name);
	return res;
}

KafObject* kafObject_genericGetAttr(KafObject* _obj, KafObject* _name) { // 1699
	return _kafObject_genericGetAttrWithDict(_obj, _name, nullptr, 0);
}

KafIntT _kafObject_genericSetAttrWithDict(KafObject* _obj, KafObject* _name,
	KafObject* _value, KafObject* _dict) { // 1705
	KafTypeObject* tp = KAF_TYPE(_obj);
	KafObject* descr{};
	DescrSetFunc f{};
	KafIntT res = -1;

	if (!KAFUSTR_CHECK(_name)) {
		kafErr_format(_kafExcTypeError_,
			"اسم الصفة يجب أن يكون نص, وليس '%.200s'",
			KAF_TYPE(_name)->name);
		return -1;
	}

	if (!kafType_isReady(tp) and kafType_ready(tp) < 0) {
		return -1;
	}

	KAF_INCREF(_name);
	KAF_INCREF(tp);
	descr = _kafType_lookupRef(tp, _name);

	if (descr != nullptr) {
		f = KAF_TYPE(descr)->descrSet;
		if (f != nullptr) {
			res = f(descr, _obj, _value);
			goto done;
		}
	}

	if (_dict == nullptr) {
		KafObject** dictptr{};

		if ((tp->flags & KAF_TPFLAGS_INLINE_VALUES)) {
			res = kafObject_storeInstanceAttribute(_obj, _name, _value);
			goto error_check;
		}

		if ((tp->flags & KAF_TPFLAGS_MANAGED_DICT)) {
			KafManagedDictPointer* managed_dict = _kafObject_managedDictPointer(_obj);
			dictptr = (KafObject**)&managed_dict->dict;
		}
		else {
			dictptr = _kafObject_computedDictPointer(_obj);
		}
		if (dictptr == nullptr) {
			if (descr == nullptr) {
				if (tp->setAttro == kafObject_genericSetAttr) {
					kafErr_format(_kafExcAttributeError_,
						"الكائن '%.100s' لا يملك هذه الصفة '%U' ولا يملك "
						"__فهرس__ لإضافة صفة جديدة",
						tp->name, _name);
				}
				else {
					kafErr_format(_kafExcAttributeError_,
						"الكائن '%.100s' لا يملك هذه الصفة '%U'",
						tp->name, _name);
				}
				_kafObject_setAttributeErrorContext(_obj, _name);
			}
			else {
				kafErr_format(_kafExcAttributeError_,
					"صفة الكائن '%.100s' '%U' للقراءة-فقط",
					tp->name, _name);
			}
			goto done;
		}
		else {
			res = kafObjectDict_setItem(tp, _obj, dictptr, _name, _value);
		}
	}
	else {
		KAF_INCREF(_dict);
		if (_value == nullptr)
			res = kafDict_delItem(_dict, _name);
		else
			res = kafDict_setItem(_dict, _name, _value);
		KAF_DECREF(_dict);
	}
error_check:
	if (res < 0 and kafErr_exceptionMatches(_kafExcKeyError_)) {
		kafErr_format(_kafExcAttributeError_,
			"الكائن '%.100s' لا يملك الصفة '%U'",
			tp->name, _name);
		_kafObject_setAttributeErrorContext(_obj, _name);
	}
done:
	KAF_XDECREF(descr);
	KAF_DECREF(tp);
	KAF_DECREF(_name);
	return res;
}


KafIntT kafObject_genericSetAttr(KafObject* _obj,
	KafObject* _name, KafObject* _value) { // 1840
	return _kafObject_genericSetAttrWithDict(_obj, _name, _value, nullptr);
}

KafIntT kafObject_genericSetDict(KafObject* _obj,
	KafObject* _value, void* _context) { // 1846
	KafObject** dictptr = _kafObject_getDictPtr(_obj);
	if (dictptr == nullptr) {
		if (_kafType_hasFeature(KAF_TYPE(_obj), KAF_TPFLAGS_INLINE_VALUES) and
			_kafObject_getManagedDict(_obj) == nullptr
			) {
			/* Was unable to convert to dict */
			//kafErr_noMemory();
		}
		else {
			kafErr_setString(_kafExcAttributeError_,
				"هذا الكائن لا يملك __فهرس__");
		}
		return -1;
	}
	if (_value == nullptr) {
		kafErr_setString(_kafExcTypeError_, "لا يمكن حذف __فهرس__");
		return -1;
	}
	if (!KAFDICT_CHECK(_value)) {
		kafErr_format(_kafExcTypeError_,
			"__فهرس__ يجب أن يضبط إلى فهرس, "
			"وليس '%.200s'", KAF_TYPE(_value)->name);
		return -1;
	}
	KAF_BEGIN_CRITICAL_SECTION(_obj);
	KAF_XSETREF(*dictptr, KAF_NEWREF(_value));
	KAF_END_CRITICAL_SECTION();
	return 0;
}

KafIntT kafObject_isTrue(KafObject* _v) { // 1883
	KafSizeT res_{};
	if (_v == KAF_TRUE)
		return 1;
	if (_v == KAF_FALSE)
		return 0;
	if (_v == KAF_NONE)
		return 0;
	else if (KAF_TYPE(_v)->asNumber != nullptr and
		KAF_TYPE(_v)->asNumber->bool_ != nullptr)
		res_ = (*KAF_TYPE(_v)->asNumber->bool_)(_v);
	else if (KAF_TYPE(_v)->asMapping != nullptr and
		KAF_TYPE(_v)->asMapping->length != nullptr)
		res_ = (*KAF_TYPE(_v)->asMapping->length)(_v);
	else if (KAF_TYPE(_v)->asSequence != nullptr and
		KAF_TYPE(_v)->asSequence->length != nullptr)
		res_ = (*KAF_TYPE(_v)->asSequence->length)(_v);
	else
		return 1;
	return (res_ > 0) ? 1 : KAF_SAFE_DOWNCAST(res_, KafSizeT, KafIntT);
}


KafIntT kafCallable_check(KafObject* _x) { // 1884
	if (_x == nullptr)
		return 0;
	return KAF_TYPE(_x)->call != nullptr;
}

static KafObject* none_repr(KafObject* _op) { // 1970
	return kafUStr_fromString("عدم");
}

KafTypeObject _kafNoneType_ = { // 2049
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "عدم",
	.repr = none_repr,
	.flags = KAF_TPFLAGS_DEFAULT,
};

KafObject _kafNoneClass_ = KAFOBJECT_HEAD_INIT(&_kafNoneType_); // 2090

KafTypeObject _kafNotImplementedType_ = { // 2149
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "نوع_غير_مطبق",
	.basicSize = 0,
	.itemSize = 0,
};

KafObject _kafNotImplementedClass_ = KAFOBJECT_HEAD_INIT(&_kafNotImplementedType_); // 2190



static KafTypeObject* staticTypes[] = {
	// The two most important base types: must be initialized first and
	// deallocated last.
	&_kafBaseObjectType_,
	&_kafTypeType_,

	//&_kafAsyncGenType_,
	//&_kafByteArrayIterType_, // 
	&_kafByteArrayType_,
	//&_kafBytesIterType_,
	&_kafBytesType_,
	&_kafCPPFunctionType_,
	//&_kafCallIterType_,
	&_kafCapsuleType_,
	&_kafCellType_,
	&_kafClassMethodDescrType_,
	&_kafClassMethodType_,
	&_kafCodeType_,
	&_kafComplexType_,
	//&_kafContextTokenType_,
	//&_kafContextVarType_,
	//&_kafContextType_,
	//&_kafCoroType_,
	&_kafDictItemsType_,
	&_kafDictIterItemType_,
	&_kafDictIterKeyType_,
	//&_kafDictIterValueType_,
	&_kafDictKeysType_,
	//&_kafDictProxyType_,
	&_kafDictRevIterItemType_,
	&_kafDictRevIterKeyType_,
	&_kafDictRevIterValueType_,
	&_kafDictValuesType_,
	&_kafDictType_,
	//&_kafEllipsisType_,
	&_kafEnumType_,
	//&_kafFilterType_,
	&_kafFloatType_,
	&_kafFrameType_,
	&_kafFrameLocalsProxyType_,
	&_kafFrozenSetType_,
	&_kafFunctionType_,
	//&_kafGenType_,
	&_kafGetSetDescrType_,
	//&_kafInstanceMethodType_,
	//&_kafListIterType_,
	//&_kafListRevIterType_,
	&_kafListType_,
	&_kafLongRangeIterType_,
	&_kafLongType_,
	//&_kafMapType_,
	&_kafMemberDescrType_,
	//&_kafMemoryViewType_,
	//&_kafMethodDescrType_,
	&_kafMethodType_,
	&_kafModuleDefType_,
	&_kafModuleType_,
	//&_kafODictIterType_,
	//&_kafPickleBufferType_,
	&_kafPropertyType_,
	&_kafRangeIterType_,
	&_kafRangeType_,
	&_kafReversedType_,
	//&_kafSTEntryType_,
	&_kafSeqIterType_,
	//&_kafSetIterType_,
	&_kafSetType_,
	&_kafSliceType_,
	&_kafStaticMethodType_,
	&_kafStdPrinterType_,
	&_kafSuperType_,
	//&_kafTraceBackType_,
	//&_kafTupleIterType_,
	&_kafTupleType_,
	//&_kafUStrIterType_,
	&_kafUStrType_,
	&_kafWrapperDescrType_,
	&_kafZipType_,
	&_kafGenericAliasType_,
	//&_kafAnextAwaitableType_,
	//&_kafAsyncGenASendType_,
	//&_kafAsyncGenAThrowType_,
	//&_kafAsyncGenWrappedValueType_,
	//&_kafBufferWrapperType_,
	//&_kafContextTokenMissingType_,
	//&_kafCoroWrapperType_,

	//&_kafGenericAliasIterType_,
	//&_kafHamtItemsType_,
	//&_kafHamtKeysType_,
	//&_kafHamtValuesType_,
	//&_kafHamtArrayNodeType_,
	//&_kafHamtBitmapNodeType_,
	//&_kafHamtCollisionNodeType_,
	//&_kafHamtType_,
	//&_kafInstructionSequenceType_,
	//&_kafLegacyEventHandlerType_,
	//&_kafLineIterator_,
	&_kafManagedBufferType_,
	//&_kafMemoryIterType_,
	//&_kafMethodWrapperType_,
	//&_kafNamespaceType_,
	&_kafNoneType_,
	&_kafNotImplementedType_,
	//&_kafPositionsIterator_,
	//&_kafUStrASCIIIterType_,
	//&_kafUnionType_,

	// class
	&_kafBoolType_,
	&_kafCPPMethodType_,
	//&_kafODictItemsType_,
	//&_kafODictKeysType_,
	//&_kafODictValuesType_,
	//&_kafODictType_,
};


KafStatus kafTypes_initTypes(KafInterpreter* _interp) { // 2362
	for (KafUSizeT i = 0; i < KAF_ARRAY_LENGTH(staticTypes); i++) {
		KafTypeObject* type = staticTypes[i];
		if (kafStaticType_initBuiltin(_interp, type) < 0) {
			return KAFSTATUS_ERR("Can't initialize builtin type");
		}
		if (type == &_kafTypeType_) {
			// nothing
		}
	}

	//if (kaf_initializeGeneric(_interp) < 0) {
	//	return KAFSTATUS_ERR("Can't initialize generic types");
	//}

	return KAFSTATUS_OK();
}


static inline void new_reference(KafObject* _op) { // 2405
	_op->threadID = kaf_threadID();
	_op->padding = 0;
	_op->mutex = { .bits = 0 };
	_op->gcBits = 0;
	_op->refLocal = 1;
	_op->refShared = 0;

	_KAFREFTRACERTRACK(_op, KafRefTracerEvent_::Kaf_RefTracer_Create);
}

void _kaf_newReference(KafObject* _op) { // 2429
	new_reference(_op);
}



void _kaf_newReferenceNoTotal(KafObject* _op) { //2438
	new_reference(_op);
}

void _kaf_setImmortalUntracked(KafObject* _op) { // 2444

	_op->threadID = KAF_UNOWNED_TID;
	_op->refLocal = KAF_IMMORTAL_REFCNT_LOCAL;
	_op->refShared = 0;
}

void _kaf_setImmortal(KafObject* _op) { // 2463
	if (kafObject_isGC(_op) and KAFOBJECT_GC_IS_TRACKED(_op)) {
		KAFOBJECT_GC_UNTRACK(_op);
	}
	_kaf_setImmortalUntracked(_op);
}

void kafObject_setDeferredRefcount(KafObject* _op) { // 2472
	kafObject_setGCBits(_op, KAFGC_BITS_DEFERRED);
	_op->refShared = KAF_REF_SHARED(KAF_REF_DEFERRED, 0);
}


KafIntT kaf_reprEnter(KafObject* _obj) { // 2690
	KafObject* dict{};
	KafObject* list{};
	KafSizeT i{};

	dict = kafThreadState_getDict();
	if (dict == nullptr)
		return 0;
	list = kafDict_getItemWithError(dict, &KAF_ID(KafRepr));
	if (list == nullptr) {
		if (kafErr_occurred()) {
			return -1;
		}
		list = kafList_new(0);
		if (list == nullptr)
			return -1;
		if (kafDict_setItem(dict, &KAF_ID(KafRepr), list) < 0)
			return -1;
		KAF_DECREF(list);
	}
	i = KAFLIST_GET_SIZE(list);
	while (--i >= 0) {
		if (KAFLIST_GET_ITEM(list, i) == _obj)
			return 1;
	}
	if (kafList_append(list, _obj) < 0)
		return -1;
	return 0;
}

void kaf_reprLeave(KafObject* _obj) { // 2724
	KafObject* dict{};
	KafObject* list{};
	KafSizeT i{};

	//KafObject* exc = kafErr_getRaisedException();

	dict = kafThreadState_getDict();
	if (dict == nullptr)
		goto finally;

	list = kafDict_getItemWithError(dict, &KAF_ID(KafRepr));
	if (list == nullptr or !KAFLIST_CHECK(list))
		goto finally;

	i = KAFLIST_GET_SIZE(list);
	/* Count backwards because we always expect obj to be list[-1] */
	while (--i >= 0) {
		if (KAFLIST_GET_ITEM(list, i) == _obj) {
			kafList_setSlice(list, i, i + 1, nullptr);
			break;
		}
	}

	finally:
	//kafErr_setRaisedException(exc);
	return; //* delete
}


void _kafTrashThread_depositObject(KafThread* _tstate, KafObject* _op) { // 2761
	_op->threadID = (uintptr_t)_tstate->deleteLater;
	_tstate->deleteLater = _op;
}

void _kafTrashThread_destroyChain(KafThread* _thread) { // 2777
	_thread->cppRecursionRemaining--;
	while (_thread->deleteLater) {
		KafObject* op = _thread->deleteLater;
		Destructor dealloc = KAF_TYPE(op)->dealloc;

		_thread->deleteLater = (KafObject*)op->threadID;
		op->threadID = 0;
		kafAtomic_storeSizeRelaxed(&op->refShared, KAF_REF_MERGED);

		(*dealloc)(op);
	}
	_thread->cppRecursionRemaining++;
}


void kaf_dealloc(KafObject* _op) { // 2868
	KafTypeObject* type = KAF_TYPE(_op);
	Destructor dealloc = type->dealloc;

	_KAFREFTRACERTRACK(_op, KafRefTracerEvent_::Kaf_RefTracer_Destroy);

	(*dealloc)(_op);
}








#undef KAF_TYPE
KafTypeObject* KAF_TYPE(KafObject* _ob) { // 3042
	return _kaf_type(_ob);
}


#undef KAF_REFCNT
KafSizeT KAF_REFCNT(KafObject* _ob) { // 3051
	return _kaf_refCnt(_ob);
}






static KafObject* constants[] = { // 3026
	&_kafNoneClass_,                   // KAF_CONSTANT_NONE
	(KafObject*)(&_kafFalseClass_),     // KAF_CONSTANT_FALSE
	(KafObject*)(&_kafTrueClass_),      // KAF_CONSTANT_TRUE
	&_kafEllipsisObject_,               // KAF_CONSTANT_ELLIPSIS
	&_kafNotImplementedClass_,         // KAF_CONSTANT_NOT_IMPLEMENTED
	nullptr,  // KAF_CONSTANT_ZERO
	nullptr,  // KAF_CONSTANT_ONE
	nullptr,  // KAF_CONSTANT_EMPTY_STR
	nullptr,  // KAF_CONSTANT_EMPTY_BYTES
	nullptr,  // KAF_CONSTANT_EMPTY_TUPLE
};

void _kaf_getConstantInit(void) { // 3039
	constants[KAF_CONSTANT_ZERO] = _kafLong_getZero();
	constants[KAF_CONSTANT_ONE] = _kafLong_getOne();
	constants[KAF_CONSTANT_EMPTY_STR] = kafUStr_new(0, 0);
	constants[KAF_CONSTANT_EMPTY_BYTES] = kafBytes_fromStringAndSize(nullptr, 0);
	constants[KAF_CONSTANT_EMPTY_TUPLE] = kafTuple_new(0);
}

KafObject* kaf_getConstant(KafUIntT _constantId) { // 3055
	if (_constantId < KAF_ARRAY_LENGTH(constants)) {
		return constants[_constantId];
	}
	else {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
}
