#include "kaf.h"

#include "KafCore_FreeList.h"

KafTypeObject _kafEllipsisType_ = { // 66
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "إضمار",
	.basicSize = 0,
	.itemSize = 0,

	.getAttro = kafObject_genericGetAttr,

	.flags = KAF_TPFLAGS_DEFAULT,
};

KafObject _kafEllipsisObject_ = KAFOBJECT_HEAD_INIT(&_kafEllipsisType_); // 107










static KafSliceObject* _kafBuildSlice_consume2(KafObject* _start,
	KafObject* _stop, KafObject* _step) { // 117
	KafSliceObject* obj_ = KAF_FREELIST_POP(KafSliceObject, slices);
	if (obj_ == nullptr) {
		obj_ = KAFOBJECT_GC_NEW(KafSliceObject, &_kafSliceType_);
		if (obj_ == nullptr) {
			goto error;
		}
	}

	obj_->start = _start;
	obj_->stop = _stop;
	obj_->step = KAF_NEWREF(_step);

	kafObject_gcTrack(obj_);
	return obj_;
error:
	KAF_DECREF(_start);
	KAF_DECREF(_stop);
	return nullptr;
}

KafObject* kafSlice_new(KafObject* _start, KafObject* _stop, KafObject* _step) { // 141
	if (_step == nullptr) {
		_step = KAF_NONE;
	}
	if (_start == nullptr) {
		_start = KAF_NONE;
	}
	if (_stop == nullptr) {
		_stop = KAF_NONE;
	}
	return (KafObject*)_kafBuildSlice_consume2(KAF_NEWREF(_start),
		KAF_NEWREF(_stop), _step);
}






KafObject* _kafBuildSlice_consumeRefs(KafObject* _start, KafObject* _stop) { // 156
	return (KafObject*)_kafBuildSlice_consume2(_start, _stop, KAF_NONE);
}












KafIntT kafSlice_unpack(KafObject* _r,
	KafSizeT* start, KafSizeT* stop, KafSizeT* step) { // 214
	KafSliceObject *r = (KafSliceObject*)_r;
	/* this is harder to get right than you might think */

	if (r->step == KAF_NONE) {
		*step = 1;
	}
	else {
		if (!_kafEval_sliceIndex(r->step, step)) return -1;
		if (*step == 0) {
			kafErr_setString(_kafExcValueError_,
				"خطوة القطعة لا يمكن أن تكون صفر");
			return -1;
		}
		/* Here *step might be -PY_SSIZE_T_MAX-1; in this case we replace it
		* with -PY_SSIZE_T_MAX.  This doesn't affect the semantics, and it
		* guards against later undefined behaviour resulting from code that
		* does "step = -step" as part of a slice reversal.
		*/
		if (*step < -KAF_SIZET_MAX)
			*step = -KAF_SIZET_MAX;
	}

	if (r->start == KAF_NONE) {
		*start = *step < 0 ? KAF_SIZET_MAX : 0;
	}
	else {
		if (!_kafEval_sliceIndex(r->start, start)) return -1;
	}

	if (r->stop == KAF_NONE) {
		*stop = *step < 0 ? KAF_SIZET_MIN : KAF_SIZET_MAX;
	}
	else {
		if (!_kafEval_sliceIndex(r->stop, stop)) return -1;
	}

	return 0;
}




KafSizeT kafSlice_adjustIndices(KafSizeT length,
	KafSizeT *start, KafSizeT *stop, KafSizeT step) { // 260
	/* this is harder to get right than you might think */

	if (*start < 0) {
		*start += length;
		if (*start < 0) {
			*start = (step < 0) ? -1 : 0;
		}
	}
	else if (*start >= length) {
		*start = (step < 0) ? length - 1 : length;
	}

	if (*stop < 0) {
		*stop += length;
		if (*stop < 0) {
			*stop = (step < 0) ? -1 : 0;
		}
	}
	else if (*stop >= length) {
		*stop = (step < 0) ? length - 1 : length;
	}

	if (step < 0) {
		if (*stop < *start) {
			return (*start - *stop - 1) / (-step) + 1;
		}
	}
	else {
		if (*start < *stop) {
			return (*stop - *start - 1) / step + 1;
		}
	}
	return 0;
}
























KafTypeObject _kafSliceType_ = { // 658
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "قطع",
	.basicSize = sizeof(KafSliceObject),
	//(Destructor)slice_dealloc,
	//(ReprFunc)slice_repr,
	//(HashFunc)slicehash,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//(TraverseProc)slice_traverse,
	//slice_richcompare,
	//slice_methods,
	//slice_members,
	//slice_new,
};
