#pragma once

#include "KafCore_GC.h"
#include "KafCore_Interpreter.h"
#include "KafCore_State.h"
#include "KafCore_UniqueID.h"




#define KAF_REF_DEFERRED (KAF_SIZET_MAX / 8) // 28


#define _KAFREFTRACERTRACK(_obj, _operation) \
    do { \
        RefTracerRuntimeState* tracer = &_kafRuntime_.refTracer; \
        if (tracer->tracerFunc != nullptr) { \
            void *data = tracer->tracerData; \
            tracer->tracerFunc((_obj), (_operation), data); \
        } \
    } while(0)


static inline void _kaf_refcntAdd(KafObject* _op, KafSizeT _n) { // 132 
	if (KAF_ISIMMORTAL(_op)) {
		return;
	}


	if (kaf_isOwnedByCurrentThread(_op)) {
		uint32_t local = _op->refLocal;
		KafSizeT refcnt = (KafSizeT)local + _n;
#  if KAF_SIZET_MAX > UINT32_MAX
		if (refcnt > (KafSizeT)UINT32_MAX) {

			refcnt = KAF_IMMORTAL_REFCNT_LOCAL;
		}
#  endif
		kafAtomic_storeUint32Relaxed(&_op->refLocal, (uint32_t)refcnt);
	}
	else {
		kafAtomic_addSize(&_op->refShared, (_n << KAF_REF_SHARED_SHIFT));
	}
}
#define KAF_REFCNTADD(_op, _n) _kaf_refcntAdd(KAFOBJECT_CAST(_op), _n)


static inline KafIntT _kafObject_isUniquelyReferenced(KafObject* ob) { // 144
	return (kaf_isOwnedByCurrentThread(ob) and
		kafAtomic_loadUint32Relaxed(&ob->refLocal) == 1 and
		kafAtomic_loadSizeRelaxed(&ob->refShared) == 0);
}

KAFAPI_FUNC(void) _kaf_setImmortal(KafObject*); // 162
KAFAPI_FUNC(void) _kaf_setImmortalUntracked(KafObject*); // 163 


static inline void _kaf_setMortal(KafObject* _op, KafSizeT _refCnt) { // 167
	if (_op) {
		_op->threadID = KAF_UNOWNED_TID;
		_op->refLocal = 0;
		_op->refShared = KAF_REF_SHARED(_refCnt, KAF_REF_MERGED);
	}
}

static inline void _kaf_clearImmortal(KafObject* _op) { // 182
	if (_op) {
		_kaf_setMortal(_op, 1);
		KAF_DECREF(_op);
	}
}
#define KAF_CLEARIMMORTAL(_op) \
    do { \
        _kaf_clearImmortal(KAFOBJECT_CAST(_op)); \
        _op = nullptr; \
    } while (0)



static inline void _kaf_decrefSpecialized(KafObject* _op, const Destructor _destruct) { // 237
	KAF_DECREF(_op);
}


KafSizeT kaf_explicitMergeRefcount(KafObject*, KafSizeT); // 263



static inline KafIntT _kafType_hasFeature(KafTypeObject* _type, unsigned long _feature) { // 281
	return ((KAFATOMIC_LOAD_ULONG_RELAXED(&_type->flags) & _feature) != 0);
}




static inline void _kaf_threadIncRefObject(KafObject* _obj, KafSizeT _uniqueID) { // 297
	KafThreadImpl* tstate = (KafThreadImpl*)_kafThread_get();

	if ((KafUSizeT)_uniqueID < (KafUSizeT)tstate->refCounts.size) {
		//_KAF_INCREF_STAT_INC();
		tstate->refCounts.vals[_uniqueID]++;
	}
	else {
		_kafObject_threadIncrefSlow(_obj, _uniqueID);
	}
}

static inline void _kaf_incRefType(KafTypeObject* type) { // 319
	if (!_kafType_hasFeature(type, KAF_TPFLAGS_HEAPTYPE)) {
		//_KAF_INCREF_IMMORTAL_STAT_INC();
		return;
	}

#if defined(__GNUC__) and __GNUC__ >= 11
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Warray-bounds"
#endif
	_kaf_threadIncRefObject((KafObject*)type, ((KafHeapTypeObject*)type)->uniqueID);
#if defined(__GNUC__) and __GNUC__ >= 11
#  pragma GCC diagnostic pop
#endif
}

static inline void _kaf_incRefCode(KafCodeObject* _co)
{
	_kaf_threadIncRefObject((KafObject*)_co, _co->uniqueID);
}


static inline void _kaf_threadDecRefObject(KafObject* _obj, KafSizeT _uniqueID) { // 347
	KafThreadImpl* thread = (KafThreadImpl*)_kafThread_get();
	if ((KafUSizeT)_uniqueID < (KafUSizeT)thread->refCounts.size) {
		thread->refCounts.vals[_uniqueID]--;
	}
	else {
		KAF_DECREF(_obj);
	}
}

static inline void _kaf_decRefType(KafTypeObject* type) { // 369
	if (!_kafType_hasFeature(type, KAF_TPFLAGS_HEAPTYPE)) {
		return;
	}
	KafHeapTypeObject* ht = (KafHeapTypeObject*)type;
	_kaf_threadDecRefObject((KafObject*)type, ht->uniqueID);
}

static inline void _kaf_decRefCode(KafCodeObject* _co) { // 381
	_kaf_threadDecRefObject((KafObject*)_co, _co->uniqueID);
}



static inline void _kafObject_init(KafObject* _op, KafTypeObject* _typeObj) { // 370
	KAF_SET_TYPE(_op, _typeObj);
	_kaf_incRefType(_typeObj);
	_kaf_newReference(_op);
}

static inline void _kafObject_initVar(KafVarObject* _op,
	KafTypeObject* _typeObj, KafSizeT _size) { // 380
	kafObject_init((KafObject*)_op, _typeObj);
	KAF_SET_SIZE(_op, _size);
}



static inline void _kafObject_gcTrack(KafObject* _op) { // 403
	kafObject_setGCBits(_op, KAFGC_BITS_TRACKED);
}

static inline void _kafObject_gcUntrack(KafObject* op) { // 443
	kafObject_clearGCBits(op, KAFGC_BITS_TRACKED);
}

// 471
#define KAFOBJECT_GC_TRACK(_op) \
        _kafObject_gcTrack(KAFOBJECT_CAST(_op))
#define KAFOBJECT_GC_UNTRACK(_op) \
        _kafObject_gcUntrack(KAFOBJECT_CAST(_op))

static inline KafIntT kaf_tryIncrefFast(KafObject* _op) { // 492
	uint32_t local = kafAtomic_loadUint32Relaxed(&_op->refLocal);
	local += 1;
	if (local == 0) {
		// immortal
		return 1;
	}
	if (kaf_isOwnedByCurrentThread(_op)) {
		kafAtomic_storeUint32Relaxed(&_op->refLocal, local);
		return 1;
	}
	return 0;
}

static inline KafIntT kaf_tryIncRefShared(KafObject* _op) { // 511
	KafSizeT shared = kafAtomic_loadSizeRelaxed(&_op->refShared);
	for (;;) {

		if (shared == 0 or shared == KAF_REF_MERGED) {
			return 0;
		}

		if (kafAtomic_compareExchangeSize( &_op->refShared, &shared,
			shared + (1 << KAF_REF_SHARED_SHIFT))) {
			return 1;
		}
	}
}

static inline KafIntT kaf_tryIncRefCompare(KafObject** _src, KafObject* _op) { // 536
	if (kaf_tryIncrefFast(_op)) {
		return 1;
	}
	if (!kaf_tryIncRefShared(_op)) {
		return 0;
	}
	if (_op != kafAtomic_loadPtr(_src)) {
		KAF_DECREF(_op);
		return 0;
	}
	return 1;
}

static inline KafObject* kaf_tryXGetRef(KafObject** _ptr) { // 571
	KafObject* value = (KafObject*)kafAtomic_loadPtr(_ptr);
	if (value == nullptr) {
		return value;
	}
	if (kaf_tryIncRefCompare(_ptr, value)) {
		return value;
	}
	return nullptr;
}

static inline KafObject* _kaf_newRefWithLock(KafObject* _op) { // 586
	if (kaf_tryIncrefFast(_op)) {
		return _op;
	}
	for (;;) {
		KafSizeT shared = kafAtomic_loadSizeRelaxed(&_op->refShared);
		KafSizeT newShared = shared + (1 << KAF_REF_SHARED_SHIFT);
		if ((shared & KAFREF_SHARED_FLAG_MASK) == 0) {
			newShared |= KAF_REF_MAYBE_WEAKREF;
		}
		if (kafAtomic_compareExchangeSize(
			&_op->refShared, &shared, newShared)) {
			return _op;
		}
	}
}


static inline void _kafObject_setMaybeWeakRef(KafObject* _op) { // 621
	if (KAF_ISIMMORTAL(_op)) {
		return;
	}
	for (;;) {
		KafSizeT shared = kafAtomic_loadSizeRelaxed(&_op->refShared);
		if ((shared & KAFREF_SHARED_FLAG_MASK) != 0) {
			return;
		}
		if (kafAtomic_compareExchangeSize(
			&_op->refShared, &shared, shared | KAF_REF_MAYBE_WEAKREF)) {
			return;
		}
	}
}


static inline KafIntT kaf_tryIncRef(KafObject* _op) { // 641
	return kaf_tryIncrefFast(_op) or kaf_tryIncRefShared(_op);
}


static inline KafObject** _kafObject_getWeakRefsListPtr(KafObject* _op) { // 677
	if (KAFTYPE_CHECK(_op) and
		((KafTypeObject*)_op)->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		KafInterpreter* interp = _kafInterpreter_get();
		ManagedStaticTypeState* state = _kafStaticType_getState(
			interp, (KafTypeObject*)_op);
		return _kafStaticType_getWeakRefsListPtr(state);
	}
	KafSizeT offset = KAF_TYPE(_op)->weakListOffset;
	return (KafObject**)((char*)_op + offset);
}


// Fast inlined version of KAFTYPE_IS_GC()
#define _KAFTYPE_IS_GC(_t) _kafType_hasFeature(_t, KAF_TPFLAGS_HAVE_GC) // 735

static inline KafIntT _kafObject_isGC(KafObject* obj) { // 739
	KafTypeObject* type = KAF_TYPE(obj);
	return (_KAFTYPE_IS_GC(type) and (type->isGC == nullptr or type->isGC(obj)));
}


static inline KafHashT kafObject_hashFast(KafObject* _op) { // 784 
	if (KAFUSTR_CHECKEXACT(_op)) {
		KafHashT hash = kafAtomic_loadSizeRelaxed(&KAFASCIIOBJECT_CAST(_op)->hash);
		if (hash != -1) {
			return hash;
		}
	}
	return kafObject_hash(_op);
}


static inline KafUSizeT kafType_preHeaderSize(KafTypeObject* _tp) { // 761 
	return (KafUSizeT)(kafType_hasFeature(_tp, KAF_TPFLAGS_PREHEADER) * 2 * sizeof(KafObject*));
}

void kafObject_gcLink(KafObject*); // 750


static inline KafIntT _kafType_supportsWeakRefs(KafTypeObject* _type) { // 759
	return (_type->weakListOffset != 0);
}


extern KafObject* kafType_allocNoTrack(KafTypeObject*, KafSizeT); // 763
extern KafTypeObject* _kafType_calculateMetaclass(KafTypeObject*, KafObject*); // 766

void kafObject_initInlineValues(KafObject*, KafTypeObject*); // 771
extern KafIntT kafObject_storeInstanceAttribute(KafObject*, KafObject*, KafObject*);
extern bool kafObject_tryGetInstanceAttribute(KafObject* , KafObject* , KafObject** ); // 774 

#define MANAGED_DICT_OFFSET    (((KafSizeT)sizeof(KafObject *))*-1) // 778 
#define MANAGED_WEAKREF_OFFSET (((KafSizeT)sizeof(KafObject *))*-2)

union KafManagedDictPointer{ // 785
	KafDictObject* dict{};
};

static inline KafManagedDictPointer* _kafObject_managedDictPointer(KafObject* obj) { // 790
	return (KafManagedDictPointer*)((char*)obj + MANAGED_DICT_OFFSET);
}

static inline KafDictObject* _kafObject_getManagedDict(KafObject* _obj) { // 797
	KafManagedDictPointer* dorv = _kafObject_managedDictPointer(_obj);
	return (KafDictObject*)kafAtomic_loadPtrAcquire(&dorv->dict);
}


static inline KafDictValues* kafObject_inlineValues(KafObject* _obj) { // 803
	KafTypeObject* tp_ = KAF_TYPE(_obj);
	return (KafDictValues*)((char*)_obj + tp_->basicSize);
}


extern KafObject** _kafObject_computedDictPointer(KafObject*); // 860


KAFAPI_FUNC(KafObject*) _kafObject_lookupSpecial(KafObject*, KafObject*); // 860
KAFAPI_FUNC(KafObject*) _kafObject_lookupSpecialMethod(KafObject*, KafObject*, KafObject**); // 861

KAFAPI_FUNC(KafIntT) _kafObject_getMethod(KafObject*, KafObject*, KafObject**); // 822
extern KafObject* _kafObject_nextNotImplemented(KafObject*); // 823




#define KAFCPPFUNCTION_TRAMPOLINECALL(_meth, _self, _args) \
    (_meth)((_self), (_args)) // 844
#define KAFCPPFUNCTIONWITHKEYWORDS_TRAMPOLINECALL(_meth, _self, _args, _kw) \
    (_meth)((_self), (_args), (_kw)) // 846

KAFAPI_DATA(KafTypeObject) _kafNoneType_; // 894


KAFAPI_DATA(KafIntT) _kafSwappedOp_[]; // 899



extern void _kaf_getConstantInit(void); // 901
