#include "kaf.h"

#include "KafCore_ModuleObject.h"
#include "KafCore_Runtime.h"
#include "KafCore_Time.h"



#include <time.h>                 // clock()
#ifdef HAVE_SYS_TIMES_H
#  include <sys/times.h>          // times()
#endif
#ifdef HAVE_SYS_TYPES_H
#  include <sys/types.h>
#endif



static KafIntT kaf_sleep(KafTimeT); // 74


class TimeModuleState { // 77
public:
	KafTypeObject* structTimeType{};
};


static inline TimeModuleState* get_timeState(KafObject* module) { // 90
	void* state = _kafModule_getState(module);
	return (TimeModuleState*)state;
}


static KafObject* _kafFloat_fromKafTime(KafTimeT _t) { // 99
	double d = kafTime_asSecondsDouble(_t);
	return kafFloat_fromDouble(d);
}

static KafObject* time_time(KafObject* _self, KafObject* _unused) { // 107
	KafTimeT t{};
	if (kafTime_time(&t) < 0) {
		return nullptr;
	}
	return _kafFloat_fromKafTime(t);
}


static KafObject* time_sleep(KafObject* _self, KafObject* _timeoutObj) { // 391
	//if (kafSys_audit("time.sleep", "O", timeout_obj) < 0) {
	//	return nullptr;
	//}

	KafTimeT timeout{};
	if (_kafTime_fromSecondsObject(&timeout, _timeoutObj,
		KafTimeRoundT::KafTime_Round_TIMEOUT))
		return nullptr;
	if (timeout < 0) {
		//kafErr_setString(_kafExcValueError_,
		//	"sleep length must be non-negative");
		return nullptr;
	}
	if (kaf_sleep(timeout) != 0) {
		return nullptr;
	}

	return KAF_NONE;
}



static KafStructSequenceField _structTimeTypeFields_[] = { // 418
	{"السنة", "year, for example, 1993"},
	{"الشهر", "month of year, range [1, 12]"},
	{"اليوم", "day of month, range [1, 31]"},
	{"الساعة", "hours, range [0, 23]"},
	{"الدقيقة", "minutes, range [0, 59]"},
	{"الثانية", "seconds, range [0, 61])"},
	{"اليوم_من_الاسبوع", "day of week, range [0, 6], Monday is 0"},
	{"اليو_من_السنة", "day of year, range [1, 366]"},
	{"النظام_الصيفي", "1 if summer time is in effect, 0 if not, and -1 if unknown"},
	{"tm_zone", "abbreviation of timezone name"},
	{"tm_gmtoff", "offset from UTC in seconds"},
	{0}
};

static KafStructSequenceDesc _structTimeTypeDesc_ = { // 433
	"time.struct_time",
	"",
	_structTimeTypeFields_,
	9,
};

 // 446
#if defined(_WINDOWS)
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

static DWORD _timerFlags_ = (DWORD)-1;
#endif


static KafObject* tmtotuple(TimeModuleState* _state, struct tm* _p
#ifndef HAVE_STRUCT_TM_TM_ZONE
	, const char* _zone, time_t _gmtoff
#endif
) { // 454
	KafObject* v = kafStructSequence_new(_state->structTimeType);
	if (v == nullptr) return nullptr;

#define SET_ITEM(_index, _call)							\
    do {												\
        KafObject *obj = (_call);						\
        if (obj == nullptr) {							\
            KAF_DECREF(v);								\
            return nullptr;								\
        }												\
        KAFSTRUCTSEQUENCE_SET_ITEM(v, (_index), obj);	\
    } while (0)

#define SET(_index, _val) \
    SET_ITEM((_index), kafLong_fromLong((long)(_val)))

	SET(0, _p->tm_year + 1900);
	SET(1, _p->tm_mon + 1);         /* Want January == 1 */
	SET(2, _p->tm_mday);
	SET(3, _p->tm_hour);
	SET(4, _p->tm_min);
	SET(5, _p->tm_sec);
	SET(6, (_p->tm_wday + 6) % 7); /* Want Monday == 0 */
	SET(7, _p->tm_yday + 1);        /* Want January, 1 == 1 */
	SET(8, _p->tm_isdst);
#ifdef HAVE_STRUCT_TM_TM_ZONE
	SET_ITEM(9, kafUStr_decodeLocale(_p->tm_zone, "surrogateescape"));
	SET(10, _p->tm_gmtoff);
#else
	SET_ITEM(9, kafUStr_decodeLocale(_zone, "surrogateescape"));
	SET_ITEM(10, _kafLong_fromTimeT(_gmtoff));
#endif /* HAVE_STRUCT_TM_TM_ZONE */

#undef SET
#undef SET_ITEM

	return v;
}

static KafObject* tmtodict(TimeModuleState* _state, struct tm* _p
#ifndef HAVE_STRUCT_TM_TM_ZONE
	, const char* _zone, time_t _gmtoff
#endif
) { // kaf
	KafObject* v = kafDict_new();
	if (v == nullptr) return nullptr;

#define SET_ITEM(_index, _call)							\
    do {												\
        KafObject *obj = (_call);						\
        if (obj == nullptr) {							\
            KAF_DECREF(v);								\
            return nullptr;								\
        }												\
        kafDict_setItemString(v, (_index), obj);	\
    } while (0)

#define SET(_index, _val) \
    SET_ITEM((_index), kafLong_fromLong((long)(_val)))

	SET("السنة", _p->tm_year + 1900);
	SET("الشهر", _p->tm_mon + 1);         /* Want January == 1 */
	SET("اليوم", _p->tm_mday);
	SET("الساعة", _p->tm_hour);
	SET("الدقيقة", _p->tm_min);
	SET("الثانية", _p->tm_sec);
	SET("يوم_اسبوع", (_p->tm_wday + 6) % 7); /* Want Monday == 0 */
	SET("يوم_سنة", _p->tm_yday + 1);        /* Want January, 1 == 1 */
	SET("هل_صيفي", _p->tm_isdst);
#ifdef HAVE_STRUCT_TM_TM_ZONE
	SET_ITEM(9, kafUStr_decodeLocale(_p->tm_zone, "surrogateescape"));
	SET(10, _p->tm_gmtoff);
#else
	SET_ITEM("النطاق", kafUStr_decodeLocale(_zone, "surrogateescape"));
	SET_ITEM("الإزاحة", _kafLong_fromTimeT(_gmtoff));
#endif /* HAVE_STRUCT_TM_TM_ZONE */

#undef SET
#undef SET_ITEM

	return v;
}

static KafIntT parse_timeTArgs(KafObject* _args, const char* _format, time_t* _pwhen) { // 505
	KafObject* ot = nullptr;
	time_t whent{};

	if (!kafArg_parseTuple(_args, _format, &ot))
		return 0;
	if (ot == nullptr or ot == KAF_NONE) {
		whent = time(nullptr);
	}
	else {
		if (_kafTime_objectToTimeT(ot, &whent, KafTimeRoundT::KafTime_Round_FLOOR) == -1)
			return 0;
	}
	*_pwhen = whent;
	return 1;
}

#ifndef HAVE_TIMEGM
static time_t timegm(struct tm* p) { // 545
	return p->tm_sec + p->tm_min * 60 + p->tm_hour * 3600 + p->tm_yday * 86400 +
		(p->tm_year - 70) * 31536000 + ((p->tm_year - 69) / 4) * 86400 -
		((p->tm_year - 1) / 100) * 86400 + ((p->tm_year + 299) / 400) * 86400;
}
#endif


static KafObject* time_localtime(KafObject* _module, KafObject* _args) { // 568 //* review
	time_t when{};
	struct tm buf{};

	if (!parse_timeTArgs(_args, "|O:localtime", &when))
		return nullptr;
	if (_kafTime_localtime(when, &buf) != 0)
		return nullptr;

	TimeModuleState* state = get_timeState(_module);
#ifdef HAVE_STRUCT_TM_TM_ZONE
	return tmtotuple(state, &buf);
#else
	{
		struct tm local = buf;
		char zone[100]{};
		time_t gmtoff{};
		strftime(zone, sizeof(zone), "%Z", &buf);
		gmtoff = timegm(&buf) - when;
		return tmtotuple(state, &local, zone, gmtoff);
	}
#endif
}

static KafObject* time_localtimeDict(KafObject* _module, KafObject* _args) { // kaf
	time_t when{};
	struct tm buf {};

	if (!parse_timeTArgs(_args, "|O:localtime", &when))
		return nullptr;
	if (_kafTime_localtime(when, &buf) != 0)
		return nullptr;

	TimeModuleState* state = get_timeState(_module);
#ifdef HAVE_STRUCT_TM_TM_ZONE
	return tmtotuple(state, &buf);
#else
	{
		struct tm local = buf;
		char zone[100]{};
		time_t gmtoff{};
		strftime(zone, sizeof(zone), "%Z", &buf);
		gmtoff = timegm(&buf) - when;
		return tmtodict(state, &local, zone, gmtoff);
	}
#endif
}




 // 594
#if defined(__linux__) && !defined(__GLIBC__)
static const char* _utcString_ = nullptr;
#endif



static KafIntT get_tmArg(TimeModuleState* _state, KafObject* _args,
	struct tm* _p, const char* _format) { // 608
	KafIntT y{};

	memset((void*)_p, '\0', sizeof(struct tm));

	if (!KAFTUPLE_CHECK(_args)) {
		//kafErr_setString(_kafExcTypeError_,
		//	"Tuple or struct_time argument required");
		return 0;
	}

	if (!kafArg_parseTuple(_args, _format,
		&y, &_p->tm_mon, &_p->tm_mday,
		&_p->tm_hour, &_p->tm_min, &_p->tm_sec,
		&_p->tm_wday, &_p->tm_yday, &_p->tm_isdst))
		return 0;

	if (y < INT_MIN + 1900) {
		kafErr_setString(_kafExcOverflowError_, "السنة المدخلة خارج النطاق");
		return 0;
	}

	_p->tm_year = y - 1900;
	_p->tm_mon--;
	_p->tm_wday = (_p->tm_wday + 1) % 7;
	_p->tm_yday--;
#ifdef HAVE_STRUCT_TM_TM_ZONE
	if (KAF_IS_TYPE(_args, state->structTimeType)) {
		KafObject* item{};
		item = KAFSTRUCTSEQUENCE_GET_ITEM(_args, 9);
		if (item != KAF_NONE) {
			_p->tm_zone = (char*)kafUStr_asUTF8(item);
			if (_p->tm_zone == nullptr) {
				return 0;
			}
#if defined(__linux__) and !defined(__GLIBC__)
			if (_utcString_ and strcmp(_p->tm_zone, _utcString_) == 0) {
				_p->tm_zone = _utcString_;
			}
			else if (_tzname[0] and strcmp(_p->tm_zone, _tzname[0]) == 0) {
				_p->tm_zone = _tzname[0];
			}
			else if (_tzname[1] and strcmp(_p->tm_zone, _tzname[1]) == 0) {
				_p->tm_zone = _tzname[1];
			}
#endif
		}
		item = KAFSTRUCTSEQUENCE_GET_ITEM(_args, 10);
		if (item != KAF_NONE) {
			_p->tm_gmtoff = kafLong_asLong(item);
			if (kafErr_occurred())
				return 0;
		}
	}
#endif /* HAVE_STRUCT_TM_TM_ZONE */
	return 1;
}


static KafIntT checktm(struct tm* _buf) { // 676
	if (_buf->tm_mon == -1)
		_buf->tm_mon = 0;
	else if (_buf->tm_mon < 0 or _buf->tm_mon > 11) {
		kafErr_setString(_kafExcValueError_, "الشهر المدخل خارج النطاق السنوي");
		return 0;
	}
	if (_buf->tm_mday == 0)
		_buf->tm_mday = 1;
	else if (_buf->tm_mday < 0 or _buf->tm_mday > 31) {
		kafErr_setString(_kafExcValueError_, "اليوم المدخل خارج النطاق الشهري");
		return 0;
	}
	if (_buf->tm_hour < 0 or _buf->tm_hour > 23) {
		kafErr_setString(_kafExcValueError_, "الساعة المدخلة خارج النطاق اليومي");
		return 0;
	}
	if (_buf->tm_min < 0 or _buf->tm_min > 59) {
		kafErr_setString(_kafExcValueError_, "الدقيقة المدخلة خارج نطاق الساعة");
		return 0;
	}
	if (_buf->tm_sec < 0 or _buf->tm_sec > 61) {
		kafErr_setString(_kafExcValueError_, "الثانية المدخلة خارج نطاق الدقيقة");
		return 0;
	}
	if (_buf->tm_wday < 0) {
		kafErr_setString(_kafExcValueError_, "اليوم المدخل خارج نطاق الاسبوع");
		return 0;
	}
	if (_buf->tm_yday == -1)
		_buf->tm_yday = 0;
	else if (_buf->tm_yday < 0 or _buf->tm_yday > 365) {
		kafErr_setString(_kafExcValueError_, "اليوم المدخل خارج نطاق السنة");
		return 0;
	}
	return 1;
}


static KafObject* _asctime(struct tm* _timeptr) { // 969
	static const char wday_name[7][17] = {
		"الأحد", "الإثنين", "الثلاثاء", "الإربعاء", "الخميس", "الجمعة", "السبت"
	};
	static const char mon_name[12][13] = {
		"يناير", "فبراير", "مارس", "أبريل", "مايو", "يونيو",
		"يوليو", "أغسطس", "سبتمبر", "أكتوبر", "نوفمبر", "ديسمبر"
	};
	return kafUStr_fromFormat(
		"%.18s %.14s%3d %.2d:%.2d:%.2d %d",
		wday_name[_timeptr->tm_wday],
		mon_name[_timeptr->tm_mon],
		_timeptr->tm_mday, _timeptr->tm_hour,
		_timeptr->tm_min, _timeptr->tm_sec,
		1900 + _timeptr->tm_year);
}

static KafObject* time_asctime(KafObject* _module, KafObject* _args) { // 990
	KafObject* tup = nullptr;
	struct tm buf {};

	if (!kafArg_unpackTuple(_args, "منسق", 0, 1, &tup))
		return nullptr;

	TimeModuleState* state = get_timeState(_module);
	if (tup == nullptr) {
		time_t tt = time(nullptr);
		if (_kafTime_localtime(tt, &buf) != 0)
			return nullptr;
	}
	else if (!get_tmArg(state, tup, &buf,
		"iiiiiiiii;asctime(): معاملات مترابطة الوقت غير صحيحة") ||
		!checktm(&buf))
	{
		return nullptr;
	}
	return _asctime(&buf);
}






static KafIntT time_exec(KafObject* module) { // 1942
	TimeModuleState* state = get_timeState(module);
	// struct_time type
	state->structTimeType = kafStructSequence_newType(&_structTimeTypeDesc_);
	if (state->structTimeType == nullptr) {
		return -1;
	}
	if (kafModule_addType(module, state->structTimeType)) {
		return -1;
	}

#if defined(__linux__) && !defined(__GLIBC__)
	struct tm tm;
	const time_t zero = 0;
	if (gmtime_r(&zero, &tm) != nullptr)
		_utcString_ = tm.tm_zone;
#endif

#if defined(_WINDOWS)
	if (_timerFlags_ == (DWORD)-1) {
		DWORD test_flags = CREATE_WAITABLE_TIMER_HIGH_RESOLUTION;
		HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, test_flags,
			TIMER_ALL_ACCESS);
		if (timer == nullptr) {
			// CREATE_WAITABLE_TIMER_HIGH_RESOLUTION is not supported.
			_timerFlags_ = 0;
		}
		else {
			// CREATE_WAITABLE_TIMER_HIGH_RESOLUTION is supported.
			_timerFlags_ = CREATE_WAITABLE_TIMER_HIGH_RESOLUTION;
			CloseHandle(timer);
		}
	}
#endif

	return 0;
}

static KafMethodDef _timeMethods_[] = { // 1870
	{"الان", time_time, METHOD_NOARGS},
	{"غفوة", time_sleep, METHOD_O},
	{"وقت", time_localtimeDict, METHOD_VARARGS},
	{"منسق", time_asctime, METHOD_VARARGS},
	{nullptr, nullptr}           /* sentinel */
};

static KafModuleDefSlot _timeSlots_[] = {
	{KAF_MOD_EXEC, (void*)time_exec},
	{KAF_MOD_MULTIPLE_INTERPRETERS, KAF_MOD_PER_INTERPRETER_GIL_SUPPORTED},
	{KAF_MOD_GIL, KAF_MOD_GIL_NOT_USED},
	{0, nullptr}
};

static KafModuleDef _timeModule_ = {
	.base = KAFMODULEDEF_HEAD_INIT,
	.name = "الوقت",
	//.size = sizeof(TimeModuleState),
	.methods = _timeMethods_,
	.slots = _timeSlots_,
	//.traverse = time_module_traverse,
	//.clear = time_module_clear,
	//.free = time_module_free,
};



KAFMODINIT_FUNC kafInit_time(void) {
	return kafModuleDef_init(&_timeModule_);
}





static KafIntT kaf_sleep(KafTimeT timeout) { // 2181
#ifndef _WINDOWS
#ifdef HAVE_CLOCK_NANOSLEEP
	struct timespec timeout_abs {};
#elif defined(HAVE_NANOSLEEP)
	struct timespec timeout_ts {};
#else
	struct timeval timeout_tv {};
#endif
	KafTimeT deadline{}, monotonic{};
	KafIntT err = 0;

	if (kafTime_monotonic(&monotonic) < 0) {
		return -1;
	}
	deadline = monotonic + timeout;
#ifdef HAVE_CLOCK_NANOSLEEP
	if (_kafTime_asTimeSpec(deadline, &timeout_abs) < 0) {
		return -1;
	}
#endif

	do {
#ifdef HAVE_CLOCK_NANOSLEEP
		// use timeout_abs
#elif defined(HAVE_NANOSLEEP)
		if (_kafTime_asTimeSpec(timeout, &timeout_ts) < 0) {
			return -1;
		}
#else
		if (_kafTime_asTimEval(timeout, &timeout_tv, KafTimeRoundT::KafTime_Round_CEILING) < 0) {
			return -1;
		}
#endif

		KafIntT ret{};
		KAF_BEGIN_ALLOW_THREADS
#ifdef HAVE_CLOCK_NANOSLEEP
			ret = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &timeout_abs, nullptr);
		err = ret;
#elif defined(HAVE_NANOSLEEP)
			ret = nanosleep(&timeout_ts, nullptr);
		err = errno;
#else
			ret = select(0, (fd_set*)0, (fd_set*)0, (fd_set*)0, &timeout_tv);
		err = errno;
#endif
		KAF_END_ALLOW_THREADS

			if (ret == 0) {
				break;
			}

		if (err != EINTR) {
			errno = err;
			//kafErr_setFromErrno(_kafExcOSError_);
			return -1;
		}

		/* sleep was interrupted by SIGINT */
		//if (kafErr_checkSignals()) {
		//	return -1;
		//}

#ifndef HAVE_CLOCK_NANOSLEEP
		if (kafTime_monotonic(&monotonic) < 0) {
			return -1;
		}
		timeout = deadline - monotonic;
		if (timeout < 0) {
			break;
		}
		/* retry with the recomputed delay */
#endif
	} while (1);

	return 0;
#else  // _WINDOWS
	KafTimeT timeout_100ns = _kafTime_as100Nanoseconds(timeout,
		KafTimeRoundT::KafTime_Round_CEILING);

	// Maintain Windows Sleep() semantics for time.sleep(0)
	if (timeout_100ns == 0) {
		KAF_BEGIN_ALLOW_THREADS
			// A value of zero causes the thread to relinquish the remainder of its
			// time slice to any other thread that is ready to run. If there are no
			// other threads ready to run, the function returns immediately, and
			// the thread continues execution.
			Sleep(0);
		KAF_END_ALLOW_THREADS
			return 0;
	}

	LARGE_INTEGER relativeTimeout{};
	// SetWaitableTimer(): a negative due time indicates relative time
	relativeTimeout.QuadPart = -timeout_100ns;

	HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, _timerFlags_,
		TIMER_ALL_ACCESS);
	if (timer == nullptr) {
		//kafErr_setFromWindowsErr(0);
		return -1;
	}

	if (!SetWaitableTimerEx(timer, &relativeTimeout,
		0, // no period; the timer is signaled once
		nullptr, nullptr, // no completion routine
		nullptr,  // no wake context; do not resume from suspend
		0)) // no tolerable delay for timer coalescing
	{
		//kafErr_setFromWindowsErr(0);
		goto error;
	}

	// Only the main thread can be interrupted by SIGINT.
	// Signal handlers are only executed in the main thread.
	if (_kafOS_isMainThread()) {
		HANDLE sigint_event = _kafOS_sigintEvent();

		while (1) {
			// Check for pending SIGINT signal before resetting the event
			//if (kafErr_checkSignals()) {
			//	goto error;
			//}
			ResetEvent(sigint_event);

			HANDLE events[] = { timer, sigint_event };
			DWORD rc;

			KAF_BEGIN_ALLOW_THREADS
				rc = WaitForMultipleObjects(KAF_ARRAY_LENGTH(events), events,
					// bWaitAll
					FALSE,
					// No wait timeout
					INFINITE);
			KAF_END_ALLOW_THREADS

				if (rc == WAIT_FAILED) {
					//kafErr_setFromWindowsErr(0);
					goto error;
				}

			if (rc == WAIT_OBJECT_0) {
				// Timer signaled: we are done
				break;
			}
		}
	}
	else {
		DWORD rc;
	
		KAF_BEGIN_ALLOW_THREADS
		rc = WaitForSingleObject(timer, INFINITE);
		KAF_END_ALLOW_THREADS
	
			if (rc == WAIT_FAILED) {
				//kafErr_setFromWindowsErr(0);
				goto error;
			}
	}

	CloseHandle(timer);
	return 0;

error:
	CloseHandle(timer);
	return -1;
#endif
}
