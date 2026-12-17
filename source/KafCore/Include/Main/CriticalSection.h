#pragma once


typedef class KafCriticalSection KafCriticalSection; // 70
typedef class KafCriticalSection2 KafCriticalSection2; // 71

KAFAPI_FUNC(void) kafCriticalSection_begin(KafCriticalSection*, KafObject*); // 73

KAFAPI_FUNC(void) kafCriticalSection_end(KafCriticalSection*); // 76

//KAFAPI_FUNC(void) kafCriticalSection2_begin(KafCriticalSection2*, KafObject*, KafObject*); // 79

//KAFAPI_FUNC(void) kafCriticalSection2_end(KafCriticalSection2*); // 82



class KafCriticalSection { // 98
public:
	uintptr_t prev{};
	KafMutex* mutex{};
};



class KafCriticalSection2 { // 110
public:
	KafCriticalSection base{};
	KafMutex* mutex2{};
};





#define KAF_BEGIN_CRITICAL_SECTION(op)                                  \
    {                                                                   \
        KafCriticalSection critSec{};                                       \
        kafCriticalSection_begin(&critSec, KAFOBJECT_CAST(op))

#define KAF_END_CRITICAL_SECTION()                                      \
        kafCriticalSection_end(&critSec);                                 \
    }

#define KAF_BEGIN_CRITICAL_SECTION2(a, b)                               \
    {                                                                   \
        KafCriticalSection2 critSec2{};                                     \
        /*kafCriticalSection2_begin(&critSec2, KAFOBJECT_CAST(a), KAFOBJECT_CAST(b))*/

#define KAF_END_CRITICAL_SECTION2()                                     \
        /*kafCriticalSection2_end(&critSec2);*/                               \
    }


