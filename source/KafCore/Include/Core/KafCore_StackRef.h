#pragma once




#include "KafCore_ObjectDeferred.h"


















union KafStackRef { // 52
	uintptr_t bits{};
};

 // 57
#define KAF_TAG_DEFERRED (1)

#define KAF_TAG_PTR      ((uintptr_t)0)
#define KAF_TAG_BITS     ((uintptr_t)1)

static const KafStackRef _kafStackRefNull_ = { .bits = 0 | KAF_TAG_DEFERRED }; // 64
#define KAFSTACKREF_ISNULL(_stackRef) ((_stackRef).bits == _kafStackRefNull_.bits) // 65
#define KAFSTACKREF_TRUE KafStackRef({.bits = ((uintptr_t)&_kafTrueClass_) | KAF_TAG_DEFERRED }) // 66
#define KAFSTACKREF_FALSE KafStackRef({.bits = ((uintptr_t)&_kafFalseClass_) | KAF_TAG_DEFERRED }) // 67
#define KAFSTACKREF_NONE KafStackRef({.bits = ((uintptr_t)&_kafNoneClass_) | KAF_TAG_DEFERRED }) // 68


static inline KafObject* kafStackRef_asKafObjectBorrow(KafStackRef _stackRef) { // 70
	KafObject* cleared = ((KafObject*)((_stackRef).bits & (~KAF_TAG_BITS)));
	return cleared;
}

#define KAFSTACKREF_ISDEFERRED(_ref) (((_ref).bits & KAF_TAG_BITS) == KAF_TAG_DEFERRED) // 77

static inline KafObject* kafStackRef_asKafObjectSteal(KafStackRef _stackRef) { // 79
	if (KAFSTACKREF_ISDEFERRED(_stackRef)) {
		return KAF_NEWREF(kafStackRef_asKafObjectBorrow(_stackRef));
	}
	return kafStackRef_asKafObjectBorrow(_stackRef);
}

static inline KafStackRef _kafStackRef_fromKafObjectSteal(KafObject* _obj) { // 89
	KafUIntT tag = KAF_ISIMMORTAL(_obj) ? (KAF_TAG_DEFERRED) : KAF_TAG_PTR;
	return { .bits = ((uintptr_t)(_obj)) | tag };
}
#define KAFSTACKREF_FROMKAFOBJECTSTEAL(_obj) _kafStackRef_fromKafObjectSteal(KAFOBJECT_CAST(_obj))

static inline KafStackRef kafStackRef_fromKafObjectNew(KafObject* _obj) { // 100
	if (KAF_ISIMMORTAL(_obj) or _kafObject_hasDeferredRefCount(_obj)) {
		return { .bits = (uintptr_t)_obj | KAF_TAG_DEFERRED };
	}
	else {
		return { .bits = (uintptr_t)(KAF_NEWREF(_obj)) | KAF_TAG_PTR };
	}
}
#define KAFSTACKREF_FROMKAFOBJECTNEW(_obj) kafStackRef_fromKafObjectNew(KAFOBJECT_CAST(_obj))


static inline KafStackRef kafStackRef_fromKafObjectImmortal(KafObject *_obj) { // 122
	return { .bits = (uintptr_t)_obj | KAF_TAG_DEFERRED };
}
#define KAFSTACKREF_FROMKAFOBJECTIMMORTAL(_obj) kafStackRef_fromKafObjectImmortal(KAFOBJECT_CAST(_obj))


// 126
#define KAFSTACKREF_CLOSE(_ref)                                        \
    do {                                                            \
        KafStackRef closeTmp = (_ref);                             \
        if (!KAFSTACKREF_ISDEFERRED(closeTmp)) {                   \
            KAF_DECREF(kafStackRef_asKafObjectBorrow(closeTmp));     \
        }                                                           \
    } while (0)



static inline KafStackRef kafStackRef_dup(KafStackRef _stackRef) { // 135
	if (KAFSTACKREF_ISDEFERRED(_stackRef)) {
		return _stackRef;
	}
	KAF_INCREF(kafStackRef_asKafObjectBorrow(_stackRef));
	return _stackRef;
}



#define KAFSTACKREF_CLOSE_SPECIALIZED(_stackref, _dealloc) \
    _kaf_decrefSpecialized(kafStackRef_asKafObjectBorrow(_stackref), _dealloc)



#define KAFSTACKREF_IS(_a, _b) ((_a).bits == (_b).bits) // 195


#define KAFSTACKREF_ASKAFOBJECTNEW(_stackref) KAF_NEWREF(kafStackRef_asKafObjectBorrow(_stackref)) // 189

#define KAFSTACKREF_TYPE(_stackref) KAF_TYPE(kafStackRef_asKafObjectBorrow(_stackref)) // 191






// 193
#define KAFSTACKREF_CLEAR(_op) \
    do { \
        KafStackRef *_tmp_op_ptr = &(_op); \
        KafStackRef _tmp_old_op = (*_tmp_op_ptr); \
        if (!KAFSTACKREF_ISNULL(_tmp_old_op)) { \
            *_tmp_op_ptr = _kafStackRefNull_; \
            KAFSTACKREF_CLOSE(_tmp_old_op); \
        } \
    } while (0)



 // 203
#define KAFSTACKREF_XCLOSE(_stackref) \
    do {                            \
        KafStackRef _tmp = (_stackref); \
        if (!KAFSTACKREF_ISNULL(_tmp)) { \
            KAFSTACKREF_CLOSE(_tmp); \
        } \
    } while (0);






