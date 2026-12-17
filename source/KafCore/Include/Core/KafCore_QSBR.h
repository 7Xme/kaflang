#pragma once

#include "KafCore_Lock.h"


// 28
#define QSBR_OFFLINE 0
#define QSBR_INITIAL 1
#define QSBR_INCR    2


#define QSBR_LT(a, b) ((int64_t)((a)-(b)) < 0) // 35
#define QSBR_LEQ(a, b) ((int64_t)((a)-(b)) <= 0) // 36


class QSBRShared; // 38
class KafThreadImpl; // 39


class QSBRThreadState { // 42
public:
	uint64_t seq{};
	QSBRShared* shared{};
	KafThread* thread{};
	KafIntT deferrals{};
	bool allocated{};
	QSBRThreadState* freeListNext{};
};


class QSBRPad { // 61
public:
	QSBRThreadState qsbr{};
	char __padding[64 - sizeof(QSBRThreadState)];
};

class QSBRShared { // 67
public:
	uint64_t wrSeq{};
	uint64_t rdSeq{};
	QSBRPad* array{};
	KafSizeT size{};
	KafMutex mutex{};
	QSBRThreadState* freeList{};
};





static inline uint64_t kafQSBR_sharedCurrent(QSBRShared* shared) { // 83
	return kafAtomic_loadUint64Acquire(&shared->wrSeq);
}

static inline void _kafQSBR_quiescentState(QSBRThreadState* _qsbr) { // 91
	uint64_t seq = kafQSBR_sharedCurrent(_qsbr->shared);
	kafAtomic_storeUint64Release(&_qsbr->seq, seq);
}

static inline bool kafQSBR_goalReached(QSBRThreadState* _qsbr, uint64_t _goal) { // 100
	uint64_t rdSeq = kafAtomic_loadUint64(&_qsbr->shared->rdSeq);
	return QSBR_LEQ(_goal, rdSeq);
}


uint64_t kafQSBR_deferredAdvance(class QSBRThreadState*); // 117

bool kafQSBR_poll(class QSBRThreadState*, uint64_t); // 122

extern void kafQSBR_attach(QSBRThreadState*); // 125
extern void kafQSBR_detach(QSBRThreadState*); // 130

extern KafSizeT kafQSBR_reserve(KafInterpreter*); // 133


extern void kafQSBR_register(KafThreadImpl*, KafInterpreter*, KafSizeT); // 138


extern void _kafQSBR_unregister(KafThread*); // 142
