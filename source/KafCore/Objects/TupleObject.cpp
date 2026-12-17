#include "kaf.h"

#include "KafCore_Eval.h"
#include "KafCore_FreeList.h"
#include "KafCore_GC.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"


#include "clinic/TupleObject.cpp.h"

static inline KafIntT maybe_freeListPush(KafTupleObject*); // 21



static KafTupleObject* tuple_alloc(KafSizeT _size) { // 34
	if (_size < 0) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	KafSizeT index = _size - 1;
	if (index < KAFTUPLE_MAXSAVESIZE) {
		KafTupleObject* op_ = KAF_FREELIST_POP(KafTupleObject, tuples[index]);
		if (op_ != nullptr) {
			return op_;
		}
	}
	if ((KafUSizeT)_size > ((KafUSizeT)KAF_SIZET_MAX - (sizeof(KafTupleObject) -
		sizeof(KafObject*))) / sizeof(KafObject*)) {
		return nullptr;
		//return (KafTupleObject*)kafErr_noMemory();
	}
	return KAFOBJECT_GC_NEWVAR(KafTupleObject, &_kafTupleType_, _size);
}

static inline KafObject* tuple_getEmpty(void) { // 62
	return (KafObject*)&KAF_SINGLETON(tupleEmpty);
}

KafObject* kafTuple_new(KafSizeT _size) { // 68
	KafTupleObject* op_{};
	if (_size == 0) {
		return tuple_getEmpty();
	}
	op_ = tuple_alloc(_size);
	if (op_ == nullptr) {
		return nullptr;
	}
	for (KafSizeT i_ = 0; i_ < _size; i_++) {
		op_->item[i_] = nullptr;
	}
	KAFOBJECT_GC_TRACK(op_);
	return (KafObject*)op_;
}


KafSizeT kafTuple_size(KafObject* _op) { // 85
	if (!KAFTUPLE_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	else
		return KAF_SIZE(_op);
}


KafObject* kafTuple_getItem(KafObject* _op, KafSizeT _i) { // 96
	if (!KAFTUPLE_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	if (_i < 0 or _i >= KAF_SIZE(_op)) {
		kafErr_setString(_kafExcIndexError_, "مؤشر المترابطة خارج النطاق");
		return nullptr;
	}
	return ((KafTupleObject*)_op)->item[_i];
}



KafObject* kafTuple_pack(KafSizeT _n, ...) { // 153
	KafSizeT i_{};
	KafObject* o_{};
	KafObject** items{};
	va_list vArgs{};

	if (_n == 0) {
		return tuple_getEmpty();
	}

	va_start(vArgs, _n);
	KafTupleObject* result = tuple_alloc(_n);
	if (result == nullptr) {
		va_end(vArgs);
		return nullptr;
	}
	items = result->item;
	for (i_ = 0; i_ < _n; i_++) {
		o_ = va_arg(vArgs, KafObject*);
		items[i_] = KAF_NEWREF(o_);
	}
	va_end(vArgs);
	KAFOBJECT_GC_TRACK(result);
	return (KafObject*)result;
}




static void tuple_dealloc(KafObject** _self) { // 184
	KafTupleObject* op = KAFTUPLE_CAST(_self);
	if (KAF_SIZE(op) == 0) {
		if (op == &KAF_SINGLETON(tupleEmpty)) {
			return;
		}
	}

	kafObject_gcUnTrack(op);
	KAF_TRASHCAN_BEGIN(op, tuple_dealloc)

		KafSizeT i = KAF_SIZE(op);
	while (--i >= 0) {
		KAF_XDECREF(op->item[i]);
	}
	if (!maybe_freeListPush(op)) {
		KAF_TYPE(op)->free((KafObject*)op);
	}

	KAF_TRASHCAN_END
}


static KafObject* tuple_repr(KafObject* _self) { // 216
	KafTupleObject* v = KAFTUPLE_CAST(_self);
	KafSizeT n = KAFTUPLE_GET_SIZE(v);
	if (n == 0) {
		return kafUStr_fromString("()");
	}

	/* While not mutable, it is still possible to end up with a cycle in a
	   tuple through an object that stores itself within a tuple (and thus
	   infinitely asks for the repr of itself). This should only be
	   possible within a type. */
	int res = kaf_reprEnter((KafObject*)v);
	if (res != 0) {
		return res > 0 ? kafUStr_fromString("(...)") : nullptr;
	}

	KafSizeT prealloc{};
	if (n > 1) {
		// "(" + "1" + ", 2" * (len - 1) + ")"
		prealloc = 1 + 1 + (2 + 1) * (n - 1) + 1;
	}
	else {
		// "(1,)"
		prealloc = 4;
	}
	KafUStrWriter* writer = kafUStrWriter_create(prealloc);
	if (writer == nullptr) {
		goto error;
	}

	if (kafUStrWriter_writeChar(writer, '(') < 0) {
		goto error;
	}

	/* Do repr() on each element. */
	for (KafSizeT i = 0; i < n; ++i) {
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

	if (n == 1) {
		if (kafUStrWriter_writeChar(writer, ',') < 0) {
			goto error;
		}
	}
	if (kafUStrWriter_writeChar(writer, ')') < 0) {
		goto error;
	}

	kaf_reprLeave((KafObject*)v);
	return kafUStrWriter_finish(writer);

error:
	kafUStrWriter_discard(writer);
	kaf_reprLeave((KafObject*)v);
	return nullptr;
}



// 304
#if SIZEOF_KAF_UHASH_T > 4
#define KAFHASH_XXPRIME_1 ((KafUHashT)11400714785074694791ULL)
#define KAFHASH_XXPRIME_2 ((KafUHashT)14029467366897019727ULL)
#define KAFHASH_XXPRIME_5 ((KafUHashT)2870177450012600261ULL)
#define KAFHASH_XXROTATE(x) ((x << 31) | (x >> 33))  /* Rotate left 31 bits */
#else
#define KAFHASH_XXPRIME_1 ((KafUHashT)2654435761UL)
#define KAFHASH_XXPRIME_2 ((KafUHashT)2246822519UL)
#define KAFHASH_XXPRIME_5 ((KafUHashT)374761393UL)
#define KAFHASH_XXROTATE(x) ((x << 13) | (x >> 19))  /* Rotate left 13 bits */
#endif


static KafHashT tuple_hash(KafObject* _op) { // 318
	KafTupleObject* v = KAFTUPLE_CAST(_op);
	KafSizeT len = KAF_SIZE(v);
	KafObject** item = v->item;

	KafUHashT acc = KAFHASH_XXPRIME_5;
	for (KafSizeT i = 0; i < len; i++) {
		KafUHashT lane = kafObject_hash(item[i]);
		if (lane == (KafUHashT)-1) {
			return -1;
		}
		acc += lane * KAFHASH_XXPRIME_2;
		acc = KAFHASH_XXROTATE(acc);
		acc *= KAFHASH_XXPRIME_1;
	}

	/* Add input length, mangled to keep the historical value of hash(()). */
	acc += len ^ (KAFHASH_XXPRIME_5 ^ 3527539UL);

	if (acc == (KafUHashT)-1) {
		return 1546275796;
	}
	return acc;
}



static KafSizeT tuple_length(KafObject* self) { // 346
	KafTupleObject* a = KAFTUPLE_CAST(self);
	return KAF_SIZE(a);
}


static KafObject* tuple_item(KafObject* _op, KafSizeT _i) { // 364
	KafTupleObject* a = KAFTUPLE_CAST(_op);
	if (_i < 0 or _i >= KAF_SIZE(a)) {
		kafErr_setString(_kafExcIndexError_, "مؤشر المترابطة خارج النطاق");
		return nullptr;
	}
	return KAF_NEWREF(a->item[_i]);
}


KafObject* _kafTuple_fromArray(KafObject* const* _src, KafSizeT _n) { // 371
	if (_n == 0) {
		return tuple_getEmpty();
	}

	KafTupleObject* tuple = tuple_alloc(_n);
	if (tuple == nullptr) {
		return nullptr;
	}
	KafObject** dst = tuple->item;
	for (KafSizeT i_ = 0; i_ < _n; i_++) {
		KafObject* item = _src[i_];
		dst[i_] = KAF_NEWREF(item);
	}
	KAFOBJECT_GC_TRACK(tuple);
	return (KafObject*)tuple;
}



KafObject* _kafTuple_fromStackRefSteal(const KafStackRef* _src, KafSizeT _n) { // 392
	if (_n == 0) {
		return tuple_getEmpty();
	}
	KafTupleObject* tuple = tuple_alloc(_n);
	if (tuple == nullptr) {
		for (KafSizeT i = 0; i < _n; i++) {
			KAFSTACKREF_CLOSE(_src[i]);
		}
		return nullptr;
	}
	KafObject** dst_ = tuple->item;
	for (KafSizeT i = 0; i < _n; i++) {
		dst_[i] = kafStackRef_asKafObjectSteal(_src[i]);
	}
	KAFOBJECT_GC_TRACK(tuple);
	return (KafObject*)tuple;
}


static KafObject* tuple_slice(KafTupleObject* a, KafSizeT ilow,
	KafSizeT ihigh) { // 434
	if (ilow < 0)
		ilow = 0;
	if (ihigh > KAF_SIZE(a))
		ihigh = KAF_SIZE(a);
	if (ihigh < ilow)
		ihigh = ilow;
	if (ilow == 0 and ihigh == KAF_SIZE(a) and KAFTUPLE_CHECKEXACT(a)) {
		return KAF_NEWREF(a);
	}
	return _kafTuple_fromArray(a->item + ilow, ihigh - ilow);
}


KafObject* kafTuple_getSlice(KafObject* _op,
	KafSizeT _i, KafSizeT _j) { // 450
	if (_op == nullptr or !KAFTUPLE_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	return tuple_slice((KafTupleObject*)_op, _i, _j);
}


static KafObject* tuple_concat(KafObject* _aa, KafObject* _bb) { // 462
	KafTupleObject* a = KAFTUPLE_CAST(_aa);
	if (KAF_SIZE(a) == 0 and KAFTUPLE_CHECKEXACT(_bb)) {
		return KAF_NEWREF(_bb);
	}
	if (!KAFTUPLE_CHECK(_bb)) {
		kafErr_format(_kafExcTypeError_,
			"يمكن جمع مترابطة فقط (وليس \"%.200s\") لمترابطة",
			KAF_TYPE(_bb)->name);
		return nullptr;
	}
	KafTupleObject* b = (KafTupleObject*)_bb;

	if (KAF_SIZE(b) == 0 and KAFTUPLE_CHECKEXACT(a)) {
		return KAF_NEWREF(a);
	}
	KafSizeT size = KAF_SIZE(a) + KAF_SIZE(b);
	if (size == 0) {
		return tuple_getEmpty();
	}

	KafTupleObject* np = tuple_alloc(size);
	if (np == nullptr) {
		return nullptr;
	}

	KafObject** src = a->item;
	KafObject** dest = np->item;
	for (KafSizeT i = 0; i < KAF_SIZE(a); i++) {
		KafObject* v = src[i];
		dest[i] = KAF_NEWREF(v);
	}

	src = b->item;
	dest = np->item + KAF_SIZE(a);
	for (KafSizeT i = 0; i < KAF_SIZE(b); i++) {
		KafObject* v = src[i];
		dest[i] = KAF_NEWREF(v);
	}

	KAFOBJECT_GC_TRACK(np);
	return (KafObject*)np;
}



static KafObject* tuple_subTypeNew(KafTypeObject*, KafObject*); // 690


static KafObject* tuple_newImpl(KafTypeObject* _type, KafObject* _iterable) { // 706
	if (_type != &_kafTupleType_)
		return tuple_subTypeNew(_type, _iterable);

	if (_iterable == nullptr) {
		return tuple_getEmpty();
	}
	else {
		return kafSequence_tuple(_iterable);
	}
}

static KafObject* tuple_vectorCall(KafObject* _type, KafObject* const* _args,
	KafUSizeT _nargsf, KafObject* _kwnames) { // 721
	if (!_KAFARG_NOKWNAMES("مترابطة", _kwnames)) {
		return nullptr;
	}

	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (!_KAFARG_CHECKPOSITIONAL("مترابطة", nargs, 0, 1)) {
		return nullptr;
	}

	if (nargs) {
		return tuple_newImpl(KAFTYPE_CAST(_type), _args[0]);
	}
	else {
		return tuple_getEmpty();
	}
}

static KafObject* tuple_subTypeNew(KafTypeObject* _type, KafObject* _iterable) { // 742
	KafObject* tmp{}, * newobj{}, * item{};
	KafSizeT i{}, n{};

	tmp = tuple_newImpl(&_kafTupleType_, _iterable);
	if (tmp == nullptr)
		return nullptr;
	newobj = _type->alloc(_type, n = KAFTUPLE_GET_SIZE(tmp));
	if (newobj == nullptr) {
		KAF_DECREF(tmp);
		return nullptr;
	}
	for (i = 0; i < n; i++) {
		item = KAFTUPLE_GET_ITEM(tmp, i);
		KAFTUPLE_SET_ITEM(newobj, i, KAF_NEWREF(item));
	}
	KAF_DECREF(tmp);

	if (!KAFOBJECT_GC_IS_TRACKED(newobj)) {
		KAFOBJECT_GC_TRACK(newobj);
	}
	return newobj;
}

static KafSequenceMethods tupleAsSequence = { // 777
	tuple_length,
	tuple_concat,
	0,//tuple_repeat,
	tuple_item,
	0,
	0,
	0,
	0,//tuple_contains,
};


static KafObject* tuple___getnewargs__Impl(KafTupleObject* _self) { // 846
	return kaf_buildValue("(N)", tuple_slice(_self, 0, KAF_SIZE(_self)));
}


static KafMethodDef _tupleMethods_[] = { // 853
	TUPLE___GETNEWARGS___METHODDEF
	{nullptr,              nullptr}           /* sentinel */
};


static KafObject* tuple_iter(KafObject* _seq); // 863

KafTypeObject _kafTupleType_ = { // 865
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مترابطة",
	.basicSize = sizeof(KafTupleObject) - sizeof(KafObject*),
	.itemSize = sizeof(KafObject*),
	.dealloc = (Destructor)tuple_dealloc,
	.repr = tuple_repr,
	.asSequence = &tupleAsSequence,
	.hash = tuple_hash,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
		KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_TUPLE_SUBCLASS |
		_KAF_TPFLAGS_MATCH_SELF | KAF_TPFLAGS_SEQUENCE,
	.iter = tuple_iter,
	.methods = _tupleMethods_,
	.new_ = tuple_new,
	.free = kafObject_gcDel,
	.versionTag = _KAF_TYPE_VERSION_TUPLE,
	.vectorCall = tuple_vectorCall,
};


KafIntT _kafTuple_resize(KafObject** _pv, KafSizeT _newSize) { // 922
	KafTupleObject* v_{};
	KafTupleObject* sv_{};
	KafSizeT i_{};
	KafSizeT oldSize{};

	v_ = (KafTupleObject*)*_pv;
	if (v_ == nullptr or !KAF_IS_TYPE(v_, &_kafTupleType_) or
		(KAF_SIZE(v_) != 0 and KAF_REFCNT(v_) != 1)) {
		*_pv = 0;
		KAF_XDECREF(v_);
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	oldSize = KAF_SIZE(v_);
	if (oldSize == _newSize) {
		return 0;
	}
	if (_newSize == 0) {
		KAF_DECREF(v_);
		*_pv = tuple_getEmpty();
		return 0;
	}
	if (oldSize == 0) {
		KAF_DECREF(v_);
		*_pv = kafTuple_new(_newSize);
		return *_pv == nullptr ? -1 : 0;
	}

	if (KAFOBJECT_GC_IS_TRACKED(v_)) {
		KAFOBJECT_GC_UNTRACK(v_);
	}
	for (i_ = _newSize; i_ < oldSize; i_++) {
		KAF_CLEAR(v_->item[i_]);
	}
	_KAFREFTRACERTRACK((KafObject*)v_, KafRefTracerEvent_::Kaf_RefTracer_Destroy);

	sv_ = KAFOBJECT_GC_RESIZE(KafTupleObject, v_, _newSize);
	if (sv_ == nullptr) {
		*_pv = nullptr;
		kafObject_gcDel(v_);
		return -1;
	}
	_kaf_newReferenceNoTotal((KafObject*)sv_);
	if (_newSize > oldSize)
		memset(&sv_->item[oldSize], 0,
			sizeof(*sv_->item) * (_newSize - oldSize));
	*_pv = (KafObject*)sv_;
	KAFOBJECT_GC_TRACK(sv_);
	return 0;
}





/* -------------------------------  Tuple Iterator ------------------------------- */

static void tupleIter_dealloc(KafTupleIterObject* _it) { // 986
	KAFOBJECT_GC_UNTRACK(_it);
	KAF_XDECREF(_it->seq);
	kafObject_gcDel(_it);
}

static KafObject* tupleIter_next(KafObject* _obj) { // 1001
	KafTupleIterObject* it = (KafTupleIterObject*)_obj;
	KafTupleObject* seq{};
	KafObject* item{};

	seq = it->seq;
	if (seq == nullptr)
		return nullptr;

	if (it->index < KAFTUPLE_GET_SIZE(seq)) {
		item = KAFTUPLE_GET_ITEM(seq, it->index);
		++it->index;
		return KAF_NEWREF(item);
	}

	it->seq = nullptr;
	KAF_DECREF(seq);
	return nullptr;
}

KafTypeObject _kafTupleIterType_ = { // 1076
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مترابطة_تكرار",
	.basicSize = sizeof(KafTupleIterObject),
	/* methods */
	.dealloc = (Destructor)tupleIter_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = (TraverseProc)tupleIter_traverse,
	.iter = kafObject_selfIter,
	.iterNext = tupleIter_next,
	//.methods = tupleIter_methods,
};



static KafObject* tuple_iter(KafObject* _seq) { // 1109
	KafTupleIterObject* it{};

	if (!KAFTUPLE_CHECK(_seq)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	it = KAFOBJECT_GC_NEW(KafTupleIterObject, &_kafTupleIterType_);
	if (it == nullptr)
		return nullptr;
	it->index = 0;
	it->seq = (KafTupleObject*)KAF_NEWREF(_seq);
	KAFOBJECT_GC_TRACK(it);
	return (KafObject*)it;
}




static inline KafIntT maybe_freeListPush(KafTupleObject* _op) { // 1132
	if (!KAF_IS_TYPE(_op, &_kafTupleType_)) {
		return 0;
	}
	KafSizeT index = KAF_SIZE(_op) - 1;
	if (index < KAFTUPLE_MAXSAVESIZE) {
		return KAF_FREELIST_PUSH(tuples[index], _op, KAFTUPLE_MAXFREELIST);
	}
	return 0;
}
