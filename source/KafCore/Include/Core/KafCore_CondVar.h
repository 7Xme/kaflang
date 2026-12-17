#pragma once


#include "KafCore_Thread.h"


#ifdef _POSIX_THREADS
/*
 * POSIX support
 */
#define KAF_HAVE_CONDVAR

#ifdef HAVE_PTHREAD_H
#  include <pthread.h>    
#endif

#define KafMutexT pthread_mutex_t
#define KafCondT pthread_cond_t

#elif defined(NT_THREADS)
/*
 * Windows (XP, 2003 server and later, as well as (hopefully) CE) support
 *
 * Emulated condition variables ones that work with XP and later, plus
 * example native support on VISTA and onwards.
 */
#define KAF_HAVE_CONDVAR

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#ifndef KAF_EMULATED_WIN_CV
#define KAF_EMULATED_WIN_CV 0
#endif

#if !defined NTDDI_VISTA or NTDDI_VERSION < NTDDI_VISTA
#undef KAF_EMULATED_WIN_CV
#define KAF_EMULATED_WIN_CV 1
#endif

#if KAF_EMULATED_WIN_CV

typedef CRITICAL_SECTION KafMutexT;


class KafCondT {
public:
	HANDLE sem{};
	KafIntT waiting{};
};

#else
typedef SRWLOCK KafMutexT;

typedef CONDITION_VARIABLE  KafCondT;

#endif
#endif
