#pragma once



KAFAPI_FUNC(void) kafErr_setObject(KafObject*, KafObject*); // 10
KAFAPI_FUNC(void) kafErr_setString(KafObject*, const char*); // 11


KAFAPI_FUNC(KafObject*) kafErr_occurred(void); // 15
KAFAPI_FUNC(void) kafErr_clear(void); // 16
KAFAPI_FUNC(void) kafErr_fetch(KafObject**, KafObject**, KafObject**); // 17
KAFAPI_FUNC(void) kafErr_restore(KafObject*, KafObject*, KafObject*); // 18
KAFAPI_FUNC(KafObject*) kafErr_getRaisedException(void); // 19
KAFAPI_FUNC(void) kafErr_setRaisedException(KafObject*); // 20
KAFAPI_FUNC(void) kafErr_setHandledException(KafObject*); // 23

KAFAPI_FUNC(void) KAF_NO_RETURN kaf_fatalError(const char* _msg); // 35

KAFAPI_FUNC(KafIntT) kafErr_givenExceptionMatches(KafObject*, KafObject*); // 38
KAFAPI_FUNC(KafIntT) kafErr_exceptionMatches(KafObject*); // 39

KAFAPI_FUNC(KafIntT) kafException_setTraceback(KafObject*, KafObject*); // 43
KAFAPI_FUNC(KafObject*) kafException_getTraceback(KafObject*); // 44

KAFAPI_FUNC(KafObject*) kafException_getCause(KafObject*); // 47
KAFAPI_FUNC(void) kafException_setCause(KafObject*, KafObject*); // 48

KAFAPI_FUNC(KafObject*) kafException_getContext(KafObject*); // 51
KAFAPI_FUNC(void) kafException_setContext(KafObject*, KafObject*); // 52


// 60
#define KAFEXCEPTIONCLASS_CHECK(_x)  (KAFTYPE_CHECK(_x)	\
			and KAFTYPE_FASTSUBCLASS((KafTypeObject*)(_x), KAF_TPFLAGS_BASE_EXC_SUBCLASS))

 // 64
#define KAFEXCEPTIONINSTANCE_CHECK(_x)                    \
    KAFTYPE_FASTSUBCLASS(KAF_TYPE(_x), KAF_TPFLAGS_BASE_EXC_SUBCLASS)

#define KAFEXCEPTIONINSTANCE_CLASS(_x) KAFOBJECT_CAST(KAF_TYPE(_x))

// 71
#define KAFBASEEXCEPTIONGROUP_CHECK(x)                   \
    KAFOBJECT_TYPECHECK((x), (KafTypeObject*)_kafExcBaseExceptionGroup_)

KAFAPI_DATA(KafObject*) _kafExcBaseException_; // 76
KAFAPI_DATA(KafObject*) _kafExcException_; // 77
KAFAPI_DATA(KafObject*) _kafExcBaseExceptionGroup_; // 77

KAFAPI_DATA(KafObject*) _kafExcStopAsyncIteration_; // 80

KAFAPI_DATA(KafObject*) _kafExcStopIteration_; // 82
KAFAPI_DATA(KafObject*) _kafExcAttributeError_; // 88
KAFAPI_DATA(KafObject*) _kafExcOSError_; // 92
KAFAPI_DATA(KafObject*) _kafExcImportError_; // 93

KAFAPI_DATA(KafObject*) _kafExcIndexError_; // 97
KAFAPI_DATA(KafObject*) _kafExcKeyError_; // 98



KAFAPI_DATA(KafObject*) _kafExcNameError_; // 101
KAFAPI_DATA(KafObject*) _kafExcOverflowError_; // 102
KAFAPI_DATA(KafObject*) _kafExcRuntimeError_; // 103
KAFAPI_DATA(KafObject*) _kafExcNotImplementedError; // 107
KAFAPI_DATA(KafObject*) _kafExcSyntaxError_; // 108
KAFAPI_DATA(KafObject*) _kafExcIndentationError_; // 109
KAFAPI_DATA(KafObject*) _kafExcSystemError_; // 112
KAFAPI_DATA(KafObject*) _kafExcSystemExit_; // 113
KAFAPI_DATA(KafObject*) _kafExcTypeError_; // 114

KAFAPI_DATA(KafObject*) _kafExcUnicodeEncodeError_; // 117

KAFAPI_DATA(KafObject*) _kafExcValueError_; // 120

KAFAPI_DATA(KafObject*) _kafExcBlockingIOError_; // 124


KAFAPI_FUNC(KafObject*) kafErr_setFromErrnoWithFilenameObject(KafObject*, KafObject*);
KAFAPI_FUNC(KafObject*) kafErr_setFromErrnoWithFilenameObjects(KafObject*, KafObject*, KafObject*);


KAFAPI_FUNC(KafObject*) kafErr_format(KafObject*, const char*, ...); // 180



#ifdef _WINDOWS // 192

KAFAPI_FUNC(KafObject*) kafErr_setExcFromWindowsErrWithFilenameObject(
	KafObject*, KafIntT, KafObject*);
KAFAPI_FUNC(KafObject*) kafErr_setExcFromWindowsErrWithFilenameObjects(
	KafObject*, KafIntT, KafObject*, KafObject*);

#endif /* _WINDOWS */ // 210



KAFAPI_FUNC(KafObject*) kafErr_setImportError(KafObject*, KafObject*, KafObject*); // 217


KAFAPI_FUNC(KafObject*) kafErr_newException(const char*, KafObject*, KafObject*); // 229



KAFAPI_FUNC(KafIntT) kafUnicodeEncodeError_setStart(KafObject*, KafSizeT); // 285

KAFAPI_FUNC(KafIntT) kafUnicodeEncodeError_setEnd(KafObject*, KafSizeT); // 297


KAFAPI_FUNC(KafIntT) kafUnicodeEncodeError_setReason(KafObject*, const char*); // 308


// 320
KAFAPI_FUNC(KafIntT) kafOS_snprintf(char*, KafUSizeT, const char*, ...)
KAF_GCC_ATTRIBUTE((format(printf, 3, 4)));
KAFAPI_FUNC(KafIntT) kafOS_vsnprintf(char*, KafUSizeT, const char*, va_list)
KAF_GCC_ATTRIBUTE((format(printf, 3, 0)));



/* --------------------------------------------------------------------------------- */

 // 8
#define KAFEXCEPTION_HEAD KAFOBJECT_HEAD; KafObject *dict{};\
             KafObject *args{}; KafObject *notes{}; KafObject *traceback{};\
             KafObject *context{}; KafObject *cause{};\
             char suppressContext{};

class KafBaseExceptionObject { // 13
public:
	KAFEXCEPTION_HEAD;
};

class KafBaseExceptionGroupObject { // 17
public:
	KAFEXCEPTION_HEAD;
	KafObject* msg{};
	KafObject* excs{};
};

class KafSyntaxErrorObject { // 23
public:
	KAFEXCEPTION_HEAD;
	KafObject* msg{};
	KafObject* filename{};
	KafObject* lineno{};
	KafObject* offset{};
	KafObject* endLineno{};
	KafObject* endOffset{};
	KafObject* text{};
	KafObject* printFileAndLine{};
};



class KafImportErrorObject { // 35
public:
	KAFEXCEPTION_HEAD;
	KafObject* msg{};
	KafObject* name{};
	KafObject* path{};
	KafObject* nameFrom{};
};


class KafUnicodeErrorObject { // 43
public:
	KAFEXCEPTION_HEAD;
	KafObject* encoding{};
	KafObject* object{};
	KafSizeT start{};
	KafSizeT end{};
	KafObject* reason{};
};


class KafSystemExitObject { // 52
public:
	KAFEXCEPTION_HEAD;
	KafObject* code{};
};

class KafOSErrorObject { // 57
public:
	KAFEXCEPTION_HEAD;
	KafObject* myErrno{};
	KafObject* strError{};
	KafObject* fileName{};
	KafObject* fileName2{};
#ifdef _WINDOWS
	KafObject* winError{};
#endif
	KafSizeT written{};
};


class KafStopIterationObject { // 69
public:
	KAFEXCEPTION_HEAD;
	KafObject* value{};
};

class KafNameErrorObject { // 74
public:
	KAFEXCEPTION_HEAD;
	KafObject* name{};
};

class KafAttributeErrorObject { // 79
public:
	KAFEXCEPTION_HEAD;
	KafObject* obj{};
	KafObject* name{};
};




KAFAPI_FUNC(void) _kafErr_chainExceptions1(KafObject*); // 93


KAFAPI_FUNC(void) kafErr_rangedSyntaxLocationObject(KafObject*, KafIntT,
	KafIntT, KafIntT, KafIntT); // 112


KAFAPI_FUNC(KafObject*) kafErr_programTextObject(KafObject*, KafIntT); // 119
