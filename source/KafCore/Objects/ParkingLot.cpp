#include "kaf.h"

#include "KafCore_LList.h"
#include "KafCore_Lock.h"
#include "KafCore_ParkingLot.h"
#include "KafCore_State.h"
#include "KafCore_Semaphore.h"
#include "KafCore_Time.h"



class Bucket { // 14
public:
	LListNode root{};
	KafRawMutex mutex{};
	KafUSizeT numWaiters{};
};

class WaitEntry { // 23
public:
	void* parkArg{};
	uintptr_t addr{};
	KafSemaphore sema{};
	LListNode node{};
	bool isUnparking{};
};


// 35
#define NUM_BUCKETS 257

//#define BUCKET_INIT(b, i) [i] = { .root = LLIST_INIT(b[i].root) }
#define BUCKET_INIT(b, i) { .root = LLIST_INIT(b[i].root) }
#define BUCKET_INIT_2(b, i)   BUCKET_INIT(b, i),     BUCKET_INIT(b, i+1)
#define BUCKET_INIT_4(b, i)   BUCKET_INIT_2(b, i),   BUCKET_INIT_2(b, i+2)
#define BUCKET_INIT_8(b, i)   BUCKET_INIT_4(b, i),   BUCKET_INIT_4(b, i+4)
#define BUCKET_INIT_16(b, i)  BUCKET_INIT_8(b, i),   BUCKET_INIT_8(b, i+8)
#define BUCKET_INIT_32(b, i)  BUCKET_INIT_16(b, i),  BUCKET_INIT_16(b, i+16)
#define BUCKET_INIT_64(b, i)  BUCKET_INIT_32(b, i),  BUCKET_INIT_32(b, i+32)
#define BUCKET_INIT_128(b, i) BUCKET_INIT_64(b, i),  BUCKET_INIT_64(b, i+64)
#define BUCKET_INIT_256(b, i) BUCKET_INIT_128(b, i), BUCKET_INIT_128(b, i+128)

static Bucket buckets[NUM_BUCKETS] = { // 48
	BUCKET_INIT_256(buckets, 0),
	BUCKET_INIT(buckets, 256),
};


void _kafSemaphore_init(KafSemaphore* _sema) { // 53
#if defined(_WINDOWS)
	_sema->platformSem = CreateSemaphore(
		nullptr,	//  attributes
		0,			//  initial count
		10,			//  maximum count
		nullptr		//  unnamed
	);
	if (!_sema->platformSem) {
		//kaf_fatalError("ParkingLot: CreateSemaphore failed");
		exit(-1);
	}
#elif defined(KAF_USE_SEMAPHORES)
	if (sem_init(&_sema->platformSem, /*pshared=*/0, /*value=*/0) < 0) {
		//kaf_fatalError("ParkingLot: sem_init failed");
		exit(-1);
	}
#else
	if (pthread_mutex_init(&_sema->mutex, nullptr) != 0) {
		//kaf_fatalError("ParkingLot: pthread_mutex_init failed");
		exit(-1);
	}
	if (pthread_cond_init(&_sema->cond, nullptr)) {
		//kaf_fatalError("ParkingLot: pthread_cond_init failed");
		exit(-1);
	}
	_sema->counter = 0;
#endif
}

void _kafSemaphore_destroy(KafSemaphore* _sema) { // 81
#if defined(_WINDOWS)
	CloseHandle(_sema->platformSem);
#elif defined(KAF_USE_SEMAPHORES)
	sem_destroy(&_sema->platformSem);
#else
	pthread_mutex_destroy(&_sema->mutex);
	pthread_cond_destroy(&_sema->cond);
#endif
}

static KafIntT kafSemaphore_platformWait(KafSemaphore* sema, KafTimeT timeout) { // 94
	KafIntT res;
#if defined(_WINDOWS)
	DWORD wait{};
	DWORD millis = 0;
	if (timeout < 0) {
		millis = INFINITE;
	}
	else {
		KafTimeT div = _kafTime_asMilliseconds(timeout, KafTimeRoundT::KafTime_Round_TIMEOUT);
		if ((KafTimeT)KAF_DWORD_MAX < div) {
			millis = KAF_DWORD_MAX;
		}
		else {
			millis = (DWORD)div;
		}
	}
	HANDLE sigint_event = _kafOS_sigintEvent();
	HANDLE handles[2] = { sema->platformSem, sigint_event };
	DWORD count = sigint_event != nullptr ? 2 : 1;
	wait = WaitForMultipleObjects(count, handles, FALSE, millis);
	if (wait == WAIT_OBJECT_0) {
		res = Kaf_Park_Ok;
	}
	else if (wait == WAIT_OBJECT_0 + 1) {
		ResetEvent(sigint_event);
		res = Kaf_Park_Intr;
	}
	else if (wait == WAIT_TIMEOUT) {
		res = Kaf_Park_Timeout;
	}
	else {
		//_kaf_fatalErrorFormat(__func__,
		//	"unexpected error from semaphore: %u (error: %u)",
		//	wait, GetLastError());
		return -1; //* kaf
	}
#elif defined(KAF_USE_SEMAPHORES)
	KafIntT err{};
	if (timeout >= 0) {
		struct timespec ts;

	#if defined(CLOCK_MONOTONIC) and defined(HAVE_SEM_CLOCKWAIT)and !defined(KAF_THREAD_SANITIZER)
		KafTimeT now{};
		(void)kafTime_monotonicRaw(&now);
		KafTimeT deadline = _kafTime_add(now, timeout);
		kafTime_asTimeSpecClamp(deadline, &ts);

		err = sem_clockwait(&sema->platformSem, CLOCK_MONOTONIC, &ts);
	#else
		KafTimeT now{};
		(void)kafTime_timeRaw(&now);
		KafTimeT deadline = _kafTime_add(now, timeout);

		kafTime_asTimeSpecClamp(deadline, &ts);

		err = sem_timedwait(&sema->platformSem, &ts);
	#endif
	}
	else {
		err = sem_wait(&sema->platformSem);
	}
	if (err == -1) {
		err = errno;
		if (err == EINTR) {
			res = Kaf_Park_Intr;
		}
		else if (err == ETIMEDOUT) {
			res = Kaf_Park_Timeout;
		}
		else {
			//kaf_fatalErrorFormat(__func__,
			//	"unexpected error from semaphore: %d",
			//	err);
			return -1; // temp
		}
	}
	else {
		res = Kaf_Park_Ok;
	}
#else
	pthread_mutex_lock(&sema->mutex);
	KafIntT err = 0;
	if (sema->counter == 0) {
		if (timeout >= 0) {
			struct timespec ts;
		#if defined(HAVE_PTHREAD_COND_TIMEDWAIT_RELATIVE_NP)
			kafTime_asTimeSpecClamp(timeout, &ts);
			err = pthread_cond_timedwait_relative_np(&sema->cond, &sema->mutex, &ts);
		#else
			KafTimeT now{};
			(void)kafTime_timeRaw(&now);
			KafTimeT deadline = _kafTime_add(now, timeout);
			_kafTime_asTimeSpecClamp(deadline, &ts);

			err = pthread_cond_timedwait(&sema->cond, &sema->mutex, &ts);
		#endif // HAVE_PTHREAD_COND_TIMEDWAIT_RELATIVE_NP
		}
		else {
			err = pthread_cond_wait(&sema->cond, &sema->mutex);
		}
	}
	if (sema->counter > 0) {
		sema->counter--;
		res = Kaf_Park_Ok;
	}
	else if (err) {
		res = Kaf_Park_Timeout;
	}
	else {
		res = Kaf_Park_Intr;
	}
	pthread_mutex_unlock(&sema->mutex);
#endif
	return res;
}

static inline void kafRawMutex_lock(KafRawMutex* m) { // 111
	uintptr_t unlocked = KAF_UNLOCKED;
	if (kafAtomic_compareExchangeUintptr(&m->v, &unlocked, KAF_LOCKED)) {
		return;
	}
	kafRawMutex_lockSlow(m);
}

KafIntT _kafSemaphore_wait(KafSemaphore* _sema,
	KafTimeT _timeout, KafIntT _detach) { // 198
	KafThread* thread = nullptr;
	if (_detach) {
		thread = _kafThread_get();
		if (thread and _kafThreadState_isAttached(thread)) {
			// Only detach if we are attached
			kafEval_releaseThread(thread);
		}
		else {
			thread = nullptr;
		}
	}
	KafIntT res = kafSemaphore_platformWait(_sema, _timeout);
	if (thread) {
		kafEval_acquireThread(thread);
	}
	return res;
}

void _kafSemaphore_wakeup(KafSemaphore* _sema) { // 220
#if defined(_WINDOWS)
	if (!ReleaseSemaphore(_sema->platformSem, 1, nullptr)) {
		//kaf_fatalError("ParkingLot: ReleaseSemaphore failed");
		return; // temp
	}
#elif defined(KAF_USE_SEMAPHORES)
	KafIntT err = sem_post(&_sema->platform_sem);
	if (err != 0) {
		//kaf_fatalError("ParkingLot: sem_post failed");
		return; // temp
	}
#else
	pthread_mutex_lock(&_sema->mutex);
	_sema->counter++;
	pthread_cond_signal(&_sema->cond);
	pthread_mutex_unlock(&_sema->mutex);
#endif
}

static void enqueue(Bucket* bucket, const void* address, WaitEntry* wait) { // 240
	llist_insertTail(&bucket->root, &wait->node);
	++bucket->numWaiters;
}

static WaitEntry* dequeue(Bucket* _bucket, const void* _address) { // 247
	LListNode* root = &_bucket->root;
	LListNode* node{};
	LLIST_FOR_EACH(node, root) {
		WaitEntry* wait = LLIST_DATA(node, WaitEntry, node);
		if (wait->addr == (uintptr_t)_address) {
			llist_remove(node);
			--_bucket->numWaiters;
			wait->isUnparking = true;
			return wait;
		}
	}
	return nullptr;
}

static void dequeue_all(Bucket* bucket, const void* address, LListNode* dst) { // 265
	LListNode* root = &bucket->root;
	LListNode* node{};
	LLIST_FOR_EACH_SAFE(node, root) {
		WaitEntry* wait = LLIST_DATA(node, WaitEntry, node);
		if (wait->addr == (uintptr_t)address) {
			llist_remove(node);
			llist_insertTail(dst, node);
			--bucket->numWaiters;
			wait->isUnparking = true;
		}
	}
}


static KafIntT atomic_memcmp(const void* _addr,
	const void* _expected, KafUSizeT _addrSize) { // 283
	switch (_addrSize) {
	case 1: return kafAtomic_loadUint8((const uint8_t*)_addr) == *(const uint8_t*)_expected;
	case 2: return kafAtomic_loadUint16((const uint16_t*)_addr) == *(const uint16_t*)_expected;
	case 4: return kafAtomic_loadUint32((const uint32_t*)_addr) == *(const uint32_t*)_expected;
	case 8: return kafAtomic_loadUint64((const uint64_t*)_addr) == *(const uint64_t*)_expected;
	default: KAF_UNREACHABLE();
	}
}


KafIntT _kafParkingLot_park(const void* addr, const void* expected, KafUSizeT size,
	KafTimeT timeout_ns, void* park_arg, KafIntT detach) { // 295
	WaitEntry wait = {
		.parkArg = park_arg,
		.addr = (uintptr_t)addr,
		.isUnparking = false,
	};

	Bucket* bucket = &buckets[((uintptr_t)addr) % NUM_BUCKETS];

	kafRawMutex_lock(&bucket->mutex);
	if (!atomic_memcmp(addr, expected, size)) {
		kafRawMutex_unlock(&bucket->mutex);
		return Kaf_Park_Again;
	}
	_kafSemaphore_init(&wait.sema);
	enqueue(bucket, addr, &wait);
	kafRawMutex_unlock(&bucket->mutex);

	KafIntT res = _kafSemaphore_wait(&wait.sema, timeout_ns, detach);
	if (res == Kaf_Park_Ok) {
		goto done;
	}

	// timeout or interrupt
	kafRawMutex_lock(&bucket->mutex);
	if (wait.isUnparking) {
		kafRawMutex_unlock(&bucket->mutex);
		do {
			res = _kafSemaphore_wait(&wait.sema, -1, detach);
		}
		while (res != Kaf_Park_Ok);
		goto done;
	}
	else {
		llist_remove(&wait.node);
		--bucket->numWaiters;
	}
	kafRawMutex_unlock(&bucket->mutex);

done:
	_kafSemaphore_destroy(&wait.sema);
	return res;

}



void _kafParkingLot_unpark(const void* addr, KafUnparkFnT* fn, void* arg) { // 344
	Bucket* bucket = &buckets[((uintptr_t)addr) % NUM_BUCKETS];

	kafRawMutex_lock(&bucket->mutex);
	WaitEntry* waiter = dequeue(bucket, addr);
	if (waiter) {
		KafIntT has_more_waiters = (bucket->numWaiters > 0);
		fn(arg, waiter->parkArg, has_more_waiters);
	}
	else {
		fn(arg, nullptr, 0);
	}
	kafRawMutex_unlock(&bucket->mutex);

	if (waiter) {
		_kafSemaphore_wakeup(&waiter->sema);
	}
}

void _kafParkingLot_unparkAll(const void* _addr) { // 367
	LListNode head = LLIST_INIT(head);
	Bucket* bucket = &buckets[((uintptr_t)_addr) % NUM_BUCKETS];

	kafRawMutex_lock(&bucket->mutex);
	dequeue_all(bucket, _addr, &head);
	kafRawMutex_unlock(&bucket->mutex);

	LListNode* node{};
	LLIST_FOR_EACH_SAFE(node, &head) {
		WaitEntry* waiter = LLIST_DATA(node, WaitEntry, node);
		llist_remove(node);
		_kafSemaphore_wakeup(&waiter->sema);
	}
}
