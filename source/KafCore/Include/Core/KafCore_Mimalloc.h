#pragma once

















enum KafMimallocHeapID_ { // 12
	Kaf_Mimalloc_Heap_Mem = 0,
	Kaf_Mimalloc_Heap_Object = 1,
	Kaf_Mimalloc_Heap_GC = 2,
	Kaf_Mimalloc_Heap_GCPre = 3,
	Kaf_Mimalloc_Heap_Count
};



#include "KafCore_Memory.h"



#include "mimalloc/mimalloc.h"
#include "mimalloc/mimalloc/types.h"
#include "mimalloc/mimalloc/internal.h"








class MimallocInterpState { // 54
public:
	mi_abandoned_pool_t abandonedPool{};
};

class MimallocThreadState {
public:
	mi_heap_t* currentObjectHeap{};
	mi_heap_t heaps[KafMimallocHeapID_::Kaf_Mimalloc_Heap_Count];
	mi_tld_t tld{};
	KafIntT initialized{};
	LListNode pageList{};
};







/* ----------------------------------------- KafCore_Memory ------------------------------------------------- */




extern void kafObject_freeDelayed(void*); // 123



extern void kafMem_processDelayed(KafThread*); // 126


