#pragma once



#include <signal.h>               // NSIG


// 24
#ifdef _SIG_MAXSIG
#  define KAF_NSIG _SIG_MAXSIG
#elif defined(NSIG)
#  define KAF_NSIG NSIG
#elif defined(_NSIG)
#  define KAF_NSIG _NSIG            // BSD/SysV
#elif defined(_SIGMAX)
#  define KAF_NSIG (_SIGMAX + 1)    // QNX
#elif defined(SIGMAX)
#  define KAF_NSIG (SIGMAX + 1)     // djgpp
#else
#  define KAF_NSIG 64               // Use a reasonable default value
#endif

#define INVALID_FD (-1)


class SignalsRuntimeState { // 39
public:
	class {
	public:
		KafIntT tripped;
		KafObject* func;
	} handlers[KAF_NSIG]{};

	volatile struct {
	#ifdef _WINDOWS
		volatile int fd{};
	#elif defined(__VXWORKS__)
		KafIntT fd{};
	#else
		sig_atomic_t fd{};
	#endif

		KafIntT warnOnFullBuffer{};
	#ifdef _WINDOWS
		KafIntT useSend{};
	#endif
	} wakeup;

	KafIntT isTripped{};

	/* These objects necessarily belong to the main interpreter. */
	KafObject* defaultHandler{};
	KafObject* ignoreHandler{};

#ifdef _WINDOWS
	void* sigintEvent{};
#endif

	KafIntT unhandledKeyboardInterrupt{};
};

#ifdef _WINDOWS
# define SIGNALS_WAKEUP_INIT \
    {.fd = INVALID_FD, .warnOnFullBuffer = 1, .useSend = 0}
#else
# define SIGNALS_WAKEUP_INIT \
    {.fd = INVALID_FD, .warnOnFullBuffer = 1}
#endif

#define SIGNALS_RUNTIME_INIT \
    { \
        .wakeup = SIGNALS_WAKEUP_INIT, \
    }



KAFAPI_FUNC(KafIntT) _kafOS_isMainThread(void); // 97


KAFAPI_FUNC(void*) _kafOS_sigintEvent(); // 102

