#pragma once

#include <intrin.h>


static inline int64_t kafAtomic_loadInt64Relaxed(const int64_t*);
static inline KafIntT kafAtomic_compareExchangeInt64(int64_t*, int64_t*, int64_t);
static inline uint64_t kafAtomic_loadUint64Relaxed(const uint64_t*);

static inline int16_t kafAtomic_addInt16(int16_t* _obj, int16_t _value) { // 31
	return (int16_t)_InterlockedExchangeAdd16((volatile short*)_obj, (short)_value);
}


static inline int32_t kafAtomic_addInt32(int32_t* _obj, int32_t _value) { // 38
	return (int32_t)_InterlockedExchangeAdd((volatile long*)_obj, (long)_value);
}

static inline int64_t kafAtomic_addInt64(int64_t* _obj, int64_t _value) { // 45
#if defined(_M_X64) or defined(_M_ARM64)
	return (int64_t)_InterlockedExchangeAdd64((volatile __int64*)_obj, (__int64)_value);
#else
	int64_t old_value = kafAtomic_loadInt64Relaxed(_obj);
	for (;;) {
		int64_t new_value = old_value + _value;
		if (kafAtomic_compareExchangeInt64(_obj, &old_value, new_value)) {
			return old_value;
		}
	}
#endif
}

static inline uint16_t kafAtomic_addUint16(uint16_t* _obj, uint16_t _value) { // 69
	return (uint16_t)kafAtomic_addInt16((int16_t*)_obj, (int16_t)_value);
}

static inline KafIntT kafAtomic_addInt(KafIntT* _obj, KafIntT _value) { // 81
	return (KafIntT)kafAtomic_addInt32((int32_t*)_obj, (int32_t)_value);
}

static inline uint64_t kafAtomic_addUint64(uint64_t* _obj, uint64_t _value) { // 96
	return (uint64_t)kafAtomic_addInt64((int64_t*)_obj, (int64_t)_value);
}

static inline intptr_t kafAtomic_addIntptr(intptr_t* _obj, intptr_t _value) { // 101
#if SIZEOF_VOID_P == 8
	return (intptr_t)kafAtomic_addInt64((int64_t*)_obj, (int64_t)_value);
#else
	return (intptr_t)kafAtomic_addInt32((int32_t*)_obj, (int32_t)_value);
#endif
}

static inline uintptr_t kafAtomic_addUintptr(uintptr_t* _obj, uintptr_t _value) { // 113
	return (uintptr_t)kafAtomic_addIntptr((intptr_t*)_obj, (intptr_t)_value);
}

static inline KafSizeT kafAtomic_addSize(KafSizeT* _obj, KafSizeT _value) { // 120
	return (KafSizeT)kafAtomic_addIntptr((intptr_t*)_obj, (intptr_t)_value);
}




static inline KafIntT kafAtomic_compareExchangeInt8(int8_t* _obj,
	int8_t* _expected, int8_t _value) { // 130
	int8_t initial = (int8_t)_InterlockedCompareExchange8( (volatile char*)_obj, (char)_value, (char)*_expected);
	if (initial == *_expected) {
		return 1;
	}
	*_expected = initial;
	return 0;
}

static inline KafIntT kafAtomic_compareExchangeInt32(int32_t* _obj,
	int32_t* _expected, int32_t _value) { // 160
	int32_t initial = (int32_t)_InterlockedCompareExchange(
		(volatile long*)_obj, (long)_value, (long)*_expected);
	if (initial == *_expected) {
		return 1;
	}
	*_expected = initial;
	return 0;
}

static inline KafIntT kafAtomic_compareExchangeInt64(int64_t* _obj,
	int64_t* _expected, int64_t _value) { // 175
	int64_t initial = (int64_t)_InterlockedCompareExchange64(
		(volatile __int64*)_obj,
		(__int64)_value,
		(__int64)*_expected);
	if (initial == *_expected) {
		return 1;
	}
	*_expected = initial;
	return 0;
}

static inline KafIntT kafAtomic_compareExchangePtr(void* _obj,
	void* _expected, void* _value) { // 190
	void* initial = _InterlockedCompareExchangePointer((void**)_obj, _value, *(void**)_expected);
	if (initial == *(void**)_expected) {
		return 1;
	}
	*(void**)_expected = initial;
	return 0;
}


static inline KafIntT kafAtomic_compareExchangeUint8(uint8_t* _obj,
	uint8_t* _expected, uint8_t _value) { // 205
	return kafAtomic_compareExchangeInt8((int8_t*)_obj, (int8_t*)_expected, (int8_t)_value);
}


static inline KafIntT kafAtomic_compareExchangeInt(KafIntT* _obj,
	KafIntT* _expected, KafIntT _value) { // 229
	return kafAtomic_compareExchangeInt32((int32_t*)_obj,
		(int32_t*)_expected, (int32_t)_value);
}


static inline KafIntT kafAtomic_compareExchangeUint64(uint64_t* _obj, uint64_t* _expected, uint64_t _value) {  // 247
	return kafAtomic_compareExchangeInt64((int64_t*)_obj,
		(int64_t*)_expected, (int64_t)_value);
}

static inline KafIntT kafAtomic_compareExchangeUintptr(uintptr_t* _obj, uintptr_t* _expected, uintptr_t _value) { // 264
	return kafAtomic_compareExchangePtr((void**)_obj,
		(void**)_expected, (void*)_value);
}


static inline KafIntT kafAtomic_compareExchangeSize(KafSizeT* _obj,
	KafSizeT* _expected, KafSizeT _value) { // 273
	return kafAtomic_compareExchangePtr((void**)_obj,
		(void**)_expected,
		(void*)_value);
}

static inline int8_t kafAtomic_exchangeInt8(int8_t* _obj, int8_t _value) { // 285
	return (int8_t)_InterlockedExchange8((volatile char*)_obj, (char)_value);
}

static inline int32_t kafAtomic_exchangeInt32(int32_t* _obj, int32_t _value) { // 299
	return (int32_t)_InterlockedExchange((volatile long*)_obj, (long)_value);
}

static inline int64_t kafAtomic_exchangeInt64(int64_t* _obj, int64_t _value) { // 306
#if defined(_M_X64) or defined(_M_ARM64)
	return (int64_t)_InterlockedExchange64((volatile __int64*)_obj, (__int64)_value);
#else
	int64_t oldValue = kafAtomic_loadInt64Relaxed(_obj);
	for (;;) {
		if (kafAtomic_compareExchangeInt64(_obj, &oldValue, _value)) {
			return oldValue;
		}
	}
#endif
}

static inline void* kafAtomic_exchangePtr(void* _obj, void* _value) { // 322
	return (void*)_InterlockedExchangePointer((void* volatile*)_obj, (void*)_value);
}

static inline uint8_t kafAtomic_exchangeUint8(uint8_t* _obj, uint8_t _value) { // 329
	return (uint8_t)kafAtomic_exchangeInt8((int8_t*)_obj, (int8_t)_value);
}

static inline KafIntT kafAtomic_exchangeInt(KafIntT* _obj, KafIntT _value) { // 350
	return (KafIntT)kafAtomic_exchangeInt32((int32_t*)_obj, (int32_t)_value);
}

static inline uint64_t kafAtomic_exchangeUint64(uint64_t* _obj, uint64_t _value) { // 366
	return (uint64_t)kafAtomic_exchangeInt64((int64_t*)_obj, (int64_t)_value);
}

static inline uintptr_t kafAtomic_exchangeUintptr(uintptr_t* _obj, uintptr_t _value) { // 381
	return (uintptr_t)kafAtomic_exchangePtr((void**)_obj, (void*)_value);
}

static inline KafSizeT kafAtomic_exchangeSize(KafSizeT* _obj, KafSizeT _value) { // 390
	return (KafSizeT)kafAtomic_exchangePtr((void**)_obj, (void*)_value);
}




static inline uint32_t kafAtomic_andUint32(uint32_t* _obj, uint32_t _value) { // 414
	return (uint32_t)_InterlockedAnd((volatile long*)_obj, (long)_value);
}

static inline uint64_t kafAtomic_andUint64(uint64_t* _obj, uint64_t _value) { // 421
#if defined(_M_X64) or defined(_M_ARM64)
	return (uint64_t)_InterlockedAnd64((volatile __int64*)_obj, (__int64)_value);
#else
	uint64_t old_value = kafAtomic_loadUint64Relaxed(_obj);
	for (;;) {
		uint64_t new_value = old_value & _value;
		if (kafAtomic_compareExchangeUint64(_obj, &old_value, new_value)) {
			return old_value;
		}
	}
#endif
}

static inline uintptr_t kafAtomic_andUintptr(uintptr_t* _obj, uintptr_t _value) { // 438
#if SIZEOF_VOID_P == 8
	return (uintptr_t)kafAtomic_andUint64((uint64_t*)_obj, (uint64_t)_value);
#else
	return (uintptr_t)kafAtomic_andUint32((uint32_t*)_obj, (uint32_t)_value);
#endif
}




static inline uint32_t kafAtomic_orUint32(uint32_t* _obj, uint32_t _value) { // 469
	return (uint32_t)_InterlockedOr((volatile long*)_obj, (long)_value);
}

static inline uint64_t kafAtomic_orUint64(uint64_t* _obj, uint64_t _value) { // 476
#if defined(_M_X64) or defined(_M_ARM64)
	return (uint64_t)_InterlockedOr64((volatile __int64*)_obj, (__int64)_value);
#else
	uint64_t oldValue = kafAtomic_loadUint64Relaxed(_obj);
	for (;;) {
		uint64_t new_value = oldValue | _value;
		if (kafAtomic_compareExchangeUint64(_obj, &oldValue, new_value)) {
			return oldValue;
		}
	}
#endif
}

static inline uintptr_t kafAtomic_orUintptr(uintptr_t* _obj, uintptr_t _value) { // 494
#if SIZEOF_VOID_P == 8
	return (uintptr_t)kafAtomic_orUint64((uint64_t*)_obj, (uint64_t)_value);
#else
	return (uintptr_t)kafAtomic_orUint32((uint32_t*)_obj, (uint32_t)_value);
#endif
}




static inline uint8_t kafAtomic_loadUint8(const uint8_t* _obj) { // 511
#if defined(_M_X64) or defined(_M_IX86)
	return *(volatile uint8_t*)_obj;
#elif defined(_M_ARM64)
	return (uint8_t)__ldar8((unsigned __int8 volatile*)_obj);
#else
#  error "no implementation of kafAtomic_loadUint8"
#endif
}

static inline uint16_t kafAtomic_loadUint16(const uint16_t* _obj) { // 523
#if defined(_M_X64) or defined(_M_IX86)
	return *(volatile uint16_t*)_obj;
#elif defined(_M_ARM64)
	return (uint16_t)__ldar16((unsigned __int16 volatile*)_obj);
#else
#  error "no implementation of kafAtomic_loadUint16"
#endif
}

static inline uint32_t kafAtomic_loadUint32(const uint32_t* _obj) { // 535
#if defined(_M_X64) or defined(_M_IX86)
	return *(volatile uint32_t*)_obj;
#elif defined(_M_ARM64)
	return (uint32_t)__ldar32((unsigned __int32 volatile*)_obj);
#else
#  error "no implementation of kafAtomic_loadUint32"
#endif
}


static inline uint64_t kafAtomic_loadUint64(const uint64_t* _obj) { // 547
#if defined(_M_X64) or defined(_M_IX86)
	return *(volatile uint64_t*)_obj;
#elif defined(_M_ARM64)
	return (uint64_t)__ldar64((unsigned __int64 volatile*)_obj);
#else
#  error "no implementation of kafAtomic_loadUint64"
#endif
}

static inline KafIntT kafAtomic_loadInt(const KafIntT* _obj) { // 577
	return (KafIntT)kafAtomic_loadUint32((uint32_t*)_obj);
}

static inline void* kafAtomic_loadPtr(const void* _obj) { // 597
#if SIZEOF_VOID_P == 8
	return (void*)kafAtomic_loadUint64((const uint64_t*)_obj);
#else
	return (void*)kafAtomic_loadUint32((const uint32_t*)_obj);
#endif
}

static inline uintptr_t kafAtomic_loadUintptr(const uintptr_t* _obj) { // 614
	return (uintptr_t)kafAtomic_loadPtr((void*)_obj);
}

static inline KafSizeT kafAtomic_loadSize(const KafSizeT* _obj) { // 621
	return (KafSizeT)kafAtomic_loadPtr((void*)_obj);
}





static inline KafIntT kafAtomic_loadIntRelaxed(const KafIntT* _obj) {  // 633
	return *(volatile KafIntT*)_obj;
}

static inline int8_t kafAtomic_loadInt8Relaxed(const int8_t* _obj) { // 638
	return *(volatile int8_t*)_obj;
}

static inline int16_t kafAtomic_loadInt16Relaxed(const int16_t* _obj) { // 644
	return *(volatile int16_t*)_obj;
}

static inline int32_t kafAtomic_loadInt32Relaxed(const int32_t* _obj) { // 649
	return *(volatile int32_t*)_obj;
}

static inline int64_t kafAtomic_loadInt64Relaxed(const int64_t* _obj) { // 655
	return *(volatile int64_t*)_obj;
}

static inline uint8_t kafAtomic_loadUint8Relaxed(const uint8_t* _obj) { // 667
	return *(volatile uint8_t*)_obj;
}

static inline uint16_t kafAtomic_loadUint16Relaxed(const uint16_t* _obj) { // 673
	return *(volatile uint16_t*)_obj;
}

static inline uint32_t kafAtomic_loadUint32Relaxed(const uint32_t* _obj) { // 679
	return *(volatile uint32_t*)_obj;
}


static inline uint64_t kafAtomic_loadUint64Relaxed(const uint64_t* _obj) { // 685
	return *(volatile uint64_t*)_obj;
}

static inline uintptr_t kafAtomic_loadUintptrRelaxed(const uintptr_t* _obj) { // 692
	return *(volatile uintptr_t*)_obj;
}


static inline KafSizeT kafAtomic_loadSizeRelaxed(const KafSizeT* _obj) { // 703
	return *(volatile KafSizeT*)_obj;
}

static inline void* kafAtomic_loadPtrRelaxed(const void* _obj) { // 709
	return *(void* volatile*)_obj;
}




static inline void kafAtomic_storeInt(KafIntT* _obj, KafIntT _value) { // 724
	(void)kafAtomic_exchangeInt(_obj, _value);
}

static inline void kafAtomic_storeUint8(uint8_t* _obj, uint8_t _value) { // 760
	(void)kafAtomic_exchangeUint8(_obj, _value);
}

static inline void kafAtomic_storeUint64(uint64_t* _obj, uint64_t _value) { // 778
	(void)kafAtomic_exchangeUint64(_obj, _value);
}

static inline void kafAtomic_storePtr(void* _obj, void* _value) { // 796
	(void)kafAtomic_exchangePtr(_obj, _value);
}

static inline void kafAtomic_storeSize(KafSizeT* _obj, KafSizeT _value) { // 802
	(void)kafAtomic_exchangeSize(_obj, _value);
}




static inline void kafAtomic_storeIntRelaxed(KafIntT* _obj, KafIntT _value) { // 811
	*(volatile KafIntT*)_obj = _value;
}

static inline void kafAtomic_storeInt8Relaxed(int8_t* _obj, int8_t _value) { // 818
	*(volatile int8_t*)_obj = _value;
}

static inline void kafAtomic_storeInt16Relaxed(int16_t* _obj, int16_t _value) { // 824
	*(volatile int16_t*)_obj = _value;
}

static inline void kafAtomic_storeInt32Relaxed(int32_t* _obj, int32_t _value) { // 830
	*(volatile int32_t*)_obj = _value;
}

static inline void kafAtomic_storeInt64Relaxed(int64_t* _obj, int64_t _value) { // 836
	*(volatile int64_t*)_obj = _value;
}

static inline void kafAtomic_storeUint8Relaxed(uint8_t* _obj, uint8_t _value) { // 847
	*(volatile uint8_t*)_obj = _value;
}

static inline void kafAtomic_storeUint16Relaxed(uint16_t* _obj, uint16_t _value) { // 853
	*(volatile uint16_t *)_obj = _value;
}

static inline void kafAtomic_storeUint32Relaxed(uint32_t* _obj, uint32_t _value) { // 859
	*(volatile uint32_t*)_obj = _value;
}

static inline void kafAtomic_storeUintptrRelaxed(uintptr_t* _obj, uintptr_t _value) { // 871
	*(volatile uintptr_t*)_obj = _value;
}

static inline void kafAtomic_storePtrRelaxed(void* _obj, void* _value) { // 883
	*(void* volatile*)_obj = _value;
}

static inline void kafAtomic_storeSizeRelaxed(KafSizeT* _obj, KafSizeT _value) { // 890
	*(volatile KafSizeT*)_obj = _value;
}


static inline void* kafAtomic_loadPtrAcquire(const void* _obj) { // 905
#if defined(_M_X64) or defined(_M_IX86)
	return *(void* volatile*)_obj;
#elif defined(_M_ARM64)
	return (void*)__ldar64((unsigned __int64 volatile*)_obj);
#else
#  error "no implementation of kafAtomic_loadPtrAcquire"
#endif
}


static inline uintptr_t kafAtomic_loadUintptrAcquire(const uintptr_t* _obj) { // 917
#if defined(_M_X64) or defined(_M_IX86)
	return *(uintptr_t volatile*)_obj;
#elif defined(_M_ARM64)
	return (uintptr_t)__ldar64((unsigned __int64 volatile*)_obj);
#else
#  error "no implementation of kafAtomic_loadUintptrAcquire"
#endif
}


static inline void kafAtomic_storePtrRelease(void* _obj, void* _value) { // 930
#if defined(_M_X64) or defined(_M_IX86)
	* (void* volatile*)_obj = _value;
#elif defined(_M_ARM64)
	__stlr64((unsigned __int64 volatile*)_obj, (uintptr_t)_value);
#else
#  error "no implementation of kafAtomic_storePtrRelease"
#endif
}

static inline void kafAtomic_storeIntRelease(KafIntT* _obj, KafIntT _value) { // 954
#if defined(_M_X64) or defined(_M_IX86)
	* (int volatile*)_obj = _value;
#elif defined(_M_ARM64)
	__stlr32((unsigned __int32 volatile*)_obj, (unsigned __int32)_value);
#else
#  error "no implementation of kafAtomic_storeIntRelease"
#endif
}

static inline void kafAtomic_storeSizeRelease(KafSizeT* _obj, KafSizeT _value) { // 967
#if defined(_M_X64) or defined(_M_IX86)
	* (KafSizeT volatile*)_obj = _value;
#elif defined(_M_ARM64)
	__stlr64((unsigned __int64 volatile*)_obj, (unsigned __int64)_value);
#else
#  error "no implementation of kafAtomic_storeSizeRelease"
#endif
}


static inline KafIntT kafAtomic_loadIntAcquire(const KafIntT* _obj) { // 979
#if defined(_M_X64) or defined(_M_IX86)
	return *(int volatile*)_obj;
#elif defined(_M_ARM64)
	return (int)__ldar32((unsigned __int32 volatile*)_obj);
#else
#  error "no implementation of kafAtomic_loadIntAcquire"
#endif
}



static inline void kafAtomic_storeUint64Release(uint64_t* _obj, uint64_t _value) { // 1005
#if defined(_M_X64) or defined(_M_IX86)
	* (uint64_t volatile*)_obj = _value;
#elif defined(_M_ARM64)
	__stlr64((unsigned __int64 volatile*)_obj, (unsigned __int64)_value);
#else
#  error "no implementation of kafAtomic_storeUint64Release"
#endif
}


static inline uint64_t kafAtomic_loadUint64Acquire(const uint64_t* _obj) { // 1018
#if defined(_M_X64) or defined(_M_IX86)
	return *(uint64_t volatile*)_obj;
#elif defined(_M_ARM64)
	return (uint64_t)__ldar64((unsigned __int64 volatile*)_obj);
#else
#  error "no implementation of kafAtomic_loadUint64Acquire"
#endif
}

static inline uint32_t kafAtomic_loadUint32Acquire(const uint32_t* _obj) { // 1031
#if defined(_M_X64) or defined(_M_IX86)
	return *(uint32_t volatile*)_obj;
#elif defined(_M_ARM64)
	return (uint32_t)__ldar32((uint32_t volatile*)_obj);
#else
#  error "no implementation of kafAtomic_loadUint32Acquire"
#endif
}

static inline KafSizeT kafAtomic_loadSizeAcquire(const KafSizeT* _obj) { // 1043
#if defined(_M_X64) or defined(_M_IX86)
	return *(KafSizeT volatile*)_obj;
#elif defined(_M_ARM64)
	return (KafSizeT)__ldar64((unsigned __int64 volatile*)_obj);
#else
#  error "no implementation of kafAtomic_loadSizeAcquire"
#endif
}


static inline void kafAtomic_fenceSeqCst(void) { // 1058
#if defined(_M_ARM64)
	__dmb(_ARM64_BARRIER_ISH);
#elif defined(_M_X64)
	__faststorefence();
#elif defined(_M_IX86)
	_mm_mfence();
#else
#  error "no implementation of kafAtomic_fenceSeqCst"
#endif
}



static inline void kafAtomic_fenceAcquire() { // 1071
#if defined(_M_ARM64)
	__dmb(_ARM64_BARRIER_ISHLD);
#elif defined(_M_X64) or defined(_M_IX86)
	_ReadBarrier();
#else
#  error "no implementation of kafAtomic_fenceAcquire"
#endif
}
