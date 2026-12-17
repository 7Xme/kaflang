#pragma once


class KafGCHead { // 12
public:
	uintptr_t gcNext{};
	uintptr_t gcPrev{};
};


static inline KafGCHead* kaf_asGC(KafObject* _op) { // 26
	char* gc_ = ((char*)_op) - sizeof(KafGCHead);
	return (KafGCHead*)gc_;
}

static inline KafObject* kaf_fromGC(KafGCHead* _gc) { // 32
	char* op_ = ((char*)_gc) + sizeof(KafGCHead);
	return (KafObject*)op_;
}

// 48
#define KAFGC_BITS_TRACKED        (1) 
#define KAFGC_BITS_FINALIZED      (2)
#define KAFGC_BITS_UNREACHABLE    (4)
#define KAFGC_BITS_FROZEN         (8)
#define KAFGC_BITS_SHARED         (16)
#define KAFGC_BITS_SHARED_INLINE  (32)
#define KAFGC_BITS_DEFERRED       (64) 




static inline void kafObject_setGCBits(KafObject* _op, uint8_t _newBits) { // 59
	uint8_t bits = kafAtomic_loadUint8Relaxed(&_op->gcBits);
	kafAtomic_storeUint8Relaxed(&_op->gcBits, bits | _newBits);
}

static inline KafIntT kafObject_hasGCBits(KafObject* _op, uint8_t _bits) { // 66
	return (kafAtomic_loadUint8Relaxed(&_op->gcBits) & _bits) != 0;
}

static inline void kafObject_clearGCBits(KafObject* op, uint8_t bits_to_clear) { // 72
	uint8_t bits = kafAtomic_loadUint8Relaxed(&op->gcBits);
	kafAtomic_storeUint8Relaxed(&op->gcBits, bits & ~bits_to_clear);
}



static inline KafIntT kafObjectGC_isTracked(KafObject* _op) { // 82
	return kafObject_hasGCBits(_op, KAFGC_BITS_TRACKED);
}
#define KAFOBJECT_GC_IS_TRACKED(_op) kafObjectGC_isTracked(KAF_CAST(KafObject*, _op))

static inline KafIntT _kafObject_gcMayBeTracked(KafObject* _obj) { // 94
	if (!kafObject_isGC(_obj)) {
		return 0;
	}
	if (KAFTUPLE_CHECKEXACT(_obj)) {
		return KAFOBJECT_GC_IS_TRACKED(_obj);
	}
	return 1;
}

static inline KafIntT kafObject_gcIsShared(KafObject* _op) { // 112
	return kafObject_hasGCBits(_op, KAFGC_BITS_SHARED);
}
#define KAFOBJECT_GC_IS_SHARED(_op) kafObject_gcIsShared(KAF_CAST(KafObject*, _op))

static inline void kafObject_gcSetShared(KafObject* _op) { // 117
	kafObject_setGCBits(_op, KAFGC_BITS_SHARED);
}
#define KAFOBJECT_GC_SET_SHARED(_op) kafObject_gcSetShared(KAF_CAST(KafObject*, _op))

static inline KafIntT kafObject_gcIsSharedInline(KafObject* _op) { // 133
	return kafObject_hasGCBits(_op, KAFGC_BITS_SHARED_INLINE);
}
#define KAFOBJECT_GC_IS_SHARED_INLINE(_op) \
    kafObject_gcIsSharedInline(KAF_CAST(KafObject*, _op))


#define KAFGC_PREV_SHIFT           2 // 162 
#define KAFGC_PREV_MASK            (((uintptr_t) -1) << KAFGC_PREV_SHIFT) // 163

static inline void kafGCHead_setNext(KafGCHead* _gc, KafGCHead* _next) { // 191
	uintptr_t unext = (uintptr_t)_next;
	_gc->gcNext = (_gc->gcNext & ~KAFGC_PREV_MASK) | unext;
}

static inline void kafGCHead_setPerv(KafGCHead* _gc, KafGCHead* _prev) { // 203
	uintptr_t uprev = (uintptr_t)_prev;
	_gc->gcPrev = ((_gc->gcPrev & ~KAFGC_PREV_MASK) | uprev);
}

static inline int _kafGC_finalized(KafObject* _op) {
	return kafObject_hasGCBits(_op, KAFGC_BITS_FINALIZED);
}
static inline void _kafGC_setFinalized(KafObject* _op) {
	kafObject_setGCBits(_op, KAFGC_BITS_FINALIZED);
}

class GCGeneration { // 280
public:
	KafGCHead head{};
	KafIntT threshold{};
	KafIntT count{};
};

class GCGenerationStats { // 296
public:
	KafSizeT collections{};
	KafSizeT collected{};
	KafSizeT uncollectable{};
};

class GCRuntimeState { // 305
public:
	KafObject* trashDeleteLater{};
	KafIntT trashDeleteNesting{};

	KafIntT enabled{};
	KafIntT debug{};
	GCGeneration young{};
	GCGeneration old[2]{};
	GCGeneration permanentGeneration{};
	GCGenerationStats generationStats[3]{};
	KafIntT collecting{};
	KafObject* garbage{};
	KafObject* callbacks{};

	KafSizeT heapSize{};
	KafSizeT workToDo{};
	KafIntT visitedSpace{};

	KafSizeT longLivedTotal{};

	KafSizeT longLivedPending{};
};

class GCThreadState { // 357
public:
	KafSizeT allocCount{};
};




extern void kafGC_initState(GCRuntimeState*); // 364



extern void kaf_scheduleGC(KafThread*); // 381


//extern void _kafGC_visitObjectsWorldStopped(KafInterpreter*, GCVisitObjectsT, void*);
