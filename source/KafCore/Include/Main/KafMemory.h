#pragma once

/*
	ذاكرة كاف، هي ذاكرة خاصة بلغة كاف النسخة الخامسة 5،
	وتخضع لترخيص كاف 2023.

	مخططات الذاكرة متوفرة في ملف ../documents/KafMemory
*/

extern class KafMemory _kafMem_;

KAFAPI_FUNC(void*) kafMem_objAlloc(KafUSizeT);
KAFAPI_FUNC(void*) kafMem_dataAlloc(KafUSizeT);

KAFAPI_FUNC(void) kafMem_objFree(void*);
KAFAPI_FUNC(void) kafMem_dataFree(void*);

KAFAPI_FUNC(void*) kafMem_objRealloc(void*, KafUSizeT);
KAFAPI_FUNC(void*) kafMem_dataRealloc(void*, KafUSizeT);

const void kaf_getMemState();











/* ------------------------------------ ذاكرة المخزن ----------------------------------- */


#define KAF_MANAGED_BUFFER_RELEASED    0x001 
#define KAF_MANAGED_BUFFER_FREE_FORMAT 0x002  


extern KafTypeObject _kafManagedBufferType_;
extern KafTypeObject _kafMemoryViewType_;


KafObject* kafMemoryView_fromMemory(char*, KafSizeT, KafIntT);

KafObject* kafMemoryView_fromBuffer(const KafBuffer*);


class KafManagedBufferObject {
public:
	KAFOBJECT_HEAD;
	KafIntT flags{};
	KafSizeT exports;
	KafBuffer master{};
};

class KafMemoryViewObject{
public:
	KAFOBJECT_VAR_HEAD;
	KafManagedBufferObject* mbuf{};
	KafHashT hash{};
	KafIntT flags{};
	KafSizeT exports{};
	KafBuffer view{};
	KafObject* weakRefList{};
	KafSizeT array[1]{};
};


/* memoryview state flags */
#define KAF_MEMORYVIEW_RELEASED    0x001
#define KAF_MEMORYVIEW_C           0x002
#define KAF_MEMORYVIEW_FORTRAN     0x004
#define KAF_MEMORYVIEW_SCALAR      0x008
#define KAF_MEMORYVIEW_PIL         0x010
#define KAF_MEMORYVIEW_RESTRICTED  0x020







/* ------------------------------------ دوال مساعدة ----------------------------------- */


#define KAFMEM_NEW(_type, _n) /* for data only */ \
  ( ((KafUSizeT)(_n) > KAF_SIZET_MAX / sizeof(_type)) ? nullptr :      \
        ( (_type *) kafMem_dataAlloc((_n) * sizeof(_type)) ) )

#define KAFMEM_RESIZE(_p, _type, _n) /* for data only */ \
  ( (_p) = ((KafUSizeT)(_n) > KAF_SIZET_MAX / sizeof(_type)) ? nullptr :        \
        (_type *) kafMem_dataRealloc((_p), (_n) * sizeof(_type)) )
