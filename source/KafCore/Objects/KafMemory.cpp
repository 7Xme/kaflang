#include "kaf.h"

#include "KafCore_Interpreter.h"
#include "KafCore_State.h"
#include "KafCore_Memory.h"
#include "KafCore_QSBR.h" // for class QsbrThreadState
#include "KafCore_Object.h"



#include "MemoryHelpers.h"


#define KAFMEM_FRAGIDX (_kafMem_.fragIdx)
#define KAFMEM_FRAGMEM (_kafMem_.fragMem)
#define KAFMEM_CURRENTSEG_INDEX (_kafMem_.curSegIdx)
#define KAFMEM_FREEDSEGMS (_kafMem_.freedSegms)
#define KAFMEM_FREEBLOCKS_NUM (_kafMem_.freeBlocksNum)
#define KAFMEM_HEADBLOCK (_kafMem_.headBlock)
#define KAFMEM_CURRENTBLOCK (_kafMem_.currentBlock)
#define KAFMEM_RAWALLOC_SIZE (_kafMem_.rawAllocSize)
#define KAFMEM_OBJNUMS (_kafMem_.objNums)

KafMemory _kafMem_{};

/* forward decleration */
static void* freeSeg_alloc();
//static inline KafUSizeT size_alignUp(KafUSizeT);


/* ----------------------------------------------------------------------------------- */
static void kafMemError_noMemory() {
	std::cout << "لا يوجد ذاكرة كافية \n" << std::endl;
	//exit(-1); // replaced with return nullptr
}
static void kafMemError_tryAllocZero() {
	std::cout << "محاولة حجز 0 في الذاكرة" << std::endl;
	//exit(-2); // replaced with return nullptr
}
static void kafMemError_reallocLessThan() {
	std::cout << "لا يمكن إعادة حجز حجم أقل من حجم المصدر " << std::endl;
	//exit(-3); // replaced with return nullptr
}


template<typename T>
static inline T* kaf_new(KafUSizeT _count = 1) {
	try {
		return new T[_count]{};
	}
	catch (const std::bad_alloc& e) {
		std::wcout << e.what() << std::endl;
		kafMemError_noMemory();
		return nullptr;
	}
	return nullptr;
}
/* ----------------------------------------------------------------------------------- */


/* ----------------------------------------------------------------------------------- */
void KafArray::push_(void* _element) {
	/* ------------------------------------
		قم بحجز شظية وقم بتهيئتها
		ومن ثم إسنادها الى مصفوفة القطع المفرغة
	------------------------------------ */
	Frag* s_ = (Frag*)freeSeg_alloc();

	/* ------------------------------------
		في حال لم يتمكن من حجز شظية
		بسبب عدم توفر ذاكرة
		لا تقم بتفريغ القطعة حالية
	------------------------------------ */
	if (s_) {
		s_->ptr_ = _element;
		s_->next_ = nullptr;

		s_->next_ = arr_;
		arr_ = s_;
	}
}
const inline Frag* KafArray::not_empty() const {
	return arr_;
}
inline void* KafArray::get_() {
	/* ------------------------------------
		قم بقطع الشظية الحالية من مصفوفة القطع الفارغة
		وارسلها لجعلها ضمن الشظايا الفارغة
		من ثم ارجع عنوان القطعة الفارغة
	------------------------------------ */
	Frag* temp_ = arr_;
	void* ptr_ = arr_->ptr_;

	arr_ = arr_->next_;

	KAFMEM_FREEDSEGMS->freeSeg_dealloc(temp_);

	return ptr_;
}
/* ----------------------------------------------------------------------------------- */


/* ----------------------------------------------------------------------------------- */
void* FreeSegments::try_alloc(KafUSizeT _size) {
	/* ------------------------------------
		حاول جلب قطعة مفرغة بنفس الحجم وذلك بحسب المؤشر
	------------------------------------ */
	KafUSizeT index_ = (_size / ALIGNMENT) - 2;
	if (freeSegs[index_].not_empty()) {
		void* ptr_ = freeSegs[index_].get_();
		return ptr_;
	}
	return nullptr;
}
void* FreeSegments::try_allocFreeSeg() {
	/* ------------------------------------
		حاول قطع شظية
	------------------------------------ */
	if (fSegs_) {
		Frag* arr_ = fSegs_;

		fSegs_ = fSegs_->next_;

		return arr_;
	}
	return nullptr;
}
void FreeSegments::dealloc_(void* _ptr) {
	/* ------------------------------------
		في حال كان حجم القطعة اقل من حجم الكتلة،
		قم بتصفيرها وارسالها الى مصفوفة القطع بحسب المؤشر،
		وإلا فقم بخذفها بإستخدام حذف النظام
	------------------------------------ */
	KafUSizeT size_ = *((KafUSizeT*)_ptr - 1);

	if (size_ <= BLOCK_SIZE) {
		KafUSizeT index_ = (size_ / ALIGNMENT) - 2;
		memset(_ptr, 0, (size_ - ALIGNMENT));
		freeSegs[index_].push_(_ptr);
	}
	else {
		KAFMEM_RAWALLOC_SIZE -= size_;
		delete[]((KafUSizeT*)_ptr - 1);
	}
}
void FreeSegments::freeSeg_dealloc(Frag* _seg) {
	/* ------------------------------------
		قم بتحرير الشظية
	------------------------------------ */
	_seg->ptr_ = nullptr;
	_seg->next_ = nullptr;

	_seg->next_ = fSegs_;
	fSegs_ = _seg;
}
/* ----------------------------------------------------------------------------------- */







/* ------------------------------------ ذاكرة كاف ------------------------------------ */

/* --- ذاكرة المفسر الرئيسي --- */
KafIntT kaf_mainMemoryInit() {
	/* --- تهيئة ذاكرة الشظايا --- */
	KAFMEM_FRAGMEM = FragsBlock();
	char* fSegs = kaf_new<char>(FSEGS_SIZE);
	if (fSegs == nullptr) {
		std::cout << "لا يمكن إكمال تهيئة الذاكرة \n لم ينجح في حجز قطعة شظايا جديدة" << std::endl;
		return -1;
	}
	KAFMEM_FRAGMEM.fSegs = fSegs;
	KAFMEM_FRAGMEM.freeSize = FSEGS_SIZE;

	/* --- تهيئة الذاكرة --- */
	KAFMEM_HEADBLOCK = new KafMemBlock();
	KAFMEM_CURRENTBLOCK = KAFMEM_HEADBLOCK;
	KAFMEM_CURRENTBLOCK->freeSize = BLOCK_SIZE;
	KAFMEM_FREEBLOCKS_NUM = BLOCK_NUMS;
	KAFMEM_FREEDSEGMS = new FreeSegments();

	char* s_ = kaf_new<char>(BLOCK_SIZE);
	if (s_ == nullptr) {
		std::cout << "لا يمكن إكمال تهيئة الذاكرة \n لم ينجح في حجز قطعة جديدة" << std::endl;
		return -1;
	}

	KAFMEM_CURRENTBLOCK->segments_ = s_;

	KafMemBlock* b_{};
	KafMemBlock* prev_ = KAFMEM_CURRENTBLOCK;
	for (int i_ = 1; i_ <= BLOCK_NUMS; i_++) {
		b_ = new KafMemBlock();
		prev_->next_ = b_;
		b_->freeSize = BLOCK_SIZE;

		s_ = kaf_new<char>(BLOCK_SIZE);
		if (s_ == nullptr) {
			std::cout << "لا يمكن إكمال تهيئة الذاكرة \n لم ينجح في حجز قطعة جديدة" << std::endl;
			return -1;
		}

		b_->segments_ = s_;
		prev_ = b_;
	}

	return 1;
}

/* --- ذاكرة المفسرات الفرعية --- */
KafMemory* kaf_memoryInit() {

	KafMemory* memory_ = new KafMemory();

	/* --- تهيئة ذاكرة الشظايا --- */
	memory_->fragMem = FragsBlock();
	char* fSegs = kaf_new<char>(FSEGS_SIZE);
	if (fSegs == nullptr) {
		std::cout << "لا يمكن إكمال تهيئة الذاكرة \n لم ينجح في حجز قطعة شظايا جديدة" << std::endl;
		return nullptr;
	}
	memory_->fragMem.fSegs = fSegs;
	memory_->fragMem.freeSize = FSEGS_SIZE;

	/* --- تهيئة الذاكرة --- */
	memory_->headBlock = new KafMemBlock();
	memory_->currentBlock = KAFMEM_HEADBLOCK;
	memory_->currentBlock->freeSize = BLOCK_SIZE;
	memory_->freeBlocksNum = BLOCK_NUMS;
	memory_->freedSegms = new FreeSegments();

	char* s_ = kaf_new<char>(BLOCK_SIZE);
	if (s_ == nullptr) {
		std::cout << "لا يمكن إكمال تهيئة الذاكرة \n لم ينجح في حجز قطعة جديدة" << std::endl;
		return nullptr;
	}

	memory_->currentBlock->segments_ = s_;

	KafMemBlock* b_{};
	KafMemBlock* prev_ = memory_->currentBlock;
	for (int i_ = 1; i_ <= BLOCK_NUMS; i_++) {
		b_ = new KafMemBlock();
		prev_->next_ = b_;
		b_->freeSize = BLOCK_SIZE;

		s_ = kaf_new<char>(BLOCK_SIZE);
		if (s_ == nullptr) {
			std::cout << "لا يمكن إكمال تهيئة الذاكرة \n لم ينجح في حجز قطعة جديدة" << std::endl;
			return nullptr;
		}

		b_->segments_ = s_;
		prev_ = b_;
	}

	return memory_;
}



/* ---------------------------------- ذاكرة النظام ----------------------------------- */

inline void* kaf_rawAlloc(KafUSizeT _size) {
	/* ------------------------------------
		قم بحجز من النظام
		من ثم اضف الحجم المحجوز للذاكرة
	------------------------------------ */
	KafUSizeT size_ = MEMORY_ALIGN_UP(_size + ALIGNMENT);
	void* ptr_ = kaf_new<char>(size_);
	if (ptr_ == nullptr) return nullptr;

	KAFMEM_RAWALLOC_SIZE += size_;

	*(KafUSizeT*)ptr_ = size_;

	return ((KafUSizeT*)ptr_ + 1);
}

inline void kaf_rawDelete(void* _ptr) {
	KafUSizeT* ptr_ = ((KafUSizeT*)_ptr - 1);
	KAFMEM_RAWALLOC_SIZE -= *(KafUSizeT*)ptr_;
	delete[] ptr_;
}

inline void* kaf_rawRealloc(void* _sourcePtr, KafUSizeT _distSize) {
	KafUSizeT sourceSize = *((KafUSizeT*)_sourcePtr - 1);
	KafUSizeT distSize = MEMORY_ALIGN_UP(_distSize + ALIGNMENT);

	// إذا كان حجم المصدر مساوي لحجم الخدف ارجع المصدر
	if (sourceSize == distSize) {
		return _sourcePtr;
	}

	/* ------------------------------------
		في حال كان حجم المصدر اقل من حجم الهدف
		قم بحجز متغير جديد
		وانقل البيانات من المصدر اليه واحذف المصدر
		وإلا اظهر خطأ منع حجز قيمة اقل من قيمة المصدر
	------------------------------------ */
	if (sourceSize < distSize) {
		void* newPtr = kaf_new<char>(distSize);
		if (newPtr == nullptr) return nullptr;

		*(KafUSizeT*)newPtr = distSize;

		memcpy(((KafUSizeT*)newPtr + 1), _sourcePtr, (sourceSize - ALIGNMENT));
		delete[]((KafUSizeT*)_sourcePtr - 1);

		KAFMEM_RAWALLOC_SIZE += distSize - sourceSize;

		return ((KafUSizeT*)newPtr + 1);
	}
	else {
		kafMemError_reallocLessThan();
	}

	return nullptr;
}
/* ----------------------------------------------------------------------------------- */



/* ----------------------------------------------------------------------------------- */
	/* ------------------------------------
		هذه المنطقة خاصة بحجز
		شظية جديدة من ذاكرة الشظايا
	------------------------------------ */
static inline void* fSeg_alloc() {
	KAFMEM_FRAGMEM.freeSize -= sizeof(Frag);
	void* ptr = (char*)KAFMEM_FRAGMEM.fSegs + KAFMEM_FRAGIDX;
	KAFMEM_FRAGIDX += sizeof(Frag);
	return ptr;
}

static inline KafIntT fSeg_newBlock() {
	KAFMEM_FRAGIDX = 0;
	KAFMEM_FRAGMEM.fSegs = kaf_new<char>(FSEGS_SIZE);
	if (KAFMEM_FRAGMEM.fSegs == nullptr) return -1;
	KAFMEM_FRAGMEM.freeSize = FSEGS_SIZE;

	return 1;
}

#define SEGMENT (ALIGNMENT + ALIGNMENT)
static void* freeSeg_alloc() {

	if (void* a = KAFMEM_FREEDSEGMS->try_allocFreeSeg())
		return a;

	if (KAFMEM_FRAGMEM.freeSize >= sizeof(Frag)) {
		return fSeg_alloc();
	}

	if (fSeg_newBlock() < 1) return nullptr;

	return fSeg_alloc();
}
/* ----------------------------------------------------------------------------------- */


static inline const void toNext_block() {
	KAFMEM_CURRENTSEG_INDEX = 0;
	KAFMEM_CURRENTBLOCK = KAFMEM_CURRENTBLOCK->next_;
	KAFMEM_FREEBLOCKS_NUM--;
}


static inline KafIntT kafMem_newBlock() {
	KAFMEM_FREEBLOCKS_NUM = BLOCK_NUMS;

	char* s_{};
	KafMemBlock* b_{};
	KafMemBlock* prev_ = KAFMEM_CURRENTBLOCK;
	for (int i_ = 0; i_ <= BLOCK_NUMS; i_++) {
		s_ = kaf_new<char>(BLOCK_SIZE);
		if (s_ == nullptr) {
			if (i_ > 0) {
				KAFMEM_FREEBLOCKS_NUM = i_;
				break;
			} 	/* ------------------------------------
					في حال تم حجز اكثر من كتلة واحدة
					ولم يعد هناك ذاكرة،
					قم بإرجاع ما تم حجزه بدون إظهار خطأ
				------------------------------------ */
			kafMemError_noMemory();
			return -1;
		}

		b_ = kaf_new<KafMemBlock>();
		if (b_ == nullptr) return -1;

		prev_->next_ = b_;
		b_->freeSize = BLOCK_SIZE;
		b_->segments_ = s_;
		prev_ = b_;
	}

	return 1;
}

// not needed
//#define ALIGN (ALIGNMENT - 1)
//static inline KafUSizeT size_alignUp(KafUSizeT _size) {
//	/* -- align _size to ALIGNMENT -- */
//	return (_size + ALIGN) & ~ALIGN;
//}
//

static inline void* kaf_allocSeg(KafUSizeT _size) {
	KAFMEM_CURRENTBLOCK->freeSize -= _size;
	void* ptr_ = KAFMEM_CURRENTBLOCK->segments_ + KAFMEM_CURRENTSEG_INDEX;
	*(KafUSizeT*)ptr_ = _size;
	KAFMEM_CURRENTSEG_INDEX += _size;
	return ((KafUSizeT*)ptr_ + 1);
}

static inline void kaf_freeLast() {
	*(KafUSizeT*)((char*)KAFMEM_CURRENTBLOCK->segments_ + KAFMEM_CURRENTSEG_INDEX)
		= KAFMEM_CURRENTBLOCK->freeSize;
	KAFMEM_CURRENTBLOCK->freeSize = 0;
	void* s = KAFMEM_CURRENTBLOCK->segments_ + KAFMEM_CURRENTSEG_INDEX + ALIGNMENT;
	KAFMEM_FREEDSEGMS->dealloc_(s);
}

static inline void* kafMem_alloc(KafUSizeT _size) {
	if (_size == 0) {
		kafMemError_tryAllocZero();
		return nullptr;
	}

	KafUSizeT size_ = MEMORY_ALIGN_UP(_size + ALIGNMENT);

	/* ------------------------------------
		إذا كان الحجم اكبر من حجم الكتلة
		قم بالحجز بإستخدام النظام
	------------------------------------ */
	if (size_ > BLOCK_SIZE) {
		return kaf_rawAlloc(_size);
	}

	/* ------------------------------------
		حاول حجز قطعة محررة
	------------------------------------ */
	if (void* a_ = KAFMEM_FREEDSEGMS->try_alloc(size_))
		return a_;

	/* ------------------------------------
		في حال توفر مساحة في الكتلة
		قم بالحجز
	------------------------------------ */
	if (KAFMEM_CURRENTBLOCK->freeSize >= size_) {
		return kaf_allocSeg(size_);
	}

	/* ------------------------------------
		قم بتحرير اخر قطعة من الكتلة في حال وجودها
	------------------------------------ */
	if (KAFMEM_CURRENTBLOCK->freeSize >= SEGMENT) {
		kaf_freeLast();
	}

	/* ------------------------------------
		في حال نفاذ الكتل
		قم بحجز مجموعة كتل جديدة
		من ثم الانتقال الى الكتلة الجديدة
	------------------------------------ */
	if (KAFMEM_FREEBLOCKS_NUM < 1) {
		if (kafMem_newBlock() < 1) return nullptr;
	}

	toNext_block();

	return kaf_allocSeg(size_);
}


/* --------------------------------- ذاكرة كاف --------------------------------------- */
void* kafMem_dataAlloc(KafUSizeT _size) {
	return kafMem_alloc(_size);
}

void* kafMem_objAlloc(KafUSizeT _size) {
	KAFMEM_OBJNUMS++;

	return kafMem_alloc(_size);
}


void kafMem_dataFree(void* _ptr) {
	/*
		يجب إضافة تحذير يظهر عند وضع التصحيح Debug
		حيث أنه لا يجب أن يتم عمل تحرير لمؤشر فارغ
	*/
	if (_ptr == nullptr) return;
	KAFMEM_FREEDSEGMS->dealloc_(_ptr);
}

void kafMem_objFree(void* _ptr) {
	/*
		يجب إضافة تحذير يظهر عند وضع التصحيح Debug
		حيث أنه لا يجب أن يتم عمل تحرير لمؤشر فارغ
	*/
	if (_ptr == nullptr) return;
	KAFMEM_FREEDSEGMS->dealloc_(_ptr);
	KAFMEM_OBJNUMS--;
}

/* ----------------------------------------------------------------------------------- */
	/* ------------------------------------
		هذه المنطقة خاصة بالدوال الفرعية
		الخاصة بإعادة الحجز
	------------------------------------ */
static inline void* kaf_dataToKafMemAlloc(void* _sourcePtr, KafUSizeT _distSize) {
	KafUSizeT sourceSize = *((KafUSizeT*)_sourcePtr - 1);

	void* s_ = kafMem_alloc(_distSize);
	if (s_ == nullptr) return nullptr;

	/* انسخ المصدر الى الهدف */
	memcpy(s_, _sourcePtr, (sourceSize - ALIGNMENT));

	return s_;
}
static inline void* kaf_dataToSysAlloc(void* _sourcePtr, KafUSizeT _distSize) {
	KafUSizeT sourceSize = *((KafUSizeT*)_sourcePtr - 1);

	void* r_ = kaf_rawAlloc(_distSize);
	if (r_ == nullptr) return nullptr;

	/* انسخ المصدر الى الهدف */
	memcpy(r_, _sourcePtr, (sourceSize - ALIGNMENT));

	return r_;
}

static inline void* kaf_objToKafMemAlloc(void* _sourcePtr, KafUSizeT _distSize) {
	KafUSizeT sourceSize = *((KafUSizeT*)_sourcePtr - 1);

	void* s_ = kafMem_alloc(_distSize);
	if (s_ == nullptr) return nullptr;

	/* انسخ المصدر الى الهدف */
	memcpy(s_, _sourcePtr, (sourceSize - ALIGNMENT));

	KAFMEM_OBJNUMS++;

	return s_;
}
static inline void* kaf_objToSysAlloc(void* _sourcePtr, KafUSizeT _distSize) {
	KafUSizeT sourceSize = *((KafUSizeT*)_sourcePtr - 1);

	void* r_ = kaf_rawAlloc(_distSize);
	if (r_ == nullptr) return nullptr;

	/* انسخ المصدر الى الهدف */
	memcpy(r_, _sourcePtr, (sourceSize - ALIGNMENT));

	KAFMEM_OBJNUMS++;

	return r_;
}
/* ----------------------------------------------------------------------------------- */

void* kafMem_dataRealloc(void* _ptr, KafUSizeT _size) {
	void* sourcePtr = _ptr;

	/*
		في حال كان مؤشر المصدر فارغ
		قم بحجز متغير جديد
	*/
	if (sourcePtr == nullptr) {
		return kafMem_alloc(_size);
	}

	KafUSizeT sourceSize = *((KafUSizeT*)_ptr - 1);
	void* distPtr{};
	KafUSizeT distSize = MEMORY_ALIGN_UP(_size + ALIGNMENT);

	//if (distSize < sourceSize) kafMemError_reallocLessThan();
	if (distSize < sourceSize) {
		distPtr = kafMem_dataAlloc(distSize);
		if (distPtr == nullptr) return nullptr;

		/* انسخ المصدر الى الهدف */
		memcpy(distPtr, sourcePtr, distSize);

		kafMem_dataFree(sourcePtr);

		return distPtr;
	}

	if (sourceSize <= BLOCK_SIZE and
		distSize <= BLOCK_SIZE) { // kafMem to kafMem

		distPtr = kaf_dataToKafMemAlloc(sourcePtr, _size);

		kafMem_dataFree(sourcePtr);

		return distPtr;
	}

	if (sourceSize <= BLOCK_SIZE and
		distSize > BLOCK_SIZE) { // kafMem to sysMem

		distPtr = kaf_dataToSysAlloc(sourcePtr, _size);

		kafMem_dataFree(sourcePtr);

		return distPtr;
	}

	if (sourceSize > BLOCK_SIZE and
		distSize > BLOCK_SIZE) { // sysAlloc to sysAlloc

		distPtr = kaf_dataToSysAlloc(sourcePtr, _size);

		delete[]((KafUSizeT*)sourcePtr - 1);
		KAFMEM_RAWALLOC_SIZE -= sourceSize;

		return distPtr;
	}

	if (sourceSize > BLOCK_SIZE and
		distSize <= BLOCK_SIZE) { // sysMem to kafMem
		kafMemError_reallocLessThan();
		return nullptr;
	}

	return sourcePtr;
}

void* kafMem_objRealloc(void* _ptr, KafUSizeT _size) {
	void* sourcePtr = _ptr;

	/*
		في حال كان مؤشر المصدر فارغ
		قم بحجز متغير جديد
	*/
	if (sourcePtr == nullptr) {
		return kafMem_alloc(_size);
	}

	KafUSizeT sourceSize = *((KafUSizeT*)_ptr - 1);
	void* distPtr{};
	KafUSizeT distSize = MEMORY_ALIGN_UP(_size + ALIGNMENT);

	//if (distSize < sourceSize) kafMemError_reallocLessThan();
	if (distSize < sourceSize) {
		distPtr = kafMem_objAlloc(distSize);
		if (distPtr == nullptr) return nullptr;

		/* انسخ المصدر الى الهدف */
		memcpy(distPtr, sourcePtr, distSize);

		kafMem_objFree(sourcePtr);

		return distPtr;
	}

	if (sourceSize <= BLOCK_SIZE and
		distSize <= BLOCK_SIZE) { // kafMem to kafMem

		distPtr = kaf_objToKafMemAlloc(sourcePtr, _size);

		kafMem_objFree(sourcePtr);

		return distPtr;
	}

	if (sourceSize <= BLOCK_SIZE and
		distSize > BLOCK_SIZE) { // kafMem to sysMem

		distPtr = kaf_objToSysAlloc(sourcePtr, _size);

		kafMem_objFree(sourcePtr);

		return distPtr;
	}

	if (sourceSize > BLOCK_SIZE and
		distSize > BLOCK_SIZE) { // sysAlloc to sysAlloc

		distPtr = kaf_objToSysAlloc(sourcePtr, _size);

		delete[]((KafUSizeT*)sourcePtr - 1);
		KAFMEM_RAWALLOC_SIZE -= sourceSize;
		KAFMEM_OBJNUMS--;

		return distPtr;
	}

	if (sourceSize > BLOCK_SIZE and
		distSize <= BLOCK_SIZE) { // sysMem to kafMem
		kafMemError_reallocLessThan();
		return nullptr;
	}

	return sourcePtr;
}
/* ----------------------------------------------------------------------------------- */











/* -------------------------------- ذاكرة شجرة المحلل -------------------------------- */

KafASTBlock* block_new(KafUSizeT _size) {
	KafASTBlock* b_ = (KafASTBlock*)kafMem_dataAlloc(sizeof(KafASTBlock) + _size);
	if (b_ == nullptr) return nullptr;
	b_->size_ = _size;
	b_->mem_ = (void*)(b_ + 1);
	b_->next_ = nullptr;
	b_->offset_ = (char*)MEMORY_ALIGN_UP((uintptr_t)b_->mem_) - (char*)(b_->mem_);

	return b_;
}


static void* block_alloc(KafASTBlock* _b, KafUSizeT _size) {
	void* p_{};
	_size = MEMORY_ALIGN_UP(_size);
	if (_b->offset_ + _size > _b->size_) {
		KafASTBlock* newBlock = block_new(_size < ASTMEM_BLOCKSIZE ? ASTMEM_BLOCKSIZE : _size);
		if (newBlock == nullptr) return nullptr;
		_b->next_ = newBlock;
		_b = newBlock;
	}

	p_ = (void*)(((char*)_b->mem_) + _b->offset_);
	_b->offset_ += _size;
	return p_;
}

static void block_free(KafASTBlock* _b) {
	while (_b) {
		KafASTBlock* next = _b->next_;
		kafMem_dataFree(_b);
		_b = next;
	}
}

KafASTMem* kafASTMem_new() {
	KafASTMem* astMem = (KafASTMem*)kafMem_dataAlloc(sizeof(KafASTMem));
	if (astMem == nullptr) return nullptr;

	astMem->head = block_new(ASTMEM_BLOCKSIZE);
	if (astMem->head == nullptr) return nullptr;

	astMem->current = astMem->head;
	astMem->objects = kafList_new(0);

	return astMem;
}

void* kafASTMem_malloc(KafASTMem* _arena, KafUSizeT _size) {
	void* p_ = block_alloc(_arena->current, _size);
	if (p_ == nullptr) return nullptr;

	if (_arena->current->next_) {
		_arena->current = _arena->current->next_;
	}

	return p_;
}

KafIntT kafASTMem_listAddKafObj(KafASTMem* _astMem, KafObject* _obj) {
	int r_ = kafList_append(_astMem->objects, _obj);
	if (r_ >= 0) {
		KAF_DECREF(_obj);
	}
	return r_;
}


void kafASTMem_free(KafASTMem* _astMem) { // 153
	block_free(_astMem->head);
	KAF_DECREF(_astMem->objects);
	kafMem_dataFree(_astMem);
}




/* ------------------------------- إسناد ذاكرة المفسر ------------------------------- */
KafIntT kafInterpreterMem_init(KafInterpreter* _interpreter) {

	if (_interpreter == _kafRuntime_.interpreters.main) {
		_interpreter->memory_ = &_kafMem_;
	}
	else {
		_interpreter->memory_ = kaf_memoryInit();
		if (_interpreter->memory_ == nullptr) {
			return -1;
		}
	}

	return 1;
}





/* --------------------------------- أدوات ذاكرة كاف --------------------------------- */

wchar_t* kafMem_wcsDup(const wchar_t* _str) {

	KafUSizeT len = wcslen(_str);
	if (len > (KafUSizeT)KAF_SIZET_MAX / sizeof(wchar_t) - 1) {
		return nullptr;
	}

	size_t size = (len + 1) * sizeof(wchar_t);
	wchar_t* str2 = (wchar_t*)kafMem_dataAlloc(size);
	if (str2 == nullptr) {
		return nullptr;
	}

	memcpy(str2, _str, size);
	return str2;
}


char* kafMem_strDup(const char* _str) {
	KafUSizeT size = strlen(_str) + 1;
	char* copy = (char*)kafMem_dataAlloc(size);
	if (copy == nullptr) {
		return nullptr;
	}
	memcpy(copy, _str, size);
	return copy;
}





/* ----------------------------------- حالة الذاكرة ----------------------------------- */
Frag* KafArray::get_arr() {
	return arr_;
}

KafArray FreeSegments::return_freeSegs(unsigned long i) {
	return freeSegs[i];
}

static std::pair<unsigned long, const char*> convert_(unsigned long _size, const char* _unit) {
	if (_size > 1073741823) {
		_size /= 1000000000;
		_unit = "غـ.ـب";
	}
	else if (_size > 1048575) {
		_size /= 1000000;
		_unit = "مـ.ـب";
	}
	else if (_size > 1023) {
		_size /= 1000;
		_unit = "كـ.ـب";
	}

	return std::pair<unsigned long, const char*>(_size, _unit);
}

static void rawMem_sizeAllocated() {
	unsigned long sysMemSize = (unsigned long)KAFMEM_RAWALLOC_SIZE;
	const char* sysMemSizeUnit = "بايت";
	std::pair<unsigned long, const char*> sysMemPair =
		std::pair<unsigned long, const char*>(sysMemSize, sysMemSizeUnit);

	sysMemPair = convert_(sysMemSize, sysMemSizeUnit);

	printf("I| --------------------------------------------- |I\n");
	printf("I|                       : ذاكرة النظام المحجوزة |I\n");
	printf("I| %9sa %9lu                          |I\n",
		sysMemPair.second, sysMemPair.first);
}

static void kafMem_sizeAllocated() {
	unsigned long kafMemSize{};
	unsigned long kafAllocSize{};
	unsigned long wasteSize{};
	const char* kafMemSizeUnit = "بايت";
	const char* kafAllocSizeUnit = "بايت";
	const char* wasteSizeUnit = "بايت";
	std::pair<unsigned long, const char*> kafMemPair =
		std::pair<unsigned long, const char*>(kafMemSize, kafMemSizeUnit);
	std::pair<unsigned long, const char*> kafAllocPair =
		std::pair<unsigned long, const char*>(kafAllocSize, kafAllocSizeUnit);
	std::pair<unsigned long, const char*> wastePair =
		std::pair<unsigned long, const char*>(wasteSize, wasteSizeUnit);

	KafMemBlock* currentBlock = KAFMEM_HEADBLOCK;
	while (currentBlock->next_) {
		if (currentBlock->freeSize < SEGMENT) {
			wasteSize += (unsigned long)currentBlock->freeSize;
			kafAllocSize += BLOCK_SIZE - (unsigned long)currentBlock->freeSize;
		}
		else if (currentBlock->freeSize < BLOCK_SIZE) {
			kafAllocSize += BLOCK_SIZE - (unsigned long)currentBlock->freeSize;
		}
		kafMemSize += BLOCK_SIZE;
		currentBlock = currentBlock->next_;
	}
	if (currentBlock->freeSize < SEGMENT) {
		wasteSize += (unsigned long)currentBlock->freeSize;
		kafAllocSize += BLOCK_SIZE - (unsigned long)currentBlock->freeSize;
	}
	else if (currentBlock->freeSize < BLOCK_SIZE) {
		kafAllocSize += BLOCK_SIZE - (unsigned long)currentBlock->freeSize;
	}
	kafMemSize += BLOCK_SIZE;


	kafMemPair = convert_(kafMemSize, kafMemSizeUnit);
	kafAllocPair = convert_(kafAllocSize, kafAllocSizeUnit);
	wastePair = convert_(wasteSize, wasteSizeUnit);

	printf("I| --------------------------------------------- |I\n");
	printf("I|                          : ذاكرة كاف المحجوزة |I\n");
	printf("I| %9sa %9lu                          |I\n",
		kafMemPair.second, kafMemPair.first);
	printf("I| --------------------------------------------- |I\n");
	printf("I|                         : ذاكرة كاف المستخدمة |I\n");
	printf("I| %9sa %9lu                          |I\n",
		kafAllocPair.second, kafAllocPair.first);
	printf("I| --------------------------------------------- |I\n");
	printf("I|                          : الهدر في ذاكرة كاف |I\n");
	printf("I| %9sa %9lu                          |I\n",
		wastePair.second, wastePair.first);
}

static void fragment_sizeAllocated() {
	unsigned long freedMemSize{};
	const char* freedMemSizeUnit = "بايت";
	std::pair<unsigned long, const char*> freedMemPair =
		std::pair<unsigned long, const char*>(freedMemSize, freedMemSizeUnit);

	for (unsigned long i_ = 0; i_ < FRAGS_NUM; i_++) {
		Frag* f_ = KAFMEM_FREEDSEGMS->return_freeSegs(i_).get_arr();
		if (f_) {
			while (f_->next_) {
				freedMemSize += *((unsigned long*)f_->ptr_ - 1);
				f_ = f_->next_;
			}
			freedMemSize += *((unsigned long*)f_->ptr_ - 1);
		}
	}
	freedMemPair = convert_(freedMemSize, freedMemSizeUnit);

	printf("I| --------------------------------------------- |I\n");
	printf("I|                             : المساحة المحررة |I\n");
	printf("I| %9sa %9lu                          |I\n",
		freedMemPair.second, freedMemPair.first);
}

static void objects_count() {
	unsigned long objsNum = (unsigned long)KAFMEM_OBJNUMS;

	printf("I| --------------------------------------------- |I\n");
	printf("I|                                : عدد الكائنات |I\n");
	printf("I| %9sa %9lu                          |I\n", "كائن", objsNum);
}

static void freeBlocks_count() {
	unsigned long freeBlocks = (unsigned long)KAFMEM_FREEBLOCKS_NUM;

	printf("I| --------------------------------------------- |I\n");
	printf("I|                             : عدد الكتل الحرة |I\n");
	printf("I| %9sa %4i%1s%4lu                          |I\n",
		"كتلة", BLOCK_NUMS, "\\", freeBlocks);
}

static void currentSeg_size() {
	unsigned long currSegSize = (unsigned long)KAFMEM_CURRENTBLOCK->freeSize;

	printf("I| --------------------------------------------- |I\n");
	printf("I|                    : حجم القطعة الحرة الحالية |I\n");
	printf("I| %9sa %4i%1s%4lu                          |I\n",
		"بايت", BLOCK_SIZE, "\\", currSegSize);
}

const void kaf_getMemState() {
	/* --- sysMemSize --- */
	rawMem_sizeAllocated();
	/* --- kafMemSize --- */
	kafMem_sizeAllocated();
	/* --- fragmentSize --- */
	fragment_sizeAllocated();
	objects_count();
	freeBlocks_count();
	currentSeg_size();

	printf("I| --------------------------------------------- |I\n");
	/* ملاحظة: حرف ال "أ" الإنكليزي المستخدم في الطباعة فقط لموازنة الطباعة في الطرفية التي لا تدعم العربية */
}






