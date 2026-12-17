#pragma once





KAFAPI_FUNC(KafObject*) _kafList_extend(KafListObject*, KafObject*); // 11

KAFAPI_FUNC(KafIntT) _kafList_appendTakeRefListResize(KafListObject*, KafObject*); // 17


static inline KafIntT kafList_appendTakeRef(KafListObject* _self,
	KafObject* _newItem) { // 20
	KafSizeT len = KAF_SIZE(_self);
	KafSizeT allocated = _self->allocated;
	if (allocated > len) {
		kafAtomic_storePtrRelease(&_self->item[len], _newItem);
		KAF_SET_SIZE(_self, len + 1);
		return 0;
	}
	return _kafList_appendTakeRefListResize(_self, _newItem);
}


static inline void kaf_memoryRepeat(char* _dest, KafSizeT _lenDest, KafSizeT _lenSrc) { // 42
	KafSizeT copied = _lenSrc;
	while (copied < _lenDest) {
		KafSizeT bytesToCopy = KAF_MIN(copied, _lenDest - copied);
		memcpy(_dest + copied, _dest, bytesToCopy);
		copied += bytesToCopy;
	}
}








KAFAPI_FUNC(KafObject*) _kafList_fromStackRefSteal(const KafStackRef*, KafSizeT); // 61
