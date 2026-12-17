#include "kaf.h"

#include "KafCore_State.h"
#include "KafCore_Thread.h"






#define INITIALIZED _kafRuntime_.threads.initialized // 43



// 55
#if defined(HAVE_PTHREAD_STUBS)
#   define KAFTHREAD_NAME "pthread-stubs"
#   include "ThreadPThreadStubs.h"
#elif defined(USE_PTHREADS)
#     define KAFTHREAD_NAME "pthread"
#   include "ThreadPThread.h"
#elif defined(NT_THREADS)
#   define KAFTHREAD_NAME "nt"
#   include "ThreadNT.h"
#endif













KafIntT kafThreadTSS_isCreated(KafTssT* _key) { // 204
	return _key->isInitialized;
}
