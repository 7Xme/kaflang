#include "kaf.h"

#include "KafCore_HashTable.h"
#include "KafCore_Hash.h"



// 51
#define HASHTABLE_MIN_SIZE 16
#define HASHTABLE_HIGH 0.50
#define HASHTABLE_LOW 0.10
#define HASHTABLE_REHASH_FACTOR 2.0 / (HASHTABLE_LOW + HASHTABLE_HIGH)

// 56
#define BUCKETS_HEAD(_slist) \
        ((KafHashTableEntryT *)KAF_SLIST_HEAD(&(_slist)))
#define TABLE_HEAD(_ht, _bucket) \
        ((KafHashTableEntryT *)KAF_SLIST_HEAD(&(_ht)->buckets[_bucket]))
#define ENTRY_NEXT(_entry) \
        ((KafHashTableEntryT *)KAF_SLIST_ITEM_NEXT(_entry))



/* Forward declaration */
static KafIntT hashTable_rehash(KafHashTableT*); // 63


static void kafSList_prepend(KafSListT* _list, KafSListItemT* _item) { // 74 
	_item->next = _list->head;
	_list->head = _item;
}



KafUHashT _kafHashTable_hashPtr(const void* _key) { // 92
	return (KafUHashT)kaf_hashPointerRaw(_key);
}


KafIntT _kafHashTable_compareDirect(const void* _key1, const void* _key2) { // 99
	return (_key1 == _key2);
}

static KafUSizeT round_size(KafUSizeT _s) { // 108
	KafUSizeT i_{};
	if (_s < HASHTABLE_MIN_SIZE)
		return HASHTABLE_MIN_SIZE;
	i_ = 1;
	while (i_ < _s)
		i_ <<= 1;
	return i_;
}


KafHashTableEntryT* kafHashTable_getEntryGeneric(KafHashTableT* ht, const void* key) { // 139
	KafUHashT keyHash = ht->hashFunc(key);
	KafUSizeT index = keyHash & (ht->nbuckets - 1);
	KafHashTableEntryT* entry = TABLE_HEAD(ht, index);
	while (1) {
		if (entry == nullptr) {
			return nullptr;
		}
		if (entry->keyHash == keyHash and ht->compareFunc(key, entry->key)) {
			break;
		}
		entry = ENTRY_NEXT(entry);
	}
	return entry;
}


static KafHashTableEntryT* kafHashTable_getEntryPtr(KafHashTableT* _ht, const void* _key) { // 161
	KafUHashT keyHash = _kafHashTable_hashPtr(_key);
	KafUSizeT index = keyHash & (_ht->nbuckets - 1);
	KafHashTableEntryT* entry = TABLE_HEAD(_ht, index);
	while (1) {
		if (entry == nullptr) {
			return nullptr;
		}
		if (entry->key == _key) {
			break;
		}
		entry = ENTRY_NEXT(entry);
	}
	return entry;
}

KafIntT _kafHashTable_set(KafHashTableT* _ht, const void* _key, void* _value) { // 217
	KafHashTableEntryT* entry{};

	entry = (KafHashTableEntryT*)_ht->alloc.malloc(sizeof(KafHashTableEntryT));
	if (entry == nullptr) {
		return -1;
	}

	entry->keyHash = _ht->hashFunc(_key);
	entry->key = (void*)_key;
	entry->value = _value;

	_ht->nentries++;
	if ((float)_ht->nentries / (float)_ht->nbuckets > HASHTABLE_HIGH) {
		if (hashTable_rehash(_ht) < 0) {
			_ht->nentries--;
			_ht->alloc.free(entry);
			return -1;
		}
	}

	KafUSizeT index = entry->keyHash & (_ht->nbuckets - 1);
	kafSList_prepend(&_ht->buckets[index], (KafSListItemT*)entry);
	return 0;
}


static KafIntT hashTable_rehash(KafHashTableT* _ht) { // 287
	KafUSizeT newSize = round_size((KafUSizeT)(_ht->nentries * HASHTABLE_REHASH_FACTOR));
	if (newSize == _ht->nbuckets) {
		return 0;
	}

	KafUSizeT bucketsSize = newSize * sizeof(_ht->buckets[0]);
	KafSListT* newBuckets = (KafSListT*)_ht->alloc.malloc(bucketsSize);
	if (newBuckets == nullptr) {
		return -1;
	}
	memset(newBuckets, 0, bucketsSize);

	for (KafUSizeT bucket = 0; bucket < _ht->nbuckets; bucket++) {
		KafHashTableEntryT* entry = BUCKETS_HEAD(_ht->buckets[bucket]);
		while (entry != nullptr) {
			KafHashTableEntryT* next = ENTRY_NEXT(entry);
			KafUSizeT entry_index = entry->keyHash & (newSize - 1);

			kafSList_prepend(&newBuckets[entry_index], (KafSListItemT*)entry);

			entry = next;
		}
	}

	_ht->alloc.free(_ht->buckets);
	_ht->nbuckets = newSize;
	_ht->buckets = newBuckets;
	return 0;
}


void* _kafHashTable_get(KafHashTableT* _ht, const void* _key) { // 255
	KafHashTableEntryT* entry = _ht->getEntryFunc(_ht, _key);
	if (entry != nullptr) {
		return entry->value;
	}
	else {
		return nullptr;
	}
}






KafHashTableT* _kafHashTable_newFull(
	KafHashTableHashFunc _hashFunc,
	KafHashTableCompareFunc _compareFunc,
	KafHashTableDestroyFunc _keyDestroyFunc,
	KafHashTableDestroyFunc _valueDestroyFunc,
	KafHashTableAllocatorT* _allocator) { // 322

	KafHashTableAllocatorT alloc{};
	if (_allocator == nullptr) {
		alloc.malloc = kafMem_dataAlloc;
		alloc.free = kafMem_dataFree;
	}
	else {
		alloc = *_allocator;
	}

	KafHashTableT* ht = (KafHashTableT*)alloc.malloc(sizeof(KafHashTableT));
	if (ht == nullptr) {
		return ht;
	}

	ht->nbuckets = HASHTABLE_MIN_SIZE;
	ht->nentries = 0;

	KafUSizeT buckets_size = ht->nbuckets * sizeof(ht->buckets[0]);
	ht->buckets = (KafSListT*)alloc.malloc(buckets_size);
	if (ht->buckets == nullptr) {
		alloc.free(ht);
		return nullptr;
	}
	memset(ht->buckets, 0, buckets_size);

	ht->getEntryFunc = kafHashTable_getEntryGeneric;
	ht->hashFunc = _hashFunc;
	ht->compareFunc = _compareFunc;
	ht->keyDestroyFunc = _keyDestroyFunc;
	ht->valueDestroyFunc = _valueDestroyFunc;
	ht->alloc = alloc;
	if (ht->hashFunc == _kafHashTable_hashPtr
		and ht->compareFunc == _kafHashTable_compareDirect) {
		ht->getEntryFunc = kafHashTable_getEntryPtr;
	}
	return ht;
}





static void _kafHashTable_destroyEntry(KafHashTableT* _ht,
	KafHashTableEntryT* _entry) { // 378
	if (_ht->keyDestroyFunc) {
		_ht->keyDestroyFunc(_entry->key);
	}
	if (_ht->valueDestroyFunc) {
		_ht->valueDestroyFunc(_entry->value);
	}
	_ht->alloc.free(_entry);
}

void _kafHashTable_destroy(KafHashTableT* _ht) { // 410
	for (KafUSizeT i = 0; i < _ht->nbuckets; i++) {
		KafHashTableEntryT* entry = TABLE_HEAD(_ht, i);
		while (entry) {
			KafHashTableEntryT* entryNext = ENTRY_NEXT(entry);
			_kafHashTable_destroyEntry(_ht, entry);
			entry = entryNext;
		}
	}

	_ht->alloc.free(_ht->buckets);
	_ht->alloc.free(_ht);
}
