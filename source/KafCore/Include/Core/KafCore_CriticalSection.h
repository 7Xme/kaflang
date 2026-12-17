#pragma once

#include "KafCore_Lock.h"
#include "KafCore_State.h"


// 19
#define KAF_CRITICAL_SECTION_INACTIVE       0x1
#define KAF_CRITICAL_SECTION_TWO_MUTEXES    0x2
#define KAF_CRITICAL_SECTION_MASK           0x3


// 23
#define KAF_BEGIN_CRITICAL_SECTION_MUT(mutex)                           \
    {                                                                   \
        KafCriticalSection critSec{};                                       \
        _kafCriticalSection_beginMutex(&critSec, mutex)

#define KAF_BEGIN_CRITICAL_SECTION2_MUT(m1, m2)                         \
    {                                                                   \
        KafCriticalSection2 critSec2{};                                     \
        _kafCriticalSection2_beginMutex(&critSec2, m1, m2)

// 39
# define KAF_BEGIN_CRITICAL_SECTION_SEQUENCE_FAST(_original)              \
    {                                                                   \
        KafObject *origSeq = KAFOBJECT_CAST(_original);                 \
        const bool shouldLockSC = KAFLIST_CHECKEXACT(origSeq);      \
        KafCriticalSection cs{};                                          \
        if (shouldLockSC) {                                          \
            _kafCriticalSection_begin(&cs, origSeq);                  \
        }
// 48
# define KAF_END_CRITICAL_SECTION_SEQUENCE_FAST()                        \
        if (shouldLockSC) {                                          \
            kafCriticalSection_end(&cs);                                \
        }                                                               \
    }



KAFAPI_FUNC(void) _kafCriticalSection_resume(KafThread*); // 89

KAFAPI_FUNC(void) kafCriticalSection_beginSlow(KafCriticalSection*, KafMutex*); // 92
KAFAPI_FUNC(void) kafCriticalSection2_beginSlow(KafCriticalSection2*, KafMutex*, KafMutex*, KafIntT); // 95
KAFAPI_FUNC(void) kafCriticalSection_suspendAll(KafThread*); // 99



static inline KafIntT kafCriticalSection_isActive(uintptr_t _tag) { // 103
	return _tag != 0 and (_tag & KAF_CRITICAL_SECTION_INACTIVE) == 0;
}


static inline void _kafCriticalSection_beginMutex(KafCriticalSection* _c,
	KafMutex* _m) { // 109
	if (kafMutex_lockFast(&_m->bits)) {
		KafThread* thread = _kafThread_get();
		_c->mutex = _m;
		_c->prev = thread->criticalSection;
		thread->criticalSection = (uintptr_t)_c;
	}
	else {
		kafCriticalSection_beginSlow(_c, _m);
	}
}


static inline void _kafCriticalSection_begin(KafCriticalSection* _c,
	KafObject* _op) { // 123
	_kafCriticalSection_beginMutex(_c, &_op->mutex);
}
#define KAFCRITICALSECTION_BEGIN _kafCriticalSection_begin


static inline void _kafCriticalSection_pop(KafCriticalSection* _c) { // 133
	KafThread* thread = _kafThread_get();
	uintptr_t prev = _c->prev;
	thread->criticalSection = prev;

	if ((prev & KAF_CRITICAL_SECTION_INACTIVE) != 0) {
		_kafCriticalSection_resume(thread);
	}
}


static inline void _kafCriticalSection_end(KafCriticalSection* _c) { // 145
	KAFMUTEX_UNLOCK(_c->mutex);
	_kafCriticalSection_pop(_c);
}
#define KAFCRITICALSECTION_END _kafCriticalSection_end


static inline void _kafCriticalSection2_beginMutex(KafCriticalSection2* _c,
	KafMutex* _m1, KafMutex* _m2) { // 153
	if (_m1 == _m2) {
		_c->mutex2 = nullptr;
		_kafCriticalSection_beginMutex(&_c->base, _m1);
		return;
	}

	if ((uintptr_t)_m2 < (uintptr_t)_m1) {
		KafMutex* tmp = _m1;
		_m1 = _m2;
		_m2 = tmp;
	}

	if (kafMutex_lockFast(&_m1->bits)) {
		if (kafMutex_lockFast(&_m2->bits)) {
			KafThread* tstate = _kafThread_get();
			_c->base.mutex = _m1;
			_c->mutex2 = _m2;
			_c->base.prev = tstate->criticalSection;

			uintptr_t p = (uintptr_t)_c | KAF_CRITICAL_SECTION_TWO_MUTEXES;
			tstate->criticalSection = p;
		}
		else {
			kafCriticalSection2_beginSlow(_c, _m1, _m2, 1);
		}
	}
	else {
		kafCriticalSection2_beginSlow(_c, _m1, _m2, 0);
	}
}















