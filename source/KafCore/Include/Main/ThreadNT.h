#pragma once


#include "KafCore_Interpreter.h"
#include "KafCore_Time.h"          

#include <windows.h>
#include <limits.h>
#ifdef HAVE_PROCESS_H
#include <process.h>
#endif


#include "CondVar.h" // 26

typedef struct _NRMUTEX { // 28
	KafMutexT cs{};
	KafCondT cv{};
	KafIntT locked{};
} NRMUTEX;
typedef NRMUTEX* PNRMUTEX;


static PNRMUTEX AllocNonRecursiveMutex(void) { // 36
	PNRMUTEX m = (PNRMUTEX)kafMem_dataAlloc(sizeof(NRMUTEX));
	if (!m)
		return NULL;
	if (kafCond_INIT(&m->cv))
		goto fail;
	if (kafMutex_INIT(&m->cs)) {
		kafCond_FINI(&m->cv);
		goto fail;
	}
	m->locked = 0;
	return m;
fail:
	kafMem_dataFree(m);
	return nullptr;
}


static VOID FreeNonRecursiveMutex(PNRMUTEX mutex) { // 55
	if (mutex) {
		kafCond_FINI(&mutex->cv);
		kafMutex_FINI(&mutex->cs);
		kafMem_dataFree(mutex);
	}
}



static BOOL leave_nonRecursiveMutex(PNRMUTEX _mutex) { // 106
	BOOL result{};
	if (kafMutex_LOCK(&_mutex->cs))
		return FALSE;
	_mutex->locked = 0;
	/* condvar APIs return 0 on success. We need to return TRUE on success. */
	result = !kafCond_SIGNAL(&_mutex->cv);
	kafMutex_UNLOCK(&_mutex->cs);
	return result;
}



unsigned long kafThread_getThreadID() { // 260

	if (!INITIALIZED) INITIALIZED = 1;

	return GetCurrentThreadId();
}


#ifdef KAF_HAVE_THREAD_NATIVE_ID
/*
 * Return the native Thread ID (TID) of the calling thread.
 * The native ID of a thread is valid and guaranteed to be unique system-wide
 * from the time the thread is created until the thread has been terminated.
 */
unsigned long kafThread_getThreadNativeID() { // 273
	if (!INITIALIZED) {
		//kafThread_initThread();
	}

	DWORD nativeID;
	nativeID = GetCurrentThreadId();
	return (unsigned long)nativeID;
}
#endif





void KAF_NO_RETURN kafThread_hangThread(void) { // 294
	while (1) {
		SleepEx(INFINITE, TRUE);
	}
}


KafThreadTypeLock kafThread_allocateLock(void) { // 307
	PNRMUTEX mutex{};

	//if (!INITIALIZED)
	//	kafThread_initThread();

	mutex = AllocNonRecursiveMutex();

	KafThreadTypeLock aLock = (KafThreadTypeLock)mutex;

	return aLock;
}

void kafThread_freeLock(KafThreadTypeLock aLock) { // 323
	FreeNonRecursiveMutex((PNRMUTEX)aLock);
}


KafIntT kafThread_acquireLock(KafThreadTypeLock aLock, KafIntT waitflag) { // 374
	//return kafThread_acquireLockTimed(aLock, waitflag ? -1 : 0, 0);
	return 0; //
}

void kafThread_releaseLock(KafThreadTypeLock _aLock) { // 388
	(void)leave_nonRecursiveMutex((PNRMUTEX) _aLock);
}









KafIntT kafThreadTSS_create(KafTssT* _key) { // 472
	/* If the key has been created, function is silently skipped. */
	if (_key->isInitialized) {
		return 0;
	}

	DWORD result = TlsAlloc();
	if (result == TLS_OUT_OF_INDEXES) {
		return -1;
	}
	/* In Windows, platform-specific key type is DWORD. */
	_key->key = result;
	_key->isInitialized = 1;
	return 0;
}



void kafThreadTSS_delete(KafTssT* _key) { // 491
	/* If the key has not been created, function is silently skipped. */
	if (!_key->isInitialized) {
		return;
	}

	TlsFree(_key->key);
	_key->key = TLS_OUT_OF_INDEXES;
	_key->isInitialized = 0;
}


KafIntT kafThreadTSS_set(KafTssT* _key, void* _value) { // 505
	BOOL ok = TlsSetValue(_key->key, _value);
	return ok ? 0 : -1;
}

void* kafThreadTSS_get(KafTssT* _key) { // 513
	int err = GetLastError();
	void* r = TlsGetValue(_key->key);
	if (r or !GetLastError()) {
		SetLastError(err);
	}
	return r;
}
