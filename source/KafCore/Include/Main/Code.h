#pragma once


#define  KAF_MONITORING_TOOL_IDS 8 // 12
#define  KAF_MONITORING_LOCAL_EVENTS 10 // 14

class KafLocalMonitors { // 21
public:
	uint8_t tools[KAF_MONITORING_LOCAL_EVENTS]{};
};


class KafCoCached { // 28
public:
	KafObject* code{};
	KafObject* varNames{};
	KafObject* cellVars{};
	KafObject* freeVars{};
};

class KafCoLineInstrumentationData { // 40
public:
	uint8_t originalOpcode{};
	int8_t lineDelta{};
};

class KafExecutorArray { // 44
public:
	KafIntT size{};
	KafIntT capacity{};
	class KafExecutorObject* executors[1]{};
};


class KafCoMonitoringData { // 55
public:
	/* Monitoring specific to this code object */
	KafLocalMonitors localMonitors{};
	/* Monitoring that is active on this code object */
	KafLocalMonitors activeMonitors{};
	/* The tools that are to be notified for events for the matching code unit */
	uint8_t* tools{};
	/* The version of tools when they instrument the code */
	uintptr_t toolVersions[KAF_MONITORING_TOOL_IDS];
	/* Information to support line events */
	KafCoLineInstrumentationData* lines{};
	/* The tools that are to be notified for line events for the matching code unit */
	uint8_t* lineTools{};
	/* Information to support instruction events */
	/* The underlying instructions, which can themselves be instrumented */
	uint8_t* perInstructionOpcodes{};
	/* The tools that are to be notified for instruction events for the matching code unit */
	uint8_t* perInstructionTools{};
};


class KafCodeArray { // 82
public:
	KafSizeT size{};
	char *entries[1]{};
};

#define _KAFCODE_DEF_THREAD_LOCAL_BYTECODE() \
    KafCodeArray *coTlbc{};


// 73
#define KAFCODE_DEF(_size) {                                                    \
public:																			\
    KAFOBJECT_VAR_HEAD;                                                         \
    KafObject *consts{};           /* list (constants used) */                 \
    KafObject *names{};            /* list of strings (names used) */          \
    KafObject *exceptiontable{};												\
    KafIntT flags{};															\
                                                                               \
    /* The rest are not so impactful on performance. */                        \
    KafIntT argCount{};              /* #arguments, except *args */               \
    KafIntT posOnlyArgCount{};       /* #positional only arguments */             \
    KafIntT kwOnlyArgCount{};        /* #keyword only arguments */                \
    KafIntT stackSize{};             /* #entries needed for evaluation stack */   \
    KafIntT firstLineno{};           /* first source line number */               \
                                                                               \
    KafIntT nLocalsPlus{};           /* number of local + cell + free variables */ \
    KafIntT frameSize{};             /* Size of frame in words */                 \
    KafIntT nLocals{};               /* number of local variables */              \
    KafIntT nCellVars{};             /* total number of cell variables */         \
    KafIntT nFreeVars{};             /* number of free variables */               \
    uint32_t version{};          /* version number */                         \
                                                                               \
    KafObject *localsPlusNames{}; /* tuple mapping offsets to names */         \
    KafObject *localsPlusKinds{};												\
    KafObject *filename{};        /* unicode (where it was loaded from) */     \
    KafObject *name{};            /* unicode (name, for reference) */          \
    KafObject *qualname{};        /* unicode (qualname, for reference) */      \
    KafObject *lineTable{};       /* bytes object that holds location info */  \
    KafObject *weakRefList{};     /* to support weakrefs to code objects */    \
    KafExecutorArray *executors{};      /* executors from optimizer */        \
    KafCoCached *cached{};      /* cached co_* attributes */                 \
    uintptr_t instrumentationVersion{}; /* current instrumentation version */ \
    KafCoMonitoringData *monitoring{}; /* Monitoring data */                 \
    KafSizeT uniqueID{};     /* ID used for per-thread refcounting */   \
    KafIntT firstTraceable{};       /* index of first traceable instruction */   \
    void *extra{};                                                           \
	_KAFCODE_DEF_THREAD_LOCAL_BYTECODE()                                     \
    char codeAdaptive[(_size)]{};                                             \
}

/* Bytecode object */
class KafCodeObject KAFCODE_DEF(1); // 140

// 143
#define CO_OPTIMIZED    0x0001
#define CO_NEWLOCALS    0x0002
#define CO_VARARGS      0x0004
#define CO_VARKEYWORDS  0x0008
#define CO_NESTED       0x0010
#define CO_GENERATOR    0x0020

#define CO_COROUTINE            0x0080
#define CO_ITERABLE_COROUTINE   0x0100
#define CO_ASYNC_GENERATOR      0x0200


 // 160
#define CO_FUTURE_DIVISION      0x20000
#define CO_FUTURE_ABSOLUTE_IMPORT 0x40000 /* do absolute imports by default */
#define CO_FUTURE_WITH_STATEMENT  0x80000
#define CO_FUTURE_PRINT_FUNCTION  0x100000
#define CO_FUTURE_UNICODE_LITERALS 0x200000

#define CO_FUTURE_BARRY_AS_BDFL  0x400000
#define CO_FUTURE_GENERATOR_STOP  0x800000
#define CO_FUTURE_ANNOTATIONS    0x1000000

#define CO_NO_MONITORING_EVENTS 0x2000000

#define CO_HAS_DOCSTRING 0x4000000 // 180


#define MAXBLOCKS 21

KAFAPI_DATA(KafTypeObject) _kafCodeType_; // 189
#define KAFCODE_CHECK(_op) KAF_IS_TYPE((_op), &_kafCodeType_)



static inline KafSizeT kafCode_getNumFree(KafCodeObject* _op) { // 212
	return _op->nFreeVars;
}

static inline KafIntT kafUnstableCode_getFirstFree(KafCodeObject* _op) { // 217
	return _op->nLocalsPlus - _op->nFreeVars;
}


KAFAPI_FUNC(KafIntT) kafCode_addr2Line(KafCodeObject*, KafIntT); // 243


// 247
#define KAF_FOREACH_CODE_EVENT(_v) \
    _v(Create)                 \
    _v(Destroy)

enum KafCodeEvent { // 274
#define KAF_DEF_EVENT(_op) Kaf_Code_Event_##_op,
	KAF_FOREACH_CODE_EVENT(KAF_DEF_EVENT)
#undef KAF_DEF_EVENT
};



typedef KafIntT(*KafCodeWatchCallback)(KafCodeEvent _event, KafCodeObject* _co); // 263


class Opaque {
public:
	KafIntT computedLine{};
	const uint8_t* loNext{};
	const uint8_t* limit{};
};

class KafCodeAddressRange { // 294
public:
	KafIntT start{};
	KafIntT end{};
	KafIntT line{};
	Opaque opaque{};
};
typedef KafCodeAddressRange LineOffsets;


KAFAPI_FUNC(KafIntT) _kafCode_checkLineNumber(KafIntT, KafCodeAddressRange*); // 329


KAFAPI_FUNC(KafObject*) _kafCode_constantKey(KafObject*); // 309

enum KafCodeLocationInfoKind { // 340
	KafCode_Location_Info_Short = 0,
	KafCode_Location_Info_One_Line0 = 10,
	KafCode_Location_Info_One_Line1 = 11,
	KafCode_Location_Info_One_Line2 = 12,
	KafCode_Location_Info_No_Columns = 13,

	KafCode_Location_Info_Long = 14,
	KafCode_Location_Info_None = 15

};
