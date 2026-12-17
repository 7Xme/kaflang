#include "kaf.h"

#include "KafCore_Lock.h"
#include "KafCore_CriticalSection.h"






void kafCriticalSection_beginSlow(KafCriticalSection* _c, KafMutex* _m) { // 11
	KafThread* thread = _kafThread_get();
	_c->mutex = nullptr;
	_c->prev = (uintptr_t)thread->criticalSection;
	thread->criticalSection = (uintptr_t)_c;

	KAFMUTEX_LOCK(_m);
	_c->mutex = _m;
}



void kafCriticalSection2_beginSlow(KafCriticalSection2* _c, KafMutex* _m1,
	KafMutex* _m2, KafIntT _isM1Locked) { // 25
	KafThread* tstate = _kafThread_get();
	_c->base.mutex = nullptr;
	_c->mutex2 = nullptr;
	_c->base.prev = tstate->criticalSection;
	tstate->criticalSection = (uintptr_t)_c | KAF_CRITICAL_SECTION_TWO_MUTEXES;

	if (!_isM1Locked) {
		KAFMUTEX_LOCK(_m1);
	}
	KAFMUTEX_LOCK(_m2);
	_c->base.mutex = _m1;
	_c->mutex2 = _m2;
}




static KafCriticalSection* untag_criticalSection(uintptr_t tag) { // 45
	return (KafCriticalSection*)(tag & ~KAF_CRITICAL_SECTION_MASK);
}







void kafCriticalSection_suspendAll(KafThread* _thread) { // 55
	uintptr_t* tagptr = &_thread->criticalSection;
	while (kafCriticalSection_isActive(*tagptr)) {
		KafCriticalSection* c = untag_criticalSection(*tagptr);

		if (c->mutex) {
			KAFMUTEX_UNLOCK(c->mutex);
			if ((*tagptr & KAF_CRITICAL_SECTION_TWO_MUTEXES)) {
				KafCriticalSection2* c2 = (KafCriticalSection2*)c;
				if (c2->mutex2) {
					KAFMUTEX_UNLOCK(c2->mutex2);
				}
			}
		}

		*tagptr |= KAF_CRITICAL_SECTION_INACTIVE;
		tagptr = &c->prev;
	}
}




void _kafCriticalSection_resume(KafThread* _thread) { // 79
	uintptr_t p_ = _thread->criticalSection;
	KafCriticalSection* c_ = untag_criticalSection(p_);

	KafMutex* m1_ = c_->mutex;
	c_->mutex = nullptr;

	KafMutex* m2_ = nullptr;
	KafCriticalSection2* c2_ = nullptr;
	if ((p_ & KAF_CRITICAL_SECTION_TWO_MUTEXES)) {
		c2_ = (KafCriticalSection2*)c_;
		m2_ = c2_->mutex2;
		c2_->mutex2 = nullptr;
	}

	if (m1_) {
		KAFMUTEX_LOCK(m1_);
	}
	if (m2_) {
		KAFMUTEX_LOCK(m2_);
	}

	c_->mutex = m1_;
	if (m2_) {
		c2_->mutex2 = m2_;
	}

	_thread->criticalSection &= ~KAF_CRITICAL_SECTION_INACTIVE;
}






#undef KAFCRITICALSECTION_BEGIN
void kafCriticalSection_begin(KafCriticalSection* _c, KafObject* _op) { // 114
	_kafCriticalSection_begin(_c, _op);
}

#undef KAFCRITICALSECTION_END
void kafCriticalSection_end(KafCriticalSection* _c) { // 124
	_kafCriticalSection_end(_c);
}
