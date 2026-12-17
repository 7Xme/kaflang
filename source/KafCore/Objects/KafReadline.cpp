#include "kaf.h"

#include "KafCore_FileUtils.h"
#include "KafCore_State.h"



extern KafThread* _kafOSReadlineThread_; // 28
KafThread* _kafOSReadlineThread_ = nullptr;

static KafMutex _kafOSReadlineLock_;


KafIntT(*_kafOSInputHook_)(void) = nullptr; // 33

static KafIntT my_fgets(KafThread* tstate,
	char* buf, KafIntT len, FILE* fp) { // 38
#ifdef _WINDOWS
	HANDLE handle;
	KAF_BEGIN_SUPPRESS_IPH
		handle = (HANDLE)_get_osfhandle(fileno(fp));
	KAF_END_SUPPRESS_IPH

		if (handle == INVALID_HANDLE_VALUE) {
			return -1; /* EOF */
		}
#endif

	while (1) {
		if (_kafOSInputHook_ != nullptr &&
			kaf_isMainInterpreter(tstate->interpreter)) {
			(void)(_kafOSInputHook_)();
		}

		errno = 0;
		clearerr(fp);
		char* p = fgets(buf, len, fp);
		if (p != nullptr) {
			return 0; /* No error */
		}
		KafIntT err = errno;

	#ifdef _WINDOWS
		if (GetLastError() == ERROR_OPERATION_ABORTED) {
			HANDLE hInterruptEvent = _kafOS_sigintEvent();
			switch (WaitForSingleObjectEx(hInterruptEvent, 10, FALSE)) {
			case WAIT_OBJECT_0:
				ResetEvent(hInterruptEvent);
				return 1; /* Interrupt */
			case WAIT_FAILED:
				return -2; /* Error */
			}
		}
	#endif /* _WINDOWS */

		if (feof(fp)) {
			clearerr(fp);
			return -1; /* EOF */
		}

	#ifdef EINTR
		if (err == EINTR) {
			kafEval_restoreThread(tstate);
			//KafIntT s = kafErr_checkSignals(); //* todo
			kafEval_saveThread();

			//if (s < 0) {
			//	return 1;
			//}
			/* try again */
			continue;
		}
	#endif

		//if (_kafOS_interruptOccurred(tstate)) {
		//	return 1; /* Interrupt */
		//}
		return -2; /* Error */
	}
	/* NOTREACHED */
}


#ifdef HAVE_WINDOWS_CONSOLE_IO // 122
/* Readline implementation using ReadConsoleW */

extern char _get_consoleType(HANDLE); // 125

char* _kafOS_windowsConsoleReadline(KafThread* tstate, HANDLE hStdIn) { // 127
	static wchar_t wbuf_local[1024 * 16]{};
	const DWORD chunk_size = 1024;

	DWORD n_read{}, total_read{}, wbuflen{}, u8len{};
	wchar_t* wbuf{};
	char* buf = nullptr;
	int err = 0;

	n_read = (DWORD)-1;
	total_read = 0;
	wbuf = wbuf_local;
	wbuflen = sizeof(wbuf_local) / sizeof(wbuf_local[0]) - 1;
	while (1) {
		if (_kafOSInputHook_ != nullptr and
			kaf_isMainInterpreter(tstate->interpreter)) {
			(void)(_kafOSInputHook_)();
		}
		if (!ReadConsoleW(hStdIn, &wbuf[total_read], wbuflen - total_read, &n_read, nullptr)) {
			err = GetLastError();
			goto exit;
		}
		if (n_read == (DWORD)-1 and (err = GetLastError()) == ERROR_OPERATION_ABORTED) {
			break;
		}
		if (n_read == 0) {
			KafIntT s{};
			err = GetLastError();
			if (err != ERROR_OPERATION_ABORTED)
				goto exit;
			err = 0;
			HANDLE hInterruptEvent = _kafOS_sigintEvent();
			if (WaitForSingleObjectEx(hInterruptEvent, 100, FALSE)
				== WAIT_OBJECT_0) {
				ResetEvent(hInterruptEvent);
				kafEval_restoreThread(tstate);
				//s = kafErr_checkSignals();
				kafEval_saveThread();
				if (s < 0) {
					goto exit;
				}
			}
			break;
		}

		total_read += n_read;
		if (total_read == 0 || wbuf[total_read - 1] == L'\n') {
			break;
		}
		wbuflen += chunk_size;
		if (wbuf == wbuf_local) {
			wbuf[total_read] = '\0';
			wbuf = (wchar_t*)kafMem_dataAlloc(wbuflen * sizeof(wchar_t));
			if (wbuf) {
				wcscpy_s(wbuf, wbuflen, wbuf_local);
			}
			else {
				kafEval_restoreThread(tstate);
				//kafErr_noMemory();
				kafEval_saveThread();
				goto exit;
			}
		}
		else {
			wchar_t* tmp = (wchar_t*)kafMem_dataRealloc(wbuf, wbuflen * sizeof(wchar_t));
			if (tmp == nullptr) {
				kafEval_restoreThread(tstate);
				//kafErr_noMemory();
				kafEval_saveThread();
				goto exit;
			}
			wbuf = tmp;
		}
	}

	if (wbuf[0] == '\x1a') {
		buf = (char*)kafMem_dataAlloc(1);
		if (buf) {
			buf[0] = '\0';
		}
		else {
			kafEval_restoreThread(tstate);
			//kafErr_noMemory();
			kafEval_saveThread();
		}
		goto exit;
	}

	u8len = WideCharToMultiByte(CP_UTF8, 0,
		wbuf, total_read,
		nullptr, 0,
		nullptr, nullptr);
	buf = (char*)kafMem_dataAlloc(u8len + 1);
	if (buf == nullptr) {
		kafEval_restoreThread(tstate);
		//kafErr_noMemory();
		kafEval_saveThread();
		goto exit;
	}

	u8len = WideCharToMultiByte(CP_UTF8, 0,
		wbuf, total_read,
		buf, u8len,
		nullptr, nullptr);
	buf[u8len] = '\0';

exit:
	if (wbuf != wbuf_local) {
		kafMem_dataFree(wbuf);
	}

	if (err) {
		kafEval_restoreThread(tstate);
		//kafErr_setFromWindowsErr(err);
		kafEval_saveThread();
	}
	return buf;
}

#endif /* HAVE_WINDOWS_CONSOLE_IO */ // 250


char* kafOS_stdioReadline(FILE* sys_stdin,
	FILE* sys_stdout, const char* prompt) { // 255
	KafUSizeT n{};
	char* p{}, * pr{};
	KafThread* tstate = _kafOSReadlineThread_;

#ifdef HAVE_WINDOWS_CONSOLE_IO
	const KafConfig* config = _kafInterpreterState_getConfig(tstate->interpreter);
	if (!config->legacyWindowsStdio and sys_stdin == stdin) {
		HANDLE hStdIn{}, hStdErr{};

		hStdIn = _kafGet_osfHandleNoRaise(fileno(sys_stdin));
		hStdErr = _kafGet_osfHandleNoRaise(fileno(stderr));

		if (_get_consoleType(hStdIn) == 'r') {
			fflush(sys_stdout);
			if (prompt) {
				if (_get_consoleType(hStdErr) == 'w') {
					wchar_t* wbuf{};
					KafIntT wlen{};
					wlen = MultiByteToWideChar(CP_UTF8, 0, prompt, -1,
						nullptr, 0);
					if (wlen) {
						wbuf = (wchar_t*)kafMem_dataAlloc(wlen * sizeof(wchar_t));
						if (wbuf == nullptr) {
							kafEval_restoreThread(tstate);
							//kafErr_noMemory();
							kafEval_saveThread();
							return nullptr;
						}
						wlen = MultiByteToWideChar(CP_UTF8, 0, prompt, -1,
							wbuf, wlen);
						if (wlen) {
							DWORD n;
							fflush(stderr);
							/* wlen includes null terminator, so subtract 1 */
							WriteConsoleW(hStdErr, wbuf, wlen - 1, &n, nullptr);
						}
						kafMem_dataFree(wbuf);
					}
				}
				else {
					fprintf(stderr, "%s", prompt);
					fflush(stderr);
				}
			}
			clearerr(sys_stdin);
			return _kafOS_windowsConsoleReadline(tstate, hStdIn);
		}
	}
#endif

	fflush(sys_stdout);
	if (prompt) {
		fprintf(stderr, "%s", prompt);
	}
	fflush(stderr);

	n = 0;
	p = nullptr;
	do {
		size_t incr = (n > 0) ? n + 2 : 100;
		if (incr > INT_MAX) {
			kafMem_dataFree(p);
			kafEval_restoreThread(tstate);
			kafErr_setString(_kafExcOverflowError_, "السطر المدخل طويل جداً");
			kafEval_saveThread();
			return nullptr;
		}
		pr = (char*)kafMem_dataRealloc(p, n + incr);
		if (pr == nullptr) {
			kafMem_dataFree(p);
			kafEval_restoreThread(tstate);
			//kafErr_noMemory();
			kafEval_saveThread();
			return nullptr;
		}
		p = pr;
		KafIntT err = my_fgets(tstate, p + n, (int)incr, sys_stdin);
		if (err == 1) {
			// Interrupt
			kafMem_dataFree(p);
			return nullptr;
		}
		else if (err != 0) {
			// EOF or error
			p[n] = '\0';
			break;
		}
		n += strlen(p + n);
	}
	while (p[n - 1] != '\n');

	pr = (char*)kafMem_dataRealloc(p, n + 1);
	if (pr == nullptr) {
		kafMem_dataFree(p);
		kafEval_restoreThread(tstate);
		//kafErr_noMemory();
		kafEval_saveThread();
		return nullptr;
	}
	return pr;
}



char* (*_kafOSReadlineFunctionPointer_)(FILE*, FILE*, const char*) = nullptr; // 364


char* kafOS_readline(FILE* sys_stdin,
	FILE* sys_stdout, const char* prompt) { // 369
	char* rv{}, * res{};
	KafUSizeT len{};

	KafThread* thread = _kafThread_get();
	if (kafAtomic_loadPtrRelaxed(&_kafOSReadlineThread_) == thread) {
		kafErr_setString(_kafExcRuntimeError_,
			"لا يستطيع إعادة الدخول إلى readline");
		return nullptr;
	}

	KAF_BEGIN_ALLOW_THREADS
		kafMutex_lock(&_kafOSReadlineLock_);
	kafAtomic_storePtrRelaxed(&_kafOSReadlineThread_, thread);
	if (_kafOSReadlineFunctionPointer_ == nullptr) {
		_kafOSReadlineFunctionPointer_ = kafOS_stdioReadline;
	}


	if (!isatty(fileno(sys_stdin)) or !isatty(fileno(sys_stdout)) or
		!kaf_isMainInterpreter(thread->interpreter)) {
		rv = kafOS_stdioReadline(sys_stdin, sys_stdout, prompt);
	}
	else {
		rv = (*_kafOSReadlineFunctionPointer_)(sys_stdin, sys_stdout, prompt);
	}

	kafAtomic_storePtrRelaxed(&_kafOSReadlineThread_, nullptr);
	kafMutex_unlock(&_kafOSReadlineLock_);
	KAF_END_ALLOW_THREADS

		if (rv == nullptr)
			return nullptr;

	len = strlen(rv) + 1;
	res = (char*)kafMem_dataAlloc(len);
	if (res != nullptr) {
		memcpy(res, rv, len);
	}
	else {
		//kafErr_noMemory();
	}
	kafMem_dataFree(rv);

	return res;
}
