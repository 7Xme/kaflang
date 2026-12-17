#pragma once


#include "kaf.h"
#include "KafCore_Thread.h"


#ifdef _POSIX_THREADS
/*
 * POSIX support
 */

KafIntT kafThread_condInit(KafCondT*);
void kafThread_condAfter(long long, timespec*);

/* The following functions return 0 on success, nonzero on error */
#define kafMutex_INIT(mut)       pthread_mutex_init((mut), nullptr)
#define kafMutex_FINI(mut)       pthread_mutex_destroy(mut)
#define kafMutex_LOCK(mut)       pthread_mutex_lock(mut)
#define kafMutex_UNLOCK(mut)     pthread_mutex_unlock(mut)

#define kafCond_INIT(cond)       kafThread_condInit(cond)
#define kafCond_FINI(cond)       pthread_cond_destroy(cond)
#define kafCond_SIGNAL(cond)     pthread_cond_signal(cond)
#define kafCond_BROADCAST(cond)  pthread_cond_broadcast(cond)
#define kafCond_WAIT(cond, mut)  pthread_cond_wait((cond), (mut))

/* return 0 for success, 1 on timeout, -1 on error */
KAF_LOCAL_INLINE(KafIntT)
kafCond_TIMEDWAIT(KafCondT* cond, KafMutexT* mut, long long us) { // 69
	timespec abs_timeout;
	kafThread_condAfter(us, &abs_timeout);
	KafIntT ret = pthread_cond_timedwait(cond, mut, &abs_timeout);
	if (ret == ETIMEDOUT) {
		return 1;
	}
	if (ret) {
		return -1;
	}
	return 0;
}


#elif defined(NT_THREADS) // 84

#if KAF_EMULATED_WIN_CV

KAF_LOCAL_INLINE(KafIntT) kafMutex_INIT(KafmutexT* cs) { // 109
	InitializeCriticalSection(cs);
	return 0;
}

KAF_LOCAL_INLINE(KafIntT) kafMutex_FINI(KafMutexT* cs) { // 116
	DeleteCriticalSection(cs);
	return 0;
}

KAF_LOCAL_INLINE(KafIntT) kafMutex_LOCK(KafMutexT* cs) { // 123
	EnterCriticalSection(cs);
	return 0;
}

KAF_LOCAL_INLINE(KafIntT) kafMutex_UNLOCK(KafMutexT* cs) { // 130
	LeaveCriticalSection(cs);
	return 0;
}


KAF_LOCAL_INLINE(KafIntT) kafCond_INIT(KafCondT* cv) { // 138
	cv->sem = CreateSemaphore(nullptr, 0, 100000, nullptr);
	if (cv->sem == nullptr)
		return -1;
	cv->waiting = 0;
	return 0;
}

KAF_LOCAL_INLINE(KafIntT) kafCond_FINI(KafCondT* cv) { // 152
	return CloseHandle(cv->sem) ? 0 : -1;
}


KAF_LOCAL_INLINE(KafIntT) _kafCond_WAIT_MS(KafCondT* cv, KafCondT* cs, DWORD ms) { // 161
	DWORD wait{};
	cv->waiting++;
	kafMutex_UNLOCK(cs);
	wait = WaitForSingleObjectEx(cv->sem, ms, FALSE);
	kafMutex_LOCK(cs);
	if (wait != WAIT_OBJECT_0)
		--cv->waiting;

	if (wait == WAIT_FAILED)
		return -1;
	/* return 0 on success, 1 on timeout */
	return wait != WAIT_OBJECT_0;
}

KAF_LOCAL_INLINE(KafIntT) kafCond_WAIT(KafCondT* cv, KafMutexT* cs) { // 192
	KafIntT result = _kafCond_WAIT_MS(cv, cs, INFINITE);
	return result >= 0 ? 0 : result;
}

KAF_LOCAL_INLINE(KafIntT) kafCond_TIMEDWAIT(KafCondT* cv, KafCondT* cs, long long us) { // 199
	return _kafCond_WAIT_MS(cv, cs, (DWORD)(us / 1000));
}


KAF_LOCAL_INLINE(KafIntT) kafCond_SIGNAL(KafCondT* cv) { // 205
	if (cv->waiting > 0) {
		cv->waiting--;
		return ReleaseSemaphore(cv->sem, 1, nullptr) ? 0 : -1;
	}
	return 0;
}



#else

KAF_LOCAL_INLINE(KafIntT) kafMutex_INIT(KafMutexT* _cs) { // 236
	InitializeSRWLock(_cs);
	return 0;
}


KAF_LOCAL_INLINE(KafIntT) kafMutex_FINI(KafMutexT* _cs) { // 243
	return 0;
}

KAF_LOCAL_INLINE(KafIntT) kafMutex_LOCK(KafMutexT* _cs) { // 249
	AcquireSRWLockExclusive(_cs);
	return 0;
}

KAF_LOCAL_INLINE(KafIntT) kafMutex_UNLOCK(KafMutexT* _cs) { // 256
	ReleaseSRWLockExclusive(_cs);
	return 0;
}

KAF_LOCAL_INLINE(KafIntT) kafCond_INIT(KafCondT* _cv) { // 263
	InitializeConditionVariable(_cv);
	return 0;
}

KAF_LOCAL_INLINE(KafIntT) kafCond_FINI(KafCondT* _cv) { // 270
	return 0;
}


KAF_LOCAL_INLINE(KafIntT) kafCond_WAIT(KafCondT* _cv, KafMutexT* _cs) { // 276
	return SleepConditionVariableSRW(_cv, _cs, INFINITE, 0) ? 0 : -1;
}

KAF_LOCAL_INLINE(KafIntT) kafCond_TIMEDWAIT(KafCondT* _cv,
	KafMutexT* _cs, long long _us) { // 283
	BOOL success = SleepConditionVariableSRW(_cv, _cs, (DWORD)(_us / 1000), 0);
	if (!success) {
		if (GetLastError() == ERROR_TIMEOUT) {
			return 1;
		}
		return -1;
	}
	return 0;
}

KAF_LOCAL_INLINE(KafIntT) kafCond_SIGNAL(KafCondT* _cv) { // 296
	WakeConditionVariable(_cv);
	return 0;
}



#endif

#endif
