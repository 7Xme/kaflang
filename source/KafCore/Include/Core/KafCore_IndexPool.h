#pragma once



// This contains code for allocating unique indices in an array. It is used by
// the free-threaded build to assign each thread a globally unique index into
// each code object's thread-local bytecode array.

// A min-heap of indices
class KafIndexHeap {
public:
	int32_t* values{};

	// Number of items stored in values
	KafSizeT size{};

	// Maximum number of items that can be stored in values
	KafSizeT capacity{};
};

// An unbounded pool of indices. Indices are allocated starting from 0. They
// may be released back to the pool once they are no longer in use.
class KafIndexPool {
public:
	KafMutex mutex{};

	// Min heap of indices available for allocation
	KafIndexHeap freeIndices{};

	// Next index to allocate if no free indices are available
	int32_t nextIndex{};
};

// Allocate the smallest available index. Returns -1 on error.
extern int32_t _kafIndexPool_allocIndex(KafIndexPool*);

// Release `index` back to the pool
extern void _kafIndexPool_freeIndex(KafIndexPool*, int32_t);

extern void _kafIndexPool_fini(KafIndexPool*);
