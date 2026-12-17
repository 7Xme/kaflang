#pragma once


#include "KafCore_Thread.h"
#include "KafCore_Time.h"


#include <unistd.h>


// 20
#if defined(__linux__)
#   include <sys/syscall.h>     /* syscall(SYS_gettid) */
#elif defined(__FreeBSD__)
#   include <pthread_np.h>      /* pthread_getthreadid_np() */
#elif defined(__FreeBSD_kernel__)
#   include <sys/syscall.h>     /* syscall(SYS_thr_self) */
#elif defined(_AIX)
#   include <sys/thread.h>      /* thread_self() */
#elif defined(__NetBSD__)
#   include <lwp.h>             /* _lwp_self() */
#elif defined(__DragonFly__)
#   include <sys/lwp.h>         /* lwp_gettid() */
#endif









#define _CONDATTR_MONOTONIC _kafRuntime_.threads.condAttrMonotonic.ptr // 130


KafIntT kafThread_condInit(KafCondT* _cond) { // 147
	return pthread_cond_init(_cond, _CONDATTR_MONOTONIC);
}


void kafThread_condAfter(long long us, struct timespec* abs) { // 154
	KafTimeT timeout = _kafTime_fromMicrosecondsClamp(us);
	KafTimeT t{};
#ifdef CONDATTR_MONOTONIC
	if (_CONDATTR_MONOTONIC) {
		(void)kafTime_monotonicRaw(&t);
	}
	else
	#endif
	{
		(void)kafTime_timeRaw(&t);
	}
	t = _kafTime_add(t, timeout);
	_kafTime_asTimeSpecClamp(t, abs);
}


class pthread_lock { // 189
public:
	char locked; /* 0=unlocked, 1=locked */
	/* a <cond, mutex> pair to handle an acquire of a locked lock */
	pthread_cond_t   lock_released{};
	pthread_mutex_t  mut{};
};

#define CHECK_STATUS(name)  if (status != 0) { perror(name); error = 1; }
#define CHECK_STATUS_PTHREAD(name)  if (status != 0) { fprintf(stderr, \
    "%s: %s\n", name, strerror(status)); error = 1; }



unsigned long kafThread_getThreadID() { // 365
	volatile pthread_t threadID{};

	if (!INITIALIZED) INITIALIZED = 1;

	threadID = pthread_self();
	return (unsigned long)threadID;
}


#ifdef KAF_HAVE_THREAD_NATIVE_ID
unsigned long kafThread_getThreadNativeID() { // 372
	if (!INITIALIZED) {/*kafThread_initThread(); */ }
#ifdef __APPLE__
	uint64_t nativeID;
	(void)pthread_threadid_np(nullptr, &nativeID);
#elif defined(__linux__)
	pid_t nativeID{};
	nativeID = syscall(SYS_gettid);
#elif defined(__FreeBSD__)
	int nativeID;
	nativeID = pthread_getthreadid_np();
#elif defined(__FreeBSD_kernel__)
	long nativeID;
	syscall(SYS_thr_self, &nativeID);
#elif defined(__OpenBSD__)
	pid_t nativeID;
	nativeID = getthrid();
#elif defined(_AIX)
	tid_t nativeID;
	nativeID = thread_self();
#elif defined(__NetBSD__)
	lwpid_t nativeID;
	nativeID = _lwp_self();
#elif defined(__DragonFly__)
	lwpid_t nativeID;
	nativeID = lwp_gettid();
#endif
	return (unsigned long)nativeID;
}
#endif





void KAF_NO_RETURN kafThread_hangThread(void) { // 421
	while (1) {
	#if defined(__wasi__)
		sleep(9999999);  // WASI doesn't have pause() ?!
	#else
		pause();
	#endif
	}
}



#ifdef USE_SEMAPHORES // 433


void kafThread_freeLock(KafThreadTypeLock lock) { // 463
	SemT* thelock = (SemT*)lock;
	KafIntT status{}, error = 0;

	(void)error; /* silence unused-but-set-variable warning */

	if (!thelock)
		return;

	status = sem_destroy(thelock);
	CHECK_STATUS("sem_destroy");

	kafMem_dataFree((void*)thelock);
}




void kafThread_releaseLock(KafThreadTypeLock _lock) { // 610
	sem_t *thelock = (sem_t *)_lock;
	KafIntT status{}, error = 0;

	(void) error; /* silence unused-but-set-variable warning */

	status = sem_post(thelock);
	CHECK_STATUS("sem_post");
}



#else /* USE_SEMAPHORES */ // 622

KafThreadTypeLock kafThread_allocateLock(void) { // 627
	pthread_lock* lock{};
	KafIntT status{}, error = 0;

	//if (!INITIALIZED)
	//	kafThread_initThread();

	lock = (pthread_lock*)kafMem_dataAlloc(sizeof(pthread_lock));
	if (lock) {
		lock->locked = 0;

		status = pthread_mutex_init(&lock->mut, NULL);
		CHECK_STATUS_PTHREAD("pthread_mutex_init");

		//_KAF_ANNOTATE_PURE_HAPPENS_BEFORE_MUTEX(&lock->mut);

		status = kafThread_condInit(&lock->lock_released);
		CHECK_STATUS_PTHREAD("pthread_cond_init");

		if (error) {
			kafMem_dataFree((void*)lock);
			lock = 0;
		}
	}

	return (KafThreadTypeLock)lock;
}


void kafThread_freeLock(KafThreadTypeLock lock) { // 661
	pthread_lock* thelock = (pthread_lock*)lock;
	KafIntT status{}, error = 0;

	(void)error; /* silence unused-but-set-variable warning */

	status = pthread_cond_destroy(&thelock->lock_released);
	CHECK_STATUS_PTHREAD("pthread_cond_destroy");

	status = pthread_mutex_destroy(&thelock->mut);
	CHECK_STATUS_PTHREAD("pthread_mutex_destroy");

	kafMem_dataFree((void*)thelock);
}


void kafThread_releaseLock(KafThreadTypeLock _lock) { // 767
	pthread_lock *thelock = (pthread_lock*)_lock;
	KafIntT status, error = 0;

	(void) error; /* silence unused-but-set-variable warning */

	status = pthread_mutex_lock( &thelock->mut );
	CHECK_STATUS_PTHREAD("pthread_mutex_lock[3]");

	thelock->locked = 0;

	/* wake up someone (anyone, if any) waiting on the lock */
	status = pthread_cond_signal( &thelock->lock_released );
	CHECK_STATUS_PTHREAD("pthread_cond_signal");

	status = pthread_mutex_unlock( &thelock->mut );
	CHECK_STATUS_PTHREAD("pthread_mutex_unlock[3]");
}

#endif /* USE_SEMAPHORES */ // 788




KafIntT kafThread_acquireLock(KafThreadTypeLock lock, KafIntT waitflag) { // 799
	//return kafThread_acquireLockTimed(lock, waitflag ? -1 : 0, /*intr_flag=*/0);
	return 0; //
}




KafIntT kafThreadTSS_create(KafTssT* _key) { // 935
	/* If the key has been created, function is silently skipped. */
	if (_key->isInitialized) {
		return 0;
	}

	KafIntT fail = pthread_key_create(&(_key->key), nullptr);
	if (fail) {
		return -1;
	}
	_key->isInitialized = 1;
	return 0;
}





void kafThreadTSS_delete(KafTssT* _key) { // 952
	/* If the key has not been created, function is silently skipped. */
	if (!_key->isInitialized) {
		return;
	}

	pthread_key_delete(_key->key);
	/* pthread has not provided the defined invalid value for the key. */
	_key->isInitialized = 0;
}


KafIntT kafThreadTSS_set(KafTssT* _key, void* _value) { // 966
	KafIntT fail = pthread_setspecific(_key->key, _value);
	return fail ? -1 : 0;
}

void* kafThreadTSS_get(KafTssT* _key) { // 974
	return pthread_getspecific(_key->key);
}
