#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Call.h"
#include "KafCore_Eval.h"
#include "KafCore_Object.h"
#include "KafCore_Long.h"
#include "KafCore_Errors.h"
#include "KafCore_State.h"
#include "KafCore_UnionObject.h"



/* Shorthands to return certain errors */

static KafObject* type_error(const char* msg, KafObject* obj) { // 18
	kafErr_format(_kafExcTypeError_, msg, KAF_TYPE(obj)->name);
	return nullptr;
}


static KafObject* null_error(void) { // 27
	KafThread* thread = _kafThread_get();
	if (!_kafErr_occurred(thread)) {
		_kafErr_setString(thread, _kafExcSystemError_,
			"معامل عدم ضمن إجراء داخلي");
	}
	return nullptr;
}

KafObject* kafObject_type(KafObject *_o) { // 40
	KafObject *v{};

	if (_o == nullptr) {
		return null_error();
	}

	v = (KafObject *)KAF_TYPE(_o);
	return KAF_NEWREF(v);
}

KafSizeT kafObject_size(KafObject* _o) { // 53
	if (_o == nullptr) {
		null_error();
		return -1;
	}

	KafSequenceMethods* m_ = KAF_TYPE(_o)->asSequence;
	if (m_ and m_->length) {
		KafSizeT len = m_->length(_o);
		return len;
	}

	return kafMapping_size(_o);
}

#undef KAFOBJECT_LENGTH
KafSizeT kafObject_length(KafObject* _o) { // 72
	return kafObject_size(_o);
}
#define KAFOBJECT_LENGTH kafObject_size

KafIntT kafObject_hasLen(KafObject* _o) { // 79
	return (KAF_TYPE(_o)->asSequence and KAF_TYPE(_o)->asSequence->length)
		or (KAF_TYPE(_o)->asMapping and KAF_TYPE(_o)->asMapping->length);
}



KafSizeT kafObject_lengthHint(KafObject* _o,
	KafSizeT _defaultValue) { // 91
	KafObject* hint{}, * result{};
	KafSizeT res{};
	if (kafObject_hasLen(_o)) {
		res = KAFOBJECT_LENGTH(_o);
		if (res < 0) {
			KafThread* thread = _kafThread_get();
			if (!_kafErr_exceptionMatches(thread, _kafExcTypeError_)) {
				return -1;
			}
			_kafErr_clear(thread);
		}
		else {
			return res;
		}
	}
	hint = _kafObject_lookupSpecial(_o, &KAF_ID(__lengthHint__));
	if (hint == nullptr) {
		if (kafErr_occurred()) {
			return -1;
		}
		return _defaultValue;
	}
	result = _kafObject_callNoArgs(hint);
	KAF_DECREF(hint);
	if (result == nullptr) {
		KafThread* tstate = _kafThread_get();
		if (_kafErr_exceptionMatches(tstate, _kafExcTypeError_)) {
			_kafErr_clear(tstate);
			return _defaultValue;
		}
		return -1;
	}
	else if (result == KAF_NOTIMPLEMENTED) {
		KAF_DECREF(result);
		return _defaultValue;
	}
	if (!KAFLONG_CHECK(result)) {
		kafErr_format(_kafExcTypeError_, "__lengthHint__ من المفترض أن تكون عدد صحيح, وليس %.100s",
			KAF_TYPE(result)->name);
		KAF_DECREF(result);
		return -1;
	}
	res = kafLong_asSizeT(result);
	KAF_DECREF(result);
	if (res < 0 and kafErr_occurred()) {
		return -1;
	}
	if (res < 0) {
		kafErr_format(_kafExcValueError_, "__lengthHint__() يجب أن ترجع >= 0");
		return -1;
	}
	return res;
}

KafObject* kafObject_getItem(KafObject* _o, KafObject* _key) { // 150

	if (_o == nullptr or _key == nullptr) {
		return null_error();
	}

	KafMappingMethods* m_ = KAF_TYPE(_o)->asMapping;
	if (m_ and m_->subscript) {
		KafObject* item = m_->subscript(_o, _key);
		return item;
	}

	KafSequenceMethods* ms = KAF_TYPE(_o)->asSequence;
	if (ms and ms->item) {
		if (_kafIndex_check(_key)) {
			KafSizeT keyValue;
			keyValue = kafNumber_asSizeT(_key, _kafExcIndexError_);
			return kafSequence_getItem(_o, keyValue);
		}
		else {
			return type_error("مؤشر التكرار يجب "
				"أن يكون عدد صحيح, وليس '%.200s'", _key);
		}
	}

	if (KAFTYPE_CHECK(_o)) {
		KafObject* meth{}, * result{};

		if ((KafTypeObject*)_o == &_kafTypeType_) {
			return kaf_genericAlias(_o, _key);
		}

		if (kafObject_getOptionalAttr(_o, &KAF_ID(__classGetItem__), &meth) < 0) {
			return nullptr;
		}
		if (meth and meth != KAF_NONE) {
			result = kafObject_callOneArg(meth, _key);
			KAF_DECREF(meth);
			return result;
		}
		KAF_XDECREF(meth);
		kafErr_format(_kafExcTypeError_, "نوع '%.200s' ليس نص جزئي",
			((KafTypeObject*)_o)->name);
		return nullptr;
	}

	return type_error("'%.200s' كائن ليس من نوع نص جزئي", _o);
}



KafIntT kafMapping_getOptionalItem(KafObject* _obj,
	KafObject* _key, KafObject** _result) { // 203
	if (KAFDICT_CHECKEXACT(_obj)) {
		return kafDict_getItemRef(_obj, _key, _result);
	}

	*_result = kafObject_getItem(_obj, _key);
	if (*_result) {
		return 1;
	}
	if (!kafErr_exceptionMatches(_kafExcKeyError_)) {
		return -1;
	}
	kafErr_clear();
	return 0;
}


KafIntT kafObject_setItem(KafObject* _o,
	KafObject* _key, KafObject* _value) { // 222
	if (_o == nullptr or _key == nullptr or _value == nullptr) {
		null_error();
		return -1;
	}

	KafMappingMethods* m_ = KAF_TYPE(_o)->asMapping;
	if (m_ and m_->assSubscript) {
		KafIntT res = m_->assSubscript(_o, _key, _value);
		return res;
	}

	if (KAF_TYPE(_o)->asSequence) {
		if (_kafIndex_check(_key)) {
			KafSizeT keyValue{};
			keyValue = kafNumber_asSizeT(_key, _kafExcIndexError_);
			if (keyValue == -1 and kafErr_occurred())
				return -1;
			return kafSequence_setItem(_o, keyValue, _value);
		}
		else if (KAF_TYPE(_o)->asSequence->assItem) {
			type_error("مؤشر التكرار يجب "
				"أن يكون عدد صحيح, وليس '%.200s'", _key);
			return -1;
		}
	}

	type_error("الكائن '%.200s' لا يدعم إسناد العنصر", _o);
	return -1;
}


KafIntT kafObject_delItem(KafObject* _o, KafObject* _key) { // 256
	if (_o == nullptr or _key == nullptr) {
		null_error();
		return -1;
	}

	KafMappingMethods* m = KAF_TYPE(_o)->asMapping;
	if (m and m->assSubscript) {
		KafIntT res = m->assSubscript(_o, _key, (KafObject*)nullptr);
		return res;
	}

	if (KAF_TYPE(_o)->asSequence) {
		if (_kafIndex_check(_key)) {
			KafSizeT keyValue{};
			keyValue = kafNumber_asSizeT(_key, _kafExcIndexError_);
			if (keyValue == -1 and kafErr_occurred())
				return -1;
			return kafSequence_delItem(_o, keyValue);
		}
		else if (KAF_TYPE(_o)->asSequence->assItem) {
			type_error("مؤشر التكرار يجب "
				"أن يكون عدد صحيح, وليس '%.200s'", _key);
			return -1;
		}
	}

	type_error("الكائن '%.200s' لا يدعم حذف العنصر", _o);
	return -1;
}


KafIntT kafObject_checkBuffer(KafObject* _obj) { // 310
	KafBufferProcs* tpAsBuffer = KAF_TYPE(_obj)->asBuffer;
	return (tpAsBuffer != nullptr and tpAsBuffer->getBuffer != nullptr);
}


KafIntT kafObject_getBuffer(KafObject* obj, KafBuffer* view, KafIntT flags) { // 425
	if (flags != KAFBUF_SIMPLE) {  /* fast path */
		if (flags == KAFBUF_READ or flags == KAFBUF_WRITE) {
			//KAFERR_BADINTERNALCALL();
			return -1;
		}
	}
	KafBufferProcs* pb = KAF_TYPE(obj)->asBuffer;

	if (pb == nullptr or pb->getBuffer == nullptr) {
		kafErr_format(_kafExcTypeError_,
			"من المفترض كائن من نوع ثمانيات, وليس '%.100s'",
			KAF_TYPE(obj)->name);
		return -1;
	}
	KafIntT res = (*pb->getBuffer)(obj, view, flags);
	return res;
}


static KafIntT _IsFortranContiguous(const KafBuffer* view) { // 447
	KafSizeT sd{}, dim{};
	KafIntT i{};

	/* 1) len = product(shape) * itemSize
	   2) itemSize > 0
	   3) len = 0 <==> exists i: shape[i] = 0 */
	if (view->len == 0) return 1;
	if (view->strides == nullptr) {  /* C-contiguous by definition */
		/* Trivially F-contiguous */
		if (view->nDim <= 1) return 1;

		/* Effectively 1-d */
		sd = 0;
		for (i = 0; i < view->nDim; i++) {
			if (view->shape[i] > 1) sd += 1;
		}
		return sd <= 1;
	}

	sd = view->itemSize;
	for (i = 0; i < view->nDim; i++) {
		dim = view->shape[i];
		if (dim > 1 and view->strides[i] != sd) {
			return 0;
		}
		sd *= dim;
	}
	return 1;
}

static KafIntT _IsCContiguous(const KafBuffer* view) { // 487
	KafSizeT sd{}, dim{};
	KafIntT i{};

	/* 1) len = product(shape) * itemSize
	   2) itemSize > 0
	   3) len = 0 <==> exists i: shape[i] = 0 */
	if (view->len == 0) return 1;
	if (view->strides == nullptr) return 1; /* C-contiguous by definition */

	sd = view->itemSize;
	for (i = view->nDim - 1; i >= 0; i--) {
		dim = view->shape[i];
		if (dim > 1 and view->strides[i] != sd) {
			return 0;
		}
		sd *= dim;
	}
	return 1;
}

KafIntT kafBuffer_isContiguous(const KafBuffer* _view, char _order) { // 514
	if (_view->subOffsets != nullptr) return 0;

	if (_order == 'C')
		return _IsCContiguous(_view);
	else if (_order == 'F')
		return _IsFortranContiguous(_view);
	else if (_order == 'A')
		return (_IsCContiguous(_view) or _IsFortranContiguous(_view));
	return 0;
}




KafIntT kafBuffer_fillInfo(KafBuffer* _view, KafObject* _obj, void* _buf,
	KafSizeT _len, KafIntT _readonly, KafIntT _flags) { // 760
	if (_view == nullptr) {
		//kafErr_setString(_kafExcBufferError_,
		//	"kafBuffer_fillInfo: view==nullptr argument is obsolete");
		return -1;
	}

	if (_flags != KAFBUF_SIMPLE) {  /* fast path */
		if (_flags == KAFBUF_READ or _flags == KAFBUF_WRITE) {
			//KAFERR_BADINTERNALCALL();
			return -1;
		}
		if (((_flags & KAFBUF_WRITABLE) == KAFBUF_WRITABLE) and
			(_readonly == 1)) {
			//kafErr_setString(_kafExcBufferError_,
			//	"Object is not writable.");
			return -1;
		}
	}

	_view->obj = KAF_XNEWREF(_obj);
	_view->buf = _buf;
	_view->len = _len;
	_view->readonly = _readonly;
	_view->itemSize = 1;
	_view->format = nullptr;
	if ((_flags & KAFBUF_FORMAT) == KAFBUF_FORMAT)
		_view->format = (char*)"B"; //* kaf
	_view->nDim = 1;
	_view->shape = nullptr;
	if ((_flags & KAFBUF_ND) == KAFBUF_ND)
		_view->shape = &(_view->len);
	_view->strides = nullptr;
	if ((_flags & KAFBUF_STRIDES) == KAFBUF_STRIDES)
		_view->strides = &(_view->itemSize);
	_view->subOffsets = nullptr;
	_view->internal = nullptr;
	return 0;
}





void kafBuffer_release(KafBuffer* _view) { // 803
	KafObject* obj = _view->obj;
	KafBufferProcs* pb{};
	if (obj == nullptr) return;
	pb = KAF_TYPE(obj)->asBuffer;
	if (pb and pb->releaseBuffer) {
		pb->releaseBuffer(obj, _view);
	}
	_view->obj = nullptr;
	KAF_DECREF(obj);
}


KafObject* kafObject_format(KafObject* _obj, KafObject* _formatSpec) { // 839
	KafObject* meth{};
	KafObject* empty = nullptr;
	KafObject* result = nullptr;

	if (_formatSpec != nullptr and !KAFUSTR_CHECK(_formatSpec)) {
		kafErr_format(_kafExcSystemError_,
			"محدد التنسيق يجب أن يكون نص, وليس %.200s",
			KAF_TYPE(_formatSpec)->name);
		return nullptr;
	}

	/* Fast path for common types. */
	if (_formatSpec == nullptr or KAFUSTR_GET_LENGTH(_formatSpec) == 0) {
		if (KAFUSTR_CHECKEXACT(_obj)) {
			return KAF_NEWREF(_obj);
		}
		if (KAFLONG_CHECKEXACT(_obj)) {
			return kafObject_str(_obj);
		}
		//* todo
		// لماذا العدد العشري لا يضف الى التنفيذ السريع هنا !!
	}

	/* If no format_spec is provided, use an empty string */
	if (_formatSpec == nullptr) {
		empty = kaf_getConstant(KAF_CONSTANT_EMPTY_STR);
		_formatSpec = empty;
	}

	/* Find the (unbound!) __تنسيق__ method */
	meth = _kafObject_lookupSpecial(_obj, &KAF_STR(__format__));
	if (meth == nullptr) {
		KafThread* thread = _kafThread_get();
		if (!_kafErr_occurred(thread)) {
			_kafErr_format(thread, _kafExcTypeError_,
				"نوع %.100s لا يعرف __نسق__",
				KAF_TYPE(_obj)->name);
		}
		goto done;
	}

	/* And call it. */
	result = kafObject_callOneArg(meth, _formatSpec);
	KAF_DECREF(meth);

	if (result and !KAFUSTR_CHECK(result)) {
		kafErr_format(_kafExcTypeError_,
			"__نسق__ يجب أن يرجع نص, وليس %.200s",
			KAF_TYPE(result)->name);
		KAF_SETREF(result, nullptr);
		goto done;
	}

done:
	KAF_XDECREF(empty);
	return result;
}


KafIntT kafNumber_check(KafObject* _o) { // 899
	if (_o == nullptr)
		return 0;
	KafNumberMethods* nb = KAF_TYPE(_o)->asNumber;
	return nb and (nb->index or nb->int_ or nb->float_ or KAFCOMPLEX_CHECK(_o));
}

#define NB_SLOT(_x) offsetof(KafNumberMethods, _x) // 910
#define NB_BINOP(_methods, _slot) \
        (*(BinaryFunc*)(& ((char*)_methods)[_slot]))
#define NB_TERNOP(_methods, _slot) \
        (*(TernaryFunc*)(&((char*)_methods)[_slot]))



static KafObject* binary_op1(KafObject* _v, KafObject* _w, const KafIntT _opSlot) { // 926
	BinaryFunc slotV{};
	if (KAF_TYPE(_v)->asNumber != nullptr) {
		slotV = NB_BINOP(KAF_TYPE(_v)->asNumber, _opSlot);
	}
	else {
		slotV = nullptr;
	}

	BinaryFunc slotW{};
	if (!KAF_IS_TYPE(_w, KAF_TYPE(_v)) and KAF_TYPE(_w)->asNumber != nullptr) {
		slotW = NB_BINOP(KAF_TYPE(_w)->asNumber, _opSlot);
		if (slotW == slotV) {
			slotW = nullptr;
		}
	}
	else {
		slotW = nullptr;
	}

	if (slotV) {
		KafObject* x{};
		if (slotW and kafType_isSubType(KAF_TYPE(_w), KAF_TYPE(_v))) {
			x = slotW(_v, _w);
			if (x != KAF_NOTIMPLEMENTED)
				return x;
			KAF_DECREF(x); /* can't do it */
			slotW = nullptr;
		}
		x = slotV(_v, _w);
		if (x != KAF_NOTIMPLEMENTED) {
			return x;
		}
		KAF_DECREF(x); /* can't do it */
	}
	if (slotW) {
		KafObject* x = slotW(_v, _w);
		if (x != KAF_NOTIMPLEMENTED) {
			return x;
		}
		KAF_DECREF(x); /* can't do it */
	}
	return KAF_NOTIMPLEMENTED;
}

#define BINARY_OP1(_v, _w, _opSlot) binary_op1(_v, _w, _opSlot) // 980

static KafObject* binOp_typeError(KafObject* _v, KafObject* _w,
	const char* _opName) { // 985
	kafErr_format(_kafExcTypeError_,
		"عملية غير مدعومة %.100s: "
		"'%.100s' و '%.100s'",
		_opName,
		KAF_TYPE(_v)->name,
		KAF_TYPE(_w)->name);
	return nullptr;
}

static KafObject* binary_op(KafObject* _v, KafObject* _w,
	const KafIntT _opSlot, const char* _opName) { // 997
	KafObject* result = BINARY_OP1(_v, _w, _opSlot);
	if (result == KAF_NOTIMPLEMENTED) {
		KAF_DECREF(result);
		return binOp_typeError(_v, _w, _opName);
	}
	return result;
}


static KafObject* ternary_op(KafObject* _v, KafObject* _w, KafObject* _z,
	const KafIntT _opSlot, const char* _opName) { // 1016
	KafNumberMethods* mv = KAF_TYPE(_v)->asNumber;
	KafNumberMethods* mw = KAF_TYPE(_w)->asNumber;

	TernaryFunc slotV{};
	if (mv != nullptr) {
		slotV = NB_TERNOP(mv, _opSlot);
	}
	else {
		slotV = nullptr;
	}

	TernaryFunc slotW{};
	if (!KAF_IS_TYPE(_w, KAF_TYPE(_v)) and mw != nullptr) {
		slotW = NB_TERNOP(mw, _opSlot);
		if (slotW == slotV) {
			slotW = nullptr;
		}
	}
	else {
		slotW = nullptr;
	}

	if (slotV) {
		KafObject* x{};
		if (slotW and kafType_isSubType(KAF_TYPE(_w), KAF_TYPE(_v))) {
			x = slotW(_v, _w, _z);
			if (x != KAF_NOTIMPLEMENTED) {
				return x;
			}
			KAF_DECREF(x); /* can't do it */
			slotW = nullptr;
		}
		x = slotV(_v, _w, _z);
		if (x != KAF_NOTIMPLEMENTED) {
			return x;
		}
		KAF_DECREF(x); /* can't do it */
	}
	if (slotW) {
		KafObject* x = slotW(_v, _w, _z);
		if (x != KAF_NOTIMPLEMENTED) {
			return x;
		}
		KAF_DECREF(x); /* can't do it */
	}

	KafNumberMethods* mz = KAF_TYPE(_z)->asNumber;
	if (mz != nullptr) {
		TernaryFunc slotz = NB_TERNOP(mz, _opSlot);
		if (slotz == slotV or slotz == slotW) {
			slotz = nullptr;
		}
		if (slotz) {
			KafObject* x = slotz(_v, _w, _z);
			if (x != KAF_NOTIMPLEMENTED) {
				return x;
			}
			KAF_DECREF(x); /* can't do it */
		}
	}

	if (_z == KAF_NONE) {
		kafErr_format(
			_kafExcTypeError_,
			"عملية غير مدعومة %.100s: "
			"'%.100s' و '%.100s'",
			_opName,
			KAF_TYPE(_v)->name,
			KAF_TYPE(_w)->name);
	}
	else {
		kafErr_format(
			_kafExcTypeError_,
			"عمليات غير مدعومة %.100s: "
			"'%.100s', '%.100s', '%.100s'",
			_opName,
			KAF_TYPE(_v)->name,
			KAF_TYPE(_w)->name,
			KAF_TYPE(_z)->name);
	}
	return nullptr;
}


// 1110
#define BINARY_FUNC(_func, _op, _opName) \
    KafObject* _func(KafObject *_v, KafObject *_w) { \
        return binary_op(_v, _w, NB_SLOT(_op), _opName); \
    }

BINARY_FUNC(kafNumber_or, or_, "|") // 1116
BINARY_FUNC(kafNumber_xor, xor_, "^^")
BINARY_FUNC(kafNumber_and, and_, "&")
BINARY_FUNC(kafNumber_lshift, lshift, "<<")
BINARY_FUNC(kafNumber_rshift, rshift, ">>")
BINARY_FUNC(kafNumber_subtract, subtract, "_")
BINARY_FUNC(kafNumber_divmod, divmod, "قسمة بدون باقي")


KafObject* kafNumber_add(KafObject* _v, KafObject* _w) { // 1124
	KafObject* result = BINARY_OP1(_v, _w, NB_SLOT(add_));
	if (result != KAF_NOTIMPLEMENTED) {
		return result;
	}
	KAF_DECREF(result);

	KafSequenceMethods* m = KAF_TYPE(_v)->asSequence;
	if (m and m->concat) {
		result = (*m->concat)(_v, _w);
		return result;
	}

	return binOp_typeError(_v, _w, "+");
}

static KafObject* sequence_repeat(SizeArgFunc _repeatFunc,
	KafObject* _seq, KafObject* _n) { // 1143
	KafSizeT count{};
	if (_kafIndex_check(_n)) {
		count = kafNumber_asSizeT(_n, _kafExcOverflowError_);
		if (count == -1 and kafErr_occurred()) {
			return nullptr;
		}
	}
	else {
		return type_error("لا يمكن ضرب التسلسل "
			"بعدد غير صحيح من النوع '%.200s'", _n);
	}
	KafObject* res = (*_repeatFunc)(_seq, count);
	return res;
}


KafObject* kafNumber_multiply(KafObject* _v, KafObject* _w) { // 1162
	KafObject* result = BINARY_OP1(_v, _w, NB_SLOT(multiply));
	if (result == KAF_NOTIMPLEMENTED) {
		KafSequenceMethods* mv = KAF_TYPE(_v)->asSequence;
		KafSequenceMethods* mw = KAF_TYPE(_w)->asSequence;
		KAF_DECREF(result);
		if (mv and mv->repeat) {
			return sequence_repeat(mv->repeat, _v, _w);
		}
		else if (mw and mw->repeat) {
			return sequence_repeat(mw->repeat, _w, _v);
		}
		result = binOp_typeError(_v, _w, "*");
	}
	return result;
}


BINARY_FUNC(kafNumber_floorDivide, floorDivide, "//") // 1182
BINARY_FUNC(kafNumber_trueDivide, trueDivide, "/") // 1183
BINARY_FUNC(kafNumber_remainder, remainder, "/*")

KafObject* kafNumber_power(KafObject* _v, KafObject* _w, KafObject* _z) { // 1186
	return ternary_op(_v, _w, _z, NB_SLOT(power), "^ او اس()");
}

KafObject* _kafNumber_powerNoMod(KafObject* _lhs, KafObject* _rhs) { // 1192
	return kafNumber_power(_lhs, _rhs, KAF_NONE);
}

static KafObject* binary_iop1(KafObject* _v, KafObject* _w,
	const KafIntT _iopSlot, const KafIntT _opSlot) { // 1214
	KafNumberMethods* mv = KAF_TYPE(_v)->asNumber;
	if (mv != nullptr) {
		BinaryFunc slot = NB_BINOP(mv, _iopSlot);
		if (slot) {
			KafObject* x = (slot)(_v, _w);
			if (x != KAF_NOTIMPLEMENTED) {
				return x;
			}
			KAF_DECREF(x);
		}
	}
	return binary_op1(_v, _w, _opSlot);
}

#define BINARY_IOP1(_v, _w, _iopSlot, _opSlot) binary_iop1(_v, _w, _iopSlot, _opSlot) // 1241

static KafObject* binary_iop(KafObject* _v, KafObject* _w,
	const KafIntT _iopSlot, const KafIntT _opSlot, const char* _opName) { // 1246
	KafObject* result = BINARY_IOP1(_v, _w, _iopSlot, _opSlot);
	if (result == KAF_NOTIMPLEMENTED) {
		KAF_DECREF(result);
		return binOp_typeError(_v, _w, _opName);
	}
	return result;
}

static KafObject* ternary_iOp(KafObject* _v, KafObject* _w,
	KafObject* _z, const KafIntT _iopSlot,
	const KafIntT _opSlot, const char* _opName) { // 1258
	KafNumberMethods* mv = KAF_TYPE(_v)->asNumber;
	if (mv != nullptr) {
		TernaryFunc slot = NB_TERNOP(mv, _iopSlot);
		if (slot) {
			KafObject* x = (slot)(_v, _w, _z);
			if (x != KAF_NOTIMPLEMENTED) {
				return x;
			}
			KAF_DECREF(x);
		}
	}
	return ternary_op(_v, _w, _z, _opSlot, _opName);
}

// 1276
#define INPLACE_BINOP(_func, _iop, _op, _opName) \
    KafObject * _func(KafObject *_v, KafObject *_w) { \
        return binary_iop(_v, _w, NB_SLOT(_iop), NB_SLOT(_op), _opName); \
    }

INPLACE_BINOP(kafNumber_inPlaceOr, inplaceOr, or_, "|=")
INPLACE_BINOP(kafNumber_inPlaceXor, inplaceXor, xor_, "*|=")
INPLACE_BINOP(kafNumber_inPlaceAnd, inplaceAnd, and_, "&=")
INPLACE_BINOP(kafNumber_inPlaceLshift, inplaceLshift, lshift, "<<=")
INPLACE_BINOP(kafNumber_inPlaceRshift, inplaceRshift, rshift, ">>=")
INPLACE_BINOP(kafNumber_inPlaceSubtract, inplaceSubtract, subtract, "-=")
INPLACE_BINOP(kafNumber_inPlaceFloorDivide, inplaceFloorDivide, floorDivide, "/*=")
INPLACE_BINOP(kafNumber_inPlaceTrueDivide, inplaceTrueDivide, trueDivide, "/=")
INPLACE_BINOP(kafNumber_inPlaceRemainder, inplaceRemainder, remainder, "//=") // 1291


KafObject* kafNumber_inPlaceAdd(KafObject* _v, KafObject* _w) { // 1293
	KafObject* result = BINARY_IOP1(_v, _w, NB_SLOT(inplaceAdd), NB_SLOT(add_));
	if (result == KAF_NOTIMPLEMENTED) {
		KafSequenceMethods* m = KAF_TYPE(_v)->asSequence;
		KAF_DECREF(result);
		if (m != nullptr) {
			BinaryFunc func = m->inplaceConcat;
			if (func == nullptr)
				func = m->concat;
			if (func != nullptr) {
				result = func(_v, _w);
				return result;
			}
		}
		result = binOp_typeError(_v, _w, "+=");
	}
	return result;
}

KafObject* kafNumber_inPlaceMultiply(KafObject* _v, KafObject* _w) { // 1316
	KafObject* result = BINARY_IOP1(_v, _w, NB_SLOT(inplaceMultiply), NB_SLOT(multiply));
	if (result == KAF_NOTIMPLEMENTED) {
		SizeArgFunc f = nullptr;
		KafSequenceMethods* mv = KAF_TYPE(_v)->asSequence;
		KafSequenceMethods* mw = KAF_TYPE(_w)->asSequence;
		KAF_DECREF(result);
		if (mv != nullptr) {
			f = mv->inplaceRepeat;
			if (f == nullptr)
				f = mv->repeat;
			if (f != nullptr)
				return sequence_repeat(f, _v, _w);
		}
		else if (mw != nullptr) {
			if (mw->repeat)
				return sequence_repeat(mw->repeat, _w, _v);
		}
		result = binOp_typeError(_v, _w, "*=");
	}
	return result;
}

KafObject* kafNumber_inPlacePower(KafObject* _v, KafObject* _w, KafObject* _z) { // 1345
	return ternary_iOp(_v, _w, _z, NB_SLOT(inplacePower), NB_SLOT(power), "^=");
}

KafObject* _kafNumber_inPlacePowerNoMod(KafObject* _lhs, KafObject* _rhs) { // 1352
	return kafNumber_inPlacePower(_lhs, _rhs, KAF_NONE);
}

// 1361
#define UNARY_FUNC(_func, _op, _methName, _descr)                           \
    KafObject* _func(KafObject *o) {                                                  \
        if (o == nullptr) {                                                 \
            return null_error();                                         \
        }                                                                \
                                                                         \
        KafNumberMethods *m = KAF_TYPE(o)->asNumber;                   \
        if (m and m->_op) {                                                \
            KafObject *res = (*m->_op)(o);                                 \
            return res;                                                  \
        }                                                                \
                                                                         \
        /*return type_error("bad operand type for "_descr": '%.200s'", o);*/  \
        return nullptr; \
    }

UNARY_FUNC(kafNumber_negative, negative, __neg__, "إشارة -")
UNARY_FUNC(kafNumber_positive, positive, __pos__, "إشارة +")
UNARY_FUNC(kafNumber_invert, invert, __invert__, "إشارة ~")
UNARY_FUNC(kafNumber_absolute, absolute, __abs__, "مطلق()")

KafIntT kafIndex_check(KafObject* _obj) { // 1384
	return _kafIndex_check(_obj);
}

KafObject* _kafNumber_index(KafObject* _item) { // 1397
	if (_item == nullptr) {
		return null_error();
	}

	if (KAFLONG_CHECK(_item)) {
		return KAF_NEWREF(_item);
	}
	if (!_kafIndex_check(_item)) {
		kafErr_format(_kafExcTypeError_,
			"'%.200s' الكائن ليس من نوع عدد صحيح ", KAF_TYPE(_item)->name);
		return nullptr;
	}

	KafObject* result = KAF_TYPE(_item)->asNumber->index(_item);
	if (!result or KAFLONG_CHECKEXACT(result)) {
		return result;
	}

	if (!KAFLONG_CHECK(result)) {
		kafErr_format(_kafExcTypeError_,
			"__مؤشر__ لم يقم بإرجاع عدد صحيح (النوع %.200s)",
			KAF_TYPE(result)->name);
		KAF_DECREF(result);
		return nullptr;
	}
	//if (kafErr_warnFormat(_kafExcDeprecationWarning_, 1,
		//"__index__ returned non-int (type %.200s).  "
		//"The ability to return an instance of a strict subclass of int "
		//"is deprecated, and may be removed in a future version of kaf.",
		//KAF_TYPE(result)->name)) {
		//KAF_DECREF(result);
		//return nullptr;
	//}
	return result;
}

KafObject* kafNumber_index(KafObject* _item) { // 1442
	KafObject* result = _kafNumber_index(_item);
	if (result != nullptr and !KAFLONG_CHECKEXACT(result)) {
		KAF_SETREF(result, _kafLong_copy((KafLongObject*)result));
	}
	return result;
}

KafSizeT kafNumber_asSizeT(KafObject* _item, KafObject* _err) { // 1455
	KafSizeT result{};
	KafObject* runErr{};
	KafObject* value = _kafNumber_index(_item);
	KafThread* thread = kafThread_get();

	if (value == nullptr)
		return -1;

	result = kafLong_asSizeT(value);
	if (result != -1)
		goto finish;

	thread = _kafThread_get();
	runErr = _kafErr_occurred(thread);
	if (!runErr) {
		goto finish;
	}

	if (!kafErr_givenExceptionMatches(runErr, _kafExcOverflowError_)) {
		goto finish;
	}
	_kafErr_clear(thread);

	if (!_err) {
		if (_kafLong_isNegative((KafLongObject*)value))
			result = KAF_SIZET_MIN;
		else
			result = KAF_SIZET_MAX;
	}
	else {
		_kafErr_format(thread, _err,
			"cannot fit '%.200s' into an index-sized integer",
			KAF_TYPE(_item)->name);
	}

finish:
	KAF_DECREF(value);
	return result;
}


KafObject* kafNumber_float(KafObject* _o) { // 1588
	if (_o == nullptr) {
		return null_error();
	}

	if (KAFFLOAT_CHECKEXACT(_o)) {
		return KAF_NEWREF(_o);
	}

	KafNumberMethods* m = KAF_TYPE(_o)->asNumber;
	if (m and m->float_) {
		KafObject* res = m->float_(_o);
		if (!res or KAFFLOAT_CHECKEXACT(res)) {
			return res;
		}

		if (!KAFFLOAT_CHECK(res)) {
			kafErr_format(_kafExcTypeError_,
				"%.50s.__عشري__ لم يرجع عدد عشري (النوع %.50s)",
				KAF_TYPE(_o)->name, KAF_TYPE(res)->name);
			KAF_DECREF(res);
			return nullptr;
		}
		//if (kafErr_warnFormat(_kafExcDeprecationWarning_, 1,
		//	"%.50s.__float__ returned non-float (type %.50s).  "
		//	"The ability to return an instance of a strict subclass of float "
		//	"is deprecated, and may be removed in a future version of Kaf.",
		//	KAF_TYPE(o)->name, KAF_TYPE(res)->name)) {
		//	KAF_DECREF(res);
		//	return nullptr;
		//}
		double val = KAFFLOAT_AS_DOUBLE(res);
		KAF_DECREF(res);
		return kafFloat_fromDouble(val);
	}

	if (m and m->index) {
		KafObject* res = _kafNumber_index(_o);
		if (!res) {
			return nullptr;
		}
		double val = kafLong_asDouble(res);
		KAF_DECREF(res);
		if (val == -1.0 and kafErr_occurred()) {
			return nullptr;
		}
		return kafFloat_fromDouble(val);
	}

	if (KAFFLOAT_CHECK(_o)) {
		return kafFloat_fromDouble(KAFFLOAT_AS_DOUBLE(_o));
	}
	return kafFloat_fromString(_o);
}


KafObject* kafNumber_toBase(KafObject* _n,
	KafIntT _base, KafIntT _isAscii) { // 1649 //* kaf
	if (!(_base == 2 or _base == 8 or _base == 10 or _base == 16)) {
		kafErr_setString(_kafExcSystemError_,
			"kafNumber_toBase: يجب أن يكون 2, 8, 10, 16");
		return nullptr;
	}
	KafObject* index = _kafNumber_index(_n);
	if (!index)
		return nullptr;
	KafObject* res = _kafLong_format(index, _base, _isAscii);
	KAF_DECREF(index);
	return res;
}



KafIntT kafSequence_check(KafObject* _s) { // 1668
	if (KAFDICT_CHECK(_s))
		return 0;
	return KAF_TYPE(_s)->asSequence and
		KAF_TYPE(_s)->asSequence->item != nullptr;
}


KafSizeT kafSequence_size(KafObject* _s) { // 1677
	if (_s == nullptr) {
		null_error();
		return -1;
	}

	KafSequenceMethods* m = KAF_TYPE(_s)->asSequence;
	if (m and m->length) {
		KafSizeT len = m->length(_s);
		return len;
	}

	if (KAF_TYPE(_s)->asMapping and KAF_TYPE(_s)->asMapping->length) {
		//type_error("%.200s is not a sequence", s);
		return -1;
	}
	//type_error("object of type '%.200s' has no len()", s);
	return -1;
}


KafObject* kafSequence_getItem(KafObject* _s, KafSizeT _i) { // 1829
	if (_s == nullptr) {
		return null_error();
	}

	KafSequenceMethods* m_ = KAF_TYPE(_s)->asSequence;
	if (m_ and m_->item) {
		if (_i < 0) {
			if (m_->length) {
				KafSizeT l_ = (*m_->length)(_s);
				if (l_ < 0) {
					return nullptr;
				}
				_i += l_;
			}
		}
		KafObject* res_ = m_->item(_s, _i);
		return res_;
	}

	if (KAF_TYPE(_s)->asMapping and KAF_TYPE(_s)->asMapping->subscript) {
		return type_error("%.200s ليست سلسلة", _s);
	}
	return type_error("الكائن '%.200s' لا يدعم المؤشر", _s);
}

KafIntT kafSequence_setItem(KafObject* _s, KafSizeT _i, KafObject* _o) { // 1880
	if (_s == nullptr) {
		null_error();
		return -1;
	}

	KafSequenceMethods* m_ = KAF_TYPE(_s)->asSequence;
	if (m_ and m_->assItem) {
		if (_i < 0) {
			if (m_->length) {
				KafSizeT l = (*m_->length)(_s);
				if (l < 0) {
					return -1;
				}
				_i += l;
			}
		}
		KafIntT res = m_->assItem(_s, _i, _o);
		return res;
	}

	if (KAF_TYPE(_s)->asMapping and KAF_TYPE(_s)->asMapping->assSubscript) {
		//type_error("%.200s is not a sequence", _s);
		return -1;
	}
	//type_error("'%.200s' object does not support item assignment", _s);
	return -1;
}


KafIntT kafSequence_delItem(KafObject* _s, KafSizeT _i) { // 1913
	if (_s == nullptr) {
		null_error();
		return -1;
	}

	KafSequenceMethods* m = KAF_TYPE(_s)->asSequence;
	if (m and m->assItem) {
		if (_i < 0) {
			if (m->length) {
				KafSizeT l = (*m->length)(_s);
				if (l < 0) {
					return -1;
				}
				_i += l;
			}
		}
		KafIntT res = m->assItem(_s, _i, (KafObject*)nullptr);
		return res;
	}

	if (KAF_TYPE(_s)->asMapping and KAF_TYPE(_s)->asMapping->assSubscript) {
		//type_error("%.200s is not a sequence", _s);
		return -1;
	}
	//type_error("'%.200s' object doesn't support item deletion", _s);
	return -1;
}


KafObject* kafSequence_tuple(KafObject* v) { // 1992
	KafObject* it{};  /* iter(v) */
	KafSizeT n{};             /* guess for result tuple size */
	KafObject* result = nullptr;
	KafSizeT j{};

	if (v == nullptr) {
		return null_error();
	}

	if (KAFTUPLE_CHECKEXACT(v)) {
		return KAF_NEWREF(v);
	}
	if (KAFLIST_CHECKEXACT(v))
		return kafList_asTuple(v);

	/* Get iterator. */
	it = kafObject_getIter(v);
	if (it == nullptr)
		return nullptr;

	/* Guess result size and allocate space. */
	n = kafObject_lengthHint(v, 10);
	if (n == -1)
		goto Fail;
	result = kafTuple_new(n);
	if (result == nullptr)
		goto Fail;

	/* Fill the tuple. */
	for (j = 0; ; ++j) {
		KafObject* item = kafIter_next(it);
		if (item == nullptr) {
			if (kafErr_occurred())
				goto Fail;
			break;
		}
		if (j >= n) {
			KafUSizeT newn = (KafUSizeT)n;
			/* The over-allocation strategy can grow a bit faster
			   than for lists because unlike lists the
			   over-allocation isn't permanent -- we reclaim
			   the excess before the end of this routine.
			   So, grow by ten and then add 25%.
			*/
			newn += 10u;
			newn += newn >> 2;
			if (newn > KAF_SIZET_MAX) {
				/* Check for overflow */
				//kafErr_noMemory();
				KAF_DECREF(item);
				goto Fail;
			}
			n = (KafSizeT)newn;
			if (_kafTuple_resize(&result, n) != 0) {
				KAF_DECREF(item);
				goto Fail;
			}
		}
		KAFTUPLE_SET_ITEM(result, j, item);
	}

	/* Cut tuple back if guess was too large. */
	if (j < n and _kafTuple_resize(&result, j) != 0)
		goto Fail;

	KAF_DECREF(it);
	return result;

Fail:
	KAF_XDECREF(result);
	KAF_DECREF(it);
	return nullptr;
}

KafObject* kafSequence_list(KafObject* _v) { // 2075
	KafObject* result{};  /* result list */
	KafObject* rv{};          /* return value from kafList_extend */

	if (_v == nullptr) {
		return null_error();
	}

	result = kafList_new(0);
	if (result == nullptr)
		return nullptr;

	rv = _kafList_extend((KafListObject*)result, _v);
	if (rv == nullptr) {
		KAF_DECREF(result);
		return nullptr;
	}
	KAF_DECREF(rv);
	return result;
}

KafObject* kafSequence_fast(KafObject* _v, const char* _m) { // 2098
	KafObject* it{};

	if (_v == nullptr) {
		return null_error();
	}

	if (KAFLIST_CHECKEXACT(_v) or KAFTUPLE_CHECKEXACT(_v)) {
		return KAF_NEWREF(_v);
	}

	it = kafObject_getIter(_v);
	if (it == nullptr) {
		KafThread* thread = _kafThread_get();
		if (_kafErr_exceptionMatches(thread, _kafExcTypeError_)) {
			_kafErr_setString(thread, _kafExcTypeError_, _m);
		}
		return nullptr;
	}

	_v = kafSequence_list(it);
	KAF_DECREF(it);

	return _v;
}


KafIntT _kafSequence_iterSearch(KafObject* seq,
	KafObject* obj, KafIntT operation) { // 2132
	KafSizeT n{};
	KafIntT wrapped{};
	KafObject* it{};  /* iter(seq) */

	if (seq == nullptr or obj == nullptr) {
		null_error();
		return -1;
	}

	it = kafObject_getIter(seq);
	if (it == nullptr) {
		if (kafErr_exceptionMatches(_kafExcTypeError_)) {
			if (operation == KAF_ITERSEARCH_CONTAINS) {
				type_error(
					"نوع المعامل '%.200s' ليس حاوية او تكرار",
					seq
				);
			}
			else {
				type_error("نوع المعامل '%.200s' ليس تكرار", seq);
			}
		}
		return -1;
	}

	n = wrapped = 0;
	for (;;) {
		int cmp;
		KafObject* item = kafIter_next(it);
		if (item == nullptr) {
			if (kafErr_occurred())
				goto Fail;
			break;
		}

		cmp = kafObject_richCompareBool(item, obj, KAF_EQ);
		KAF_DECREF(item);
		if (cmp < 0)
			goto Fail;
		if (cmp > 0) {
			switch (operation) {
			case KAF_ITERSEARCH_COUNT:
				if (n == KAF_SIZET_MAX) {
					kafErr_setString(_kafExcOverflowError_,
						"العد تجاوز حجم الرقم الصحيح في c++");
					goto Fail;
				}
				++n;
				break;

			case KAF_ITERSEARCH_INDEX:
				if (wrapped) {
					kafErr_setString(_kafExcOverflowError_,
						"العد تجاوز حجم الرقم الصحيح في c++");
					goto Fail;
				}
				goto Done;

			case KAF_ITERSEARCH_CONTAINS:
				n = 1;
				goto Done;

			default:
				KAF_UNREACHABLE();
			}
		}

		if (operation == KAF_ITERSEARCH_INDEX) {
			if (n == KAF_SIZET_MAX)
				wrapped = 1;
			++n;
		}
	}

	if (operation != KAF_ITERSEARCH_INDEX)
		goto Done;

	kafErr_setString(_kafExcValueError_,
		"سلسلة.مؤشر(س): س ليست في السلسلة");
	/* fall into failure code */
Fail:
	n = -1;
	/* fall through */
Done:
	KAF_DECREF(it);
	return n;

}


KafIntT kafSequence_contains(KafObject* _seq, KafObject* _ob) { // 2234
	KafSequenceMethods* sqm = KAF_TYPE(_seq)->asSequence;
	if (sqm != nullptr and sqm->contains != nullptr) {
		KafIntT res = (*sqm->contains)(_seq, _ob);
		return res;
	}
	KafSizeT result = _kafSequence_iterSearch(_seq, _ob, KAF_ITERSEARCH_CONTAINS);
	return KAF_SAFE_DOWNCAST(result, KafSizeT, KafIntT);
}


KafIntT kafMapping_check(KafObject* _o) { // 2263
	return _o and KAF_TYPE(_o)->asMapping and
		KAF_TYPE(_o)->asMapping->subscript;
}


KafSizeT kafMapping_size(KafObject* _o) { // 2270
	if (_o == nullptr) {
		null_error();
		return -1;
	}

	KafMappingMethods* m_ = KAF_TYPE(_o)->asMapping;
	if (m_ and m_->length) {
		KafSizeT len = m_->length(_o);
		return len;
	}

	if (KAF_TYPE(_o)->asSequence and KAF_TYPE(_o)->asSequence->length) {
		//type_error("%.200s is not a mapping", _o);
		return -1;
	}
	//type_error("object of type '%.200s' has no len()", _o);
	return -1;
}

KafIntT kafMapping_setItemString(KafObject* o,
	const char* key, KafObject* value) { // 2337
	KafObject* okey{};
	KafIntT r{};

	if (key == nullptr) {
		null_error();
		return -1;
	}

	okey = kafUStr_fromString(key);
	if (okey == nullptr)
		return -1;
	r = kafObject_setItem(o, okey, value);
	KAF_DECREF(okey);
	return r;
}


static KafObject* methodOutput_asList(KafObject* o, KafObject* meth) { // 2427
	KafObject* it{}, * result{}, * meth_output{};

	meth_output = kafObject_callMethodNoArgs(o, meth);
	if (meth_output == nullptr or KAFLIST_CHECKEXACT(meth_output)) {
		return meth_output;
	}
	it = kafObject_getIter(meth_output);
	if (it == nullptr) {
		KafThread* tstate = _kafThread_get();
		if (_kafErr_exceptionMatches(tstate, _kafExcTypeError_)) {
			_kafErr_format(tstate, _kafExcTypeError_,
				"%.200s.%U() لم يرجع نوع يمكن التكرار عليه (النوع %.200s)",
				KAF_TYPE(o)->name,
				meth,
				KAF_TYPE(meth_output)->name);
		}
		KAF_DECREF(meth_output);
		return nullptr;
	}
	KAF_DECREF(meth_output);
	result = kafSequence_list(it);
	KAF_DECREF(it);
	return result;
}


KafObject* kafMapping_keys(KafObject* _o) { // 2456
	if (_o == nullptr) {
		return null_error();
	}
	if (KAFDICT_CHECKEXACT(_o)) {
		return kafDict_keys(_o);
	}
	return methodOutput_asList(_o, &KAF_ID(keys));
}


static KafObject* abstract_getBases(KafObject* _cls) { // 2518
	KafObject* bases{};

	(void)kafObject_getOptionalAttr(_cls, &KAF_ID(__bases__), &bases);
	if (bases != nullptr and !KAFTUPLE_CHECK(bases)) {
		KAF_DECREF(bases);
		return nullptr;
	}
	return bases;
}


static KafIntT abstract_isSubclass(KafObject* _derived, KafObject* _cls) { // 2532
	KafObject* bases = nullptr;
	KafSizeT i{}, n{};
	KafIntT r = 0;

	while (1) {
		if (_derived == _cls) {
			KAF_XDECREF(bases);
			return 1;
		}
		KAF_XSETREF(bases, abstract_getBases(_derived));
		if (bases == nullptr) {
			if (kafErr_occurred())
				return -1;
			return 0;
		}
		n = KAFTUPLE_GET_SIZE(bases);
		if (n == 0) {
			KAF_DECREF(bases);
			return 0;
		}
		if (n == 1) {
			_derived = KAFTUPLE_GET_ITEM(bases, 0);
			continue;
		}
		break;
	}
	if (_kaf_enterRecursiveCall(" in __isSubclass__")) {
		KAF_DECREF(bases);
		return -1;
	}
	for (i = 0; i < n; i++) {
		r = abstract_isSubclass(KAFTUPLE_GET_ITEM(bases, i), _cls);
		if (r != 0) {
			break;
		}
	}
	_kaf_leaveRecursiveCall();
	KAF_DECREF(bases);
	return r;
}


static KafIntT check_class(KafObject* cls, const char* error) { // 2583
	KafObject* bases = abstract_getBases(cls);
	if (bases == nullptr) {
		/* Do not mask errors. */
		KafThread* tstate = _kafThread_get();
		if (!_kafErr_occurred(tstate)) {
			_kafErr_setString(tstate, _kafExcTypeError_, error);
		}
		return 0;
	}
	KAF_DECREF(bases);
	return -1;
}


static KafIntT abstract_isSubClass(KafObject *_derived, KafObject *_cls) { // 2532
	KafObject *bases = nullptr;
	KafSizeT i{}, n{};
	KafIntT r = 0;

	while (1) {
		if (_derived == _cls) {
			KAF_XDECREF(bases); /* See below comment */
			return 1;
		}
		KAF_XSETREF(bases, abstract_getBases(_derived));
		if (bases == nullptr) {
			if (kafErr_occurred())
				return -1;
			return 0;
		}
		n = KAFTUPLE_GET_SIZE(bases);
		if (n == 0) {
			KAF_DECREF(bases);
			return 0;
		}
		/* Avoid recursivity in the single inheritance case */
		if (n == 1) {
			_derived = KAFTUPLE_GET_ITEM(bases, 0);
			continue;
		}
		break;
	}
	if (_kaf_enterRecursiveCall(" في __isSubClass__")) {
		KAF_DECREF(bases);
		return -1;
	}
	for (i = 0; i < n; i++) {
		r = abstract_isSubClass(KAFTUPLE_GET_ITEM(bases, i), _cls);
		if (r != 0) {
			break;
		}
	}
	_kaf_leaveRecursiveCall();
	KAF_DECREF(bases);
	return r;
}

static KafIntT object_isInstance(KafObject *_inst, KafObject *_cls) { // 2599
	KafObject *icls{};
	KafIntT retval{};
	if (KAFTYPE_CHECK(_cls)) {
		retval = kafObject_typeCheck(_inst, (KafTypeObject*)_cls);
		if (retval == 0) {
			retval = kafObject_getOptionalAttr(_inst, &KAF_ID(__class__), &icls);
			if (icls != nullptr) {
				if (icls != (KafObject *)(KAF_TYPE(_inst)) and KAFTYPE_CHECK(icls)) {
					retval = kafType_isSubType(
						(KafTypeObject *)icls,
						(KafTypeObject *)_cls);
				}
				else {
					retval = 0;
				}
				KAF_DECREF(icls);
			}
		}
	}
	else {
		if (!check_class(_cls,
			"هل_نوع() معاملات 2 يجب أن تكون نوع, مترابطة من الانواع, او اتحاد"))
			return -1;
		retval = kafObject_getOptionalAttr(_inst, &KAF_ID(__class__), &icls);
		if (icls != nullptr) {
			retval = abstract_isSubClass(icls, _cls);
			KAF_DECREF(icls);
		}
	}

	return retval;
}

static KafIntT objectRecursive_isInstance(KafThread *_thread, KafObject *_inst,
	KafObject *_cls) { // 2635
	/* Quick test for an exact match */
	if (KAF_IS_TYPE(_inst, (KafTypeObject *)_cls)) {
		return 1;
	}

	/* We know what type's __instancecheck__ does. */
	if (KAFTYPE_CHECKEXACT(_cls)) {
		return object_isInstance(_inst, _cls);
	}

	if (KAFUNION_CHECK(_cls)) {
		_cls = _kafUnion_args(_cls);
	}

	if (KAFTUPLE_CHECK(_cls)) {
		/* Not a general sequence -- that opens up the road to
		recursion and stack overflow. */
		if (_kaf_enterRecursiveCallThread(_thread, " في __instancecheck__")) {
			return -1;
		}
		KafSizeT n = KAFTUPLE_GET_SIZE(_cls);
		KafIntT r = 0;
		for (KafSizeT i = 0; i < n; ++i) {
			KafObject *item = KAFTUPLE_GET_ITEM(_cls, i);
			r = objectRecursive_isInstance(_thread, _inst, item);
			if (r != 0) {
				/* either found it, or got an error */
				break;
			}
		}
		_kaf_leaveRecursiveCallThread(_thread);
		return r;
	}

	KafObject *checker = _kafObject_lookupSpecial(_cls, &KAF_ID(__instanceCheck__));
	if (checker != nullptr) {
		if (_kaf_enterRecursiveCallThread(_thread, " في __instancecheck__")) {
			KAF_DECREF(checker);
			return -1;
		}

		KafObject *res = kafObject_callOneArg(checker, _inst);
		_kaf_leaveRecursiveCallThread(_thread);
		KAF_DECREF(checker);

		if (res == nullptr) {
			return -1;
		}
		KafIntT ok = kafObject_isTrue(res);
		KAF_DECREF(res);

		return ok;
	}
	else if (_kafErr_occurred(_thread)) {
		return -1;
	}

	/* cls has no __instancecheck__() method */
	return object_isInstance(_inst, _cls);
}

KafIntT kafObject_isInstance(KafObject *_inst, KafObject *_cls) { // 2700
	KafThread* thread = _kafThread_get();
	return objectRecursive_isInstance(thread, _inst, _cls);
}


static  KafIntT recursive_isSubclass(KafObject* _derived, KafObject* _cls) { // 2708
	if (KAFTYPE_CHECK(_cls) and KAFTYPE_CHECK(_derived)) {
		/* Fast path (non-recursive) */
		return kafType_isSubType((KafTypeObject*)_derived, (KafTypeObject*)_cls);
	}
	if (!check_class(_derived,
		"isSubclass() arg 1 must be a class"))
		return -1;

	if (!KAFUNION_CHECK(_cls) and !check_class(_cls,
		"isSubclass() arg 2 must be a class,"
		" a tuple of classes, or a union")) {
		return -1;
	}

	return abstract_isSubclass(_derived, _cls);
}


static KafIntT object_isSubclass(KafThread* _thread,
	KafObject* _derived, KafObject* _cls) { // 2728
	KafObject* checker{};

	/* We know what type's __subclasscheck__ does. */
	if (KAFTYPE_CHECKEXACT(_cls)) {
		/* Quick test for an exact match */
		if (_derived == _cls)
			return 1;
		return recursive_isSubclass(_derived, _cls);
	}

	if (KAFUNION_CHECK(_cls)) {
		_cls = _kafUnion_args(_cls);
	}

	if (KAFTUPLE_CHECK(_cls)) {

		if (_kaf_enterRecursiveCallThread(_thread, " in __subclasscheck__")) {
			return -1;
		}
		KafSizeT n = KAFTUPLE_GET_SIZE(_cls);
		KafIntT r = 0;
		for (KafSizeT i = 0; i < n; ++i) {
			KafObject* item = KAFTUPLE_GET_ITEM(_cls, i);
			r = object_isSubclass(_thread, _derived, item);
			if (r != 0)
				/* either found it, or got an error */
				break;
		}
		_kaf_leaveRecursiveCallThread(_thread);
		return r;
	}

	checker = _kafObject_lookupSpecial(_cls, &KAF_ID(__subClassCheck__));
	if (checker != nullptr) {
		KafIntT ok = -1;
		if (_kaf_enterRecursiveCallThread(_thread, " in __subClassCheck__")) {
			KAF_DECREF(checker);
			return ok;
		}
		KafObject* res = kafObject_callOneArg(checker, _derived);
		_kaf_leaveRecursiveCallThread(_thread);
		KAF_DECREF(checker);
		if (res != nullptr) {
			ok = kafObject_isTrue(res);
			KAF_DECREF(res);
		}
		return ok;
	}
	else if (_kafErr_occurred(_thread)) {
		return -1;
	}

	/* Can be reached when infinite recursion happens. */
	return recursive_isSubclass(_derived, _cls);
}

KafIntT kafObject_isSubclass(KafObject* _derived, KafObject* _cls) { // 2788
	KafThread* thread = _kafThread_get();
	return object_isSubclass(thread, _derived, _cls);
}


KafObject* kafObject_getIter(KafObject* _o) { // 2809
	KafTypeObject* t_ = KAF_TYPE(_o);
	GetIterFunc f_{};

	f_ = t_->iter;
	if (f_ == nullptr) {
		if (kafSequence_check(_o))
			return kafSeqIter_new(_o);
		return type_error("'%.200s' كائن لا يمكن التكرار عليه", _o);
	}
	else {
		KafObject* res = (*f_)(_o);
		if (res != nullptr and !kafIter_check(res)) {
			kafErr_format(_kafExcTypeError_,
				"iter() لم ترجع نوع يمكن التكرار عليه "
				"النوع '%.100s'",
				KAF_TYPE(res)->name);
			KAF_SETREF(res, nullptr);
		}
		return res;
	}
}

KafIntT kafIter_check(KafObject* _obj) { // 2853
	KafTypeObject* tp = KAF_TYPE(_obj);
	return (tp->iterNext != nullptr
		and tp->iterNext != &_kafObject_nextNotImplemented);
}

static KafIntT iter_next(KafObject* _iter, KafObject** _item) { // 2871
	IterNextFunc iterNext = KAF_TYPE(_iter)->iterNext;
	if ((*_item = iterNext(_iter))) {
		return 1;
	}

	KafThread* threadState = _kafThread_get();
	if (!_kafErr_occurred(threadState)) {
		return 0;
	}
	if (_kafErr_exceptionMatches(threadState, _kafExcStopIteration_)) {
		_kafErr_clear(threadState);
		return 0;
	}

	return -1;
}


KafObject* kafIter_next(KafObject* _iter) { // 2921
	KafObject* item{};
	iter_next(_iter, &item);
	return item;
}
