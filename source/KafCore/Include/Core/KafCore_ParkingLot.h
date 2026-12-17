#pragma once





enum { // 22
	Kaf_Park_Ok = 0,
	Kaf_Park_Again = -1,
	Kaf_Park_Timeout = -2,
	Kaf_Park_Intr = -3,
};








KAFAPI_FUNC(KafIntT) _kafParkingLot_park(const void*, const void*, KafUSizeT, KafTimeT, void*, KafIntT); // 61


typedef void KafUnparkFnT(void* arg, void* parkArg, KafIntT hasMoreWaiters); // 74


KAFAPI_FUNC(void) _kafParkingLot_unpark(const void*, KafUnparkFnT*, void*); // 85

KAFAPI_FUNC(void) _kafParkingLot_unparkAll(const void*); // 89
