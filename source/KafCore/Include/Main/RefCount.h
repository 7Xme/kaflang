#pragma once



#if SIZEOF_VOID_P > 4
#define KAF_IMMORTAL_INITIAL_REFCNT ((KafSizeT)(3UL << 30)) // 42
#else
#define KAF_IMMORTAL_INITIAL_REFCNT ((KafSizeT)(3L << 29)) // 57
#define KAF_IMMORTAL_MINIMUM_REFCNT ((KafSizeT)(1L << 30))
#endif


#define KAF_IMMORTAL_REFCNT_LOCAL UINT32_MAX // 64


#define KAF_REF_SHARED_SHIFT		2 // 65
#define KAFREF_SHARED_FLAG_MASK	0x3 // 66

#define KAF_REF_SHARED_INIT	0x0 // 69
#define KAF_REF_MAYBE_WEAKREF	0x1
#define KAF_REF_QUEUED			0x2
#define KAF_REF_MERGED			0x3 // 79

#define KAF_REF_SHARED(_refcnt, _flags)	\
	(((_refcnt) << KAF_REF_SHARED_SHIFT) + (_flags)) // 75

static inline KafSizeT _kaf_refCnt(KafObject* _ob) { // 80
	uint32_t local = kafAtomic_loadUint32Relaxed(&_ob->refLocal);
	if (local == KAF_IMMORTAL_REFCNT_LOCAL) {
		return KAF_IMMORTAL_INITIAL_REFCNT;
	}
	KafSizeT shared = kafAtomic_loadSizeRelaxed(&_ob->refShared);
	return KAF_STATIC_CAST(KafSizeT, local) +
		KAF_ARITHMETIC_RIGHT_SHIFT(KafSizeT, shared, KAF_REF_SHARED_SHIFT);
}
#define KAF_REFCNT(_ob) _kaf_refCnt(KAFOBJECT_CAST(_ob))

static inline KAF_ALWAYS_INLINE KafIntT kaf_isImmortal(KafObject* op) { // 98
	return (kafAtomic_loadUint32Relaxed(&op->refLocal) ==
		KAF_IMMORTAL_REFCNT_LOCAL);
}
#define KAF_ISIMMORTAL(_op) kaf_isImmortal(KAFOBJECT_CAST(_op))


static inline void kafSet_refCount(KafObject* ob, KafSizeT refcnt) { // 115
	if (KAF_ISIMMORTAL(ob)) {
		return;
	}

	if (kaf_isOwnedByCurrentThread(ob)) {
		if ((size_t)refcnt > (size_t)UINT32_MAX) {
			// On overflow, make the object immortal
			ob->threadID = KAF_UNOWNED_TID;
			ob->refLocal = KAF_IMMORTAL_REFCNT_LOCAL;
			ob->refShared = 0;
		}
		else {
			ob->refLocal = KAF_STATIC_CAST(uint32_t, refcnt);
			ob->refShared &= KAFREF_SHARED_FLAG_MASK;
		}
	}
	else {
		ob->threadID = KAF_UNOWNED_TID;
		ob->refLocal = 0;
		ob->refShared = KAF_REF_SHARED(refcnt, KAF_REF_MERGED);
	}
}
#define KAF_SET_REFCNT(_ob, _refcnt) kafSet_refCount(KAFOBJECT_CAST(_ob), (_refcnt))

KAFAPI_FUNC(void) kaf_dealloc(KafObject*); // 196

static inline KAF_ALWAYS_INLINE void kaf_incRef(KafObject* op) { // 211
	uint32_t local = kafAtomic_loadUint32Relaxed(&op->refLocal);
	uint32_t newLocal = local + 1;
	if (newLocal == 0) {
		// do nothing
		return;
	}
	if (kaf_isOwnedByCurrentThread(op)) {
		kafAtomic_storeUint32Relaxed(&op->refLocal, newLocal);
	}
	else {
		kafAtomic_addSize(&op->refShared, (1 << KAF_REF_SHARED_SHIFT));
	}

}
#define KAF_INCREF(_op) kaf_incRef(KAFOBJECT_CAST(_op))



KAFAPI_FUNC(void) kaf_decRefShared(KafObject*); // 269
KAFAPI_FUNC(void) kaf_decRefSharedDebug(KafObject*, const char*, KafIntT); // 270

KAFAPI_FUNC(void) kaf_mergeZeroLocalRefcount(KafObject*); // 276


static inline void kaf_decreaseRef(KafObject* _op) { // 319
	uint32_t local = kafAtomic_loadUint32Relaxed(&_op->refLocal);
	if (local == KAF_IMMORTAL_REFCNT_LOCAL) {
		return;
	}

	if (kaf_isOwnedByCurrentThread(_op)) {
		local--;
		kafAtomic_storeUint32Relaxed(&_op->refLocal, local);
		if (local == 0) {
			kaf_mergeZeroLocalRefcount(_op);
		}
	}
	else {
		kaf_decRefShared(_op);
	}
}
#define KAF_DECREF(_op) kaf_decreaseRef(KAFOBJECT_CAST(_op)) // 337

// 432
#define KAF_CLEAR(_op) \
    do { \
        KafObject **tmpOpPtr = KAF_CAST(KafObject**, &(_op)); \
        KafObject *tmpOldOp = (*tmpOpPtr); \
        if (tmpOldOp != nullptr) { \
            KafObject *nullPtr = nullptr; \
            memcpy(tmpOpPtr, &nullPtr, sizeof(KafObject*)); \
            KAF_DECREF(tmpOldOp); \
        } \
    } while (0)



static inline void kaf_xincRef(KafObject* _op) { // 446
	if (_op != nullptr) {
		KAF_INCREF(_op);
	}
}
#define KAF_XINCREF(_op) kaf_xincRef(KAFOBJECT_CAST(_op))


static inline void kaf_xdecRef(KafObject* _op) { // 456
	if (_op != nullptr) {
		KAF_DECREF(_op);
	}
}
#define KAF_XDECREF(op) kaf_xdecRef(KAFOBJECT_CAST(op))




static inline KafObject* kaf_newRef(KafObject* _obj) { // 473
	KAF_INCREF(_obj);
	return _obj;
}


static inline KafObject* kaf_xnewRef(KafObject* _obj) { // 479
	KAF_XINCREF(_obj);
	return _obj;
}



#define KAF_NEWREF(_obj) kaf_newRef(KAFOBJECT_CAST(_obj)) // 489
#define KAF_XNEWREF(_obj) kaf_xnewRef(KAFOBJECT_CAST(_obj)) // 490


