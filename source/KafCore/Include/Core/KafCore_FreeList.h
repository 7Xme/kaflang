#pragma once

#include "KafCore_FreeListState.h"
#include "KafCore_Object.h"
#include "KafCore_State.h"




static inline KafFreeLists* _kafFreeLists_get(void) { // 16 
	KafThread* thread = _kafThread_get();
	
	return &((KafThreadImpl*)thread)->freeLists;
}

#define KAF_FREELIST_FREE(_name , _nameMcro, _op, _freeFunc) \
    kafFreeList_free(&_kafFreeLists_get()->_name, KAFOBJECT_CAST(_op),	\
		KAF ## _nameMcro ## _MAXFREELIST, _freeFunc) // 39

#define KAF_FREELIST_PUSH(_name, _op, _limit) \
    kafFreeList_push(&_kafFreeLists_get()->_name, KAFOBJECT_CAST(_op), _limit)

#define KAF_FREELIST_POP(_type, _name) KAF_CAST(_type*, kafFreeList_pop(&_kafFreeLists_get()->_name)) // 46

#define KAF_FREELIST_POP_MEM(_name) \
    kafFreeList_popMem(&_kafFreeLists_get()->_name) // 52

static inline KafIntT kafFreeList_push(KafFreeList* _fl,
	void* _obj, KafSizeT _maxSize) {  // 57
	if (_fl->size < _maxSize and _fl->size >= 0) {
		*(void**)_obj = _fl->freeList;
		_fl->freeList = _obj;
		_fl->size++;
		return 1;
	}
	return 0;
}

static inline void kafFreeList_free(KafFreeList* _fl, void* _obj,
	KafSizeT _maxSize, FreeFunc _doFree) { // 71
	if (!kafFreeList_push(_fl, _obj, _maxSize)) {
		_doFree(_obj);
	}
}

static inline void* kafFreeList_popNoStats(KafFreeList* _fl)  { // 80
	void* obj_ = _fl->freeList;
	if (obj_ != nullptr) {
		_fl->freeList = *(void**)obj_;
		_fl->size--;
	}
	return obj_;
}

static inline KafObject* kafFreeList_pop(KafFreeList* _fl)  {// 91
	KafObject* op_ = (KafObject*)kafFreeList_popNoStats(_fl);
	if (op_ != nullptr) {
		_kaf_newReference(op_);
	}
	return op_;
}

static inline void* kafFreeList_popMem(KafFreeList* _fl) { // 102
	void* op = kafFreeList_popNoStats(_fl);
	if (op != nullptr) {
		//OBJECT_STAT_INC(_fromFreeList_); // not needed
	}
	return op;
}
