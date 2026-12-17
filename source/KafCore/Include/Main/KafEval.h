#pragma once




KAFAPI_FUNC(KafObject*) kafEval_evalCode(KafObject*, KafObject*, KafObject*); // 10

KAFAPI_FUNC(KafObject*) kafEval_evalCodeEx(KafObject*, KafObject*, KafObject*,
	KafObject* const*, KafIntT, KafObject* const*, KafIntT,
	KafObject* const*, KafIntT, KafObject*, KafObject*);

KAFAPI_FUNC(KafObject*) kafEval_getBuiltins(); // 20
KAFAPI_FUNC(KafObject*) kafEval_getGlobals(); // 21

KAFAPI_FUNC(KafIntT) kaf_makePendingCalls(); // 30







KAFAPI_FUNC(KafThread*) kafEval_saveThread(); // 111
KAFAPI_FUNC(void) kafEval_restoreThread(KafThread*); // 112

KAFAPI_FUNC(void) kafEval_acquireThread(KafThread*); // 116
KAFAPI_FUNC(void) kafEval_releaseThread(KafThread*); // 117

 // 119
#define KAF_BEGIN_ALLOW_THREADS { \
                        KafThread *_save; \
                        _save = kafEval_saveThread();
#define KAF_BLOCK_THREADS        kafEval_restoreThread(_save);
#define KAF_UNBLOCK_THREADS      _save = kafEval_saveThread();
#define KAF_END_ALLOW_THREADS    kafEval_restoreThread(_save); \
                 }



 // 127
/* Masks and values used by FORMAT_VALUE opcode. */
#define FVC_MASK      0x3
#define FVC_NONE      0x0
#define FVC_STR       0x1
#define FVC_REPR      0x2
#define FVC_ASCII     0x3
#define FVS_MASK      0x4
#define FVS_HAVE_SPEC 0x4


/* Special methods used by LOAD_SPECIAL */
#define SPECIAL___ENTER__   0
#define SPECIAL___EXIT__    1
#define SPECIAL___AENTER__  2
#define SPECIAL___AEXIT__   3
#define SPECIAL_MAX   3


/* ----------------------------------------------------------------------------------------------------- */





KAFAPI_FUNC(KafIntT) kafEval_mergeCompilerFlags(KafCompilerFlags*); // 13

KAFAPI_FUNC(KafObject*) kafEval_evalFrameDefault(KafThread*, class KafInterpreterFrame*, KafIntT); // 15



KAFAPI_FUNC(KafIntT) _kafEval_sliceIndex(KafObject*, KafSizeT*); // 24
