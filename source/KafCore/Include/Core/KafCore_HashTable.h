#pragma once



typedef class KafSListItemS { // 13
public:
	KafSListItemS* next{};
} KafSListItemT;


class KafSListT { // 17
public:
	KafSListItemT* head{};
};


#define KAF_SLIST_ITEM_NEXT(_item) KAF_RVALUE(((KafSListItemT *)(_item))->next) // 21

#define KAF_SLIST_HEAD(_slist) KAF_RVALUE(((KafSListT *)(_slist))->head) // 23


class KafHashTableEntryT { // 28
public:
	KafSListItemT kafSListItem{};
	KafUHashT keyHash{};
	void* key{};
	void* value{};
};

// Forward declaration
class KafHashTableT; // 41 
typedef class KafHashTableT KafHashTableT; // 42

typedef KafUHashT(*KafHashTableHashFunc) (const void*);
typedef KafIntT(*KafHashTableCompareFunc) (const void*, const void*);
typedef void (*KafHashTableDestroyFunc) (void*);
typedef KafHashTableEntryT* (*KafHashTableGetEntryFunc)(KafHashTableT*, const void*); // 47

class KafHashTableAllocatorT { // 50
public:
	void* (*malloc) (KafUSizeT _size);
	void (*free) (void* _ptr);
};

class KafHashTableT { // 60
public:
	KafUSizeT nentries{}; // Total number of entries in the table
	KafUSizeT nbuckets{};

	KafSListT* buckets{};

	KafHashTableGetEntryFunc getEntryFunc{};
	KafHashTableHashFunc hashFunc{};
	KafHashTableCompareFunc compareFunc{};
	KafHashTableDestroyFunc keyDestroyFunc{};
	KafHashTableDestroyFunc valueDestroyFunc{};
	KafHashTableAllocatorT alloc{};
};


KAFAPI_FUNC(KafUHashT) _kafHashTable_hashPtr(const void*); // 79

KAFAPI_FUNC(KafIntT) _kafHashTable_compareDirect(const void*, const void*); // 82

KAFAPI_FUNC(KafHashTableT*) _kafHashTable_newFull(KafHashTableHashFunc,
	KafHashTableCompareFunc, KafHashTableDestroyFunc,
	KafHashTableDestroyFunc, KafHashTableAllocatorT*); // 86

KAFAPI_FUNC(void) _kafHashTable_destroy(KafHashTableT*); // 93

KAFAPI_FUNC(KafIntT) _kafHashTable_set(KafHashTableT*, const void*, void*); // 114


static inline KafHashTableEntryT* _kafHashTable_getEntry(KafHashTableT* _ht, const void* _key) { // 123
	return _ht->getEntryFunc(_ht, _key);
}



KAFAPI_FUNC(void*) _kafHashTable_get(KafHashTableT*, const void*); // 134
