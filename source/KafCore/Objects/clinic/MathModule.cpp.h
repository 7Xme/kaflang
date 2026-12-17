
#include "KafCore_ModSupport.h"


#define MATH_GCD_METHODDEF    \
    {"قم_اكبر", KAF_CPPFUNCTION_CAST(math_gcd), METHOD_FASTCALL},

static KafObject* math_gcdImpl(KafObject*, KafObject* const*, KafSizeT);

static KafObject* math_gcd(KafObject* _module,
	KafObject* const* _args, KafSizeT _nArgs) { // 23
	KafObject* returnValue{};
	KafObject* const* __clinicArgs{};
	KafSizeT argsLength{};

	__clinicArgs = _args;
	argsLength = _nArgs;
	returnValue = math_gcdImpl(_module, __clinicArgs, argsLength);
	return returnValue;
}

#define MATH_LCM_METHODDEF    \
    {"قم_اصغر", KAF_CPPFUNCTION_CAST(math_lcm), METHOD_FASTCALL},

static KafObject* math_lcmImpl(KafObject*, KafObject* const*, KafSizeT);

static KafObject* math_lcm(KafObject* _module,
	KafObject* const* _args, KafSizeT _nArgs) { // 52
	KafObject* returnValue{};
	KafObject* const* __clinicArgs{};
	KafSizeT argsLength{};

	__clinicArgs = _args;
	argsLength = _nArgs;
	returnValue = math_lcmImpl(_module, __clinicArgs, argsLength);

	return returnValue;
}





// 77
#define MATH_CEIL_METHODDEF    \
    {"حد_اعلى", (KafCPPFunction)math_ceil, METHOD_O},

// 88
#define MATH_FLOOR_METHODDEF    \
    {"حد_ادنى", (KafCPPFunction)math_floor, METHOD_O},


// 119
#define MATH_FACTORIAL_METHODDEF    \
    {"المضروب", (KafCPPFunction)math_factorial, METHOD_O},

// 388
#define MATH_DIST_METHODDEF    \
    {"مسافة", KAF_CPPFUNCTION_CAST(math_dist), METHOD_FASTCALL},

static KafObject* math_distImpl(KafObject* , KafObject* , KafObject* ); // 334

static KafObject* math_dist(KafObject* _module, KafObject* const* _args, KafSizeT _nArgs) { // 337
	KafObject* returnValue = nullptr;
	KafObject* p{};
	KafObject* q{};

	if (!_KAFARG_CHECKPOSITIONAL("مسافة", _nArgs, 2, 2)) {
		goto exit;
	}
	p = _args[0];
	q = _args[1];
	returnValue = math_distImpl(_module, p, q);

exit:
	return returnValue;
}

// 445
#define MATH_DEGREES_METHODDEF    \
    {"درجة", (KafCPPFunction)math_degrees, METHOD_O},

static KafObject* math_degreesImpl(KafObject* , double ); // 449

static KafObject* math_degrees(KafObject* _module, KafObject* _arg) { // 452
	KafObject* returnValue = nullptr;
	double x{};

	if (KAFFLOAT_CHECKEXACT(_arg)) {
		x = KAFFLOAT_AS_DOUBLE(_arg);
	}
	else
	{
		x = kafFloat_asDouble(_arg);
		if (x == -1.0 and kafErr_occurred()) {
			goto exit;
		}
	}
	returnValue = math_degreesImpl(_module, x);

exit:
	return returnValue;
}

// 479
#define MATH_RADIANS_METHODDEF    \
    {"راديان", (KafCPPFunction)math_radians, METHOD_O},


static KafObject* math_radiansImpl(KafObject* , double ); // 483

static KafObject* math_radians(KafObject* _module, KafObject* _arg) { // 486
	KafObject* returnValue = nullptr;
	double x{};

	if (KAFFLOAT_CHECKEXACT(_arg)) {
		x = KAFFLOAT_AS_DOUBLE(_arg);
	}
	else
	{
		x = kafFloat_asDouble(_arg);
		if (x == -1.0 and kafErr_occurred()) {
			goto exit;
		}
	}
	returnValue = math_radiansImpl(_module, x);

exit:
	return returnValue;
}

