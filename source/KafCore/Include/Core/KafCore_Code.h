#pragma once

#include "KafCore_StackRef.h"
#include "KafCore_Lock.h"
#include "KafCore_Backoff.h"
#include "KafCore_ThreadState.h"




union KafCodeUnit { // 25
	uint16_t cache{};
	class {
	public:
		uint8_t code{};
		uint8_t arg{};
	} op;
	KafBackoffCounter counter;  // First cache entry of specializable op
};

#define KAFCODE_CODE(_co) KAF_RVALUE((KafCodeUnit *)(_co)->codeAdaptive) // 34
#define KAFCODE_NBYTES(_co) (KAF_SIZE(_co) * (KafSizeT)sizeof(KafCodeUnit)) // 35



class KafCodeState { // 69
public:
	KafMutex mutex{};
	class KafHashTableT* constants{};
};


extern KafStatus kafCode_init(KafInterpreter*); // 75

#define CODE_MAX_WATCHERS 8 // 78



#define CACHE_ENTRIES(cache) (sizeof(cache)/sizeof(KafCodeUnit)) // 89




class KafBinaryOpCache { // 101
public:
	KafBackoffCounter counter{};
};
#define INLINE_CACHE_ENTRIES_BINARY_OP CACHE_ENTRIES(KafBinaryOpCache)


class KafSendCache { // 173
public:
	KafBackoffCounter counter{};
};

#define INLINE_CACHE_ENTRIES_SEND CACHE_ENTRIES(KafSendCache)


class KafContainsOpCache { // 187
public:
	KafBackoffCounter counter{};
};

#define INLINE_CACHE_ENTRIES_CONTAINS_OP CACHE_ENTRIES(KafContainsOpCache)


class KafCallCache { // 153
public:
	KafBackoffCounter counter{};
	uint16_t funcVersion[2]{};
};

#define INLINE_CACHE_ENTRIES_CALL_KW CACHE_ENTRIES(KafCallCache) // 159




// 219
#define CO_FAST_HIDDEN  0x10
#define CO_FAST_LOCAL   0x20
#define CO_FAST_CELL    0x40
#define CO_FAST_FREE    0x80

typedef unsigned char KafLocalsKind; // 224

static inline KafLocalsKind _kafLocals_getKind(KafObject* kinds,
	KafIntT i) { // 226
	char* ptr = KAFBYTES_AS_STRING(kinds);
	return (KafLocalsKind)(ptr[i]);
}



static inline void _kafLocals_setKind(KafObject* kinds,
	KafIntT i, KafLocalsKind kind) { // 235
	char* ptr = KAFBYTES_AS_STRING(kinds);
	ptr[i] = (char)kind;
}


class KafCodeConstructor { // 245
public:
	/* metadata */
	KafObject* filename{};
	KafObject* name{};
	KafObject* qualname{};
	KafIntT flags{};

	/* the code */
	KafObject* code{};
	KafIntT firstLineno{};
	KafObject* lineTable{};

	/* used by the code */
	KafObject* consts{};
	KafObject* names{};

	/* mapping frame offsets to information */
	KafObject* localsPlusNames{};  // Tuple of strings
	KafObject* localsPlusKinds{};  // Bytes object, one byte per variable

	/* args (within varnames) */
	KafIntT argCount{};
	KafIntT posOnlyArgCount{};
	KafIntT kwOnlyArgCount{};

	/* needed to create the frame */
	KafIntT stackSize{};

	/* used by the eval loop */
	KafObject* exceptionTable{};
};



extern KafIntT _kafCode_validate(KafCodeConstructor*); // 287
extern KafCodeObject* kafCode_new(KafCodeConstructor*); // 288


extern KafObject* _kafCode_getCode(KafCodeObject*); // 297


extern KafIntT _kafCode_initAddressRange(KafCodeObject*, KafCodeAddressRange*); // 300


extern KafIntT _kafLineTable_nextAddressRange(KafCodeAddressRange*); // 310
extern KafIntT _kafLineTable_previousAddressRange(KafCodeAddressRange*); // 311


#define ENABLE_SPECIALIZATION_FT 1 // 324


extern void _kafSpecialize_binaryOp(KafStackRef, KafStackRef,
	KafCodeUnit*, KafIntT, KafStackRef*); // 348

extern void _kafSpecialize_containsOp(KafStackRef, KafCodeUnit*); // 357



static inline uint16_t read_u16(uint16_t* _p) { // 439
	return *_p;
}


static inline unsigned char* parse_varint(unsigned char* _p, KafIntT* _result) { // 471
	KafIntT val = _p[0] & 63;
	while (_p[0] & 64) {
		_p++;
		val = (val << 6) | (_p[0] & 63);
	}
	*_result = val;
	return _p + 1;
}


static inline KafIntT write_varint(uint8_t* _ptr, KafUIntT _val) { // 482
	KafIntT written = 1;
	while (_val >= 64) {
		*_ptr++ = 64 | (_val & 63);
		_val >>= 6;
		written++;
	}
	*_ptr = (uint8_t)_val;
	return written;
}

static inline KafIntT write_signedVarint(uint8_t* _ptr, KafIntT _val) { // 496
	KafUIntT uVal{};
	if (_val < 0) {
		uVal = ((0 - (KafUIntT)_val) << 1) | 1;
	}
	else {
		uVal = (KafUIntT)_val << 1;
	}
	return write_varint(_ptr, uVal);
}


static inline KafIntT write_locationEntryStart(uint8_t* _ptr,
	KafIntT _code, KafIntT _length) { // 510
	*_ptr = 128 | (uint8_t)(_code << 3) | (uint8_t)(_length - 1);
	return 1;
}




// 540
#define ADAPTIVE_WARMUP_VALUE 1
#define ADAPTIVE_WARMUP_BACKOFF 1


// 549
#define ADAPTIVE_COOLDOWN_VALUE 52
#define ADAPTIVE_COOLDOWN_BACKOFF 0


static inline KafBackoffCounter adaptive_counterBits(uint16_t value,
	uint16_t backoff) { // 557
	return make_backoffCounter(value, backoff);
}

static inline KafBackoffCounter adaptive_counterWarmup(void) {
	return adaptive_counterBits(ADAPTIVE_WARMUP_VALUE,
		ADAPTIVE_WARMUP_BACKOFF);
}

static inline KafBackoffCounter adaptive_counterCooldown(void) { // 568
	return adaptive_counterBits(ADAPTIVE_COOLDOWN_VALUE,
		ADAPTIVE_COOLDOWN_BACKOFF);
}

static inline KafBackoffCounter adaptive_counterBackoff(KafBackoffCounter _counter) { // 574
	return restart_backoffCounter(_counter);
}


// 584
#define COMPARISON_UNORDERED 1

#define COMPARISON_LESS_THAN 2
#define COMPARISON_GREATER_THAN 4
#define COMPARISON_EQUALS 8

#define COMPARISON_NOT_EQUALS (COMPARISON_UNORDERED | COMPARISON_LESS_THAN | COMPARISON_GREATER_THAN)

extern KafIntT _kaf_instrument(KafCodeObject*, KafInterpreter*);

extern KafCodeUnit _kaf_getBaseCodeUnit(KafCodeObject*, KafIntT);


extern KafIntT _kafInstruction_getLength(KafCodeObject*, KafIntT); // 604


// Return a pointer to the thread-local bytecode for the current thread, if it
// exists.
static inline KafCodeUnit* _kafCode_getTLBCFast(KafThread* _thread,
	KafCodeObject* _co) { // 614
	KafCodeArray* code = (KafCodeArray*)kafAtomic_loadPtrAcquire(&_co->coTlbc);
	int32_t idx = ((KafThreadImpl*)_thread)->tlbcIndex;
	if (idx < code->size and code->entries[idx] != nullptr) {
		return (KafCodeUnit*)code->entries[idx];
	}
	return nullptr;
}

// Return a pointer to the thread-local bytecode for the current thread,
// creating it if necessary.
extern KafCodeUnit* _kafCode_getTLBC(KafCodeObject*);

// Reserve an index for the current thread into thread-local bytecode
// arrays
//
// Returns the reserved index or -1 on error.
extern int32_t _kaf_reserveTLBCIndex(KafInterpreter*);

// Release the current thread's index into thread-local bytecode arrays
extern void _kaf_clearTLBCIndex(KafThreadImpl*);

// Free all TLBC copies not associated with live threads.
//
// Returns 0 on success or -1 on error.
extern KafIntT _kaf_clearUnusedTLBC(KafInterpreter*);
