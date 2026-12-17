#include "kaf.h"

#ifndef PLATFORM
#define PLATFORM "غير_معروف"
#endif // PLATFORM



const char* kaf_getPlatform(void) {
	return PLATFORM;
}
