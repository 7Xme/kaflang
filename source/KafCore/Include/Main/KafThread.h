#pragma once


typedef void* KafThreadTypeLock; // 4


enum KafLockStatus_ { // 12
	Kaf_Lock_Failure = 0,
	Kaf_Lock_Acquired = 1,
	Kaf_Lock_Intr
};

//void KAF_NO_RETURN kafThread_exitThread(void); // 20
KAFAPI_FUNC(unsigned long) kafThread_getThreadID(); // 21

// 23
#if (defined(__APPLE__) or defined(__linux__) or defined(_WIN32) \
     or defined(__FreeBSD__) or defined(__FreeBSD_kernel__) \
     or defined(__OpenBSD__) or defined(__NetBSD__) \
     or defined(__DragonFly__) or defined(_AIX))
#define KAF_HAVE_THREAD_NATIVE_ID
KAFAPI_FUNC(unsigned long)  kafThread_getThreadNativeID();
#endif


KAFAPI_FUNC(KafThreadTypeLock) kafThread_allocateLock(void); // 50
KAFAPI_FUNC(KafIntT) kafThread_acquireLock(KafThreadTypeLock, KafIntT); // 52
KAFAPI_FUNC(void) kafThread_freeLock(KafThreadTypeLock); // 51
#define WAIT_LOCK       1
#define NOWAIT_LOCK     0



KAFAPI_FUNC(void) kafThread_releaseLock(KafThreadTypeLock); // 77

// Forward Declaration
class KafTssT;

KAFAPI_FUNC(KafIntT) kafThreadTSS_isCreated(KafTssT*); // 115
KAFAPI_FUNC(KafIntT) kafThreadTSS_create(KafTssT*); // 116
KAFAPI_FUNC(void) kafThreadTSS_delete(KafTssT*); // 117
KAFAPI_FUNC(KafIntT) kafThreadTSS_set(KafTssT*, void*); // 118
KAFAPI_FUNC(void*) kafThreadTSS_get(KafTssT*); // 119

/* --------------------------------------------------------------------------------------------------------- */









#ifdef HAVE_PTHREAD_H
#   include <pthread.h>
#   define NATIVE_TSS_KEY_T		pthread_key_t
#elif defined(NT_THREADS)
/* In Windows, native TSS key type is DWORD,
   but hardcode the unsigned long to avoid errors for include directive.
*/
#   define NATIVE_TSS_KEY_T     unsigned long
#elif defined(HAVE_PTHREAD_STUBS)
#   include "PThreadStubs.h"
#   define NATIVE_TSS_KEY_T     pthread_key_t
#else
#   error "Require native threads."
#endif

class KafTssT { // 35
public:
	KafIntT isInitialized{};
	NATIVE_TSS_KEY_T key;
};
