#pragma once

#include "KafCore_Frame.h"










#define KAFGENOBJECT_HEAD(prefix)                                           \
    KAFOBJECT_HEAD;                                                           \
    /* List of weak reference. */                                           \
    KafObject *prefix##WeakRefList;                                         \
    /* Name of the generator. */                                            \
    KafObject *prefix##Name;                                                \
    /* Qualified name of the generator. */                                  \
    KafObject *prefix##Qualname;                                            \
    KafErrStackItem prefix##ExcState;                                    \
    KafObject *prefix##OriginOrFinalizer;                                 \
    char prefix##HooksInited;                                             \
    char prefix##Closed;                                                   \
    char prefix##RunningAsync;                                            \
    /* The frame */                                                         \
    int8_t prefix##FrameState;                                            \
    KafInterpreterFrame prefix##IFrame;                             \


class KafGenObject {
public:
	KAFGENOBJECT_HEAD(gi)
};
class KafCoroObject {
public:
	KAFGENOBJECT_HEAD(cr)
};
class KafAsyncGenObject {
public:
	KAFGENOBJECT_HEAD(ag)
};



static inline KafGenObject* _kafGen_getGeneratorFromFrame(KafInterpreterFrame* _frame) {
	KafUSizeT offsetInGen = offsetof(KafGenObject, giIFrame);
	return (KafGenObject*)(((char*)_frame) - offsetInGen);
}




KAFAPI_FUNC(KafIntT) _kafGen_setStopIterationValue(KafObject*); // 59
