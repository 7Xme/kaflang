#pragma once



#define _SIZEOF_KAFTIME_T 8 // 65

enum KafTimeRoundT { // 67
	KafTime_Round_FLOOR = 0,
	KafTime_Round_CEILING = 1,
	KafTime_Round_HALF_EVEN = 2,
	KafTime_Round_UP = 3,
	KafTime_Round_TIMEOUT = KafTime_Round_UP
};



KAFAPI_FUNC(KafObject*) _kafLong_fromTimeT(time_t); // 96


KAFAPI_FUNC(time_t) _kafLong_asTimeT(KafObject*); // 100

KAFAPI_FUNC(KafIntT) _kafTime_objectToTimeT(KafObject*, time_t*, KafTimeRoundT); // 104


extern KafTimeT _kafTime_fromMicrosecondsClamp(KafTimeT); // 147


KAFAPI_FUNC(KafIntT) _kafTime_fromSecondsObject(KafTimeT*, KafObject*, KafTimeRoundT); // 157


KAFAPI_FUNC(KafTimeT) _kafTime_asMilliseconds(KafTimeT, KafTimeRoundT); // 170


#ifdef _WINDOWS
extern KafTimeT _kafTime_as100Nanoseconds(KafTimeT, KafTimeRoundT); // 180
#endif


KAFAPI_FUNC(KafIntT) _kafTime_asTimEval(KafTimeT, struct timeval*, KafTimeRoundT); // 199


#if defined(HAVE_CLOCK_GETTIME) or defined(HAVE_KQUEUE)

KAFAPI_FUNC(KafIntT) _kafTime_asTimeSpec(KafTimeT, struct timespec*); // 232

KAFAPI_FUNC(void) _kafTime_asTimeSpecClamp(KafTimeT, timespec*); // 237
#endif

extern KafTimeT _kafTime_add(KafTimeT, KafTimeT); // 242

class KafClockInfoT { // 245
public:
	const char* implementation{};
	KafIntT monotonic{};
	KafIntT adjustable{};
	double resolution{};
};



KAFAPI_FUNC(KafIntT) _kafTime_localtime(time_t, struct tm*); // 276



KAFAPI_FUNC(KafTimeT) _kafDeadline_get(KafTimeT); // 305


class KafTimeFraction { // 310
public:
	KafTimeT numer{};
	KafTimeT denom{};
};


extern KafIntT kafTimeFraction_set(KafTimeFraction*, KafTimeT, KafTimeT); // 318

extern KafTimeT kafTimeFraction_mul(KafTimeT, const KafTimeFraction*); // 325
extern double kafTimeFraction_resolution(const KafTimeFraction*); // 330
