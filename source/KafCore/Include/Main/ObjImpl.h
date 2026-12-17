#pragma once


static inline KafUSizeT _kafObject_size(KafTypeObject* _type) { // 5
	return KAF_STATIC_CAST(KafUSizeT, _type->basicSize);
}

KAFAPI_FUNC(KafIntT) kafObject_isGC(KafObject*); // 78

KAFAPI_FUNC(KafObject*) kafObject_init(KafObject*, KafTypeObject*); // 117
KAFAPI_FUNC(KafVarObject*) kafObject_initVar(KafVarObject*, KafTypeObject*, KafSizeT); // 118

KAFAPI_FUNC(KafObject*) kafObject_new(KafTypeObject*); // 127

#define KAFOBJECT_NEW(_type, _typeObj) ((_type *)kafObject_new(_typeObj)) // 130


#define KAFTYPE_IS_GC(_t) kafType_hasFeature(_t, KAF_TPFLAGS_HAVE_GC) // 157

KAFAPI_FUNC(KafVarObject*) _kafObject_gcResize(KafVarObject*, KafSizeT); // 159
#define KAFOBJECT_GC_RESIZE(_type, _op, _n) \
                ( (_type *) _kafObject_gcResize(KAFVAROBJECT_CAST(_op), (_n)) )


KAFAPI_FUNC(KafObject*) kafObject_gcNew(KafTypeObject* _tp); // 165
KAFAPI_FUNC(KafVarObject*) kafObject_gcNewVar(KafTypeObject*, KafSizeT); // 166

KAFAPI_FUNC(void) kafObject_gcTrack(void*); // 171


KAFAPI_FUNC(void) kafObject_gcUnTrack(void*); // 176

KAFAPI_FUNC(void) kafObject_gcDel(void*); // 178

#define KAFOBJECT_GC_NEW(_type, _typeObj) KAF_CAST(_type*, kafObject_gcNew(_typeObj)) // 180
#define KAFOBJECT_GC_NEWVAR(_type, _typeObj, _n) KAF_CAST(_type*, kafObject_gcNewVar((_typeObj), (_n))) // 181


 // 193
#define KAF_VISIT(_op)                                                    \
    do {                                                                \
        if (_op) {                                                       \
            KafIntT vret = visit(KAFOBJECT_CAST(_op), arg);                  \
            if (vret)                                                   \
                return vret;                                            \
        }                                                               \
    } while (0)








/* -------------------------------------------------------------------------------------------------------------------------- */






static inline KafUSizeT kafObject_varSize(KafTypeObject* _type, KafSizeT _nItems) { // 23
	KafUSizeT size = KAF_STATIC_CAST(KafUSizeT, _type->basicSize);
	size += KAF_STATIC_CAST(KafUSizeT, _nItems) * KAF_STATIC_CAST(KafUSizeT, _type->itemSize);
	return KAF_SIZE_ROUND_UP(size, SIZEOF_VOID_P);
}








typedef KafIntT (*GCVisitObjectsT)(KafObject*, void*); // 103
