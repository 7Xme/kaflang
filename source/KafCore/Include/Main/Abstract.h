#pragma once


KAFAPI_FUNC(KafObject*) kafObject_callOneArg(KafObject*, KafObject*); // 59

KAFAPI_FUNC(KafObject*) kafObject_callNoArgs(KafObject*); // 189

KAFAPI_FUNC(KafObject*) kafObject_call(KafObject*, KafObject*, KafObject*); // 201

KAFAPI_FUNC(KafObject*) kafObject_callObject(KafObject*, KafObject*); // 212

KAFAPI_FUNC(KafObject*) kafObject_callFunction(KafObject*, const char*, ...); // 225

KAFAPI_FUNC(KafObject*) kafObject_callMethod(KafObject*, const char*, const char*, ...); // 237

KAFAPI_FUNC(KafObject*) kafObject_callFunctionObjArgs(KafObject* _callable, ...); // 249

KAFAPI_FUNC(KafObject*) kafObject_callMethodObjArgs(KafObject*, KafObject*, ...); // 260

KAFAPI_FUNC(KafObject*) kafVectorCall_call(KafObject*, KafObject*, KafObject*); // 273

// 276
#define KAF_VECTORCALL_ARGUMENTS_OFFSET \
    (KAF_STATIC_CAST(KafUSizeT, 1) << (8 * sizeof(KafUSizeT) - 1))

KAFAPI_FUNC(KafObject*) kafObject_vectorCall(KafObject*, KafObject* const*, KafUSizeT, KafObject*); // 280


KAFAPI_FUNC(KafObject*) kafObject_vectorCallMethod(KafObject*, KafObject* const*, KafUSizeT, KafObject*); // 287


KAFAPI_FUNC(KafObject*) kafObject_type(KafObject*); // 328

KAFAPI_FUNC(KafSizeT) kafObject_size(KafObject*); // 337


#undef KAFOBJECT_LENGTH
KAFAPI_FUNC(KafSizeT) kafObject_length(KafObject*); // 342
#define KAFOBJECT_LENGTH kafObject_size


KAFAPI_FUNC(KafObject*) kafObject_getItem(KafObject*, KafObject*); // 349


KAFAPI_FUNC(KafIntT) kafObject_setItem(KafObject*, KafObject*, KafObject*); // 357

KAFAPI_FUNC(KafIntT) kafObject_delItem(KafObject*, KafObject*); // 369

KAFAPI_FUNC(KafObject*) kafObject_format(KafObject*, KafObject*); // 374

KAFAPI_FUNC(KafObject*) kafObject_getIter(KafObject*); // 383

KAFAPI_FUNC(KafIntT) kafIter_check(KafObject*); // 393

KAFAPI_FUNC(KafObject*) kafIter_next(KafObject*); // 417


KAFAPI_FUNC(KafIntT) kafNumber_check(KafObject*); // 438

KAFAPI_FUNC(KafObject*) kafNumber_add(KafObject*, KafObject*); // 443
KAFAPI_FUNC(KafObject*) kafNumber_subtract(KafObject*, KafObject*); // 448

KAFAPI_FUNC(KafObject*) kafNumber_multiply(KafObject*, KafObject*); // 453
KAFAPI_FUNC(KafObject*) kafNumber_floorDivide(KafObject*, KafObject*); // 464
KAFAPI_FUNC(KafObject*) kafNumber_trueDivide(KafObject*, KafObject*); // 470
KAFAPI_FUNC(KafObject*) kafNumber_remainder(KafObject*, KafObject*); // 475
KAFAPI_FUNC(KafObject*) kafNumber_divmod(KafObject*, KafObject*); // 482
KAFAPI_FUNC(KafObject*) kafNumber_power(KafObject*, KafObject*, KafObject*); // 488


// this funcs in Abstract.cpp alter-line: 1361
KAFAPI_FUNC(KafObject*) kafNumber_negative(KafObject*); // 494
KAFAPI_FUNC(KafObject*) kafNumber_positive(KafObject*); // 499
KAFAPI_FUNC(KafObject*) kafNumber_absolute(KafObject*); // 504
KAFAPI_FUNC(KafObject*) kafNumber_invert(KafObject*); // 509
KAFAPI_FUNC(KafObject*) kafNumber_lshift(KafObject*, KafObject*); // 514
KAFAPI_FUNC(KafObject*) kafNumber_rshift(KafObject*, KafObject*); // 520
KAFAPI_FUNC(KafObject*) kafNumber_and(KafObject*, KafObject*); // 526
KAFAPI_FUNC(KafObject*) kafNumber_xor(KafObject*, KafObject*); // 531
KAFAPI_FUNC(KafObject*) kafNumber_or(KafObject*, KafObject*); // 537

KAFAPI_FUNC(KafIntT) kafIndex_check(KafObject*); // 541
KAFAPI_FUNC(KafObject*) kafNumber_index(KafObject*); // 545

KAFAPI_FUNC(KafSizeT) kafNumber_asSizeT(KafObject*, KafObject*); // 553

KAFAPI_FUNC(KafObject*) kafNumber_float(KafObject* o); // 565

KAFAPI_FUNC(KafObject*) kafNumber_inPlaceAdd(KafObject*, KafObject*); // 574
KAFAPI_FUNC(KafObject*) kafNumber_inPlaceSubtract(KafObject*, KafObject*); // 580
KAFAPI_FUNC(KafObject*) kafNumber_inPlaceMultiply(KafObject*, KafObject*); // 586
KAFAPI_FUNC(KafObject*) kafNumber_inPlaceFloorDivide(KafObject*, KafObject*); // 597
KAFAPI_FUNC(KafObject*) kafNumber_inPlaceTrueDivide(KafObject*, KafObject*); // 604
KAFAPI_FUNC(KafObject*) kafNumber_inPlaceRemainder(KafObject*, KafObject*); // 611
KAFAPI_FUNC(KafObject*) kafNumber_inPlaceLshift(KafObject*, KafObject*); // 625
KAFAPI_FUNC(KafObject*) kafNumber_inPlaceRshift(KafObject*, KafObject*); // 631
KAFAPI_FUNC(KafObject*) kafNumber_inPlaceAnd(KafObject*, KafObject*); // 637
KAFAPI_FUNC(KafObject*) kafNumber_inPlaceXor(KafObject*, KafObject*); // 643
KAFAPI_FUNC(KafObject*) kafNumber_inPlaceOr(KafObject*, KafObject*); // 649

KAFAPI_FUNC(KafObject*) kafNumber_toBase(KafObject*, KafIntT, KafIntT); // 655

KAFAPI_FUNC(KafIntT) kafSequence_check(KafObject*); // 664

KAFAPI_FUNC(KafSizeT) kafSequence_size(KafObject*); // 667

KAFAPI_FUNC(KafObject*) kafSequence_getItem(KafObject*, KafSizeT); // 689

KAFAPI_FUNC(KafIntT) kafSequence_setItem(KafObject*, KafSizeT, KafObject*); // 700

KAFAPI_FUNC(KafIntT) kafSequence_delItem(KafObject*, KafSizeT); // 705

KAFAPI_FUNC(KafObject*) kafSequence_tuple(KafObject*); // 723

KAFAPI_FUNC(KafObject*) kafSequence_list(KafObject*); // 727

KAFAPI_FUNC(KafObject*) kafSequence_fast(KafObject*, const char*); // 736


// 740
#define KAFSEQUENCE_FAST_GET_SIZE(o) \
    (KAFLIST_CHECK(o) ? KAFLIST_GET_SIZE(o) : KAFTUPLE_GET_SIZE(o))


 // 750
#define KAFSEQUENCE_FAST_ITEMS(sf) \
    (KAFLIST_CHECK(sf) ? ((KafListObject *)(sf))->item \
                      : ((KafTupleObject *)(sf))->item)


KAFAPI_FUNC(KafIntT) kafSequence_contains(KafObject*, KafObject*); // 765


KAFAPI_FUNC(KafIntT) kafMapping_check(KafObject*); // 806

KAFAPI_FUNC(KafSizeT) kafMapping_size(KafObject*); // 810

#define KAFMAPPING_DELITEM(_o, _k) kafObject_delItem(_o, _k) // 836

KAFAPI_FUNC(KafObject*) kafMapping_keys(KafObject*); // 867

KAFAPI_FUNC(KafIntT) kafMapping_getOptionalItem(KafObject*, KafObject*, KafObject**); // 895

KAFAPI_FUNC(KafIntT) kafMapping_setItemString(KafObject*, const char*, KafObject*); // 903

KAFAPI_FUNC(KafIntT) kafObject_isInstance(KafObject*, KafObject*); // 907

KAFAPI_FUNC(KafIntT) kafObject_isSubclass(KafObject*, KafObject*); // 910

/* ------------------------------------------------------------------------------------- */



KAFAPI_FUNC(KafObject*) _kafStack_asDict(KafObject* const*, KafObject*); // 24

static inline KafSizeT _kafVectorCall_nArgs(KafUSizeT _n) { // 32
	return _n & ~KAF_VECTORCALL_ARGUMENTS_OFFSET;
}
#define KAFVECTORCALL_NARGS(_n) _kafVectorCall_nArgs(_n)


KAFAPI_FUNC(VectorCallFunc) kafVectorCall_function(KafObject*); // 39

KAFAPI_FUNC(KafObject*) kafObject_vectorCallDict(KafObject*, KafObject* const*, KafUSizeT, KafObject*); // 53


static inline KafObject* kafObject_callMethodNoArgs(KafObject* _self, KafObject* _name) { // 61
	KafUSizeT nargsf = 1 | KAF_VECTORCALL_ARGUMENTS_OFFSET;
	return kafObject_vectorCallMethod(_name, &_self, nargsf, nullptr);
}

static inline KafObject* kafObject_callMethodOneArg(KafObject* _self,
	KafObject* _name, KafObject* _arg) { // 68
	KafObject* args[2] = { _self, _arg };
	KafUSizeT nargsf = 2 | KAF_VECTORCALL_ARGUMENTS_OFFSET;
	return kafObject_vectorCallMethod(_name, args, nargsf, nullptr);
}


KAFAPI_FUNC(KafSizeT) kafObject_lengthHint(KafObject*, KafSizeT); // 80
