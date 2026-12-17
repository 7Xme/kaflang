#pragma once



KAFAPI_DATA(KafTypeObject) _kafFloatType_; // 14

// 16
#define KAFFLOAT_CHECK(_op) KAFOBJECT_TYPECHECK(_op, &_kafFloatType_)
#define KAFFLOAT_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafFloatType_)



KAFAPI_FUNC(KafObject*) kafFloat_fromString(KafObject*); // 36

KAFAPI_FUNC(KafObject*) kafFloat_fromDouble(double); // 39






KAFAPI_FUNC(double) kafFloat_asDouble(KafObject*); // 43


/*----------------------------------------------------------------------------------------------------------------------------------------------------------------*/

class KafFloatObject { // 5
public:
	KAFOBJECT_HEAD;
	double val{};
};


#define KAFFLOAT_CAST(_op) (KAF_CAST(KafFloatObject*, _op)) // 10

static inline double _kafFloat_asDouble(KafObject* _op) { // 15
	return KAFFLOAT_CAST(_op)->val;
}
#define KAFFLOAT_AS_DOUBLE(_op) _kafFloat_asDouble(KAFOBJECT_CAST(_op))

KAFAPI_FUNC(KafIntT) kafFloat_pack8(double, char*, KafIntT); // 23

KAFAPI_FUNC(double) kafFloat_unpack8(const char*, KafIntT); // 27




















