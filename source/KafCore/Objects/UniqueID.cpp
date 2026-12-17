#include "kaf.h"

#include "KafCore_Dict.h"
#include "KafCore_Lock.h"
#include "KafCore_State.h"
#include "KafCore_Object.h"
#include "KafCore_UniqueID.h"



#define POOL_MIN_SIZE 8 // 15

// 17
#define LOCK_POOL(_pool) kafMutex_lockFlags(&_pool->mutex, KafLockFlags_::Kaf_Lock_Dont_Detach)
#define UNLOCK_POOL(_pool) KAFMUTEX_UNLOCK(&_pool->mutex)


static KafIntT resizeInterp_typeIDPool(KafUniqueIDPool* pool) { // 20
	if ((size_t)pool->size > KAF_SIZET_MAX / (2 * sizeof(*pool->table))) {
		return -1;
	}

	KafSizeT new_size = pool->size * 2;
	if (new_size < POOL_MIN_SIZE) {
		new_size = POOL_MIN_SIZE;
	}

	KafUniqueIDEntry* table = (KafUniqueIDEntry*)kafMem_dataRealloc(pool->table, new_size * sizeof(*pool->table));

	if (table == nullptr) {
		return -1;
	}

	KafSizeT start = pool->size;
	for (KafSizeT i = start; i < new_size - 1; i++) {
		table[i].next = &table[i + 1];
	}
	table[new_size - 1].next = nullptr;

	pool->table = table;
	pool->freelist = &table[start];
	kafAtomic_storeSize(&pool->size, new_size);
	return 0;
}



static KafIntT resize_localRefCounts(KafThreadImpl* _thread) { // 50
	if (_thread->refCounts.isFinalized) return -1;

	KafUniqueIDPool* pool = &_thread->base.interpreter->uniqueIDs;
	KafSizeT size = kafAtomic_loadSize(&pool->size);

	KafSizeT* refCnts = (KafSizeT*)kafMem_dataRealloc(_thread->refCounts.vals, size * sizeof(KafSizeT));
	if (refCnts == nullptr)	return -1;

	KafSizeT oldSize = _thread->refCounts.size;
	if (oldSize < size) {
		memset(refCnts + oldSize, 0, (size - oldSize) * sizeof(KafSizeT));
	}

	_thread->refCounts.vals = refCnts;
	_thread->refCounts.size = size;
	return 0;
}



KafSizeT _kafObject_assignUniqueId(KafObject* _obj) { // 76
	KafInterpreter* interp = _kafInterpreter_get();
	KafUniqueIDPool* pool = &interp->uniqueIDs;

	LOCK_POOL(pool);
	if (pool->freelist == nullptr) {
		if (resizeInterp_typeIDPool(pool) < 0) {
			UNLOCK_POOL(pool);
			return -1;
		}
	}

	KafUniqueIDEntry* entry = pool->freelist;
	pool->freelist = entry->next;
	entry->obj = _obj;
	kafObject_setDeferredRefcount(_obj);
	KafSizeT unicodeID = (entry - pool->table);
	UNLOCK_POOL(pool);
	return unicodeID;
}





void _kafObject_releaseUniqueId(KafSizeT _uniqueID) { // 102
	KafInterpreter* interp = _kafInterpreter_get();
	KafUniqueIDPool* pool = &interp->uniqueIDs;

	LOCK_POOL(pool);
	KafUniqueIDEntry* entry = &pool->table[_uniqueID];
	entry->next = pool->freelist;
	pool->freelist = entry;

	UNLOCK_POOL(pool);
}


static KafSizeT clear_uniqueID(KafObject* _obj) { // 115
	KafSizeT id = -1;
	if (KAFTYPE_CHECK(_obj)) {
		if (kafType_hasFeature((KafTypeObject*)_obj, KAF_TPFLAGS_HEAPTYPE)) {
			KafHeapTypeObject* ht = (KafHeapTypeObject*)_obj;
			id = ht->uniqueID;
			ht->uniqueID = -1;
		}
	}
	else if (KAFCODE_CHECK(_obj)) {
		KafCodeObject* co = (KafCodeObject*)_obj;
		id = co->uniqueID;
		co->uniqueID = -1;
	}
	else if (KAFDICT_CHECK(_obj)) {
		KafDictObject* mp = (KafDictObject*)_obj;
		id = _kafDict_uniqueId(mp);
		mp->watcherTag &= ~(UINT64_MAX << DICT_UNIQUE_ID_SHIFT);
	}
	return id;
}


void _kafObject_disablePerThreadRefcounting(KafObject* _obj) { // 134
	KafSizeT id = clear_uniqueID(_obj);
	if (id >= 0) {
		_kafObject_releaseUniqueId(id);
	}
}



void _kafObject_threadIncrefSlow(KafObject* _obj, KafSizeT _uniqueID) { // 143
	KafThreadImpl* thread = (KafThreadImpl*)_kafThread_get();
	if (_uniqueID < 0 or resize_localRefCounts(thread) < 0) {
		KAF_INCREF(_obj);
		return;
	}
	thread->refCounts.vals[_uniqueID]++;
}
