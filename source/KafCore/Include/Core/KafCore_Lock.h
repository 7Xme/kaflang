#pragma once





// 17
#define KAF_HAS_PARKED  2
#define KAF_ONCE_INITIALIZED 4

static inline KafIntT kafMutex_lockFast(uint8_t* _lockBits) { // 20
	uint8_t expected = KAF_UNLOCKED;
	return kafAtomic_compareExchangeUint8(_lockBits, &expected, KAF_LOCKED);
}


enum KafLockFlags_ { // 41
	Kaf_Lock_Dont_Detach = 0,
	Kaf_Lock_Detach = 1,
	Kaf_Lock_Handle_Signals = 2,
};




extern KafLockStatus_ kafMutex_lockTimed(KafMutex*, KafTimeT, KafLockFlags_); // 54

static inline void kafMutex_lockFlags(KafMutex* m, KafLockFlags_ flags) { // 58
	uint8_t expected = KAF_UNLOCKED;
	if (!kafAtomic_compareExchangeUint8(&m->bits, &expected, KAF_LOCKED)) {
		kafMutex_lockTimed(m, -1, flags);
	}
}


extern KafIntT kafMutex_tryUnlock(KafMutex*); // 69


class KafEvent { // 73
public:
	uint8_t v_{};
};



KAFAPI_FUNC(KafIntT) kafEvent_waitTimed(KafEvent*, KafTimeT, KafIntT); // 94



class KafRawMutex { // 103
public:
	uintptr_t v{};
};



extern void kafRawMutex_lockSlow(KafRawMutex*); // 108
extern void kafRawMutex_unlockSlow(KafRawMutex*); // 109


static inline void kafRawMutex_unlock(KafRawMutex* m) { // 131
	uintptr_t locked = KAF_LOCKED;
	if (kafAtomic_compareExchangeUintptr(&m->v, &locked, KAF_UNLOCKED)) {
		return;
	}
	kafRawMutex_unlockSlow(m);
}

typedef KafIntT KafOnceFnT(void* _arg); // 133


KAFAPI_FUNC(KafIntT) _kafOnceFlag_callOnceSlow(KafOnceFlag*, KafOnceFnT*, void*); // 137

static inline KafIntT _kafOnceFlag_callOnce(KafOnceFlag* _flag, KafOnceFnT* _fn, void* _arg) { // 145
	if (kafAtomic_loadUint8(&_flag->v) == KAF_ONCE_INITIALIZED) {
		return 0;
	}
	return _kafOnceFlag_callOnceSlow(_flag, _fn, _arg);
}





class KafRWMutex { // 192
public:
	uintptr_t bits{};
};


KAFAPI_FUNC(void) _kafRWMutex_rLock(KafRWMutex*); // 197
KAFAPI_FUNC(void) _kafRWMutex_rUnlock(KafRWMutex*); // 198

KAFAPI_FUNC(void) _kafRWMutex_lock(KafRWMutex*); // 201
KAFAPI_FUNC(void) _kafRWMutex_unlock(KafRWMutex*);


class KafSeqLock { // 213
public:
	uint32_t sequence{};
};




KAFAPI_FUNC(uint32_t) _kafSeqLock_beginRead(KafSeqLock*); // 228


KAFAPI_FUNC(KafIntT) _kafSeqLock_endRead(KafSeqLock*, uint32_t); // 232
