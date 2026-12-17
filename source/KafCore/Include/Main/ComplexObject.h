#pragma once


KAFAPI_DATA(KafTypeObject) _kafComplexType_;


#define KAFCOMPLEX_CHECK(_op) KAFOBJECT_TYPECHECK((_op), &_kafComplexType_) // 13
#define KAFCOMPLEX_CHECKEXACT(_op) KAF_IS_TYPE((_op), &_kafComplexType_)

/*-----------------------------------------------------------------------------------------------------*/

class KafComplex { // 5
public:
	double real{};
	double imag{};
};


class KafComplexObject { // 26
public:
	KAFOBJECT_HEAD;
	KafComplex cVal{};
};



KAFAPI_FUNC(KafComplex) kafComplex_asCComplex(KafObject*); // 33
