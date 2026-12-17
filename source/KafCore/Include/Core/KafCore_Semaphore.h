#pragma once





#if (defined(_POSIX_SEMAPHORES) and (_POSIX_SEMAPHORES+0) != -1 and \
        defined(HAVE_SEM_TIMEDWAIT))
#   define KAF_USE_SEMAPHORES
#   include <semaphore.h>
#endif


class KafSemaphore { // 34
public:
#if defined(_WINDOWS)
	HANDLE platformSem{};
#elif defined(KAF_USE_SEMAPHORES)
	sem_t platformSem{};
#else
	pthread_mutex_t mutex{};
	pthread_cond_t cond{};
	KafIntT counter{};
#endif
};

KAFAPI_FUNC(KafIntT) _kafSemaphore_wait(KafSemaphore*, KafTimeT, KafIntT); // 50

KAFAPI_FUNC(void) _kafSemaphore_wakeup(KafSemaphore*); // 54

KAFAPI_FUNC(void) _kafSemaphore_init(KafSemaphore*); // 58
KAFAPI_FUNC(void) _kafSemaphore_destroy(KafSemaphore*); // 59
