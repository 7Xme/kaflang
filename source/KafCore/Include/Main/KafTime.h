#pragma once



using KafTimeT = int64_t;
#define KAFTIME_MIN INT64_MIN
#define KAFTIME_MAX INT64_MAX



KAFAPI_FUNC(double) kafTime_asSecondsDouble(KafTimeT);
KAFAPI_FUNC(KafIntT) kafTime_monotonic(KafTimeT*);

KAFAPI_FUNC(KafIntT) kafTime_time(KafTimeT*);

KAFAPI_FUNC(KafIntT) kafTime_monotonicRaw(KafTimeT*);


KAFAPI_FUNC(KafIntT) kafTime_timeRaw(KafTimeT*);
