#pragma once



#include "KafCore_GC.h"




extern void kafObject_setDeferredRefcount(KafObject*);

static inline KafIntT _kafObject_hasDeferredRefCount(KafObject* _op) { // 20
	return kafObject_hasGCBits(_op, KAFGC_BITS_DEFERRED);
}
