#include "kaf.h"

#include "KafCore_Long.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"




static KafObject* bool_repr(KafObject* _self) { // 13
	return _self == KAF_TRUE ? &KAF_STR(True) : &KAF_STR(False);
}


KafObject* kafBool_fromLong(long _ok) { // 21
	return _ok ? KAF_TRUE : KAF_FALSE;
}



static KafObject* bool_vectorCall(KafObject* _type, KafObject* const* _args,
	KafUSizeT _nargsf, KafObject* _kwnames) { // 44
	long ok = 0;
	if (!_KAFARG_NOKWNAMES("منطق", _kwnames)) {
		return nullptr;
	}

	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (!_KAFARG_CHECKPOSITIONAL("منطق", nargs, 0, 1)) {
		return nullptr;
	}

	if (nargs) {
		ok = kafObject_isTrue(_args[0]);
		if (ok < 0) {
			return nullptr;
		}
	}
	return kafBool_fromLong(ok);
}

static KafObject* bool_and(KafObject* _a, KafObject* _b) { // 86
	if (!KAFBOOL_CHECK(_a) or !KAFBOOL_CHECK(_b))
		return _kafLongType_.asNumber->and_(_a, _b);
	return kafBool_fromLong((_a == KAF_TRUE) & (_b == KAF_TRUE));
}

static KafObject* bool_or(KafObject* _a, KafObject* _b) {
	if (!KAFBOOL_CHECK(_a) or !KAFBOOL_CHECK(_b))
		return _kafLongType_.asNumber->or_(_a, _b);
	return kafBool_fromLong((_a == KAF_TRUE) | (_b == KAF_TRUE));
}

static KafObject* bool_xor(KafObject* _a, KafObject* _b) { // 102
	if (!KAFBOOL_CHECK(_a) or !KAFBOOL_CHECK(_b))
		return _kafLongType_.asNumber->xor_(_a, _b);
	return kafBool_fromLong((_a == KAF_TRUE) ^ (_b == KAF_TRUE));
}

static KafNumberMethods _boolAsNumber_ = { // 122
	//.invert = (UnaryFunc)bool_invert, // depricated
	.and_ = bool_and,
	.xor_ = bool_xor,
	.or_ = bool_or,
};

KafTypeObject _kafBoolType_ = { // 171
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "منطق",
	.basicSize = offsetof(KafLongObject, longValue.digit),
	.itemSize = sizeof(digit),
	.repr = bool_repr,
	.asNumber = &_boolAsNumber_,
	.flags = KAF_TPFLAGS_DEFAULT,
	.base = &_kafLongType_,
	.vectorCall = bool_vectorCall,
};

KafLongObject _kafFalseClass_ = { // 215
	KAFOBJECT_HEAD_INIT(&_kafBoolType_),
	{
		.tag = KAFLONG_FALSE_TAG,
		.digit = {0},
	}
};

KafLongObject _kafTrueClass_ = { // 222
	KAFOBJECT_HEAD_INIT(&_kafBoolType_),
	{
		.tag = KAFLONG_TRUE_TAG,
		.digit = {1},
	}
};
