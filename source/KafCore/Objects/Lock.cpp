#include "kaf.h"

#include "KafCore_Lock.h"
#include "KafCore_ParkingLot.h"
#include "KafCore_Time.h"
#include "KafCore_Semaphore.h"



static const KafTimeT _timeToBeFairNS_ = 1000 * 1000; // 20


static const KafIntT _maxSpinCount_ = 40; // 26


class MutexEntry { // 31
public:
	KafTimeT timeToBeFair{};
	KafIntT handedOff{};
};


static void kaf_yield(void) { // 40
#ifdef _WINDOWS
	SwitchToThread();
#elif defined(HAVE_SCHED_H)
	sched_yield();
#endif
}


KafLockStatus_ kafMutex_lockTimed(KafMutex* _m,
	KafTimeT _timeout, KafLockFlags_ _flags) { // 50
	uint8_t v = kafAtomic_loadUint8Relaxed(&_m->bits);
	if ((v & KAF_LOCKED) == 0) {
		if (kafAtomic_compareExchangeUint8(&_m->bits, &v, v | KAF_LOCKED)) {
			return KafLockStatus_::Kaf_Lock_Acquired;
		}
	}
	else if (_timeout == 0) {
		return KafLockStatus_::Kaf_Lock_Failure;
	}

	KafTimeT now{};
	(void)kafTime_monotonicRaw(&now);
	KafTimeT endtime = 0;
	if (_timeout > 0) {
		endtime = _kafTime_add(now, _timeout);
	}

	MutexEntry entry = {
		.timeToBeFair = now + _timeToBeFairNS_,
		.handedOff = 0,
	};

	KafSizeT spin_count = 0;
	for (;;) {
		if ((v & KAF_LOCKED) == 0) {
			if (kafAtomic_compareExchangeUint8(&_m->bits, &v, v | KAF_LOCKED)) {
				return KafLockStatus_::Kaf_Lock_Acquired;
			}
			continue;
		}

		if (!(v & KAF_HAS_PARKED) and spin_count < _maxSpinCount_) {
			kaf_yield();
			spin_count++;
			continue;
		}

		if (_timeout == 0) {
			return KafLockStatus_::Kaf_Lock_Failure;
		}

		uint8_t newv = v;
		if (!(v & KAF_HAS_PARKED)) {
			newv = v | KAF_HAS_PARKED;
			if (!kafAtomic_compareExchangeUint8(&_m->bits, &v, newv)) {
				continue;
			}
		}

		int ret = _kafParkingLot_park(&_m->bits, &newv, sizeof(newv), _timeout,
			&entry, (_flags & KafLockFlags_::Kaf_Lock_Detach) != 0);

		if (ret == Kaf_Park_Ok) {
			if (entry.handedOff) {
				return KafLockStatus_::Kaf_Lock_Acquired;
			}
		}
		else if (ret == Kaf_Park_Intr
			and (_flags & KafLockFlags_::Kaf_Lock_Handle_Signals)) {
			if (kaf_makePendingCalls() < 0) {
				return Kaf_Lock_Intr;
			}
		}
		else if (ret == Kaf_Park_Timeout) {
			return KafLockStatus_::Kaf_Lock_Failure;
		}

		if (_timeout > 0) {
			_timeout = _kafDeadline_get(endtime);
			if (_timeout <= 0) {
				_timeout = 0;
			}
		}

		v = kafAtomic_loadUint8Relaxed(&_m->bits);
	}
}

static void mutex_unpark(KafMutex* _m, MutexEntry* _entry, KafIntT _hasMoreWaiters) { // 137
	uint8_t v = 0;
	if (_entry) {
		KafTimeT now{};
		(void)kafTime_monotonicRaw(&now);
		int should_be_fair = now > _entry->timeToBeFair;

		_entry->handedOff = should_be_fair;
		if (should_be_fair) {
			v |= KAF_LOCKED;
		}
		if (_hasMoreWaiters) {
			v |= KAF_HAS_PARKED;
		}
	}
	kafAtomic_storeUint8(&_m->bits, v);
}

KafIntT kafMutex_tryUnlock(KafMutex* _m) { // 158
	uint8_t v = kafAtomic_loadUint8(&_m->bits);
	for (;;) {
		if ((v & KAF_LOCKED) == 0) {
			return -1;
		}
		else if ((v & KAF_HAS_PARKED)) {
			_kafParkingLot_unpark(&_m->bits, (KafUnparkFnT*)mutex_unpark, _m);
			return 0;
		}
		else if (kafAtomic_compareExchangeUint8(&_m->bits, &v, KAF_UNLOCKED)) {
			return 0;
		}
	}
}








class RawMutexEntry { // 181
public:
	RawMutexEntry* next{};
	KafSemaphore sema{};
};

void kafRawMutex_lockSlow(KafRawMutex* m) { // 186
	RawMutexEntry waiter;
	_kafSemaphore_init(&waiter.sema);

	uintptr_t v = kafAtomic_loadUintptr(&m->v);
	for (;;) {
		if ((v & KAF_LOCKED) == 0) {
			if (kafAtomic_compareExchangeUintptr(&m->v, &v, v | KAF_LOCKED)) {
				break;
			}
			continue;
		}

		waiter.next = (RawMutexEntry*)(v & ~1);
		uintptr_t desired = ((uintptr_t)&waiter) | KAF_LOCKED;
		if (!kafAtomic_compareExchangeUintptr(&m->v, &v, desired)) {
			continue;
		}

		_kafSemaphore_wait(&waiter.sema, -1, /*detach=*/0);
	}

	_kafSemaphore_destroy(&waiter.sema);
}




void kafRawMutex_unlockSlow(KafRawMutex* _m) { // 217
	uintptr_t v = kafAtomic_loadUintptr(&_m->v);
	for (;;) {
		if ((v & KAF_LOCKED) == 0) {
			//kaf_fatalError("unlocking mutex that is not locked");
			return; // temp
		}

		RawMutexEntry* waiter = (RawMutexEntry*)(v & ~1);
		if (waiter) {
			uintptr_t next_waiter = (uintptr_t)waiter->next;
			if (kafAtomic_compareExchangeUintptr(&_m->v, &v, next_waiter)) {
				_kafSemaphore_wakeup(&waiter->sema);
				return;
			}
		}
		else {
			if (kafAtomic_compareExchangeUintptr(&_m->v, &v, KAF_UNLOCKED)) {
				return;
			}
		}
	}
}



KafIntT kafEvent_waitTimed(KafEvent* _evt, KafTimeT _timeoutNS, KafIntT _detach) { // 274
	for (;;) {
		uint8_t v = kafAtomic_loadUint8(&_evt->v_);
		if (v == KAF_LOCKED) {
			// event already set
			return 1;
		}
		if (v == KAF_UNLOCKED) {
			if (!kafAtomic_compareExchangeUint8(&_evt->v_, &v, KAF_HAS_PARKED)) {
				continue;
			}
		}

		uint8_t expected = KAF_HAS_PARKED;
		(void)_kafParkingLot_park(&_evt->v_, &expected, sizeof(_evt->v_),
			_timeoutNS, nullptr, _detach);

		return kafAtomic_loadUint8(&_evt->v_) == KAF_LOCKED;
	}
}




static KafIntT unlock_once(KafOnceFlag* _o, KafIntT _res) { // 297
	uint8_t newValue{};
	switch (_res) {
	case -1: newValue = KAF_UNLOCKED; break;
	case  0: newValue = KAF_ONCE_INITIALIZED; break;
	default: {
		//kaf_fatalError("invalid result from _kafOnceFlag_callOnce");
		KAF_UNREACHABLE();
		break;
	}
	}

	uint8_t old_value = kafAtomic_exchangeUint8(&_o->v, newValue);
	if ((old_value & KAF_HAS_PARKED) != 0) {
		_kafParkingLot_unparkAll(&_o->v);
	}
	return _res;
}



KafIntT _kafOnceFlag_callOnceSlow(KafOnceFlag* _flag, KafOnceFnT* _fn, void* _arg) { // 321
	uint8_t v = kafAtomic_loadUint8(&_flag->v);
	for (;;) {
		if (v == KAF_UNLOCKED) {
			if (!kafAtomic_compareExchangeUint8(&_flag->v, &v, KAF_LOCKED)) {
				continue;
			}
			KafIntT res = _fn(_arg);
			return unlock_once(_flag, res);
		}

		if (v == KAF_ONCE_INITIALIZED) {
			return 0;
		}

		// The once flag is initializing (locked).
		if (!(v & KAF_HAS_PARKED)) {
			// We are the first waiter. Set the _Py_HAS_PARKED flag.
			uint8_t newValue = v | KAF_HAS_PARKED;
			if (!kafAtomic_compareExchangeUint8(&_flag->v, &v, newValue)) {
				continue;
			}
			v = newValue;
		}

		// Wait for initialization to finish.
		_kafParkingLot_park(&_flag->v, &v, sizeof(v), -1, nullptr, 1);
		v = kafAtomic_loadUint8(&_flag->v);
	}
}



 // 397
#define KAF_WRITE_LOCKED 1
#define KAFRWMUTEX_READER_SHIFT 2
#define KAF_RWMUTEX_MAX_READERS (UINTPTR_MAX >> KAFRWMUTEX_READER_SHIFT)

static uintptr_t rwMutexSet_parkedAndWait(KafRWMutex* _rwMutex, uintptr_t _bits) { // 401
	if ((_bits & KAF_HAS_PARKED) == 0) {
		uintptr_t newval = _bits | KAF_HAS_PARKED;
		if (!kafAtomic_compareExchangeUintptr(&_rwMutex->bits, &_bits, newval)) {
			return _bits;
		}
		_bits = newval;
	}

	_kafParkingLot_park(&_rwMutex->bits, &_bits, sizeof(_bits), -1, nullptr, 1);
	return kafAtomic_loadUintptrRelaxed(&_rwMutex->bits);
}

static uintptr_t rwMutex_readerCount(uintptr_t _bits) { // 419
	return _bits >> KAFRWMUTEX_READER_SHIFT;
}

void _kafRWMutex_rLock(KafRWMutex* _rwMutex) { // 425
	uintptr_t bits = kafAtomic_loadUintptrRelaxed(&_rwMutex->bits);
	for (;;) {
		if ((bits & KAF_WRITE_LOCKED)) {
			// A writer already holds the lock.
			bits = rwMutexSet_parkedAndWait(_rwMutex, bits);
			continue;
		}
		else if ((bits & KAF_HAS_PARKED)) {
			bits = rwMutexSet_parkedAndWait(_rwMutex, bits);
			continue;
		}
		else {
			// The lock is unlocked or read-locked. Try to grab it.
			uintptr_t newval = bits + (1 << KAFRWMUTEX_READER_SHIFT);
			if (!kafAtomic_compareExchangeUintptr(&_rwMutex->bits,
				&bits, newval)) {
				continue;
			}
			return;
		}
	}
}



void _kafRWMutex_rUnlock(KafRWMutex* _rwMutex) { // 456
	uintptr_t bits = kafAtomic_addUintptr(&_rwMutex->bits, -(1 << KAFRWMUTEX_READER_SHIFT));
	bits -= (1 << KAFRWMUTEX_READER_SHIFT);

	if (rwMutex_readerCount(bits) == 0 and (bits & KAF_HAS_PARKED)) {
		_kafParkingLot_unparkAll(&_rwMutex->bits);
		return;
	}
}


void _kafRWMutex_lock(KafRWMutex* _rwMutex) { // 469
	uintptr_t bits = kafAtomic_loadUintptrRelaxed(&_rwMutex->bits);
	for (;;) {
		if ((bits & ~KAF_HAS_PARKED) == 0) {
			if (!kafAtomic_compareExchangeUintptr(&_rwMutex->bits,
				&bits,
				bits | KAF_WRITE_LOCKED)) {
				continue;
			}
			return;
		}

		// Otherwise, we have to wait.
		bits = rwMutexSet_parkedAndWait(_rwMutex, bits);
	}
}




void _kafRWMutex_unlock(KafRWMutex* _rwMutex) { // 490
	uintptr_t oldBits = kafAtomic_exchangeUintptr(&_rwMutex->bits, 0);

	if ((oldBits & KAF_HAS_PARKED) != 0) {
		_kafParkingLot_unparkAll(&_rwMutex->bits);
	}
}


#define SEQLOCK_IS_UPDATING(_sequence) (_sequence & 0x01) // 503



uint32_t _kafSeqLock_beginRead(KafSeqLock* _seqLock) { // 540
	uint32_t sequence = kafAtomic_loadUint32Acquire(&_seqLock->sequence);
	while (SEQLOCK_IS_UPDATING(sequence)) {
		kaf_yield();
		sequence = kafAtomic_loadUint32Acquire(&_seqLock->sequence);
	}

	return sequence;
}

KafIntT _kafSeqLock_endRead(KafSeqLock* _seqLock, uint32_t _previous) { // 552
	kafAtomic_fenceAcquire();

	if (kafAtomic_loadUint32Relaxed(&_seqLock->sequence) == _previous) {
		return 1;
	}

	kaf_yield();
	return 0;
}


void kafMutex_lock(KafMutex* _m) { // 579
	kafMutex_lockTimed(_m, -1, KafLockFlags_::Kaf_Lock_Detach);
}



void kafMutex_unlock(KafMutex* _m) { // 586
	if (kafMutex_tryUnlock(_m) < 0) {
		//kaf_fatalError("unlocking mutex that is not locked");
		return; // temp
	}
}
