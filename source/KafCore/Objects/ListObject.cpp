#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Eval.h"
#include "KafCore_Dict.h"
#include "KafCore_FreeList.h"
#include "KafCore_Interpreter.h"
#include "KafCore_List.h"
#include "KafCore_Object.h"
#include "KafCore_SetObject.h"


#include "clinic/ListObject.cpp.h"

class KafListArray { // 28
public:
	KafSizeT allocated{};
	KafObject* item[0];
};
static KafListArray* list_allocateArray(KafUSizeT _capacity) { // 34
	if (_capacity > KAF_SIZET_MAX / sizeof(KafObject*) - 1) {
		return nullptr;
	}
	KafListArray* array = (KafListArray*)kafMem_objAlloc(sizeof(KafListArray) + _capacity * sizeof(KafObject*));
	if (array == nullptr) {
		return nullptr;
	}
	array->allocated = _capacity;
	return array;
}

static KafSizeT list_capacity(KafObject** _items) { // 48
	KafListArray* array = KAF_CONTAINER_OF(_items, KafListArray, item);
	return array->allocated;
}



static void free_listItems(KafObject** _items, bool _useQSBR) { // 55
	KafListArray* array = KAF_CONTAINER_OF(_items, KafListArray, item);
	if (_useQSBR) {
		_kafMem_freeDelayed(array);
	}
	else {
		kafMem_objFree(array);
	}
}






static KafIntT list_resize(KafListObject* _self, KafSizeT _newSize) { // 84
	KafUSizeT newAllocated{}, targetBytes{};
	KafSizeT allocated = _self->allocated;

	if (allocated >= _newSize and _newSize >= (allocated >> 1)) {
		KAF_SET_SIZE(_self, _newSize);
		return 0;
	}

	newAllocated = ((KafUSizeT)_newSize + (_newSize >> 3) + 6) & ~(KafUSizeT)3;
	if (_newSize - KAF_SIZE(_self) > (KafSizeT)(newAllocated - _newSize))
		newAllocated = ((KafUSizeT)_newSize + 3) & ~(KafUSizeT)3;

	if (_newSize == 0)
		newAllocated = 0;

	KafListArray* array = list_allocateArray(newAllocated);
	if (array == nullptr) {
		//kafErr_noMemory();
		return -1;
	}
	KafObject** oldItems = _self->item;
	if (_self->item) {
		if (newAllocated < (KafUSizeT)allocated) {
			targetBytes = newAllocated * sizeof(KafObject*);
		}
		else {
			targetBytes = allocated * sizeof(KafObject*);
		}
		memcpy(array->item, _self->item, targetBytes);
	}
	if (newAllocated > (KafUSizeT)allocated) {
		memset(array->item + allocated, 0, sizeof(KafObject*) * (newAllocated - allocated));
	}
	kafAtomic_storePtrRelease(&_self->item, &array->item);
	_self->allocated = newAllocated;
	KAF_SET_SIZE(_self, _newSize);
	if (oldItems != nullptr) {
		free_listItems(oldItems, KAFOBJECT_GC_IS_SHARED(_self));
	}
	return 0;
}

static KafIntT list_preallocateExact(KafListObject* _self,
	KafSizeT _size) { //167
	KafObject** items{};
	_size = (_size + 1) & ~(size_t)1;
	KafListArray* array = list_allocateArray(_size);
	if (array == nullptr) {
		//kafErr_noMemory();
		return -1;
	}
	items = array->item;
	memset(items, 0, _size * sizeof(KafObject*));
	kafAtomic_storePtrRelaxed(&_self->item, items);
	_self->allocated = _size;
	return 0;
}


KafObject* kafList_new(KafSizeT _size) { // 212 
	if (_size < 0) {
		//kafErr_badInternalCall();
		return nullptr;
	}

	KafListObject* op_ = KAF_FREELIST_POP(KafListObject, lists);
	if (op_ == nullptr) {
		op_ = KAFOBJECT_GC_NEW(KafListObject, &_kafListType_);
		if (op_ == nullptr) {
			return nullptr;
		}
	}
	if (_size <= 0) {
		op_->item = nullptr;
	}
	else {
		KafListArray* array = list_allocateArray(_size);
		if (array == nullptr) {
			KAF_DECREF(op_);
			return nullptr;
			//return kafErr_noMemory();
		}
		memset(&array->item, 0, _size * sizeof(KafObject*));
		op_->item = array->item;
		if (op_->item == nullptr) {
			KAF_DECREF(op_);
			return nullptr;
			//return kafErr_noMemory();
		}
	}
	KAF_SET_SIZE(op_, _size);
	op_->allocated = _size;
	KAFOBJECT_GC_TRACK(op_);
	return (KafObject*)op_;
}

static KafObject* list_newPrealloc(KafSizeT _size) { // 252
	KafListObject* op_ = (KafListObject*)kafList_new(0);
	if (op_ == nullptr) {
		return nullptr;
	}
	KafListArray* array = list_allocateArray(_size);
	if (array == nullptr) {
		KAF_DECREF(op_);
		//return kafErr_noMemory();
	}
	op_->item = array->item;
	op_->allocated = _size;
	return (KafObject*)op_;
}

KafSizeT kafList_size(KafObject* _op) { // 279
	if (!KAFLIST_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	else {
		return KAFLIST_GET_SIZE(_op);
	}
}

static inline KafIntT valid_index(KafSizeT i, KafSizeT limit) { // 291
	/* The cast to KafUSizeT lets us use just a single comparison
	   to check whether i is in the range: 0 <= i < limit.

	   See:  Section 14.2 "Bounds Checking" in the Agner Fog
	   optimization manual found at:
	   https://www.agner.org/optimize/optimizing_cpp.pdf
	*/
	return (KafUSizeT)i < (KafUSizeT)limit;
}


static KafObject* list_itemImpl(KafListObject* _self, KafSizeT _idx) { // 307
	KafObject* item = nullptr;
	KAF_BEGIN_CRITICAL_SECTION(_self);
	if (!KAFOBJECT_GC_IS_SHARED(_self)) {
		KAFOBJECT_GC_SET_SHARED(_self);
	}
	KafSizeT size = KAF_SIZE(_self);
	if (!valid_index(_idx, size)) {
		goto exit;
	}
	item = _kaf_newRefWithLock(_self->item[_idx]);
exit:
	KAF_END_CRITICAL_SECTION();
	return item;
}

static inline KafObject* listGet_itemRef(KafListObject* _op, KafSizeT _i) { // 329
	if (!kaf_isOwnedByCurrentThread((KafObject*)_op) and !KAFOBJECT_GC_IS_SHARED(_op)) {
		return list_itemImpl(_op, _i);
	}
	KafSizeT size = KAFLIST_GET_SIZE(_op);
	if (!valid_index(_i, size)) {
		return nullptr;
	}
	KafObject** obItem = (KafObject**)kafAtomic_loadPtr(&_op->item);
	if (obItem == nullptr) {
		return nullptr;
	}
	KafSizeT cap_ = list_capacity(obItem);
	if (!valid_index(_i, cap_)) {
		return nullptr;
	}
	KafObject* item = kaf_tryXGetRef(&obItem[_i]);
	if (item == nullptr) {
		return list_itemImpl(_op, _i);
	}
	return item;
}


KafObject* kafList_getItem(KafObject* _op, KafSizeT _i) { // 365
	if (!KAFLIST_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	if (!valid_index(_i, KAF_SIZE(_op))) {
		kafErr_setObject(_kafExcIndexError_, &KAF_STR(ListErr));
		return nullptr;
	}
	return ((KafListObject*)_op)->item[_i];
}


KafObject* kafList_getItemRef(KafObject* op, KafSizeT i) { // 380
	if (!KAFLIST_CHECK(op)) {
		kafErr_setString(_kafExcTypeError_, "يتوقع العمل على مصفوفة");
		return nullptr;
	}
	KafObject* item = listGet_itemRef((KafListObject*)op, i);
	if (item == nullptr) {
		kafErr_setObject(_kafExcIndexError_, &KAF_STR(ListErr));
		return nullptr;
	}
	return item;
}


KafIntT kafList_setItem(KafObject* _op, KafSizeT _i,
	KafObject* _newitem) { // 394
	KafObject** p{};
	if (!KAFLIST_CHECK(_op)) {
		KAF_XDECREF(_newitem);
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	KafIntT ret{};
	KafListObject* self = ((KafListObject*)_op);
	KAF_BEGIN_CRITICAL_SECTION(self);
	if (!valid_index(_i, KAF_SIZE(self))) {
		KAF_XDECREF(_newitem);
		kafErr_setString(_kafExcIndexError_,
			"مؤشر إسناد المصفوفة خارج النطاق");
		ret = -1;
		goto end;
	}
	p = self->item + _i;
	KAF_XSETREF(*p, _newitem);
	ret = 0;
end:;
	KAF_END_CRITICAL_SECTION();
	return ret;
}


static KafIntT ins1(KafListObject* _self,
	KafSizeT _where, KafObject* _v) { // 424
	KafSizeT i{}, n = KAF_SIZE(_self);
	KafObject** items{};
	if (_v == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	if (list_resize(_self, n + 1) < 0)
		return -1;

	if (_where < 0) {
		_where += n;
		if (_where < 0)
			_where = 0;
	}
	if (_where > n)
		_where = n;
	items = _self->item;
	for (i = n; --i >= _where; )
		items[i + 1] = items[i];
	items[_where] = KAF_NEWREF(_v);
	return 0;
}


KafIntT kafList_insert(KafObject* _op,
	KafSizeT _where, KafObject* _newItem) { // 450
	if (!KAFLIST_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	KafListObject* self = (KafListObject*)_op;
	KafIntT err{};
	KAF_BEGIN_CRITICAL_SECTION(self);
	err = ins1(self, _where, _newItem);
	KAF_END_CRITICAL_SECTION();
	return err;
}


KafIntT _kafList_appendTakeRefListResize(KafListObject* _self,
	KafObject* _newItem) { // 468
	KafSizeT len_ = KAF_SIZE(_self);
	if (list_resize(_self, len_ + 1) < 0) {
		KAF_DECREF(_newItem);
		return -1;
	}
	kafAtomic_storePtrRelease(&_self->item[len_], _newItem);
	return 0;
}

KafIntT kafList_append(KafObject* _op, KafObject* _newItem) { // 481
	if (KAFLIST_CHECK(_op) and (_newItem != nullptr)) {
		KafIntT ret_{};
		KAF_BEGIN_CRITICAL_SECTION(_op);
		ret_ = kafList_appendTakeRef((KafListObject*)_op, KAF_NEWREF(_newItem));
		KAF_END_CRITICAL_SECTION();
		return ret_;
	}
	//KAFERR_BADINTERNALCALL();
	return -1;
}

static void list_dealloc(KafObject* _self) { // 497
	KafListObject* op_ = (KafListObject*)_self;
	KafSizeT i_{};
	KAFOBJECT_GC_UNTRACK(op_);
	KAF_TRASHCAN_BEGIN(op_, list_dealloc)
		if (op_->item != nullptr) {
			i_ = KAF_SIZE(op_);
			while (--i_ >= 0) {
				KAF_XDECREF(op_->item[i_]);
			}
			free_listItems(op_->item, false);
		}
	if (KAFLIST_CHECKEXACT(op_)) {
		KAF_FREELIST_FREE(lists, LISTS, op_, kafObject_gcDel);
	}
	else {
		kafObject_gcDel(op_);
	}
	KAF_TRASHCAN_END
}


static KafObject* list_reprImpl(KafListObject* v) { // 524
	KafIntT res = kaf_reprEnter((KafObject*)v);
	if (res != 0) {
		return (res > 0 ? kafUStr_fromString("[...]") : nullptr);
	}

	/* "[" + "1" + ", 2" * (len - 1) + "]" */
	KafSizeT prealloc = 1 + 1 + (2 + 1) * (KAF_SIZE(v) - 1) + 1;
	KafUStrWriter* writer = kafUStrWriter_create(prealloc);
	if (writer == nullptr) {
		goto error;
	}

	if (kafUStrWriter_writeChar(writer, '[') < 0) {
		goto error;
	}

	/* Do repr() on each element.  Note that this may mutate the list,
	   so must refetch the list size on each iteration. */
	for (KafSizeT i = 0; i < KAF_SIZE(v); ++i) {
		if (i > 0) {
			if (kafUStrWriter_writeChar(writer, ',') < 0) {
				goto error;
			}
			if (kafUStrWriter_writeChar(writer, ' ') < 0) {
				goto error;
			}
		}

		if (kafUStrWriter_writeRepr(writer, v->item[i]) < 0) {
			goto error;
		}
	}

	if (kafUStrWriter_writeChar(writer, ']') < 0) {
		goto error;
	}

	kaf_reprLeave((KafObject*)v);
	return kafUStrWriter_finish(writer);

error:
	kafUStrWriter_discard(writer);
	kaf_reprLeave((KafObject*)v);
	return nullptr;
}

static KafObject* list_repr(KafObject* self) { // 574
	if (KAFLIST_GET_SIZE(self) == 0) {
		return kafUStr_fromString("[]");
	}
	KafListObject* v = (KafListObject*)self;
	KafObject* ret = nullptr;
	KAF_BEGIN_CRITICAL_SECTION(v);
	ret = list_reprImpl(v);
	KAF_END_CRITICAL_SECTION();
	return ret;
}


static KafSizeT list_length(KafObject* _a) { // 588
	return KAFLIST_GET_SIZE(_a);
}

static KafIntT list_contains(KafObject* _aa, KafObject* _el) { // 594

	for (KafSizeT i = 0; ; i++) {
		KafObject* item = listGet_itemRef((KafListObject*)_aa, i);
		if (item == nullptr) {
			// out-of-bounds
			return 0;
		}
		KafIntT cmp = kafObject_richCompareBool(item, _el, KAF_EQ);
		KAF_DECREF(item);
		if (cmp != 0) {
			return cmp;
		}
	}
	return 0;
}

static KafObject* list_item(KafObject* _aa, KafSizeT _i) { // 613
	KafListObject* a = (KafListObject*)_aa;
	if (!valid_index(_i, KAFLIST_GET_SIZE(a))) {
		kafErr_setObject(_kafExcIndexError_, &KAF_STR(ListErr));
		return nullptr;
	}
	KafObject* item{};
	item = listGet_itemRef(a, _i);
	if (item == nullptr) {
		kafErr_setObject(_kafExcIndexError_, &KAF_STR(ListErr));
		return nullptr;
	}
	return item;
}


static KafObject* list_sliceLockHeld(KafListObject* _a,
	KafSizeT _iLow, KafSizeT _iHigh) { // 635
	KafListObject* np_{};
	KafObject** src_{}, ** dest{};
	KafSizeT i_{}, len_{};
	len_ = _iHigh - _iLow;
	if (len_ <= 0) {
		return kafList_new(0);
	}
	np_ = (KafListObject*)list_newPrealloc(len_);
	if (np_ == nullptr)
		return nullptr;

	src_ = _a->item + _iLow;
	dest = np_->item;
	for (i_ = 0; i_ < len_; i_++) {
		KafObject* _v = src_[i_];
		dest[i_] = KAF_NEWREF(_v);
	}
	KAF_SET_SIZE(np_, len_);
	return (KafObject*)np_;
}

static KafObject* listConcat_lockHeld(KafListObject* _a, KafListObject* _b) { // 685
	KafSizeT size{};
	KafSizeT i_{};
	KafObject** src_{}, ** dest{};
	KafListObject* np_{};
	size = KAF_SIZE(_a) + KAF_SIZE(_b);
	if (size == 0) {
		return kafList_new(0);
	}
	np_ = (KafListObject*)list_newPrealloc(size);
	if (np_ == nullptr) {
		return nullptr;
	}
	src_ = _a->item;
	dest = np_->item;
	for (i_ = 0; i_ < KAF_SIZE(_a); i_++) {
		KafObject* v_ = src_[i_];
		dest[i_] = KAF_NEWREF(v_);
	}
	src_ = _b->item;
	dest = np_->item + KAF_SIZE(_a);
	for (i_ = 0; i_ < KAF_SIZE(_b); i_++) {
		KafObject* v_ = src_[i_];
		dest[i_] = KAF_NEWREF(v_);
	}
	KAF_SET_SIZE(np_, size);
	return (KafObject*)np_;
}

static KafObject* list_concat(KafObject* aa, KafObject* bb) { // 716
	if (!KAFLIST_CHECK(bb)) {
		//kafErr_format(_kafExcTypeError_,
		//	"can only concatenate list (not \"%.200s\") to list",
		//	KAF_TYPE(bb)->name);
		return nullptr;
	}
	KafListObject* a = (KafListObject*)aa;
	KafListObject* b = (KafListObject*)bb;
	KafObject* ret{};
	KAF_BEGIN_CRITICAL_SECTION2(a, b);
	ret = listConcat_lockHeld(a, b);
	KAF_END_CRITICAL_SECTION2();
	return ret;
}

static KafObject* listRepeat_lockHeld(KafListObject* _a, KafSizeT _n) { // 735
	const KafSizeT inputSize = KAF_SIZE(_a);
	if (inputSize == 0 or _n <= 0)
		return kafList_new(0);

	//if (inputSize > KAF_SIZET_MAX / _n)
		//return kafErr_noMemory();
	KafSizeT outputSize = inputSize * _n;

	KafListObject* np_ = (KafListObject*)list_newPrealloc(outputSize);
	if (np_ == nullptr)
		return nullptr;

	KafObject** dest = np_->item;
	if (inputSize == 1) {
		KafObject* elem = _a->item[0];
		KAF_REFCNTADD(elem, _n);
		KafObject** destEnd = dest + outputSize;
		while (dest < destEnd) {
			*dest++ = elem;
		}
	}
	else {
		KafObject** src_ = _a->item;
		KafObject** srcEnd = src_ + inputSize;
		while (src_ < srcEnd) {
			KAF_REFCNTADD(*src_, _n);
			*dest++ = *src_++;
		}

		kaf_memoryRepeat((char*)np_->item, sizeof(KafObject*) * outputSize,
			sizeof(KafObject*) * inputSize);
	}

	KAF_SET_SIZE(np_, outputSize);
	return (KafObject*)np_;
}

static KafObject* list_repeat(KafObject* _aa, KafSizeT _n) { // 775
	KafObject* ret{};
	KafListObject* a = (KafListObject*)_aa;
	KAF_BEGIN_CRITICAL_SECTION(a);
	ret = listRepeat_lockHeld(a, _n);
	KAF_END_CRITICAL_SECTION();
	return ret;
}

static void list_clearImpl(KafListObject* _a, bool _isResize) { // 787
	KafObject** items = _a->item;
	if (items == nullptr) {
		return;
	}

	KafSizeT i_ = KAF_SIZE(_a);
	KAF_SET_SIZE(_a, 0);
	kafAtomic_storePtrRelease(&_a->item, nullptr);
	_a->allocated = 0;
	while (--i_ >= 0) {
		KAF_XDECREF(items[i_]);
	}
	bool useQsbr = _isResize and KAFOBJECT_GC_IS_SHARED(_a);
	free_listItems(items, useQsbr);
}

static void list_clear(KafListObject* _a) { // 814
	list_clearImpl(_a, true);
}

static KafIntT listAssSlice_lockHeld(KafListObject* _a, KafSizeT _iLow,
	KafSizeT _iHigh, KafObject* _v) { // 833 
	KafObject* recycleOnStack[8]{};
	KafObject** recycle = recycleOnStack; /* will allocate more if needed */
	KafObject** item{};
	KafObject** vitem = nullptr;
	KafObject* vAsSF = nullptr;	/* kafSequence_fast(_v) */
	KafSizeT n_{};					/* # of elements in replacement list */
	KafSizeT norig{};				/* # of elements in list getting replaced */
	KafSizeT d_{};					/* Change in size */
	KafSizeT k_{};
	KafUSizeT s_{};
	KafIntT result = -1;            /* guilty until proved innocent */
#define b ((KafListObject *)_v)
	if (_v == nullptr)
		n_ = 0;
	else {
		vAsSF = kafSequence_fast(_v, "can only assign an iterable");
		if (vAsSF == nullptr)
			goto Error;
		n_ = KAFSEQUENCE_FAST_GET_SIZE(vAsSF);
		vitem = KAFSEQUENCE_FAST_ITEMS(vAsSF);
	}
	if (_iLow < 0)
		_iLow = 0;
	else if (_iLow > KAF_SIZE(_a))
		_iLow = KAF_SIZE(_a);

	if (_iHigh < _iLow)
		_iHigh = _iLow;
	else if (_iHigh > KAF_SIZE(_a))
		_iHigh = KAF_SIZE(_a);

	norig = _iHigh - _iLow;
	d_ = n_ - norig;
	if (KAF_SIZE(_a) + d_ == 0) {
		KAF_XDECREF(vAsSF);
		list_clear(_a);
		return 0;
	}
	item = _a->item;
	s_ = norig * sizeof(KafObject*);
	if (s_) {
		if (s_ > sizeof(recycleOnStack)) {
			recycle = (KafObject**)kafMem_dataAlloc(s_);
			if (recycle == nullptr) {
				//kafErr_noMemory();
				goto Error;
			}
		}
		memcpy(recycle, &item[_iLow], s_);
	}

	if (d_ < 0) { /* Delete -d_ items */
		KafSizeT tail{};
		tail = (KAF_SIZE(_a) - _iHigh) * sizeof(KafObject*);
		memmove(&item[_iHigh + d_], &item[_iHigh], tail);
		if (list_resize(_a, KAF_SIZE(_a) + d_) < 0) {
			memmove(&item[_iHigh], &item[_iHigh + d_], tail);
			memcpy(&item[_iLow], recycle, s_);
			goto Error;
		}
		item = _a->item;
	}
	else if (d_ > 0) { /* Insert d_ items */
		k_ = KAF_SIZE(_a);
		if (list_resize(_a, k_ + d_) < 0)
			goto Error;
		item = _a->item;
		memmove(&item[_iHigh + d_], &item[_iHigh],
			(k_ - _iHigh) * sizeof(KafObject*));
	}
	for (k_ = 0; k_ < n_; k_++, _iLow++) {
		KafObject* w_ = vitem[k_];
		item[_iLow] = KAF_XNEWREF(w_);
	}
	for (k_ = norig - 1; k_ >= 0; --k_)
		KAF_XDECREF(recycle[k_]);
	result = 0;
Error:
	if (recycle != recycleOnStack)
		kafMem_dataFree(recycle);
	KAF_XDECREF(vAsSF);
	return result;
#undef b
}


static KafIntT list_assSlice(KafListObject* _a, KafSizeT _iLow,
	KafSizeT _iHigh, KafObject* _v) { // 930
	KafIntT ret_{};
	if (_a == (KafListObject*)_v) {
		KAF_BEGIN_CRITICAL_SECTION(_a);
		KafSizeT n_ = KAFLIST_GET_SIZE(_a);
		KafObject* copy = list_sliceLockHeld(_a, 0, n_);
		if (copy == nullptr) {
			return -1;
		}
		ret_ = listAssSlice_lockHeld(_a, _iLow, _iHigh, copy);
		KAF_DECREF(copy);
		KAF_END_CRITICAL_SECTION();
	}
	else if (_v != nullptr and KAFLIST_CHECKEXACT(_v)) {
		KAF_BEGIN_CRITICAL_SECTION2(_a, _v);
		ret_ = listAssSlice_lockHeld(_a, _iLow, _iHigh, _v);
		KAF_END_CRITICAL_SECTION2();
	}
	else {
		KAF_BEGIN_CRITICAL_SECTION(_a);
		ret_ = listAssSlice_lockHeld(_a, _iLow, _iHigh, _v);
		KAF_END_CRITICAL_SECTION();
	}
	return ret_;
}

KafIntT kafList_setSlice(KafObject* _a, KafSizeT _iLow,
	KafSizeT _iHigh, KafObject* _v) { // 958
	if (!KAFLIST_CHECK(_a)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	return list_assSlice((KafListObject*)_a, _iLow, _iHigh, _v);
}


static KafIntT listInplaceRepeat_lockHeld(KafListObject* _self, KafSizeT _n) { // 968
	KafSizeT inputSize = KAFLIST_GET_SIZE(_self);
	if (inputSize == 0 or _n == 1) {
		return 0;
	}

	if (_n < 1) {
		list_clear(_self);
		return 0;
	}

	if (inputSize > KAF_SIZET_MAX / _n) {
		//kafErr_noMemory();
		return -1;
	}
	KafSizeT outputSize = inputSize * _n;

	if (list_resize(_self, outputSize) < 0) {
		return -1;
	}

	KafObject** items = _self->item;
	for (KafSizeT j = 0; j < inputSize; j++) {
		KAF_REFCNTADD(items[j], _n - 1);
	}
	kaf_memoryRepeat((char*)items, sizeof(KafObject*) * outputSize,
		sizeof(KafObject*) * inputSize);
	return 0;
}

static KafObject* list_inplaceRepeat(KafObject* _self, KafSizeT n) { // 999
	KafObject* ret{};
	KafListObject* self = (KafListObject*)_self;
	KAF_BEGIN_CRITICAL_SECTION(self);
	if (listInplaceRepeat_lockHeld(self, n) < 0) {
		ret = nullptr;
	}
	else {
		ret = KAF_NEWREF(self);
	}
	KAF_END_CRITICAL_SECTION();
	return ret;
}

static KafIntT listAssItem_lockHeld(KafListObject* a, KafSizeT i, KafObject* v) { // 1015
	if (!valid_index(i, KAF_SIZE(a))) {
		kafErr_setString(_kafExcIndexError_,
			"مؤشر إسناد المصفوفة خارج النطاق");
		return -1;
	}
	KafObject* tmp = a->item[i];
	if (v == nullptr) {
		KafSizeT size = KAF_SIZE(a);
		for (KafSizeT idx = i; idx < size - 1; idx++) {
			kafAtomic_storePtrRelaxed(&a->item[idx], a->item[idx + 1]);
		}
		KAF_SET_SIZE(a, size - 1);
	}
	else {
		kafAtomic_storePtrRelease(&a->item[i], KAF_NEWREF(v));
	}
	KAF_DECREF(tmp);
	return 0;
}

static KafIntT list_assItem(KafObject* _aa, KafSizeT _i, KafObject* _v) { // 1038
	KafIntT ret{};
	KafListObject* a = (KafListObject*)_aa;
	KAF_BEGIN_CRITICAL_SECTION(a);
	ret = listAssItem_lockHeld(a, _i, _v);
	KAF_END_CRITICAL_SECTION();
	return ret;
}

static KafObject* list_insertImpl(KafListObject* _self,
	KafSizeT _index, KafObject* _object) { // 1060
	if (ins1(_self, _index, _object) == 0) {
		return KAF_NONE;
	}
	return nullptr;
}

static KafObject* list_appendImpl(KafListObject* _self, KafObject* _object) { // 1109
	if (kafList_appendTakeRef(_self, KAF_NEWREF(_object)) < 0) {
		return nullptr;
	}
	return KAF_NONE;
}

static KafIntT list_extendFast(KafListObject* _self, KafObject* _iterable) { // 1120
	KafSizeT n_ = KAFSEQUENCE_FAST_GET_SIZE(_iterable);
	if (n_ == 0) {
		return 0;
	}

	KafSizeT m_ = KAF_SIZE(_self);
	if (_self->item == nullptr) {
		if (list_preallocateExact(_self, n_) < 0) {
			return -1;
		}
		KAF_SET_SIZE(_self, n_);
	}
	else if (list_resize(_self, m_ + n_) < 0) {
		return -1;
	}
	KafObject** src_ = KAFSEQUENCE_FAST_ITEMS(_iterable);
	KafObject** dest = _self->item + m_;
	for (KafSizeT i_ = 0; i_ < n_; i_++) {
		KafObject* o_ = src_[i_];
		kafAtomic_storePtrRelaxed(&dest[i_], KAF_NEWREF(o_));
	}
	return 0;
}



static KafIntT listExtendIter_lockHeld(KafListObject* _self, KafObject* _iterable) { // 1157
	KafObject* it = kafObject_getIter(_iterable);
	if (it == nullptr) {
		return -1;
	}
	KafObject* (*iternext)(KafObject*) = *KAF_TYPE(it)->iterNext;

	/* Guess a result list size. */
	KafSizeT n = kafObject_lengthHint(_iterable, 8);
	if (n < 0) {
		KAF_DECREF(it);
		return -1;
	}

	KafSizeT m = KAF_SIZE(_self);
	if (m > KAF_SIZET_MAX - n) {
		/* m + n overflowed; on the chance that n lied, and there really
		 * is enough room, ignore it.  If n was telling the truth, we'll
		 * eventually run out of memory during the loop.
		 */
	}
	else if (_self->item == nullptr) {
		if (n and list_preallocateExact(_self, n) < 0)
			goto error;
	}
	else {
		/* Make room. */
		if (list_resize(_self, m + n) < 0) {
			goto error;
		}

		/* Make the list sane again. */
		KAF_SET_SIZE(_self, m);
	}

	/* Run iterator to exhaustion. */
	for (;;) {
		KafObject* item = iternext(it);
		if (item == nullptr) {
			if (kafErr_occurred()) {
				if (kafErr_exceptionMatches(_kafExcStopIteration_))
					kafErr_clear();
				else
					goto error;
			}
			break;
		}

		if (KAF_SIZE(_self) < _self->allocated) {
			KafSizeT len = KAF_SIZE(_self);
			kafAtomic_storePtrRelease(&_self->item[len], item); //* kaf
			KAF_SET_SIZE(_self, len + 1);
		}
		else {
			if (kafList_appendTakeRef(_self, item) < 0)
				goto error;
		}
	}

	/* Cut back result list if initial guess was too large. */
	if (KAF_SIZE(_self) < _self->allocated) {
		if (list_resize(_self, KAF_SIZE(_self)) < 0)
			goto error;
	}

	KAF_DECREF(it);
	return 0;

error:
	KAF_DECREF(it);
	return -1;
}


static KafIntT listExtend_lockHeld(KafListObject* _self, KafObject* _iterable) { // 1233
	KafObject* seq_ = kafSequence_fast(_iterable, "argument must be iterable");
	if (!seq_) {
		return -1;
	}

	KafIntT res_ = list_extendFast(_self, seq_);
	KAF_DECREF(seq_);
	return res_;
}

static KafIntT listExtend_set(KafListObject* _self, KafSetObject* _other) { // 1245
	KafSizeT m_ = KAF_SIZE(_self);
	KafSizeT n_ = KAFSET_GET_SIZE(_other);
	if (list_resize(_self, m_ + n_) < 0) {
		return -1;
	}
	/* populate the end of self with iterable's items */
	KafSizeT setpos = 0;
	KafHashT hash{};
	KafObject* key{};
	KafObject** dest = _self->item + m_;
	while (_kafSet_nextEntryRef((KafObject*)_other, &setpos, &key, &hash)) {
		kafAtomic_storePtrRelease(&*dest, key);
		dest++;
	}
	KAF_SET_SIZE(_self, m_ + n_);
	return 0;
}

static KafIntT listExtend_dict(KafListObject* _self, KafDictObject* _dict, KafIntT _whichItem) { // 1267
	KafSizeT m_ = KAF_SIZE(_self);
	KafSizeT n_ = KAFDICT_GET_SIZE(_dict);
	if (list_resize(_self, m_ + n_) < 0) {
		return -1;
	}

	KafObject** dest = _self->item + m_;
	KafSizeT pos_ = 0;
	KafObject* keyValue[2]{};
	while (_kafDict_next((KafObject*)_dict, &pos_, &keyValue[0], &keyValue[1], nullptr)) {
		KafObject* obj = keyValue[_whichItem];
		KAF_INCREF(obj);
		kafAtomic_storePtrRelaxed(&*dest, obj);
		dest++;
	}

	KAF_SET_SIZE(_self, m_ + n_);
	return 0;
}

static KafIntT listExtend_dictItems(KafListObject* _self, KafDictObject* _dict) { // 1291
	KafSizeT m_ = KAF_SIZE(_self);
	KafSizeT n_ = KAFDICT_GET_SIZE(_dict);
	if (list_resize(_self, m_ + n_) < 0) {
		return -1;
	}

	KafObject** dest = _self->item + m_;
	KafSizeT pos_ = 0;
	KafSizeT i_ = 0;
	KafObject* key_{}, * value{};
	while (_kafDict_next((KafObject*)_dict, &pos_, &key_, &value, nullptr)) {
		KafObject* item = kafTuple_pack(2, key_, value);
		if (item == nullptr) {
			KAF_SET_SIZE(_self, m_ + i_);
			return -1;
		}
		kafAtomic_storePtrRelaxed(&*dest, item);
		dest++;
		i_++;
	}

	KAF_SET_SIZE(_self, m_ + n_);
	return 0;
}


static KafIntT _list_extend(KafListObject* _self, KafObject* _iterable) { // 1318
	// Special case:
	// lists and tuples which can use kafSequence_fast ops
	KafIntT res = -1;
	if ((KafObject*)_self == _iterable) {
		KAF_BEGIN_CRITICAL_SECTION(_self);
		res = listInplaceRepeat_lockHeld(_self, 2);
		KAF_END_CRITICAL_SECTION();
	}
	else if (KAFLIST_CHECKEXACT(_iterable)) {
		KAF_BEGIN_CRITICAL_SECTION2(_self, _iterable);
		res = listExtend_lockHeld(_self, _iterable);
		KAF_END_CRITICAL_SECTION2();
	}
	else if (KAFTUPLE_CHECKEXACT(_iterable)) {
		KAF_BEGIN_CRITICAL_SECTION(_self);
		res = listExtend_lockHeld(_self, _iterable);
		KAF_END_CRITICAL_SECTION();
	}
	else if (KAFANYSET_CHECKEXACT(_iterable)) {
		KAF_BEGIN_CRITICAL_SECTION2(_self, _iterable);
		res = listExtend_set(_self, (KafSetObject*)_iterable);
		KAF_END_CRITICAL_SECTION2();
	}
	else if (KAFDICT_CHECKEXACT(_iterable)) {
		KAF_BEGIN_CRITICAL_SECTION2(_self, _iterable);
		res = listExtend_dict(_self, (KafDictObject*)_iterable, 0 /*keys*/);
		KAF_END_CRITICAL_SECTION2();
	}
	else if (KAF_IS_TYPE(_iterable, &_kafDictKeysType_)) {
		KafDictObject* dict = ((KafDictViewObject*)_iterable)->dict;
		KAF_BEGIN_CRITICAL_SECTION2(_self, dict);
		res = listExtend_dict(_self, dict, 0 /*keys*/);
		KAF_END_CRITICAL_SECTION2();
	}
	else if (KAF_IS_TYPE(_iterable, &_kafDictValuesType_)) {
		KafDictObject* dict = ((KafDictViewObject*)_iterable)->dict;
		KAF_BEGIN_CRITICAL_SECTION2(_self, dict);
		res = listExtend_dict(_self, dict, 1 /*values*/);
		KAF_END_CRITICAL_SECTION2();
	}
	else if (KAF_IS_TYPE(_iterable, &_kafDictItemsType_)) {
		KafDictObject* dict = ((KafDictViewObject*)_iterable)->dict;
		KAF_BEGIN_CRITICAL_SECTION2(_self, dict);
		res = listExtend_dictItems(_self, dict);
		KAF_END_CRITICAL_SECTION2();
	}
	else {
		KAF_BEGIN_CRITICAL_SECTION(_self);
		res = listExtendIter_lockHeld(_self, _iterable);
		KAF_END_CRITICAL_SECTION();
	}
	return res;
}

static KafObject* list_extend(KafListObject* _self, KafObject* _iterable) { // 1384
	if (_list_extend(_self, _iterable) < 0) {
		return nullptr;
	}
	return KAF_NONE; //* kaf
}

KafObject* _kafList_extend(KafListObject* _self, KafObject* _iterable) { // 1394
	return list_extend(_self, _iterable);
}

static KafObject* list_inplaceConcat(KafObject* _self, KafObject* other) { // 1423
	KafListObject* self = (KafListObject*)_self;
	if (_list_extend(self, other) < 0) {
		return nullptr;
	}
	return KAF_NEWREF(self);
}


static KafObject* list_popImpl(KafListObject* self,
	KafSizeT index) { // 1442
	KafObject* v{};
	KafIntT status{};

	if (KAF_SIZE(self) == 0) {
		/* Special-case most common failure cause */
		kafErr_setString(_kafExcIndexError_, "يتم السحب من مصفوفة فارغة");
		return nullptr;
	}
	if (index < 0)
		index += KAF_SIZE(self);
	if (!valid_index(index, KAF_SIZE(self))) {
		kafErr_setString(_kafExcIndexError_, "مؤشر السحب خارج النطاق");
		return nullptr;
	}

	KafObject** items = self->item;
	v = items[index];
	const KafSizeT size_after_pop = KAF_SIZE(self) - 1;
	if (size_after_pop == 0) {
		KAF_INCREF(v);
		list_clear(self);
		status = 0;
	}
	else {
		if ((size_after_pop - index) > 0) {
			memmove(&items[index], &items[index + 1], (size_after_pop - index) * sizeof(KafObject*));
		}
		status = list_resize(self, size_after_pop);
	}
	if (status >= 0) {
		return v; // and v now owns the reference the list had
	}
	else {
		// list resize failed, need to restore
		memmove(&items[index + 1], &items[index], (size_after_pop - index) * sizeof(KafObject*));
		items[index] = v;
		return nullptr;
	}
}


static void reverse_slice(KafObject** _lo, KafObject** _hi) { // 1491
	--_hi;
	while (_lo < _hi) {
		KafObject* t_ = *_lo;
		*_lo = *_hi;
		*_hi = t_;
		++_lo;
		--_hi;
	}
}

class SortSlice { // 1518
public:
	KafObject** keys{};
	KafObject** values{};
};


KAF_LOCAL_INLINE(void) sortSlice_copy(SortSlice* _s1, KafSizeT _i, SortSlice* _s2, KafSizeT _j) { // 1524
	_s1->keys[_i] = _s2->keys[_j];
	if (_s1->values != nullptr)
		_s1->values[_i] = _s2->values[_j];
}

KAF_LOCAL_INLINE(void) sortSlice_copyIncr(SortSlice* _dst, SortSlice* _src) { // 1532
	*_dst->keys++ = *_src->keys++;
	if (_dst->values != nullptr)
		*_dst->values++ = *_src->values++;
}

KAF_LOCAL_INLINE(void) sortSlice_copyDecr(SortSlice* _dst, SortSlice* _src) { // 1540
	*_dst->keys-- = *_src->keys--;
	if (_dst->values != nullptr)
		*_dst->values-- = *_src->values--;
}

KAF_LOCAL_INLINE(void) sortSlice_memcpy(SortSlice* _s1, KafSizeT _i, SortSlice* _s2, KafSizeT _j,
	KafSizeT _n) { // 1549
	memcpy(&_s1->keys[_i], &_s2->keys[_j], sizeof(KafObject*) * _n);
	if (_s1->values != nullptr)
		memcpy(&_s1->values[_i], &_s2->values[_j], sizeof(KafObject*) * _n);
}

KAF_LOCAL_INLINE(void) sortSlice_memMove(SortSlice* _s1, KafSizeT _i, SortSlice* _s2, KafSizeT _j,
	KafSizeT _n) { //  1558
	memmove(&_s1->keys[_i], &_s2->keys[_j], sizeof(KafObject*) * _n);
	if (_s1->values != nullptr)
		memmove(&_s1->values[_i], &_s2->values[_j], sizeof(KafObject*) * _n);
}

KAF_LOCAL_INLINE(void) sortSlice_advance(SortSlice* _slice, KafSizeT _n) { // 1566
	_slice->keys += _n;
	if (_slice->values != nullptr)
		_slice->values += _n;
}


#define ISLT(_x, _y) (*(_ms->KeyCompare))(_x, _y, _ms) // 1579


#define IFLT(_x, _y) if ((k_ = ISLT(_x, _y)) < 0) goto fail;  \
           if (k_) // 1585

#define MAX_MERGE_PENDING (SIZEOF_SIZE_T * 8) // 1593
#define MIN_GALLOP 7 // 1598
#define MERGESTATE_TEMP_SIZE 256 // 1601

#define MAX_MINRUN 64 // 1607

class SSlice { // 1615
public:
	SortSlice base{};
	KafSizeT len_{};   /* length of run */
	KafIntT power{}; /* node "level" for powersort merge strategy */
};

typedef class SMergeState MergeState; // 1621
class SMergeState { // 1622
public:
	KafSizeT minGallop{};

	KafSizeT listLen{};
	KafObject** baseKeys{};
	SortSlice a_{};
	KafSizeT alloced{};

	KafIntT n_{};
	SSlice pending[MAX_MERGE_PENDING]{};

	KafObject* temparray[MERGESTATE_TEMP_SIZE]{};

	KafIntT(*KeyCompare)(KafObject*, KafObject*, MergeState*);

	KafObject* (*KeyRichcompare)(KafObject*, KafObject*, KafIntT);

	KafIntT(*TupleElemCompare)(KafObject*, KafObject*, MergeState*);
};

static KafIntT binarySort(MergeState* _ms, const SortSlice* _ss, KafSizeT _n, KafSizeT _ok) { // 1681
	KafSizeT k_{};
	KafObject** const a_ = _ss->keys;
	KafObject** const v_ = _ss->values;
	const bool hasValues = v_ != nullptr;
	KafObject* pivot{};
	KafSizeT m_{};

	if (!_ok)
		++_ok;

#if 0 
	KafObject* vPivot = nullptr;
	for (; ok < n; ++ok) {
		pivot = a[ok];
		if (hasValues)
			vPivot = v[ok];
		for (M = ok - 1; M >= 0; --M) {
			k = ISLT(pivot, a[M]);
			if (k < 0) {
				a[M + 1] = pivot;
				if (hasValues)
					v[M + 1] = vPivot;
				goto fail;
			}
			else if (k) {
				a[M + 1] = a[M];
				if (hasValues)
					v[M + 1] = v[M];
			}
			else
				break;
		}
		a[M + 1] = pivot;
		if (hasValues)
			v[M + 1] = vPivot;
	}
#else // binary insertion sort
	KafSizeT l_{}, r_{};
	for (; _ok < _n; ++_ok) {
		l_ = 0;
		r_ = _ok;
		pivot = a_[_ok];
		do {

			m_ = (l_ + r_) >> 1;
		#if 1 
			IFLT(pivot, a_[m_])
				r_ = m_;
	else
		l_ = m_ + 1;
#else
			k = ISLT(pivot, a[M]);
			if (k < 0)
				goto fail;
			KafSizeT Mp1 = M + 1;
			R = k ? M : R;
			L = k ? L : Mp1;
		#endif
		}
		while (l_ < r_);
		for (m_ = _ok; m_ > l_; --m_)
			a_[m_] = a_[m_ - 1];
		a_[l_] = pivot;
		if (hasValues) {
			pivot = v_[_ok];
			for (m_ = _ok; m_ > l_; --m_)
				v_[m_] = v_[m_ - 1];
			v_[l_] = pivot;
		}
	}
#endif
	return 0;

fail:
	return -1;
}

static void sortSlice_reverse(SortSlice* _s, KafSizeT _n) { // 1803
	reverse_slice(_s->keys, &_s->keys[_n]);
	if (_s->values != nullptr)
		reverse_slice(_s->values, &_s->values[_n]);
}

static KafSizeT count_run(MergeState* _ms, SortSlice* _slo, KafSizeT _nremaining) { // 1819
	KafSizeT k_{};
	KafSizeT n_{};
	KafObject** const lo_ = _slo->keys;
	KafSizeT neq_{};

#define REVERSE_LAST_NEQ                        \
    if (neq_) {                                  \
        SortSlice slice = *_slo;                 \
        ++neq_;                                  \
        sortSlice_advance(&slice, n_ - neq_);     \
        sortSlice_reverse(&slice, neq_);         \
        neq_ = 0;                                \
    }


#define IF_NEXT_LARGER  IFLT(lo_[n_-1], lo_[n_])
#define IF_NEXT_SMALLER IFLT(lo_[n_], lo_[n_-1])

	for (n_ = 1; n_ < _nremaining; ++n_) {
		IF_NEXT_SMALLER
			break;
	}
	if (n_ == _nremaining)
		return n_;

	if (n_ > 1) {
		IFLT(lo_[0], lo_[n_ - 1])
			return n_;
		sortSlice_reverse(_slo, n_);
	}
	++n_;

	neq_ = 0;
	for (; n_ < _nremaining; ++n_) {
		IF_NEXT_SMALLER{

			REVERSE_LAST_NEQ
		}
	else {
		IF_NEXT_LARGER /* descending run is over */
			break;
	else /* not x < y and not y < x implies x == y */
		++neq_;
	}
	}
	REVERSE_LAST_NEQ
		sortSlice_reverse(_slo, n_);
	for (; n_ < _nremaining; ++n_) {
		IF_NEXT_SMALLER
			break;
	}

	return n_;
fail:
	return -1;

#undef REVERSE_LAST_NEQ
#undef IF_NEXT_SMALLER
#undef IF_NEXT_LARGER
}

static KafSizeT gallop_left(MergeState* _ms, KafObject* _key, KafObject** _a, KafSizeT _n, KafSizeT _hint) { // 1935
	KafSizeT ofs_{};
	KafSizeT lastOfS{};
	KafSizeT k_{};

	_a += _hint;
	lastOfS = 0;
	ofs_ = 1;
	IFLT(*_a, _key) {
		const KafSizeT maxofs = _n - _hint;
		while (ofs_ < maxofs) {
			IFLT(_a[ofs_], _key) {
				lastOfS = ofs_;
				ofs_ = (ofs_ << 1) + 1;
			}
		   else
	break;
		}
		if (ofs_ > maxofs)
			ofs_ = maxofs;
		lastOfS += _hint;
		ofs_ += _hint;
	}
		   else {
			   const KafSizeT maxofs = _hint + 1;
			   while (ofs_ < maxofs) {
				   IFLT(*(_a - ofs_), _key)
					   break;
				   lastOfS = ofs_;
				   ofs_ = (ofs_ << 1) + 1;
			   }
			   if (ofs_ > maxofs)
				   ofs_ = maxofs;
			   k_ = lastOfS;
			   lastOfS = _hint - ofs_;
			   ofs_ = _hint - k_;
		   }
_a -= _hint;

++lastOfS;
while (lastOfS < ofs_) {
	KafSizeT m = lastOfS + ((ofs_ - lastOfS) >> 1);

	IFLT(_a[m], _key)
		lastOfS = m + 1;
else
ofs_ = m;
}
return ofs_;

fail:
return -1;
}

static KafSizeT gallop_right(MergeState* _ms, KafObject* _key,
	KafObject** _a, KafSizeT _n, KafSizeT _hint) { // 2024
	KafSizeT ofs_{};
	KafSizeT lastOfS{};
	KafSizeT k_{};


	_a += _hint;
	lastOfS = 0;
	ofs_ = 1;
	IFLT(_key, *_a) {
		const KafSizeT maxofs = _hint + 1;
		while (ofs_ < maxofs) {
			IFLT(_key, *(_a - ofs_)) {
				lastOfS = ofs_;
				ofs_ = (ofs_ << 1) + 1;
			}
		   else
	break;
		}
		if (ofs_ > maxofs)
			ofs_ = maxofs;
		k_ = lastOfS;
		lastOfS = _hint - ofs_;
		ofs_ = _hint - k_;
	}
		   else {
			   const KafSizeT maxOfS = _n - _hint;             /* &a[n-1] is highest */
			   while (ofs_ < maxOfS) {
				   IFLT(_key, _a[ofs_])
					   break;
				   lastOfS = ofs_;
				   ofs_ = (ofs_ << 1) + 1;
			   }
			   if (ofs_ > maxOfS)
				   ofs_ = maxOfS;
			   lastOfS += _hint;
			   ofs_ += _hint;
		   }
_a -= _hint;

++lastOfS;
while (lastOfS < ofs_) {
	KafSizeT m_ = lastOfS + ((ofs_ - lastOfS) >> 1);

	IFLT(_key, _a[m_])
		ofs_ = m_;                    /* key < a[m] */
else
lastOfS = m_ + 1;
}
return ofs_;

fail:
return -1;
}

static void merge_init(MergeState* _ms, KafSizeT _listSize, KafIntT _hasKeyFunc,
	SortSlice* _lo) { // 2099
	if (_hasKeyFunc) {

		_ms->alloced = (_listSize + 1) / 2;

		if (MERGESTATE_TEMP_SIZE / 2 < _ms->alloced)
			_ms->alloced = MERGESTATE_TEMP_SIZE / 2;
		_ms->a_.values = &_ms->temparray[_ms->alloced];
	}
	else {
		_ms->alloced = MERGESTATE_TEMP_SIZE;
		_ms->a_.values = nullptr;
	}
	_ms->a_.keys = _ms->temparray;
	_ms->n_ = 0;
	_ms->minGallop = MIN_GALLOP;
	_ms->listLen = _listSize;
	_ms->baseKeys = _lo->keys;
}

static void merge_freeMem(MergeState* _ms) { // 2135
	if (_ms->a_.keys != _ms->temparray) {
		kafMem_dataFree(_ms->a_.keys);
		_ms->a_.keys = nullptr;
	}
}

static KafIntT merge_getMem(MergeState* _ms, KafSizeT _need) { // 2147
	KafIntT multiplier{};

	if (_need <= _ms->alloced)
		return 0;

	multiplier = _ms->a_.values != nullptr ? 2 : 1;

	merge_freeMem(_ms);
	if ((KafUSizeT)_need > KAF_SIZET_MAX / sizeof(KafObject*) / multiplier) {
		//kafErr_noMemory();
		return -1;
	}
	_ms->a_.keys = (KafObject**)kafMem_dataAlloc(multiplier * _need
		* sizeof(KafObject*));
	if (_ms->a_.keys != nullptr) {
		_ms->alloced = _need;
		if (_ms->a_.values != nullptr)
			_ms->a_.values = &_ms->a_.keys[_need];
		return 0;
	}
	//kafErr_noMemory();
	return -1;
}
#define MERGE_GETMEM(_ms, _need) ((_need) <= (_ms)->alloced ? 0 :   \
                                merge_getMem(_ms, _need))

static KafSizeT merge_lo(MergeState* _ms, SortSlice _ssa, KafSizeT _na,
	SortSlice _ssb, KafSizeT _nb) { // 2186
	KafSizeT k_{};
	SortSlice dest_{};
	KafIntT result = -1;
	KafSizeT minGallop{};

	if (MERGE_GETMEM(_ms, _na) < 0)
		return -1;
	sortSlice_memcpy(&_ms->a_, 0, &_ssa, 0, _na);
	dest_ = _ssa;
	_ssa = _ms->a_;

	sortSlice_copyIncr(&dest_, &_ssb);
	--_nb;
	if (_nb == 0)
		goto Succeed;
	if (_na == 1)
		goto CopyB;

	minGallop = _ms->minGallop;
	for (;;) {
		KafSizeT aCount = 0;          /* # of times A won in a row */
		KafSizeT bCount = 0;          /* # of times B won in a row */
		for (;;) {
			k_ = ISLT(_ssb.keys[0], _ssa.keys[0]);
			if (k_) {
				if (k_ < 0)
					goto Fail;
				sortSlice_copyIncr(&dest_, &_ssb);
				++bCount;
				aCount = 0;
				--_nb;
				if (_nb == 0)
					goto Succeed;
				if (bCount >= minGallop)
					break;
			}
			else {
				sortSlice_copyIncr(&dest_, &_ssa);
				++aCount;
				bCount = 0;
				--_na;
				if (_na == 1)
					goto CopyB;
				if (aCount >= minGallop)
					break;
			}
		}

		++minGallop;
		do {
			minGallop -= minGallop > 1;
			_ms->minGallop = minGallop;
			k_ = gallop_right(_ms, _ssb.keys[0], _ssa.keys, _na, 0);
			aCount = k_;
			if (k_) {
				if (k_ < 0)
					goto Fail;
				sortSlice_memcpy(&dest_, 0, &_ssa, 0, k_);
				sortSlice_advance(&dest_, k_);
				sortSlice_advance(&_ssa, k_);
				_na -= k_;
				if (_na == 1)
					goto CopyB;

				if (_na == 0)
					goto Succeed;
			}
			sortSlice_copyIncr(&dest_, &_ssb);
			--_nb;
			if (_nb == 0)
				goto Succeed;

			k_ = gallop_left(_ms, _ssa.keys[0], _ssb.keys, _nb, 0);
			bCount = k_;
			if (k_) {
				if (k_ < 0)
					goto Fail;
				sortSlice_memMove(&dest_, 0, &_ssb, 0, k_);
				sortSlice_advance(&dest_, k_);
				sortSlice_advance(&_ssb, k_);
				_nb -= k_;
				if (_nb == 0)
					goto Succeed;
			}
			sortSlice_copyIncr(&dest_, &_ssa);
			--_na;
			if (_na == 1)
				goto CopyB;
		}
		while (aCount >= MIN_GALLOP or bCount >= MIN_GALLOP);
		++minGallop;
		_ms->minGallop = minGallop;
	}
Succeed:
	result = 0;
Fail:
	if (_na)
		sortSlice_memcpy(&dest_, 0, &_ssa, 0, _na);
	return result;
CopyB:
	sortSlice_memMove(&dest_, 0, &_ssb, 0, _nb);
	sortSlice_copy(&dest_, _nb, &_ssa, 0);
	return 0;
}

static KafSizeT merge_hi(MergeState* _ms, SortSlice _ssa, KafSizeT _na,
	SortSlice _ssb, KafSizeT _nb) { // 2319
	KafSizeT k_{};
	SortSlice dest{}, basea{}, baseb{};
	KafIntT result = -1;            /* guilty until proved innocent */
	KafSizeT minGallop{};


	if (MERGE_GETMEM(_ms, _nb) < 0)
		return -1;
	dest = _ssb;
	sortSlice_advance(&dest, _nb - 1);
	sortSlice_memcpy(&_ms->a_, 0, &_ssb, 0, _nb);
	basea = _ssa;
	baseb = _ms->a_;
	_ssb.keys = _ms->a_.keys + _nb - 1;
	if (_ssb.values != nullptr)
		_ssb.values = _ms->a_.values + _nb - 1;
	sortSlice_advance(&_ssa, _na - 1);

	sortSlice_copyDecr(&dest, &_ssa);
	--_na;
	if (_na == 0)
		goto Succeed;
	if (_nb == 1)
		goto CopyA;

	minGallop = _ms->minGallop;
	for (;;) {
		KafSizeT aCount = 0;          /* # of times A won in a row */
		KafSizeT bCount = 0;          /* # of times B won in a row */

		for (;;) {
			k_ = ISLT(_ssb.keys[0], _ssa.keys[0]);
			if (k_) {
				if (k_ < 0)
					goto Fail;
				sortSlice_copyDecr(&dest, &_ssa);
				++aCount;
				bCount = 0;
				--_na;
				if (_na == 0)
					goto Succeed;
				if (aCount >= minGallop)
					break;
			}
			else {
				sortSlice_copyDecr(&dest, &_ssb);
				++bCount;
				aCount = 0;
				--_nb;
				if (_nb == 1)
					goto CopyA;
				if (bCount >= minGallop)
					break;
			}
		}

		++minGallop;
		do {
			minGallop -= minGallop > 1;
			_ms->minGallop = minGallop;
			k_ = gallop_right(_ms, _ssb.keys[0], basea.keys, _na, _na - 1);
			if (k_ < 0)
				goto Fail;
			k_ = _na - k_;
			aCount = k_;
			if (k_) {
				sortSlice_advance(&dest, -k_);
				sortSlice_advance(&_ssa, -k_);
				sortSlice_memMove(&dest, 1, &_ssa, 1, k_);
				_na -= k_;
				if (_na == 0)
					goto Succeed;
			}
			sortSlice_copyDecr(&dest, &_ssb);
			--_nb;
			if (_nb == 1)
				goto CopyA;

			k_ = gallop_left(_ms, _ssa.keys[0], baseb.keys, _nb, _nb - 1);
			if (k_ < 0)
				goto Fail;
			k_ = _nb - k_;
			bCount = k_;
			if (k_) {
				sortSlice_advance(&dest, -k_);
				sortSlice_advance(&_ssb, -k_);
				sortSlice_memcpy(&dest, 1, &_ssb, 1, k_);
				_nb -= k_;
				if (_nb == 1)
					goto CopyA;
				if (_nb == 0)
					goto Succeed;
			}
			sortSlice_copyDecr(&dest, &_ssa);
			--_na;
			if (_na == 0)
				goto Succeed;
		}
		while (aCount >= MIN_GALLOP or bCount >= MIN_GALLOP);
		++minGallop;           /* penalize it for leaving galloping mode */
		_ms->minGallop = minGallop;
	}
Succeed:
	result = 0;
Fail:
	if (_nb)
		sortSlice_memcpy(&dest, -(_nb - 1), &baseb, 0, _nb);
	return result;
CopyA:
	sortSlice_memMove(&dest, 1 - _na, &_ssa, 1 - _na, _na);
	sortSlice_advance(&dest, -_na);
	sortSlice_advance(&_ssa, -_na);
	sortSlice_copy(&dest, 0, &_ssb, 0);
	return 0;
}


static KafSizeT merge_at(MergeState* _ms, KafSizeT _i) { // 2458
	SortSlice ssa_{}, ssb_{};
	KafSizeT na_{}, nb_{};
	KafSizeT k_{};

	ssa_ = _ms->pending[_i].base;
	na_ = _ms->pending[_i].len_;
	ssb_ = _ms->pending[_i + 1].base;
	nb_ = _ms->pending[_i + 1].len_;

	_ms->pending[_i].len_ = na_ + nb_;
	if (_i == _ms->n_ - 3)
		_ms->pending[_i + 1] = _ms->pending[_i + 2];
	--_ms->n_;

	k_ = gallop_right(_ms, *ssb_.keys, ssa_.keys, na_, 0);
	if (k_ < 0)
		return -1;
	sortSlice_advance(&ssa_, k_);
	na_ -= k_;
	if (na_ == 0)
		return 0;


	nb_ = gallop_left(_ms, ssa_.keys[na_ - 1], ssb_.keys, nb_, nb_ - 1);
	if (nb_ <= 0)
		return nb_;

	if (na_ <= nb_)
		return merge_lo(_ms, ssa_, na_, ssb_, nb_);
	else
		return merge_hi(_ms, ssa_, na_, ssb_, nb_);
}

static KafIntT powerLoop(KafSizeT _s1, KafSizeT _n1, KafSizeT _n2, KafSizeT _n) { // 2518
	KafIntT result = 0;
	KafSizeT a_ = 2 * _s1 + _n1;  /* 2*a */
	KafSizeT b_ = a_ + _n1 + _n2;  /* 2*b */
	for (;;) {
		++result;
		if (a_ >= _n) {  /* both quotient bits are 1 */
			a_ -= _n;
			b_ -= _n;
		}
		else if (b_ >= _n) {  /* a/n bit is 0, b/n bit is 1 */
			break;
		} /* else both quotient bits are 0 */
		a_ <<= 1;
		b_ <<= 1;
	}
	return result;
}

static KafIntT found_newRun(MergeState* _ms, KafSizeT _n2) { // 2565
	if (_ms->n_) {
		SSlice* p_ = _ms->pending;
		KafSizeT s1_ = p_[_ms->n_ - 1].base.keys - _ms->baseKeys;
		KafSizeT n1_ = p_[_ms->n_ - 1].len_;
		KafIntT power = powerLoop(s1_, n1_, _n2, _ms->listLen);
		while (_ms->n_ > 1 and p_[_ms->n_ - 2].power > power) {
			if (merge_at(_ms, _ms->n_ - 2) < 0)
				return -1;
		}
		p_[_ms->n_ - 1].power = power;
	}
	return 0;
}


static KafIntT merge_forceCollapse(MergeState* _ms) { // 2590
	SSlice* p_ = _ms->pending;
	while (_ms->n_ > 1) {
		KafSizeT n_ = _ms->n_ - 2;
		if (n_ > 0 and p_[n_ - 1].len_ < p_[n_ + 1].len_)
			--n_;
		if (merge_at(_ms, n_) < 0)
			return -1;
	}
	return 0;
}

static KafSizeT merge_computeMinRun(KafSizeT _n) { // 2616
	KafSizeT r_ = 0;

	while (_n >= MAX_MINRUN) {
		r_ |= _n & 1;
		_n >>= 1;
	}
	return _n + r_;
}


static KafIntT safe_objectCompare(KafObject* _v, KafObject* _w, MergeState* _ms) { // 2639
	return kafObject_richCompareBool(_v, _w, KAF_LT);
}
static KafIntT unsafe_objectCompare(KafObject* _v, KafObject* _w, MergeState* _ms) { // 2650
	KafObject* resObj{}; KafIntT res_{};

	if (KAF_TYPE(_v)->richCompare != _ms->KeyRichcompare)
		return kafObject_richCompareBool(_v, _w, KAF_LT);

	resObj = (*(_ms->KeyRichcompare))(_v, _w, KAF_LT);

	if (resObj == KAF_NOTIMPLEMENTED) {
		KAF_DECREF(resObj);
		return kafObject_richCompareBool(_v, _w, KAF_LT);
	}
	if (resObj == nullptr)
		return -1;

	if (KAFBOOL_CHECK(resObj)) {
		res_ = (resObj == KAF_TRUE);
	}
	else {
		res_ = kafObject_isTrue(resObj);
	}
	KAF_DECREF(resObj);


	return res_;
}


static KafIntT unsafe_latinCompare(KafObject* _v, KafObject* _w, MergeState* _ms) { // 2686
	KafSizeT len_{};
	KafIntT res_{};

	len_ = KAF_MIN(KAFUSTR_GET_LENGTH(_v), KAFUSTR_GET_LENGTH(_w));
	res_ = memcmp(KAFUSTR_DATA(_v), KAFUSTR_DATA(_w), len_);

	res_ = (res_ != 0 ?
		res_ < 0 :
		KAFUSTR_GET_LENGTH(_v) < KAFUSTR_GET_LENGTH(_w));

	return res_;
}

static KafIntT unsafe_longCompare(KafObject* _v, KafObject* _w, MergeState* _ms) { // 2710
	KafLongObject* vl_{}, * wl_{};
	intptr_t v0_{}, w0_{};
	KafIntT res_{};

	vl_ = (KafLongObject*)_v;
	wl_ = (KafLongObject*)_w;

	v0_ = kafLong_compactValue(vl_);
	w0_ = kafLong_compactValue(wl_);

	res_ = v0_ < w0_;
	return res_;
}

static KafIntT unsafe_floatCompare(KafObject* _v, KafObject* _w, MergeState* _ms) { // 2735
	KafIntT res_{};
	res_ = KAFFLOAT_AS_DOUBLE(_v) < KAFFLOAT_AS_DOUBLE(_w);
	return res_;
}


static KafIntT unsafe_tupleCompare(KafObject* _v, KafObject* _w, MergeState* _ms) { // 2755
	KafTupleObject* vt_{}, * wt_{};
	KafSizeT i_{}, vLen{}, wLen{};
	KafIntT k_{};

	vt_ = (KafTupleObject*)_v;
	wt_ = (KafTupleObject*)_w;

	vLen = KAF_SIZE(vt_);
	wLen = KAF_SIZE(wt_);

	for (i_ = 0; i_ < vLen and i_ < wLen; i_++) {
		k_ = kafObject_richCompareBool(vt_->item[i_], wt_->item[i_], KAF_EQ);
		if (k_ < 0)
			return -1;
		if (!k_)
			break;
	}

	if (i_ >= vLen or i_ >= wLen)
		return vLen < wLen;

	if (i_ == 0)
		return _ms->TupleElemCompare(vt_->item[i_], wt_->item[i_], _ms);
	else
		return kafObject_richCompareBool(vt_->item[i_], wt_->item[i_], KAF_LT);
}

static KafObject* list_sortImpl(KafListObject* _self,
	KafObject* _keyFunc, KafIntT _reverse) { // 2814
	MergeState ms{};
	KafSizeT nremaining{};
	KafSizeT minrun{};
	SortSlice lo{};
	KafSizeT savedObjSize{}, savedAllocated{};
	KafObject** savedObjItem{};
	KafObject** finalObjItem{};
	KafObject* result = nullptr;            /* guilty until proved innocent */
	KafSizeT i{};
	KafObject** keys{};

	if (_keyFunc == KAF_NONE) _keyFunc = nullptr;

	savedObjSize = KAF_SIZE(_self);
	savedObjItem = _self->item;
	savedAllocated = _self->allocated;
	KAF_SET_SIZE(_self, 0);
	kafAtomic_storePtrRelease(&_self->item, nullptr);
	_self->allocated = -1; /* any operation will reset it to >= 0 */

	if (_keyFunc == nullptr) {
		keys = nullptr;
		lo.keys = savedObjItem;
		lo.values = nullptr;
	}
	else {
		if (savedObjSize < MERGESTATE_TEMP_SIZE / 2)
			/* Leverage stack space we allocated but won't otherwise use */
			keys = &ms.temparray[savedObjSize + 1];
		else {
			keys = (KafObject**)kafMem_dataAlloc(sizeof(KafObject*) * savedObjSize);
			if (keys == nullptr) {
				//kafErr_noMemory();
				goto keyFuncFail;
			}
		}

		for (i = 0; i < savedObjSize; i++) {
			keys[i] = kafObject_callOneArg(_keyFunc, savedObjItem[i]);
			if (keys[i] == nullptr) {
				for (i = i - 1; i >= 0; i--)
					KAF_DECREF(keys[i]);
				if (savedObjSize >= MERGESTATE_TEMP_SIZE / 2)
					kafMem_dataFree(keys);
				goto keyFuncFail;
			}
		}

		lo.keys = keys;
		lo.values = savedObjItem;
	}


	if (savedObjSize > 1) {
		/* Assume the first element is representative of the whole list. */
		KafIntT keysAreInTuples = (KAF_IS_TYPE(lo.keys[0], &_kafTupleType_) and
			KAF_SIZE(lo.keys[0]) > 0);

		KafTypeObject* keyType = (keysAreInTuples ?
			KAF_TYPE(KAFTUPLE_GET_ITEM(lo.keys[0], 0)) :
			KAF_TYPE(lo.keys[0]));

		KafIntT keysAreAllSameType = 1;
		KafIntT stringsAreLatin = 1;
		KafIntT intsAreBounded = 1;

		/* Prove that assumption by checking every key. */
		for (i = 0; i < savedObjSize; i++) {

			if (keysAreInTuples and
				!(KAF_IS_TYPE(lo.keys[i], &_kafTupleType_)
					and KAF_SIZE(lo.keys[i]) != 0)) {
				keysAreInTuples = 0;
				keysAreAllSameType = 0;
				break;
			}

			KafObject* key = (keysAreInTuples ?
				KAFTUPLE_GET_ITEM(lo.keys[i], 0) :
				lo.keys[i]);

			if (!KAF_IS_TYPE(key, keyType)) {
				keysAreAllSameType = 0;
				if (!keysAreInTuples) {
					break;
				}
			}

			if (keysAreAllSameType) {
				if (keyType == &_kafLongType_ and
					intsAreBounded and
					!kafLong_isCompact((KafLongObject*)key)) {

					intsAreBounded = 0;
				}
				else if (keyType == &_kafUStrType_ and
					stringsAreLatin and
					KAFUSTR_KIND(key) != KafUStrKind_::KafUStr_1Byte_Kind) {

					stringsAreLatin = 0;
				}
			}
		}

		/* Choose the best compare, given what we now know about the keys. */
		if (keysAreAllSameType) {

			if (keyType == &_kafUStrType_ and stringsAreLatin) {
				ms.KeyCompare = unsafe_latinCompare;
			}
			else if (keyType == &_kafLongType_ and intsAreBounded) {
				ms.KeyCompare = unsafe_longCompare;
			}
			else if (keyType == &_kafFloatType_) {
				ms.KeyCompare = unsafe_floatCompare;
			}
			else if ((ms.KeyRichcompare = keyType->richCompare) != nullptr) {
				ms.KeyCompare = unsafe_objectCompare;
			}
			else {
				ms.KeyCompare = safe_objectCompare;
			}
		}
		else {
			ms.KeyCompare = safe_objectCompare;
		}

		if (keysAreInTuples) {
			/* Make sure we're not dealing with tuples of tuples
			 * (remember: here, key_type refers list [key[0] for key in keys]) */
			if (keyType == &_kafTupleType_) {
				ms.TupleElemCompare = safe_objectCompare;
			}
			else {
				ms.TupleElemCompare = ms.KeyCompare;
			}

			ms.KeyCompare = unsafe_tupleCompare;
		}
	}

	merge_init(&ms, savedObjSize, keys != nullptr, &lo);

	nremaining = savedObjSize;
	if (nremaining < 2) goto succeed;

	if (_reverse) {
		if (keys != nullptr)
			reverse_slice(&keys[0], &keys[savedObjSize]);
		reverse_slice(&savedObjItem[0], &savedObjItem[savedObjSize]);
	}

	minrun = merge_computeMinRun(nremaining);
	do {
		KafSizeT n{};

		/* Identify next run. */
		n = count_run(&ms, &lo, nremaining);
		if (n < 0) goto fail;
		/* If short, extend to min(minrun, nremaining). */
		if (n < minrun) {
			const KafSizeT force = nremaining <= minrun ?
				nremaining : minrun;
			if (binarySort(&ms, &lo, force, n) < 0)
				goto fail;
			n = force;
		}
		/* Maybe merge pending runs. */
		if (found_newRun(&ms, n) < 0)
			goto fail;
		/* Push new run on stack. */
		ms.pending[ms.n_].base = lo;
		ms.pending[ms.n_].len_ = n;
		++ms.n_;
		/* Advance to find next run. */
		sortSlice_advance(&lo, n);
		nremaining -= n;
	}
	while (nremaining);

	if (merge_forceCollapse(&ms) < 0)
		goto fail;
	lo = ms.pending[0].base;

succeed:
	result = KAF_NONE;
fail:
	if (keys != nullptr) {
		for (i = 0; i < savedObjSize; i++)
			KAF_DECREF(keys[i]);
		if (savedObjSize >= MERGESTATE_TEMP_SIZE / 2)
			kafMem_dataFree(keys);
	}

	if (_self->allocated != -1 and result != nullptr) {
		kafErr_setString(_kafExcValueError_, "تم التعديل على المصفوفة اثناء الترتيب");
		result = nullptr;
	}

	if (_reverse and savedObjSize > 1)
		reverse_slice(savedObjItem, savedObjItem + savedObjSize);

	merge_freeMem(&ms);

keyFuncFail:
	finalObjItem = _self->item;
	i = KAF_SIZE(_self);
	KAF_SET_SIZE(_self, savedObjSize);
	kafAtomic_storePtrRelease(&_self->item, savedObjItem);
	kafAtomic_storeSizeRelaxed(&_self->allocated, savedAllocated);
	if (finalObjItem != nullptr) {
		/* we cannot use list_clear() for this because it does not
		   guarantee that the list is really empty when it returns */
		while (--i >= 0) {
			KAF_XDECREF(finalObjItem[i]);
		}
		bool use_qsbr = KAFOBJECT_GC_IS_SHARED(_self);
		free_listItems(finalObjItem, use_qsbr);
	}
	return KAF_XNEWREF(result);
}
#undef IFLT
#undef ISLT

KafIntT kafList_sort(KafObject* _v) { // 3080
	if (_v == nullptr or !KAFLIST_CHECK(_v)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	KAF_BEGIN_CRITICAL_SECTION(_v);
	_v = list_sortImpl((KafListObject*)_v, nullptr, 0);
	KAF_END_CRITICAL_SECTION();
	if (_v == nullptr) return -1;
	KAF_DECREF(_v);
	return 0;
}


KafIntT kafList_reverse(KafObject* _v) { // 3109
	KafListObject* self = (KafListObject*)_v;

	if (_v == nullptr or !KAFLIST_CHECK(_v)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	KAF_BEGIN_CRITICAL_SECTION(self);
	if (KAF_SIZE(self) > 1) {
		reverse_slice(self->item, self->item + KAF_SIZE(self));
	}
	KAF_END_CRITICAL_SECTION()
	return 0;
}


KafObject* kafList_asTuple(KafObject* _v) { // 3129
	if (_v == nullptr or !KAFLIST_CHECK(_v)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	KafObject* ret_{};
	KafListObject* self = (KafListObject*)_v;
	KAF_BEGIN_CRITICAL_SECTION(self);
	ret_ = _kafTuple_fromArray(self->item, KAF_SIZE(_v));
	KAF_END_CRITICAL_SECTION();
	return ret_;
}


KafObject* _kafList_fromStackRefSteal(const KafStackRef* _src, KafSizeT _n) { // 3144
	if (_n == 0) {
		return kafList_new(0);
	}

	KafListObject* list = (KafListObject*)kafList_new(_n);
	if (list == nullptr) {
		for (KafSizeT i = 0; i < _n; i++) {
			KAFSTACKREF_CLOSE(_src[i]);
		}
		return nullptr;
	}

	KafObject** dst = list->item;
	for (KafSizeT i = 0; i < _n; i++) {
		dst[i] = kafStackRef_asKafObjectSteal(_src[i]);
	}

	return (KafObject*)list;
}


static KafObject* list_removeImpl(KafListObject* _self, KafObject* _value) { // 3259
	KafSizeT i{};

	for (i = 0; i < KAF_SIZE(_self); i++) {
		KafObject* obj = _self->item[i];
		KAF_INCREF(obj);
		KafIntT cmp = kafObject_richCompareBool(obj, _value, KAF_EQ);
		KAF_DECREF(obj);
		if (cmp > 0) {
			if (listAssSlice_lockHeld(_self, i, i + 1, nullptr) == 0)
				return KAF_NONE;
			return nullptr;
		}
		else if (cmp < 0)
			return nullptr;
	}
	//kafErr_setString(_kafExcValueError_, "list.remove(x): x not in list");
	return nullptr;
}


static KafIntT list___init__Impl(KafListObject* _self, KafObject* _iterable) { // 3375
	/* Empty previous contents */
	if (_self->item != nullptr) {
		list_clear(_self);
	}
	if (_iterable != nullptr) {
		if (_list_extend(_self, _iterable) < 0) {
			return -1;
		}
	}
	return 0;
}

static KafObject* list_vectorCall(KafObject* _type, KafObject* const* _args,
	KafUSizeT _nargsf, KafObject* _kwnames) { // 3397
	if (!_KAFARG_NOKWNAMES("مصفوفة", _kwnames)) {
		return nullptr;
	}
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (!_KAFARG_CHECKPOSITIONAL("مصفوفة", nargs, 0, 1)) {
		return nullptr;
	}

	KafObject* list = kafType_genericAlloc(KAFTYPE_CAST(_type), 0);
	if (list == nullptr) {
		return nullptr;
	}
	if (nargs) {
		if (list___init__Impl((KafListObject*)list, _args[0])) {
			KAF_DECREF(list);
			return nullptr;
		}
	}
	return list;
}



static KafMethodDef _listMethods_[] = { // 3445
	LIST_APPEND_METHODDEF
	LIST_INSERT_METHODDEF
	LIST_EXTEND_METHODDEF
	LIST_POP_METHODDEF
	LIST_REMOVE_METHODDEF
	//LIST_INDEX_METHODDEF
	//LIST_COUNT_METHODDEF
	//LIST_REVERSE_METHODDEF
	LIST_SORT_METHODDEF
	{nullptr, nullptr}
};



static KafSequenceMethods _listAsSequence_ = { // 3465
	.length = list_length,
	.concat = list_concat,
	.repeat = list_repeat,
	.item = list_item,
	.assItem = list_assItem,
	.contains = list_contains,
	.inplaceConcat = list_inplaceConcat,
	.inplaceRepeat = list_inplaceRepeat,
};


static inline KafObject* list_sliceStepLockHeld(KafListObject* _a,
	KafSizeT _start, KafSizeT _step, KafSizeT _len) { // 3475
	KafListObject* np = (KafListObject*)list_newPrealloc(_len);
	if (np == nullptr) {
		return nullptr;
	}
	size_t cur;
	KafSizeT i;
	KafObject** src = _a->item;
	KafObject** dest = np->item;
	for (cur = _start, i = 0; i < _len;
		cur += (size_t)_step, i++) {
		KafObject* v = src[cur];
		dest[i] = KAF_NEWREF(v);
	}
	KAF_SET_SIZE(np, _len);
	return (KafObject*)np;
}

static KafObject* list_sliceWrap(KafListObject* _aa,
	KafSizeT _start, KafSizeT _stop, KafSizeT _step) { // 3495
	KafObject* res = nullptr;
	KAF_BEGIN_CRITICAL_SECTION(_aa);
	KafSizeT len = kafSlice_adjustIndices(KAF_SIZE(_aa), &_start, &_stop, _step);
	if (len <= 0) {
		res = kafList_new(0);
	}
	else if (_step == 1) {
		res = list_sliceLockHeld(_aa, _start, _stop);
	}
	else {
		res = list_sliceStepLockHeld(_aa, _start, _step, len);
	}
	KAF_END_CRITICAL_SECTION();
	return res;
}

static KafObject* list_subScript(KafObject* _self,
	KafObject* _item) { // 3514
	KafListObject* self = (KafListObject*)_self;
	if (_kafIndex_check(_item)) {
		KafSizeT i{};
		i = kafNumber_asSizeT(_item, _kafExcIndexError_);
		if (i == -1 and kafErr_occurred())
			return nullptr;
		if (i < 0)
			i += KAFLIST_GET_SIZE(self);
		return list_item((KafObject*)self, i);
	}
	else if (KAFSLICE_CHECK(_item)) {
		KafSizeT start{}, stop{}, step{};
		if (kafSlice_unpack(_item, &start, &stop, &step) < 0) {
			return nullptr;
		}
		return list_sliceWrap(self, start, stop, step);
	}
	else {
		kafErr_format(_kafExcTypeError_,
			"مؤشر المصفوفة يجب أن يكون عدد صحيح او قطع, وليس %.200s",
			KAF_TYPE(_item)->name);
		return nullptr;
	}
}


static KafMappingMethods _listAsMapping_ = { // 3728
	.length = list_length,
	.subscript = list_subScript,
	//.assSubscript = list_assSubScript
};

KafTypeObject _kafListType_ = { // 3737
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مصفوفة",
	.basicSize = sizeof(KafListObject),
	.dealloc = list_dealloc,
	.repr = list_repr,
	.asSequence = &_listAsSequence_,
	.asMapping = &_listAsMapping_,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
		KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_LIST_SUBCLASS |
		_KAF_TPFLAGS_MATCH_SELF | KAF_TPFLAGS_SEQUENCE,
	.methods = _listMethods_,
	.alloc = kafType_genericAlloc,
	.free = kafObject_gcDel,
	.versionTag = _KAF_TYPE_VERSION_LIST,
	.vectorCall = list_vectorCall,
};
