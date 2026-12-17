#pragma once


class KafExecutorLinkListNode {
public:
	KafExecutorObject* next{};
	KafExecutorObject* previous{};
};

#define KAF_BLOOM_FILTER_WORDS 8

class KafBloomFilter { // 25
public:
	uint32_t bits[KAF_BLOOM_FILTER_WORDS];
};

class KafVMData { // 29
public:
	uint8_t opcode;
	uint8_t oparg;
	uint8_t valid : 1;
	uint8_t linked : 1;
	uint8_t chain_depth : 6;  // Must be big enough for MAX_CHAIN_DEPTH - 1.
	bool warm;
	KafIntT index;           // Index of ENTER_EXECUTOR (if code isn't NULL, below).
	KafBloomFilter bloom;
	KafExecutorLinkListNode links;
	KafCodeObject* code;  // Weak (NULL if no corresponding ENTER_EXECUTOR).
};

class KafUOpInstruction { // 49
public:
	uint16_t opcode : 15;
	uint16_t format : 1;
	uint16_t oparg{};
	union {
		uint32_t target;
		class {
		public:
			uint16_t jumpTarget;
			uint16_t errorTarget;
		};
	};
	uint64_t operand{};  // A cache entry
	uint64_t operand1{};
};


class KafExitData { // 63
public:
	uint32_t target{};
	KafBackoffCounter temperature{};
	const class KafExecutorObject* executor{};
};

class KafExecutorObject { // 69
public:
	KAFOBJECT_VAR_HEAD;
	const KafUOpInstruction* trace{};
	KafVMData data{}; /* Used by the VM, but opaque to the optimizer */
	uint32_t exitCount{};
	uint32_t codeSize{};
	KafUSizeT size{};
	void* code{};
	void* sideEntry{};
	KafExitData exits[1];
};
