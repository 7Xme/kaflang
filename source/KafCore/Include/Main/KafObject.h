#pragma once




#define KAFOBJECT_HEAD		KafObject objBase // 60


#define KAFOBJECT_HEAD_INIT(_type)		\
    {									\
        0,								\
        0,								\
        { 0 },							\
        0,								\
        KAF_IMMORTAL_REFCNT_LOCAL,		\
        0,								\
        (_type),						\
    }

// 89
#define KAFVAROBJECT_HEAD_INIT(_type, _size)	\
    {											\
        KAFOBJECT_HEAD_INIT(_type),			\
        (_size)									\
    }


#define KAFOBJECT_VAR_HEAD		KafVarObject objBase // 101


#define KAF_UNOWNED_TID		0

class KafObject { // 140
public:
	uintptr_t threadID{};
	uint16_t padding{};
	KafMutex mutex{};
	uint8_t gcBits{};
	uint32_t refLocal{};
	KafSizeT refShared{};
	KafTypeObject* type{};
};

#define KAFOBJECT_CAST(_op) KAF_CAST(KafObject*, _op) // 155

#define KAF_IS(_x, _y) ((_x) == (_y)) // 168


class KafVarObject { // 157
public:
	KafObject objBase{};
	KafSizeT objSize{};
};

#define KAFVAROBJECT_CAST(_op) KAF_CAST(KafVarObject*, (_op)) // 163

uintptr_t kaf_getThreadLocalAddr(void); // 171

static inline uintptr_t kaf_threadID(void) { // 173
	uintptr_t threadID;
#if defined(_MSC_VER) and defined(_M_X64)
	threadID = __readgsqword(48);
#elif defined(_MSC_VER) and defined(_M_IX86)
	threadID = __readfsdword(24);
#elif defined(_MSC_VER) and defined(_M_ARM64)
	threadID = __getReg(18);
#elif defined(__MINGW32__) && defined(_M_X64)
	tid = __readgsqword(48);
#elif defined(__MINGW32__) && defined(_M_IX86)
	tid = __readfsdword(24);
#elif defined(__MINGW32__) && defined(_M_ARM64)
	tid = __getReg(18);
#elif defined(__i386__)
	__asm__("movl %%gs:0, %0" : "=r" (threadID));  // 32-bit always uses GS
#elif defined(__MACH__) and defined(__x86_64__)
	__asm__("movq %%gs:0, %0" : "=r" (threadID));  // x86_64 macOSX uses GS
#elif defined(__x86_64__)
	__asm__("movq %%fs:0, %0" : "=r" (threadID));  // x86_64 Linux, BSD uses FS
#elif defined(__arm__)
	__asm__("mrc p15, 0, %0, c13, c0, 3\nbic %0, %0, #3" : "=r" (threadID));
#elif defined(__aarch64__) and defined(__APPLE__)
	__asm__("mrs %0, tpidrro_el0" : "=r" (threadID));
#elif defined(__aarch64__)
	__asm__("mrs %0, tpidr_el0" : "=r" (threadID));
#elif defined(__powerpc64__)
#if defined(__clang__) and KAF_HAS_BUILTIN(__builtin_thread_pointer)
	threadID = (uintptr_t)__builtin_thread_pointer();
#else
	// r13 is reserved for use as system thread ID by the Power 64-bit ABI.
	register uintptr_t tp __asm__("r13");
	__asm__("" : "=r" (tp));
	threadID = tp;
#endif
#elif defined(__powerpc__)
#if defined(__clang__) and KAF_HAS_BUILTIN(__builtin_thread_pointer)
	threadID = (uintptr_t)__builtin_thread_pointer();
#else
	// r2 is reserved for use as system thread ID by the Power 32-bit ABI.
	register uintptr_t tp __asm__("r2");
	__asm__("" : "=r" (tp));
	threadID = tp;
#endif
#elif defined(__s390__) and defined(__GNUC__)
	// Both GCC and Clang have supported __builtin_thread_pointer
	// for s390 from long time ago.
	threadID = (uintptr_t)__builtin_thread_pointer();
#elif defined(__riscv)
#if defined(__clang__) and KAF_HAS_BUILTIN(__builtin_thread_pointer)
	threadID = (uintptr_t)__builtin_thread_pointer();
#else
	// tp is Thread Pointer provided by the RISC-V ABI.
	__asm__("mv %0, tp" : "=r" (threadID));
#endif
#else
	// Fallback to a portable implementation if we do not have a faster
	// platform-specific implementation.
	threadID = kaf_getThreadLocalAddr();
#endif
	return threadID;
}


static inline KAF_ALWAYS_INLINE KafIntT
kaf_isOwnedByCurrentThread(KafObject* ob) { // 232
	return ob->threadID == kaf_threadID();
}

static inline KafTypeObject* _kaf_type(KafObject* _ob) { // 250
	return _ob->type;
}
#define KAF_TYPE(_ob) _kaf_type(KAFOBJECT_CAST(_ob))

KAFAPI_DATA(KafTypeObject) _kafLongType_; // 261
KAFAPI_DATA(KafTypeObject) _kafBoolType_; // 262

static inline KafSizeT kaf_size(KafObject* ob) { // 265
	return  KAFVAROBJECT_CAST(ob)->objSize;
}
#define KAF_SIZE(ob) kaf_size(KAFOBJECT_CAST(ob))

static inline KafIntT kaf_isType(KafObject* _obj, KafTypeObject* _type) { // 274
	return KAF_TYPE(_obj) == _type;
}
#define KAF_IS_TYPE(_obj, _type) kaf_isType(KAFOBJECT_CAST(_obj), (_type))


static inline void kaf_setType(KafObject* _obj, KafTypeObject* _type) { // 282
	_obj->type = _type;
}
# define KAF_SET_TYPE(_ob, _type) kaf_setType(KAFOBJECT_CAST(_ob), _type)


static inline void kaf_setSize(KafVarObject* _ob, KafSizeT _size) { // 289
	kafAtomic_storeSizeRelaxed(&_ob->objSize, _size);
}
#  define KAF_SET_SIZE(_ob, _size) kaf_setSize(KAFVAROBJECT_CAST(_ob), (_size)) // 300


typedef KafObject* (*UnaryFunc)(KafObject*); // 318
typedef KafObject* (*BinaryFunc)(KafObject*, KafObject*); // 319
typedef KafObject* (*TernaryFunc)(KafObject*, KafObject*, KafObject*); // 320
typedef KafIntT(*Inquiry)(KafObject*); // 321
typedef KafSizeT(*LenFunc)(KafObject*); // 322
typedef KafObject* (*SizeArgFunc)(KafObject*, KafSizeT); // 323
typedef KafIntT(*SizeObjArgProc)(KafObject*, KafSizeT, KafObject*); // 325
typedef KafIntT(*ObjObjArgProc)(KafObject*, KafObject*, KafObject*); // 327
typedef KafIntT(*ObjObjProc)(KafObject*, KafObject*); // 329
typedef KafIntT(*VisitProc)(KafObject*, void*); // 330
typedef KafIntT(*TraverseProc)(KafObject*, VisitProc, void*); // 331

typedef void (*FreeFunc)(void*); // 334
typedef void (*Destructor)(KafObject*); // 335
typedef KafObject* (*GetAttrFunc)(KafObject*, char*); // 336
typedef KafObject* (*GetAttroFunc)(KafObject*, KafObject*); // 337
typedef KafIntT(*SetAttrFunc)(KafObject*, char*, KafObject*); // 338
typedef KafIntT(*SetAttroFunc)(KafObject*, KafObject*, KafObject*); // 339
typedef KafObject* (*ReprFunc)(KafObject*); // 340
typedef KafHashT(*HashFunc)(KafObject*); // 341
typedef KafObject* (*RichCmpFunc) (KafObject*, KafObject*, KafIntT); // 342
typedef KafObject* (*GetIterFunc) (KafObject*); // 343
typedef KafObject* (*IterNextFunc) (KafObject*); // 344
typedef KafObject* (*DescrGetFunc) (KafObject*, KafObject*, KafObject*); // 345
typedef KafIntT(*DescrSetFunc) (KafObject*, KafObject*, KafObject*); // 346
typedef KafIntT(*InitProc)(KafObject*, KafObject*, KafObject*); // 347
typedef KafObject* (*NewFunc)(KafTypeObject*, KafObject*, KafObject*); // 348
typedef KafObject* (*AllocFunc)(KafTypeObject*, KafSizeT); // 349

typedef KafObject* (*VectorCallFunc)(KafObject*, KafObject* const*, KafUSizeT, KafObject*); // 352



class KafTypeSlot { // 362
public:
	KafIntT slot{};    /* slot id */
	void* pfunc{}; /* function pointer */
};

class KafTypeSpec { // 367
public:
	const char* name{};
	KafIntT basicsize{};
	KafIntT itemsize{};
	KafUIntT flags{};
	KafTypeSlot* slots{}; /* terminated by slot==0. */
};



KAFAPI_FUNC(KafObject*) kafType_fromSpec(KafTypeSpec*); // 375
KAFAPI_FUNC(KafObject*) kafType_fromSpecWithBases(KafTypeSpec*, KafObject*); // 377


KAFAPI_FUNC(KafObject*) kafType_fromModuleAndSpec(KafObject*, KafTypeSpec*, KafObject*); // 383

KAFAPI_FUNC(KafObject*) kafType_getQualName(KafTypeObject*); // 389



KAFAPI_FUNC(KafIntT) kafType_isSubType(KafTypeObject*, KafTypeObject*); // 406





static inline KafIntT kafObject_typeCheck(KafObject* _ob, KafTypeObject* _type) { // 398
	return KAF_IS_TYPE(_ob, _type) or kafType_isSubType(KAF_TYPE(_ob), _type);
}
#define KAFOBJECT_TYPECHECK(ob, type) kafObject_typeCheck(KAFOBJECT_CAST(ob), (type))




KAFAPI_DATA(KafTypeObject) _kafTypeType_; // 405
KAFAPI_DATA(KafTypeObject) _kafBaseObjectType_; // 406 /* built-in 'object' */
KAFAPI_DATA(KafTypeObject) _kafSuperType_; // 407 /* built-in 'super' */

KAFAPI_FUNC(KafIntT) kafType_ready(KafTypeObject*); // 411
KAFAPI_FUNC(KafObject*) kafType_genericAlloc(KafTypeObject*, KafSizeT); // 412
KAFAPI_FUNC(KafObject*) kafType_genericNew(KafTypeObject*, KafObject*, KafObject*); // 423
KAFAPI_FUNC(void) kafType_modified(KafTypeObject*); // 416

KAFAPI_FUNC(KafObject*) kafObject_repr(KafObject*); // 419
KAFAPI_FUNC(KafObject*) kafObject_str(KafObject*); // 420
KAFAPI_FUNC(KafObject*) kafObject_richCompare(KafObject*, KafObject*, KafIntT); // 433
KAFAPI_FUNC(KafIntT) kafObject_richCompareBool(KafObject*, KafObject*, KafIntT); // 434
KAFAPI_FUNC(KafObject*) kafObject_getAttrString(KafObject*, const char*); // 425
KAFAPI_FUNC(KafIntT) kafObject_setAttrString(KafObject*, const char*, KafObject*); // 426
KAFAPI_FUNC(KafObject*) kafObject_getAttr(KafObject*, KafObject*); // 429
KAFAPI_FUNC(KafIntT) kafObject_getOptionalAttr(KafObject*, KafObject*, KafObject**); // 431
KAFAPI_FUNC(KafIntT) kafObject_setAttr(KafObject*, KafObject*, KafObject*); // 434
KAFAPI_FUNC(KafIntT) kafObject_hasAttrWithError(KafObject*, KafObject*); // 438

KAFAPI_FUNC(KafIntT) kafObject_delAttr(KafObject*, KafObject*); // 445

KAFAPI_FUNC(KafIntT) kafObject_genericSetDict(KafObject*, KafObject*, void*); // 455

KAFAPI_FUNC(KafHashT) kafObject_hash(KafObject*); // 447
KAFAPI_FUNC(KafHashT) kafObject_hashNotImplemented(KafObject*); // 448
KAFAPI_FUNC(KafIntT) kafObject_isTrue(KafObject*); // 449

KAFAPI_FUNC(KafObject*) kafObject_selfIter(KafObject*); // 451
KAFAPI_FUNC(KafObject*) kafObject_genericGetAttr(KafObject*, KafObject*); // 452
KAFAPI_FUNC(KafIntT) kafObject_genericSetAttr(KafObject*, KafObject*, KafObject*); // 453
KAFAPI_FUNC(KafIntT) kafCallable_check(KafObject*); // 461
KAFAPI_FUNC(void) kafObject_clearWeakRefs(KafObject*); // 462



KAFAPI_FUNC(KafIntT) kaf_reprEnter(KafObject*); // 462
KAFAPI_FUNC(void) kaf_reprLeave(KafObject*); // 463



// 466
#define KAF_PRINT_RAW    1



// 491
#define KAF_TPFLAGS_STATIC_BUILTIN (1 << 1)
#define KAF_TPFLAGS_INLINE_VALUES (1 << 2)
#define KAF_TPFLAGS_MANAGED_WEAKREF (1 << 3)
#define KAF_TPFLAGS_MANAGED_DICT (1 << 4)
#define KAF_TPFLAGS_PREHEADER (KAF_TPFLAGS_MANAGED_WEAKREF | KAF_TPFLAGS_MANAGED_DICT)
#define KAF_TPFLAGS_SEQUENCE (1 << 5)
#define KAF_TPFLAGS_MAPPING (1 << 6)
#define KAF_TPFLAGS_DISALLOW_INSTANTIATION (1UL << 7)
#define KAF_TPFLAGS_IMMUTABLETYPE (1UL << 8)
#define KAF_TPFLAGS_HEAPTYPE (1UL << 9)
#define KAF_TPFLAGS_BASETYPE (1UL << 10)
#define KAF_TPFLAGS_HAVE_VECTORCALL (1UL << 11)
#define _KAF_TPFLAGS_HAVE_VECTORCALL KAF_TPFLAGS_HAVE_VECTORCALL
#define KAF_TPFLAGS_READY (1UL << 12)
#define KAF_TPFLAGS_READYING (1UL << 13)
#define KAF_TPFLAGS_HAVE_GC (1UL << 14)
#define KAF_TPFLAGS_HAVE_STACKLESS_EXTENSION 0
#define KAF_TPFLAGS_METHOD_DESCRIPTOR (1UL << 17)
#define KAF_TPFLAGS_VALID_VERSION_TAG  (1UL << 19)
#define KAF_TPFLAGS_IS_ABSTRACT (1UL << 20)
#define _KAF_TPFLAGS_MATCH_SELF (1UL << 22)
#define KAF_TPFLAGS_ITEMS_AT_END (1UL << 23)
#define KAF_TPFLAGS_LONG_SUBCLASS        (1UL << 24)
#define KAF_TPFLAGS_LIST_SUBCLASS        (1UL << 25)
#define KAF_TPFLAGS_TUPLE_SUBCLASS       (1UL << 26)
#define KAF_TPFLAGS_BYTES_SUBCLASS       (1UL << 27)
#define KAF_TPFLAGS_UNICODE_SUBCLASS     (1UL << 28)
#define KAF_TPFLAGS_DICT_SUBCLASS        (1UL << 29)
#define KAF_TPFLAGS_BASE_EXC_SUBCLASS    (1UL << 30)
#define KAF_TPFLAGS_TYPE_SUBCLASS        (1UL << 31)
#define KAF_TPFLAGS_DEFAULT  (KAF_TPFLAGS_HAVE_STACKLESS_EXTENSION | 0)


#define KAF_TPFLAGS_HAVE_FINALIZE (1UL << 0)

// 612
#define KAF_CONSTANT_NONE 0
#define KAF_CONSTANT_FALSE 1
#define KAF_CONSTANT_TRUE 2
#define KAF_CONSTANT_ELLIPSIS 3
#define KAF_CONSTANT_NOT_IMPLEMENTED 4
#define KAF_CONSTANT_ZERO 5
#define KAF_CONSTANT_ONE 6
#define KAF_CONSTANT_EMPTY_STR 7
#define KAF_CONSTANT_EMPTY_BYTES 8
#define KAF_CONSTANT_EMPTY_TUPLE 9

KAFAPI_FUNC(KafObject*) kaf_getConstant(KafUIntT); // 624



KAFAPI_DATA(KafObject) _kafNoneClass_; // 633

#define KAF_NONE (&_kafNoneClass_) // 628


#define KAF_ISNONE(_x) KAF_IS((_x), KAF_NONE) // 633

/* Macro for returning KAF_NONE from a function */
#define KAF_RETURN_NONE return KAF_NONE

KAFAPI_DATA(KafObject) _kafNotImplementedClass_;  // 642

#define KAF_NOTIMPLEMENTED (&_kafNotImplementedClass_) // 647


#define KAF_RETURN_NOTIMPLEMENTED return KAF_NOTIMPLEMENTED


// 654
#define KAF_LT 0
#define KAF_LE 1
#define KAF_EQ 2
#define KAF_NE 3
#define KAF_GT 4
#define KAF_GE 5


#if !defined(KAF_LIMITED_API) or KAF_LIMITED_API+0 >= 0x030A0000
enum KafSendResult { // 673
	KafGen_Return = 0,
	KafGen_Error = -1,
	KafGen_Next = 1,
};
#endif



// 675
#define KAF_RETURN_RICHCOMPARE(_val1, _val2, _op)                               \
    do {                                                                    \
        switch (_op) {                                                       \
        case KAF_EQ: if ((_val1) == (_val2)) KAF_RETURN_TRUE; KAF_RETURN_FALSE;  \
        case KAF_NE: if ((_val1) != (_val2)) KAF_RETURN_TRUE; KAF_RETURN_FALSE;  \
        case KAF_LT: if ((_val1) < (_val2)) KAF_RETURN_TRUE; KAF_RETURN_FALSE;   \
        case KAF_GT: if ((_val1) > (_val2)) KAF_RETURN_TRUE; KAF_RETURN_FALSE;   \
        case KAF_LE: if ((_val1) <= (_val2)) KAF_RETURN_TRUE; KAF_RETURN_FALSE;  \
        case KAF_GE: if ((_val1) >= (_val2)) KAF_RETURN_TRUE; KAF_RETURN_FALSE;  \
        default:                                                            \
            KAF_UNREACHABLE();                                               \
        }                                                                   \
    } while (0)













/* -------------------------------------------------------------------------------------------------------------- */




KAFAPI_FUNC(void) _kaf_newReference(KafObject*); // 5
KAFAPI_FUNC(void) _kaf_newReferenceNoTotal(KafObject*); // 6


class KafNumberMethods { // 60
public:
	BinaryFunc add_{};
	BinaryFunc subtract{};
	BinaryFunc multiply{};
	BinaryFunc remainder{};
	BinaryFunc divmod{};
	TernaryFunc power{};
	UnaryFunc negative{};
	UnaryFunc positive{};
	UnaryFunc absolute{};
	Inquiry bool_{};
	UnaryFunc invert{};
	BinaryFunc lshift{};
	BinaryFunc rshift{};
	BinaryFunc and_{};
	BinaryFunc xor_{};
	BinaryFunc or_{};
	UnaryFunc int_{};
	void* reserved{};
	UnaryFunc float_{};

	BinaryFunc inplaceAdd{};
	BinaryFunc inplaceSubtract{};
	BinaryFunc inplaceMultiply{};
	BinaryFunc inplaceRemainder{};
	TernaryFunc inplacePower{};
	BinaryFunc inplaceLshift{};
	BinaryFunc inplaceRshift{};
	BinaryFunc inplaceAnd{};
	BinaryFunc inplaceXor{};
	BinaryFunc inplaceOr{};

	BinaryFunc floorDivide{};
	BinaryFunc trueDivide{};
	BinaryFunc inplaceFloorDivide{};
	BinaryFunc inplaceTrueDivide{};

	UnaryFunc index{};

	BinaryFunc matrixMultiply{};
	BinaryFunc inplaceMatrixMultiply{};
};

class KafSequenceMethods { // 107
public:

	LenFunc length{};
	BinaryFunc concat{};
	SizeArgFunc repeat{};
	SizeArgFunc item{};
	void* wasSlice{};
	SizeObjArgProc assItem{};
	void* wasAssSlice{};
	ObjObjProc contains{};

	BinaryFunc inplaceConcat{};
	SizeArgFunc inplaceRepeat{};
};

class KafMappingMethods { // 121
public:
	LenFunc length{};
	BinaryFunc subscript{};
	ObjObjArgProc assSubscript{};
};


class KafBufferProcs { // 136
public:
	GetBufferProc getBuffer{};
	ReleaseBufferProc releaseBuffer{};
};


class KafTypeObject { // 147
public:
	KAFOBJECT_VAR_HEAD{};
	const char* name{};
	KafSizeT basicSize{}, itemSize{};

	Destructor dealloc{};
	KafSizeT vectorCallOffset{};
	GetAttrFunc getAttr{};
	SetAttrFunc setAttr{};

	ReprFunc repr{};

	KafNumberMethods* asNumber{};
	KafSequenceMethods* asSequence{};
	KafMappingMethods* asMapping{};

	HashFunc hash{};
	TernaryFunc call{};
	ReprFunc str{};
	GetAttroFunc getAttro{};
	SetAttroFunc setAttro{};

	KafBufferProcs* asBuffer{};

	unsigned long flags{};

	const char doc{};

	TraverseProc traverse{};

	Inquiry clear{};

	RichCmpFunc richCompare{};

	KafSizeT weakListOffset{};

	GetIterFunc iter{};
	IterNextFunc iterNext{};


	KafMethodDef* methods{};
	KafMemberDef* members{};
	KafGetSetDef* getSet{};

	KafTypeObject* base{};
	KafObject* dict{};
	DescrGetFunc descrGet{};
	DescrSetFunc descrSet{};
	KafSizeT dictOffset{};
	InitProc init{};
	AllocFunc alloc{};
	NewFunc new_{};
	FreeFunc free{};
	Inquiry isGC{};
	KafObject* bases{};
	KafObject* mro{}; // MethodResolutionOrder
	void* subclasses{};
	KafObject* weakList{};
	Destructor del{};

	KafUIntT versionTag{};

	Destructor finalize{};
	VectorCallFunc vectorCall{};

	unsigned char watched{};
	uint16_t versionsUsed{};
};




class SpecializationCache { // 238
public:
	KafObject* getItem{};
	uint32_t getItemVersion{};
	KafObject* init{};
};

class KafHeapTypeObject { // 255
public:
	KafTypeObject type{};
	//KafAsyncMethods async;
	KafNumberMethods number;
	KafMappingMethods mapping;
	KafSequenceMethods sequence;
	KafBufferProcs buffer;
	KafObject* name{}, * slots{}, * qualname{};
	class DictKeysObject* cachedKeys{};
	KafObject* module_{};
	char* tpName_{};
	SpecializationCache specCache{};
	KafSizeT uniqueID{};
};


KAFAPI_FUNC(const char*) _kafType_name(KafTypeObject*); // 280
KAFAPI_FUNC(KafObject*) _kafType_lookupRef(KafTypeObject*, KafObject*); // 281
KAFAPI_FUNC(KafIntT) kafObject_print(KafObject*, FILE*, KafIntT); // 285

KAFAPI_FUNC(KafObject*)* _kafObject_getDictPtr(KafObject*); // 291
KAFAPI_FUNC(void) kafObject_callFinalizer(KafObject*); // 291
KAFAPI_FUNC(KafIntT) kafObject_callFinalizerFromDealloc(KafObject*); // 292

KAFAPI_FUNC(KafObject*) _kafObject_genericGetAttrWithDict(KafObject*, KafObject*, KafObject*, KafIntT); // 298

KAFAPI_FUNC(KafIntT) _kafObject_genericSetAttrWithDict(KafObject*, KafObject*, KafObject*, KafObject*); // 301

KAFAPI_FUNC(KafObject*) _kafObject_functionStr(KafObject*); // 304




// 338
#define KAF_SETREF(_dst, _src) \
    do { \
        KafObject **tmpDstPtr = KAF_CAST(KafObject**, &(_dst)); \
        KafObject *tmpOldDst = (*tmpDstPtr); \
        KafObject *tmpSrc = KAFOBJECT_CAST(_src); \
        memcpy(tmpDstPtr, &tmpSrc, sizeof(KafObject*)); \
        KAF_DECREF(tmpOldDst); \
    } while (0)


// 360
#define KAF_XSETREF(_dst, _src) \
    do { \
        KafObject **tmpDstPtr = KAF_CAST(KafObject**, &(_dst)); \
        KafObject *tmpOldDst = (*tmpDstPtr); \
        KafObject *tmpSrc = KAFOBJECT_CAST(_src); \
        memcpy(tmpDstPtr, &tmpSrc, sizeof(KafObject*)); \
        kaf_xdecRef(tmpOldDst); \
    } while (0)

KAFAPI_FUNC(void) _kafTrashThread_depositObject(KafThread*, KafObject*); // 471
KAFAPI_FUNC(void) _kafTrashThread_destroyChain(KafThread*); // 472


#define KAF_TRASHCAN_HEADROOM 50 // 480

// 482
#define KAF_TRASHCAN_BEGIN(_op, _dealloc) \
do { \
    KafThread* tstate = kafThread_get(); \
    if (tstate->cppRecursionRemaining <= KAF_TRASHCAN_HEADROOM	\
			and KAF_TYPE(_op)->dealloc == (Destructor)_dealloc) { \
        _kafTrashThread_depositObject(tstate, (KafObject*)_op); \
        break; \
    } \
    tstate->cppRecursionRemaining--;
	/* The body of the deallocator is here. */
#define KAF_TRASHCAN_END \
    tstate->cppRecursionRemaining++; \
    if (tstate->deleteLater and tstate->cppRecursionRemaining > (KAF_TRASHCAN_HEADROOM*2)) { \
        _kafTrashThread_destroyChain(tstate); \
    } \
} while (0);



KAFAPI_FUNC(void*) kafObject_getItemData(KafObject*); // 500


enum KafRefTracerEvent_ { // 521
	Kaf_RefTracer_Create = 0,
	Kaf_RefTracer_Destroy = 1,
};

typedef KafIntT(*KafRefTracer)(KafObject*, KafRefTracerEvent_ event, void*); // 526










/* -------------------------------------------------------------------------------------------------------------------------------- */




// 775
#define KAFTYPE_CAST(_op) \
    (KAF_CAST(KafTypeObject*, (_op)))

static inline KafIntT kafType_checkExact(KafObject* _op) { // 778
	return KAF_IS_TYPE(_op, &_kafTypeType_);
}
#define KAFTYPE_CHECKEXACT(_op) kafType_checkExact(KAFOBJECT_CAST(_op))

static inline KafIntT kafType_hasFeature(KafTypeObject* _type, unsigned long _feature) { // 749
	unsigned long flags{};
	flags = KAFATOMIC_LOAD_ULONG_RELAXED(&_type->flags);
	return ((flags & _feature) != 0);
}
#define KAFTYPE_FASTSUBCLASS(_type, _flag) kafType_hasFeature((_type), (_flag)) // 766


static inline KafIntT kafType_check(KafObject* _op) { // 768
	return KAFTYPE_FASTSUBCLASS(KAF_TYPE(_op), KAF_TPFLAGS_TYPE_SUBCLASS);
}
#define KAFTYPE_CHECK(_op) kafType_check(KAFOBJECT_CAST(_op))



KAFAPI_FUNC(KafObject*) kafType_getModuleByDef(KafTypeObject*, KafModuleDef*); // 796
