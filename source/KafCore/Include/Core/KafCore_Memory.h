#pragma once

/*
	ذاكرة كاف، هي ذاكرة خاصة بلغة كاف النسخة الخامسة 5،
	وتخضع لترخيص برمجيات كاف 2025.

	مخططات الذاكرة متوفرة في ملف ../documents/KafMemory
*/


#include "KafCore_LList.h"
#include "KafCore_Lock.h"

/* ------------------------------------ التعريفات ------------------------------------ */


#define ALIGNMENT		sizeof(KafUSizeT)
#define MEMORY_ALIGN_UP(_size) ((_size + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1))


/* ------------------------------------ ذاكرة كاف ------------------------------------ */

#if defined(_OS64)
#define BLOCK_SIZE         1024
#define BLOCK_NUMS         1024

#define FSEGS_SIZE         2048
#elif defined(_OS32)
#define BLOCK_SIZE         512
#define BLOCK_NUMS         64

#define FSEGS_SIZE         512
#else
#define BLOCK_SIZE         1024
#define BLOCK_NUMS         128

#define FSEGS_SIZE         1024
#endif

#define FRAGS_NUM              (BLOCK_SIZE / ALIGNMENT - 1)


/* -------------------------------------- القطع -------------------------------------- */
class Frag {
public:
	void* ptr_{};
	Frag* next_{};
};

class FragsBlock {
public:
	KafUSizeT freeSize{};
	char* fSegs{};
};
/* ----------------------------------------------------------------------------------- */

class KafArray {
	Frag* arr_{};

public:
	void push_(void*);
	const inline Frag* not_empty() const;
	inline void* get_();
	Frag* get_arr();
};

class FreeSegments {
	KafArray freeSegs[FRAGS_NUM]{};
	Frag* fSegs_{};

public:
	void* try_alloc(KafUSizeT);
	void* try_allocFreeSeg();
	void dealloc_(void*);
	void freeSeg_dealloc(Frag*);

	KafArray return_freeSegs(unsigned long);
};

/* -------------------------------------- الكتلة ------------------------------------- */

class KafMemBlock {
public:
	KafUSizeT freeSize{};
	KafMemBlock* next_{};

	char* segments_{};
};

/* ---------------------------------- إدارة الذاكرة --------------------------------- */

class KafMemory {
public:
	KafUSizeT fragIdx{};
	FragsBlock fragMem{};


	KafUSizeT curSegIdx{};

	FreeSegments* freedSegms{};

	KafUSizeT freeBlocksNum{};

	KafMemBlock* headBlock{};
	KafMemBlock* currentBlock{};

	KafUSizeT rawAllocSize{};
	KafUSizeT objNums{};
};


KafIntT kaf_mainMemoryInit();
KafMemory* kaf_memoryInit();


inline void* kaf_rawAlloc(KafUSizeT);
inline void kaf_rawDelete(void*);
inline void* kaf_rawRealloc(void*, KafUSizeT);

extern KafIntT kafInterpreterMem_init(KafInterpreter*);





/* -------------------------------- ذاكرة شجرة المحلل -------------------------------- */

/*
	ذاكرة الشجرة يتم إنشاؤها في مرحلة المحلل وتمريرها مع كل دالة
	لانه سيتم تفريغها وحذفها بعد الإنتهاء من مرحلة التحليل اللغوي
*/

#define ASTMEM_BLOCKSIZE 8192

class KafASTBlock {
public:
	KafUSizeT size_{};
	KafUSizeT offset_{};
	KafASTBlock* next_{};
	void* mem_{};
};

class KafASTMem {
public:
	KafASTBlock* head{};
	KafASTBlock* current{};
	KafObject* objects{};
};


KafASTBlock* block_new(KafUSizeT);
KafASTMem* kafASTMem_new();
void* kafASTMem_malloc(KafASTMem*, KafUSizeT);
KafIntT kafASTMem_listAddKafObj(KafASTMem*, KafObject*);
void kafASTMem_free(KafASTMem*);




/* --------------------------------- ادوات ذاكرة كاف --------------------------------- */

extern wchar_t* kafMem_wcsDup(const wchar_t*);
extern char* kafMem_strDup(const char*);


/* ---------------------------------------KafCore_Mem-----------------------------------------------------------------*/

class KafMemInterpFreeQueue { // 52
public:
	KafIntT hasWork{};
	KafMutex mutex{};
	class LListNode head {};
};









extern void _kafMem_freeDelayed(void*); // 120
