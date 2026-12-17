#pragma once


#include "KafCore_CriticalSection.h"
#include "KafCore_Lock.h"


 // 18
#define WEAKREF_LIST_LOCK(_obj) \
    _kafInterpreter_get()  \
        ->weakrefLocks[((uintptr_t)_obj) % NUM_WEAKREF_LIST_LOCKS]

#define LOCK_WEAKREFS(_obj) \
    kafMutex_lockFlags(&WEAKREF_LIST_LOCK(_obj), KafLockFlags_::Kaf_Lock_Dont_Detach)
#define UNLOCK_WEAKREFS(_obj) KAFMUTEX_UNLOCK(&WEAKREF_LIST_LOCK(_obj))



static inline KafObject* _kafWeakRef_getRef(KafObject* ref_obj) { // 58
	KafWeakReference* ref = KAF_CAST(KafWeakReference*, ref_obj);

	KafObject* obj = (KafObject*)kafAtomic_loadPtr(&ref->object);
	if (obj == KAF_NONE) {
		// clear_weakref() was called
		return nullptr;
	}

	LOCK_WEAKREFS(obj);
	if (ref->object == KAF_NONE) {
		// clear_weakref() was called
		UNLOCK_WEAKREFS(obj);
		return nullptr;
	}
	if (kaf_tryIncRef(obj)) {
		UNLOCK_WEAKREFS(obj);
		return obj;
	}
	UNLOCK_WEAKREFS(obj);
	return nullptr;
}



extern KafSizeT _kafWeakref_getWeakrefCount(KafObject*); // 108
