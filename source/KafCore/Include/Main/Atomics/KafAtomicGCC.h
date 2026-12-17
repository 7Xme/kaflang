#pragma once


static inline KafIntT kafAtomic_addInt(KafIntT* _obj, KafIntT _value) { // 13
	return __atomic_fetch_add(_obj, _value, __ATOMIC_SEQ_CST);
}


static inline int16_t kafAtomic_addInt16(int16_t* _obj, int16_t _value) { // 21
	return __atomic_fetch_add(_obj, _value, __ATOMIC_SEQ_CST);
}


static inline int32_t kafAtomic_addInt32(int32_t* _obj, int32_t _value) { // 25
	return __atomic_fetch_add(_obj, _value, __ATOMIC_SEQ_CST);
}


static inline int64_t kafAtomic_addInt64(int64_t* _obj, int64_t _value) { // 29
	return __atomic_fetch_add(_obj, _value, __ATOMIC_SEQ_CST);
}


static inline intptr_t kafAtomic_addIntptr(intptr_t* _obj, intptr_t _value) { // 33
	return __atomic_fetch_add(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline uint16_t kafAtomic_addUint16(uint16_t* _obj, uint16_t _value) { // 45
	return __atomic_fetch_add(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline uint64_t kafAtomic_addUint64(uint64_t* _obj, uint64_t _value) { // 53
	return __atomic_fetch_add(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline uintptr_t kafAtomic_addUintptr(uintptr_t* _obj, uintptr_t _value) { // 57
	return __atomic_fetch_add(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline KafSizeT kafAtomic_addSize(KafSizeT* _obj, KafSizeT _value) { // 61
	return __atomic_fetch_add(_obj, _value, __ATOMIC_SEQ_CST);
}



static inline KafIntT kafAtomic_compareExchangeInt(KafIntT* _obj,
	KafIntT* _expected, KafIntT _desired) { // 68
	return __atomic_compare_exchange_n(_obj, _expected, _desired, 0,
		__ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}

static inline KafIntT kafAtomic_compareExchangeInt8(int8_t* _obj,
	int8_t* _expected, int8_t _desired) { // 73
	return __atomic_compare_exchange_n(_obj, _expected, _desired, 0,
		__ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}

static inline KafIntT kafAtomic_compareExchangeInt32(int32_t* _obj,
	int32_t* _expected, int32_t _desired) { // 83
	return __atomic_compare_exchange_n(_obj, _expected, _desired, 0,
		__ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}


static inline KafIntT kafAtomic_compareExchangeInt64(int64_t* _obj,
	int64_t* _expected, int64_t _desired) { // 88
	return __atomic_compare_exchange_n(_obj, _expected, _desired, 0,
		__ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}


static inline KafIntT kafAtomic_compareExchangeUint8(uint8_t* _obj,
	uint8_t* _expected, uint8_t _desired) { // 103
	return __atomic_compare_exchange_n(_obj, _expected, _desired, 0,
		__ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}

static inline KafIntT kafAtomic_compareExchangeUint64(uint64_t* _obj,
	uint64_t* _expected, uint64_t _desired) { // 118
	return __atomic_compare_exchange_n(_obj, _expected, _desired, 0,
		__ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}

static inline KafIntT kafAtomic_compareExchangeUintptr(uintptr_t* _obj,
	uintptr_t* _expected, uintptr_t _desired) { // 123
	return __atomic_compare_exchange_n(_obj, _expected, _desired, 0,
		__ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}


static inline KafIntT kafAtomic_compareExchangeSize(KafSizeT* _obj,
	KafSizeT* _expected, KafSizeT _desired) { // 128
	return __atomic_compare_exchange_n(_obj, _expected, _desired, 0,
		__ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}



static inline KafIntT kafAtomic_compareExchangePtr(void* _obj,
	void* _expected, void* _desired) { // 133
	return __atomic_compare_exchange_n((void**)_obj, (void**)_expected, _desired, 0,
		__ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}



static inline KafIntT kafAtomic_exchangeInt(KafIntT* _obj, KafIntT _value) { // 141
	return __atomic_exchange_n(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline int8_t kafAtomic_exchangeInt8(int8_t* _obj, int8_t _value) { // 145
	return __atomic_exchange_n(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline int32_t kafAtomic_exchangeInt32(int32_t* _obj, int32_t _value) { // 153
	return __atomic_exchange_n(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline int64_t kafAtomic_exchangeInt64(int64_t* _obj, int64_t _value) { // 157
	return __atomic_exchange_n(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline uint8_t kafAtomic_exchangeUint8(uint8_t* _obj, uint8_t _value) { // 169
	return __atomic_exchange_n(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline uint64_t kafAtomic_exchangeUint64(uint64_t* _obj, uint64_t _value) { // 181
	return __atomic_exchange_n(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline uintptr_t kafAtomic_exchangeUintptr(uintptr_t* _obj, uintptr_t _value) { // 185
	return __atomic_exchange_n(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline KafSizeT kafAtomic_exchangeSize(KafSizeT* _obj, KafSizeT _value) { // 189
	return __atomic_exchange_n(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline void* kafAtomic_exchangePtr(void* _obj, void* _value) { // 193
	return __atomic_exchange_n((void**)_obj, _value, __ATOMIC_SEQ_CST);
}




static inline uint32_t kafAtomic_andUint32(uint32_t* _obj, uint32_t _value) { // 208
	return __atomic_fetch_and(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline uint64_t kafAtomic_andUint64(uint64_t* _obj, uint64_t _value) { // 212
	return __atomic_fetch_and(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline uintptr_t kafAtomic_andUintptr(uintptr_t* _obj, uintptr_t _value) { // 216
	return __atomic_fetch_and(_obj, _value, __ATOMIC_SEQ_CST);
}



static inline uint32_t kafAtomic_orUint32(uint32_t* _obj, uint32_t _value) { // 231
	return __atomic_fetch_or(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline uint64_t kafAtomic_orUint64(uint64_t* _obj, uint64_t _value) { // 235
	return __atomic_fetch_or(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline uintptr_t kafAtomic_orUintptr(uintptr_t* _obj, uintptr_t _value) { // 239
	return __atomic_fetch_or(_obj, _value, __ATOMIC_SEQ_CST);
}


static inline KafIntT kafAtomic_loadInt(const KafIntT* _obj) { // 246
	return __atomic_load_n(_obj, __ATOMIC_SEQ_CST);
}


static inline uint8_t kafAtomic_loadUint8(const uint8_t* _obj) { // 270
	return __atomic_load_n(_obj, __ATOMIC_SEQ_CST);
}

static inline uint16_t kafAtomic_loadUint16(const uint16_t* _obj) { // 274
	return __atomic_load_n(_obj, __ATOMIC_SEQ_CST);
}

static inline uint32_t kafAtomic_loadUint32(const uint32_t* _obj) { // 278
	return __atomic_load_n(_obj, __ATOMIC_SEQ_CST);
}


static inline uint64_t kafAtomic_loadUint64(const uint64_t* _obj) { // 282
	return __atomic_load_n(_obj, __ATOMIC_SEQ_CST);
}

static inline uintptr_t kafAtomic_loadUintptr(const uintptr_t* _obj) { // 286
	return __atomic_load_n(_obj, __ATOMIC_SEQ_CST);
}

static inline KafSizeT kafAtomic_loadSize(const KafSizeT* _obj) { // 294
	return __atomic_load_n(_obj, __ATOMIC_SEQ_CST);
}

static inline void* kafAtomic_loadPtr(const void* _obj) { // 298
	return (void*)__atomic_load_n((void* const*)_obj, __ATOMIC_SEQ_CST);
}





static inline KafIntT kafAtomic_loadIntRelaxed(const KafIntT* _obj) { // 305
	return __atomic_load_n(_obj, __ATOMIC_RELAXED);
}

static inline int8_t kafAtomic_loadInt8Relaxed(const int8_t* _obj) { // 309
	return __atomic_load_n(_obj, __ATOMIC_RELAXED);
}

static inline int16_t kafAtomic_loadInt16Relaxed(const int16_t* _obj) { // 313
	return __atomic_load_n(_obj, __ATOMIC_RELAXED);
}

static inline int32_t kafAtomic_loadInt32Relaxed(const int32_t* _obj) { // 317
	return __atomic_load_n(_obj, __ATOMIC_RELAXED);
}

static inline int64_t kafAtomic_loadInt64Relaxed(const int64_t* _obj) { // 321
	return __atomic_load_n(_obj, __ATOMIC_RELAXED);
}


static inline uint8_t kafAtomic_loadUint8Relaxed(const uint8_t* _obj) { // 329
	return __atomic_load_n(_obj, __ATOMIC_RELAXED);
}

static inline uint16_t kafAtomic_loadUint16Relaxed(const uint16_t* _obj) { // 333
	return __atomic_load_n(_obj, __ATOMIC_RELAXED);
}

static inline uint32_t kafAtomic_loadUint32Relaxed(const uint32_t* _obj) { // 337
	return __atomic_load_n(_obj, __ATOMIC_RELAXED);
}

static inline uint64_t kafAtomic_loadUint64Relaxed(const uint64_t* _obj) { // 341
	return __atomic_load_n(_obj, __ATOMIC_RELAXED);
}

static inline uintptr_t kafAtomic_loadUintptrRelaxed(const uintptr_t* _obj) { // 345
	return __atomic_load_n(_obj, __ATOMIC_RELAXED);
}

static inline KafSizeT kafAtomic_loadSizeRelaxed(const KafSizeT* _obj) { // 353
	return __atomic_load_n(_obj, __ATOMIC_RELAXED);
}

static inline void* kafAtomic_loadPtrRelaxed(const void* _obj) { // 357
	return (void*)__atomic_load_n((void* const*)_obj, __ATOMIC_RELAXED);
}




static inline void kafAtomic_storeInt(KafIntT* _obj, KafIntT _value) { // 368
	__atomic_store_n(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline void kafAtomic_storeUint8(uint8_t* _obj, uint8_t _value) { // 392
	__atomic_store_n(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline void kafAtomic_storeUint64(uint64_t* _obj, uint64_t _value) { // 404
	__atomic_store_n(_obj, _value, __ATOMIC_SEQ_CST);
}

static inline void kafAtomic_storePtr(void* _obj, void* _value) { // 416
	__atomic_store_n((void**)_obj, _value, __ATOMIC_SEQ_CST);
}

static inline void kafAtomic_storeSize(KafSizeT* _obj, KafSizeT _value) { // 420
	__atomic_store_n(_obj, _value, __ATOMIC_SEQ_CST);
}




static inline void kafAtomic_storeIntRelaxed(KafIntT* _obj, KafIntT _value) { // 427
	__atomic_store_n(_obj, _value, __ATOMIC_RELAXED);
}

static inline void kafAtomic_storeInt8Relaxed(int8_t* _obj, int8_t _value) { // 431
	__atomic_store_n(_obj, _value, __ATOMIC_RELAXED);
}

static inline void kafAtomic_storeInt16Relaxed(int16_t* _obj, int16_t _value) { // 435
	__atomic_store_n(_obj, _value, __ATOMIC_RELAXED);
}

static inline void kafAtomic_storeInt32Relaxed(int32_t* _obj, int32_t _value) { // 439
	__atomic_store_n(_obj, _value, __ATOMIC_RELAXED);
}

static inline void kafAtomic_storeInt64Relaxed(int64_t* _obj, int64_t _value) { // 443
	__atomic_store_n(_obj, _value, __ATOMIC_RELAXED);
}

static inline void kafAtomic_storeUint8Relaxed(uint8_t* _obj, uint8_t _value) { // 451
	__atomic_store_n(_obj, _value, __ATOMIC_RELAXED);
}

static inline void kafAtomic_storeUint16Relaxed(uint16_t* _obj, uint16_t _value) { // 455
	__atomic_store_n(_obj, _value, __ATOMIC_RELAXED); }

static inline void kafAtomic_storeUint32Relaxed(uint32_t* _obj, uint32_t _value) { // 459
	__atomic_store_n(_obj, _value, __ATOMIC_RELAXED);
}

static inline void kafAtomic_storeUint64Relaxed(uint64_t* _obj, uint64_t _value) { // 463
	__atomic_store_n(_obj, _value, __ATOMIC_RELAXED);
}

static inline void kafAtomic_storeUintptrRelaxed(uintptr_t* _obj, uintptr_t _value) { // 467
	__atomic_store_n(_obj, _value, __ATOMIC_RELAXED);
}

static inline void kafAtomic_storePtrRelaxed(void* _obj, void* _value) { // 475
	__atomic_store_n((void**)_obj, _value, __ATOMIC_RELAXED);
}

static inline void kafAtomic_storeSizeRelaxed(KafSizeT* _obj, KafSizeT _value) { // 479
	__atomic_store_n(_obj, _value, __ATOMIC_RELAXED);
}




static inline void* kafAtomic_loadPtrAcquire(const void* _obj) { // 491
	return (void*)__atomic_load_n((void* const*)_obj, __ATOMIC_ACQUIRE);
}

static inline uintptr_t kafAtomic_loadUintptrAcquire(const uintptr_t* _obj) { // 495
	return (uintptr_t)__atomic_load_n(_obj, __ATOMIC_ACQUIRE);
}

static inline void kafAtomic_storePtrRelease(void* _obj, void* _value) { // 499
	__atomic_store_n((void**)_obj, _value, __ATOMIC_RELEASE);
}

static inline void kafAtomic_storeIntRelease(KafIntT* _obj, KafIntT _value) { // 507
	__atomic_store_n(_obj, _value, __ATOMIC_RELEASE);
}

static inline void kafAtomic_storeSizeRelease(KafSizeT* _obj, KafSizeT _value) { // 511
	__atomic_store_n(_obj, _value, __ATOMIC_RELEASE);
}

static inline KafIntT kafAtomic_loadIntAcquire(const KafIntT* _obj) { // 515
	return __atomic_load_n(_obj, __ATOMIC_ACQUIRE);
}

static inline void kafAtomic_storeUint64Release(uint64_t* _obj, uint64_t _value) { // 523
	__atomic_store_n(_obj, _value, __ATOMIC_RELEASE);
}

static inline uint64_t kafAtomic_loadUint64Acquire(const uint64_t* _obj) { // 527
	return __atomic_load_n(_obj, __ATOMIC_ACQUIRE);
}

static inline uint32_t kafAtomic_loadUint32Acquire(const uint32_t* _obj) { // 531
	return __atomic_load_n(_obj, __ATOMIC_ACQUIRE);
}

static inline KafSizeT kafAtomic_loadSizeAcquire(const KafSizeT* _obj) { // 535
	return __atomic_load_n(_obj, __ATOMIC_ACQUIRE);
}

static inline void kafAtomic_fenceSeqCst() { // 541
	__atomic_thread_fence(__ATOMIC_SEQ_CST);
}

static inline void kafAtomic_fenceAcquire() { // 545
	__atomic_thread_fence(__ATOMIC_ACQUIRE);
}
