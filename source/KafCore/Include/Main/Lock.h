#pragma once


#define KAF_UNLOCKED    0
#define KAF_LOCKED      1







class KafMutex { // 29
public:
	uint8_t bits;  // (private)
};


KAFAPI_FUNC(void) kafMutex_lock(KafMutex*); // 34
KAFAPI_FUNC(void) kafMutex_unlock(KafMutex*); // 37

static inline void _kafMutex_lock(KafMutex* m) { // 44
	uint8_t expected = KAF_UNLOCKED;
	if (!kafAtomic_compareExchangeUint8(&m->bits, &expected, KAF_LOCKED)) {
		kafMutex_lock(m);
	}
}
#define KAFMUTEX_LOCK _kafMutex_lock


static inline void _kafMutex_unlock(KafMutex* m) { // 55
	uint8_t expected = KAF_LOCKED;
	if (!kafAtomic_compareExchangeUint8(&m->bits, &expected, KAF_UNLOCKED)) {
		kafMutex_unlock(m);
	}
}
#define KAFMUTEX_UNLOCK _kafMutex_unlock
