#pragma once


#include "KafCore_Object.h"
#include "KafCore_State.h"
#include "KafCore_ThreadState.h"








static inline mi_heap_t* kafObject_getAllocationHeap(KafThreadImpl* _thread, KafTypeObject* _tp) { // 17
	MimallocThreadState* m = &_thread->mimalloc;
	if (_kafType_hasFeature(_tp, KAF_TPFLAGS_PREHEADER)) {
		return &m->heaps[KafMimallocHeapID_::Kaf_Mimalloc_Heap_GCPre];
	}
	else if (KAFTYPE_IS_GC(_tp)) {
		return &m->heaps[KafMimallocHeapID_::Kaf_Mimalloc_Heap_GC];
	}
	else {
		return &m->heaps[KafMimallocHeapID_::Kaf_Mimalloc_Heap_Object];
	}
}




static inline void* kafObject_mallocWithType(KafTypeObject* _tp, KafUSizeT _size) { // 38
	KafThreadImpl* tState = (KafThreadImpl*)_kafThread_get();
	MimallocThreadState* m_ = &tState->mimalloc;
	m_->currentObjectHeap = kafObject_getAllocationHeap(tState, _tp);

	void* mem_ = kafMem_objAlloc(_size);
	m_->currentObjectHeap = &m_->heaps[KafMimallocHeapID_::Kaf_Mimalloc_Heap_Object];
	return mem_;
}


static inline void* kafObject_reallocWithType(KafTypeObject* _tp, void* _ptr, KafUSizeT _size) { // 54
	KafThreadImpl* threadState = (KafThreadImpl*)_kafThread_get();
	MimallocThreadState* m_ = &threadState->mimalloc;
	m_->currentObjectHeap = kafObject_getAllocationHeap(threadState, _tp);
	void* mem_ = kafMem_objRealloc(_ptr, _size);
	m_->currentObjectHeap = &m_->heaps[KafMimallocHeapID_::Kaf_Mimalloc_Heap_Object];
	return mem_;
}
