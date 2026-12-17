#include "kaf.h"

#include "KafCore_Time.h"

#include <time.h>                 // gmtime_r()
#ifdef HAVE_SYS_TIME_H
#  include <sys/time.h>           // gettimeofday()
#endif
#ifdef MS_WINDOWS
#  include <winsock2.h>           // struct timeval
#endif

#if defined(__APPLE__)
#  include <mach/mach_time.h>     // mach_absolute_time(), mach_timebase_info()

#if defined(__APPLE__) and defined(__has_builtin)
#  if __has_builtin(__builtin_available)
#    define HAVE_CLOCK_GETTIME_RUNTIME __builtin_available(macOS 10.12, iOS 10.0, tvOS 10.0, watchOS 3.0, *)
#  endif
#endif
#endif


/* To millisecond (10^-3) */
#define SEC_TO_MS 1000

/* To microseconds (10^-6) */
#define MS_TO_US 1000
#define SEC_TO_US (SEC_TO_MS * MS_TO_US)

/* To nanoseconds (10^-9) */
#define US_TO_NS 1000
#define MS_TO_NS (MS_TO_US * US_TO_NS)
#define SEC_TO_NS (SEC_TO_MS * MS_TO_NS)

/* Conversion from nanoseconds */
#define NS_TO_MS (1000 * 1000)
#define NS_TO_US (1000)
#define NS_TO_100NS (100)

#if SIZEOF_TIME_T == SIZEOF_LONG_LONG
#  define KAF_TIMET_MAX LLONG_MAX
#  define KAF_TIMET_MIN LLONG_MIN
#elif SIZEOF_TIME_T == SIZEOF_LONG
#  define KAF_TIMET_MAX LONG_MAX
#  define KAF_TIMET_MIN LONG_MIN
#else
#  error "unsupported time_t size"
#endif









// 58
#ifdef _WINDOWS
KafTimeFraction _kafQPCBase_ = { .numer = 0, .denom = 0 };

// Forward declaration
static KafIntT kafWin_perfCounterFrequency(KafTimeFraction*, KafIntT);
#endif



static KafTimeT kafTime_gcd(KafTimeT x, KafTimeT y) { // 66
	while (y != 0) {
		KafTimeT tmp = y;
		y = x % y;
		x = tmp;
	}

	return x;
}

KafIntT kafTimeFraction_set(KafTimeFraction* frac,
	KafTimeT numer, KafTimeT denom) { // 82
	if (numer < 1 or denom < 1) {
		return -1;
	}

	KafTimeT gcd = kafTime_gcd(numer, denom);
	frac->numer = numer / gcd;
	frac->denom = denom / gcd;
	return 0;
}




double kafTimeFraction_resolution(const KafTimeFraction* _frac) { // 96
	return (double)_frac->numer / (double)_frac->denom / 1e9;
}


static void kafTime_timeTOverflow() { // 103
	kafErr_setString(_kafExcOverflowError_,
		"الطابع الزمني خارج نطاق النظام الأساسي time_t");
}

static void kafTime_overflow(void) { // 111
	kafErr_setString(_kafExcOverflowError_,
		"الطابع الزمني كبير جداً ولا يمكن تحويله إلى KafTimeT");
}

static inline KafIntT kafTime_add(KafTimeT* _t1, KafTimeT _t2) { // 120
	if (_t2 > 0 and *_t1 > KAFTIME_MAX - _t2) {
		*_t1 = KAFTIME_MAX;
		return -1;
	}
	else if (_t2 < 0 && *_t1 < KAFTIME_MIN - _t2) {
		*_t1 = KAFTIME_MIN;
		return -1;
	}
	else {
		*_t1 += _t2;
		return 0;
	}
}


KafTimeT _kafTime_add(KafTimeT _t1, KafTimeT _t2) { // 138
	(void)kafTime_add(&_t1, _t2);
	return _t1;
}


static inline KafIntT kafTimeMul_checkOverflow(KafTimeT _a, KafTimeT _b) { // 146
	if (_b != 0) {
		return ((_a < KAFTIME_MIN / _b) or (KAFTIME_MAX / _b < _a));
	}
	else {
		return 0;
	}
}



static inline KafIntT kafTime_mul(KafTimeT* _t, KafTimeT _k) { // 160
	if (kafTimeMul_checkOverflow(*_t, _k)) {
		*_t = (*_t >= 0) ? KAFTIME_MAX : KAFTIME_MIN;
		return -1;
	}
	else {
		*_t *= _k;
		return 0;
	}
}


static inline KafTimeT _kafTime_mul(KafTimeT _t, KafTimeT _k) { // 176
	(void)kafTime_mul(&_t, _k);
	return _t;
}




KafTimeT kafTimeFraction_mul(KafTimeT _ticks,
	const KafTimeFraction* _frac) { // 184
	const KafTimeT mul = _frac->numer;
	const KafTimeT div = _frac->denom;

	if (div == 1) {
		// Fast-path taken by mach_absolute_time() with 1/1 time base.
		return _kafTime_mul(_ticks, mul);
	}

	/* Compute (ticks * mul / div) in two parts to reduce the risk of integer
	   overflow: compute the integer part, and then the remaining part.

	   (ticks * mul) / div == (ticks / div) * mul + (ticks % div) * mul / div
	*/
	KafTimeT intpart, remaining;
	intpart = _ticks / div;
	_ticks %= div;
	remaining = _kafTime_mul(_ticks, mul) / div;
	// intpart * mul + remaining
	return _kafTime_add(_kafTime_mul(intpart, mul), remaining);
}


time_t _kafLong_asTimeT(KafObject* _obj) { // 209
#if SIZEOF_TIME_T == SIZEOF_LONG_LONG
	long long val = kafLong_asLongLong(_obj);
#elif SIZEOF_TIME_T <= SIZEOF_LONG
	long val = kafLong_asLong(_obj);
#else
#   error "unsupported time_t size"
#endif
	if (val == -1 and kafErr_occurred()) {
		if (kafErr_exceptionMatches(_kafExcOverflowError_)) {
			kafTime_timeTOverflow();
		}
		return -1;
	}
	return (time_t)val;
}


KafObject* _kafLong_fromTimeT(time_t _t) { // 229
#if SIZEOF_TIME_T == SIZEOF_LONG_LONG
	return kafLong_fromLongLong((long long)_t);
#elif SIZEOF_TIME_T <= SIZEOF_LONG
	return kafLong_fromLong((long)_t);
#else
#   error "unsupported time_t size"
#endif
}

static KafIntT _kafTime_asTimeT(KafTimeT t, time_t* t2) { // 244
#if SIZEOF_TIME_T < _SIZEOF_KAFTIME_T
	if ((KafTimeT)KAF_TIMET_MAX < t) {
		*t2 = KAF_TIMET_MAX;
		return -1;
	}
	if (t < (KafTimeT)KAF_TIMET_MIN) {
		*t2 = KAF_TIMET_MIN;
		return -1;
	}
#endif
	* t2 = (time_t)t;
	return 0;
}


#ifdef _WINDOWS
static KafIntT _kafTime_asCLong(KafTimeT t, long* t2) { // 265
#if SIZEOF_LONG < _SIZEOF_KAFTIME_T
	if ((KafTimeT)LONG_MAX < t) {
		*t2 = LONG_MAX;
		return -1;
	}
	if (t < (KafTimeT)LONG_MIN) {
		*t2 = LONG_MIN;
		return -1;
	}
#endif
	* t2 = (long)t;
	return 0;
}
#endif


static double kafTime_roundHalfEven(double x) { // 286
	double rounded = round(x);
	if (fabs(x - rounded) == 0.5) {
		/* halfway case: round to even */
		rounded = 2.0 * round(x / 2.0);
	}
	return rounded;
}

static double kafTime_round(double x, KafTimeRoundT round) { // 298
	volatile double d{};

	d = x;
	if (round == KafTimeRoundT::KafTime_Round_HALF_EVEN) {
		d = kafTime_roundHalfEven(d);
	}
	else if (round == KafTimeRoundT::KafTime_Round_CEILING) {
		d = ceil(d);
	}
	else if (round == KafTimeRoundT::KafTime_Round_FLOOR) {
		d = floor(d);
	}
	else {
		d = (d >= 0.0) ? ceil(d) : floor(d);
	}
	return d;
}






KafIntT _kafTime_objectToTimeT(KafObject* _obj,
	time_t* _sec, KafTimeRoundT _round) { // 401
	if (KAFFLOAT_CHECK(_obj)) {
		double intpart{};
		volatile double d{};

		d = kafFloat_asDouble(_obj);
		if (isnan(d)) {
			kafErr_setString(_kafExcValueError_, "قيمة غير صحيحة - ليست رقم");
			return -1;
		}

		d = kafTime_round(d, _round);
		(void)modf(d, &intpart);

		if (!((double)KAF_TIMET_MIN <= intpart and intpart < -(double)KAF_TIMET_MIN)) {
			kafTime_timeTOverflow();
			return -1;
		}
		*_sec = (time_t)intpart;
		return 0;
	}
	else {
		*_sec = _kafLong_asTimeT(_obj);
		if (*_sec == (time_t)-1 and kafErr_occurred()) {
			return -1;
		}
		return 0;
	}
}



KafTimeT _kafTime_fromMicrosecondsClamp(KafTimeT _us) { // 465
	KafTimeT ns_ = _kafTime_mul(_us, US_TO_NS);
	return ns_;
}




#ifdef HAVE_CLOCK_GETTIME
static KafIntT kafTime_fromTimeSpec(KafTimeT* tp, const struct timespec* ts,
	KafIntT raise_exc) { // 498

	KafTimeT t{}, tv_nsec{};

	t = (KafTimeT)ts->tv_sec;

	KafIntT res1 = kafTime_mul(&t, SEC_TO_NS);

	tv_nsec = ts->tv_nsec;
	KafIntT res2 = kafTime_add(&t, tv_nsec);

	*tp = t;

	if (raise_exc and (res1 < 0 or res2 < 0)) {
		kafTime_overflow();
		return -1;
	}
	return 0;
}

KafIntT _kafTime_fromTimeSpec(KafTimeT* tp, const struct timespec* ts) { // 522
	return kafTime_fromTimeSpec(tp, ts, 1);
}
#endif


static KafIntT kafTime_fromDouble(KafTimeT* tp,
	double value, KafTimeRoundT round, long unit_to_ns) { // 565
	volatile double d{};

	d = value;
	d *= (double)unit_to_ns;
	d = kafTime_round(d, round);

	if (!((double)KAFTIME_MIN <= d and d < -(double)KAFTIME_MIN)) {
		kafTime_timeTOverflow();
		*tp = 0;
		return -1;
	}
	KafTimeT ns = (KafTimeT)d;

	*tp = ns;
	return 0;
}


static KafIntT kafTime_fromObject(KafTimeT* tp,
	KafObject* obj, KafTimeRoundT round, long unit_to_ns) { // 590
	if (KAFFLOAT_CHECK(obj)) {
		double d{};
		d = kafFloat_asDouble(obj);
		if (isnan(d)) {
			kafErr_setString(_kafExcValueError_, "قيمة غير متوقعة (ليست عدد)");
			return -1;
		}
		return kafTime_fromDouble(tp, d, round, unit_to_ns);
	}
	else {
		long long sec = kafLong_asLongLong(obj);
		if (sec == -1 and kafErr_occurred()) {
			if (kafErr_exceptionMatches(_kafExcOverflowError_)) {
				kafTime_overflow();
			}
			return -1;
		}

		static_assert(sizeof(long long) <= sizeof(KafTimeT),
			"KafTimeT is smaller than long long");
		KafTimeT ns = (KafTimeT)sec;
		if (kafTime_mul(&ns, unit_to_ns) < 0) {
			kafTime_overflow();
			return -1;
		}

		*tp = ns;
		return 0;
	}
}

KafIntT _kafTime_fromSecondsObject(KafTimeT* _tp,
	KafObject* _obj, KafTimeRoundT _round) { // 626
	return kafTime_fromObject(_tp, _obj, _round, SEC_TO_NS);
}


double kafTime_asSecondsDouble(KafTimeT _ns) { // 640
	volatile double d{};

	if (_ns % SEC_TO_NS == 0) {
		KafTimeT secs = _ns / SEC_TO_NS;
		d = (double)secs;
	}
	else {
		d = (double)_ns;
		d /= 1e9;
	}
	return d;
}


static KafTimeT kafTime_divideRoundUp(const KafTimeT t, const KafTimeT k) { // 675
	if (t >= 0) {
		KafTimeT q = t / k;
		if (t % k) {
			q += 1;
		}
		return q;
	}
	else {
		KafTimeT q = t / k;
		if (t % k) {
			q -= 1;
		}
		return q;
	}
}




static KafTimeT kafTime_divide(const KafTimeT t, const KafTimeT k,
	const KafTimeRoundT round) { // 700
	if (round == KafTimeRoundT::KafTime_Round_HALF_EVEN) {
		KafTimeT x = t / k;
		KafTimeT r = t % k;
		KafTimeT abs_r = KAF_ABS(r);
		if (abs_r > k / 2 or (abs_r == k / 2 and (KAF_ABS(x) & 1))) {
			if (t >= 0) {
				x++;
			}
			else {
				x--;
			}
		}
		return x;
	}
	else if (round == KafTimeRoundT::KafTime_Round_CEILING) {
		if (t >= 0) {
			return kafTime_divideRoundUp(t, k);
		}
		else {
			return t / k;
		}
	}
	else if (round == KafTimeRoundT::KafTime_Round_FLOOR) {
		if (t >= 0) {
			return t / k;
		}
		else {
			return kafTime_divideRoundUp(t, k);
		}
	}
	else {
		return kafTime_divideRoundUp(t, k);
	}
}


static KafIntT kafTime_divMod(const KafTimeT _t, const KafTimeT _k,
	KafTimeT* _pq, KafTimeT* _pr) { // 742
	KafTimeT q = _t / _k;
	KafTimeT r = _t % _k;
	if (r < 0) {
		if (q == KAFTIME_MIN) {
			*_pq = KAFTIME_MIN;
			*_pr = 0;
			return -1;
		}
		r += _k;
		q -= 1;
	}

	*_pq = q;
	*_pr = r;
	return 0;
}


#ifdef _WINDOWS
KafTimeT _kafTime_as100Nanoseconds(KafTimeT _ns,
	KafTimeRoundT _round) { // 771
	return kafTime_divide(_ns, NS_TO_100NS, _round);
}
#endif


KafTimeT _kafTime_asMilliseconds(KafTimeT _ns, KafTimeRoundT _round) { // 786
	return kafTime_divide(_ns, NS_TO_MS, _round);
}




static KafIntT kafTime_asTimEval(KafTimeT _ns, KafTimeT* _ptvSec,
	KafIntT* _ptvUsec, KafTimeRoundT _round) { // 793
	KafTimeT us = kafTime_divide(_ns, US_TO_NS, _round);

	KafTimeT tvSec{}, tvUsec{};
	KafIntT res = kafTime_divMod(us, SEC_TO_US, &tvSec, &tvUsec);
	*_ptvSec = tvSec;
	*_ptvUsec = (int)tvUsec;
	return res;
}

static KafIntT kafTime_asTimEvalStruct(KafTimeT t, struct timeval* tv,
	KafTimeRoundT round, KafIntT raise_exc) { // 807
	KafTimeT tv_sec{};
	KafIntT tv_usec{};
	KafIntT res = kafTime_asTimEval(t, &tv_sec, &tv_usec, round);
	KafIntT res2{};
#ifdef _WINDOWS
	// On Windows, timeval.tv_sec type is long
	res2 = _kafTime_asCLong(tv_sec, &tv->tv_sec);
#else
	res2 = _kafTime_asTimeT(tv_sec, &tv->tv_sec);
#endif
	if (res2 < 0) {
		tv_usec = 0;
	}
	tv->tv_usec = tv_usec;

	if (raise_exc and (res < 0 or res2 < 0)) {
		kafTime_timeTOverflow();
		return -1;
	}
	return 0;
}


KafIntT _kafTime_asTimEval(KafTimeT t,
	struct timeval* tv, KafTimeRoundT round) { // 834
	return kafTime_asTimEvalStruct(t, tv, round, 1);
}



#if defined(HAVE_CLOCK_GETTIME) or defined(HAVE_KQUEUE) // 862

static KafIntT kafTime_asTimeSpec(KafTimeT ns, timespec* ts, KafIntT raise_exc) { // 863
	KafTimeT tv_sec{}, tv_nsec{};
	KafIntT res = kafTime_divMod(ns, SEC_TO_NS, &tv_sec, &tv_nsec);

	KafIntT res2 = _kafTime_asTimeT(tv_sec, &ts->tv_sec);
	if (res2 < 0) {
		tv_nsec = 0;
	}
	ts->tv_nsec = tv_nsec;

	if (raise_exc and (res < 0 or res2 < 0)) {
		kafTime_timeTOverflow();
		return -1;
	}
	return 0;
}

void _kafTime_asTimeSpecClamp(KafTimeT t, timespec* ts) { // 882
	kafTime_asTimeSpec(t, ts, 0);
}

KafIntT _kafTime_asTimeSpec(KafTimeT t, struct timespec* ts) { // 892
	return kafTime_asTimeSpec(t, ts, 1);
}

#endif // 893

static KafIntT kafGet_systemClock(KafTimeT* tp, KafClockInfoT* info, KafIntT raise_exc) { // 897
	if (raise_exc) {
	}

#ifdef _WINDOWS
	FILETIME system_time{};
	ULARGE_INTEGER large{};

	GetSystemTimePreciseAsFileTime(&system_time);
	large.u.LowPart = system_time.dwLowDateTime;
	large.u.HighPart = system_time.dwHighDateTime;
	/* 11,644,473,600,000,000,000: number of nanoseconds between
	   the 1st january 1601 and the 1st january 1970 (369 years + 89 leap
	   days). */
	KafTimeT ns = large.QuadPart * 100 - 11644473600000000000;
	*tp = ns;
	if (info) {
		// GetSystemTimePreciseAsFileTime() is implemented using
		// QueryPerformanceCounter() internally.
		if (_kafQPCBase_.denom == 0) {
			if (kafWin_perfCounterFrequency(&_kafQPCBase_, raise_exc) < 0) {
				return -1;
			}
		}

		info->implementation = "GetSystemTimePreciseAsFileTime()";
		info->monotonic = 0;
		info->resolution = kafTimeFraction_resolution(&_kafQPCBase_);
		info->adjustable = 1;
	}

#else   /* _WINDOWS */
	KafIntT err{};
#if defined(HAVE_CLOCK_GETTIME)
	struct timespec ts;
#endif

#if !defined(HAVE_CLOCK_GETTIME) or defined(__APPLE__)
	struct timeval tv;
#endif

#ifdef HAVE_CLOCK_GETTIME

#ifdef HAVE_CLOCK_GETTIME_RUNTIME
	if (HAVE_CLOCK_GETTIME_RUNTIME) {
	#endif

		err = clock_gettime(CLOCK_REALTIME, &ts);
		if (err) {
			if (raise_exc) {
				//kafErr_setFromErrno(_kafExcOSError_);
			}
			return -1;
		}
		if (kafTime_fromTimeSpec(tp, &ts, raise_exc) < 0) {
			return -1;
		}

		if (info) {
			struct timespec res;
			info->implementation = "clock_gettime(CLOCK_REALTIME)";
			info->monotonic = 0;
			info->adjustable = 1;
			if (clock_getres(CLOCK_REALTIME, &res) == 0) {
				info->resolution = (double)res.tv_sec + (double)res.tv_nsec * 1e-9;
			}
			else {
				info->resolution = 1e-9;
			}
		}

	#ifdef HAVE_CLOCK_GETTIME_RUNTIME
	}
	else {
	#endif

	#endif

	#if !defined(HAVE_CLOCK_GETTIME) || defined(HAVE_CLOCK_GETTIME_RUNTIME)

		/* test gettimeofday() */
		err = gettimeofday(&tv, (struct timezone*)NULL);
		if (err) {
			if (raise_exc) {
				//kafErr_setFromErrno(_kafExcOSError_);
			}
			return -1;
		}
		//if (kafTime_fromTimeVal(tp, &tv, raise_exc) < 0) {
		//	return -1;
		//}

		if (info) {
			info->implementation = "gettimeofday()";
			info->resolution = 1e-6;
			info->monotonic = 0;
			info->adjustable = 1;
		}

	#if defined(HAVE_CLOCK_GETTIME_RUNTIME) && defined(HAVE_CLOCK_GETTIME)
	} /* end of availability block */
#endif

#endif   /* !HAVE_CLOCK_GETTIME */
#endif   /* !MS_WINDOWS */
	return 0;
}



KafIntT kafTime_time(KafTimeT* _result) { // 1015
	if (kafGet_systemClock(_result, nullptr, 1) < 0) {
		*_result = 0;
		return -1;
	}
	return 0;
}


KafIntT kafTime_timeRaw(KafTimeT* _result) { // 1022
	if (kafGet_systemClock(_result, nullptr, 0) < 0) {
		*_result = 0;
		return -1;
	}
	return 0;
}




#ifdef _WINDOWS
static KafIntT kafWin_perfCounterFrequency(KafTimeFraction* _base,
	KafIntT _raiseExc) { // 1041
	LARGE_INTEGER freq;
	(void)QueryPerformanceFrequency(&freq);
	LONGLONG frequency = freq.QuadPart;

	KafTimeT denom = (KafTimeT)frequency;

	// Known QueryPerformanceFrequency() values:
	//
	// * 10,000,000 (10 MHz): 100 ns resolution
	// * 3,579,545 Hz (3.6 MHz): 279 ns resolution
	if (kafTimeFraction_set(_base, SEC_TO_NS, denom) < 0) {
		if (_raiseExc) {
			kafErr_setString(_kafExcRuntimeError_,
				"غير صحيح QueryPerformanceFrequency");
		}
		return -1;
	}
	return 0;
}


static KafIntT kafGet_winPerfCounter(KafTimeT* _tp,
	KafClockInfoT* _info, KafIntT _raiseExc) { // 1071

	if (_kafQPCBase_.denom == 0) {
		if (kafWin_perfCounterFrequency(&_kafQPCBase_, _raiseExc) < 0) {
			return -1;
		}
	}

	if (_info) {
		_info->implementation = "QueryPerformanceCounter()";
		_info->resolution = kafTimeFraction_resolution(&_kafQPCBase_);
		_info->monotonic = 1;
		_info->adjustable = 0;
	}

	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	LONGLONG ticksll = now.QuadPart;

	KafTimeT ticks;
	static_assert(sizeof(ticksll) <= sizeof(ticks),
		"LONGLONG is larger than KafTimeT");
	ticks = (KafTimeT)ticksll;

	*_tp = kafTimeFraction_mul(ticks, &_kafQPCBase_);
	return 0;
}
#endif  // _WINDOWS



#ifdef __APPLE__
static KafIntT kafMach_timeBaseInfo(KafTimeFraction* base, KafIntT raise_exc) { // 1107
	mach_timebase_info_data_t timebase;
	(void)mach_timebase_info(&timebase);

	KafTimeT numer = (KafTimeT)timebase.numer;
	KafTimeT denom = (KafTimeT)timebase.denom;

	// Known time bases:
	//
	// * (1, 1) on Intel: 1 ns
	// * (1000000000, 33333335) on PowerPC: ~30 ns
	// * (1000000000, 25000000) on PowerPC: 40 ns
	if (kafTimeFraction_set(base, numer, denom) < 0) {
		if (raise_exc) {
			kafErr_setString(_kafExcRuntimeError_,
				"غير صحيح mach_timebase_info");
		}
		return -1;
	}
	return 0;
}
#endif



static KafIntT kafGet_monotonicClock(KafTimeT* _tp,
	KafClockInfoT* _info, KafIntT _raiseExc) { // 1142

#if defined(_WINDOWS)
	if (kafGet_winPerfCounter(_tp, _info, _raiseExc) < 0) {
		return -1;
	}
#elif defined(__APPLE__)
	KafTimeFraction base = { .numer = 0, .denom = 0 };
	if (base.denom == 0) {
		if (kafMach_timeBaseInfo(&base, _raiseExc) < 0) {
			return -1;
		}
	}

	if (_info) {
		_info->implementation = "mach_absolute_time()";
		_info->resolution = kafTimeFraction_resolution(&base);
		_info->monotonic = 1;
		_info->adjustable = 0;
	}

	uint64_t uticks = mach_absolute_time();
	// unsigned => signed
	KafTimeT ticks = (KafTimeT)uticks;

	KafTimeT ns = kafTimeFraction_mul(ticks, &base);
	*_tp = ns;

#elif defined(__hpux)
	hrtime_t time = gethrtime();
	if (time == -1) {
		if (_raiseExc) {
			//kafErr_setFromErrno(kafExcOSError);
		}
		return -1;
	}

	*_tp = time;

	if (_info) {
		_info->implementation = "gethrtime()";
		_info->resolution = 1e-9;
		_info->monotonic = 1;
		_info->adjustable = 0;
	}

#else

#ifdef CLOCK_HIGHRES
	const clockid_t clk_id = CLOCK_HIGHRES;
	const char* implementation = "clock_gettime(CLOCK_HIGHRES)";
#else
	const clockid_t clk_id = CLOCK_MONOTONIC;
	const char* implementation = "clock_gettime(CLOCK_MONOTONIC)";
#endif

	struct timespec ts;
	if (clock_gettime(clk_id, &ts) != 0) {
		if (_raiseExc) {
			//kafErr_setFromErrno(kafExcOSError);
			return -1;
		}
		return -1;
	}

	if (kafTime_fromTimeSpec(_tp, &ts, _raiseExc) < 0) {
		return -1;
	}

	if (_info) {
		_info->monotonic = 1;
		_info->implementation = implementation;
		_info->adjustable = 0;
		struct timespec res;
		if (clock_getres(clk_id, &res) != 0) {
			//kafErr_setFromErrno(kafExcOSError);
			return -1;
		}
		_info->resolution = res.tv_sec + res.tv_nsec * 1e-9;
	}
#endif
	return 0;
}



KafIntT kafTime_monotonic(KafTimeT* result) { // 1239
	if (kafGet_monotonicClock(result, nullptr, 1) < 0) {
		*result = 0;
		return -1;
	}
	return 0;
}


KafIntT kafTime_monotonicRaw(KafTimeT* _result) { // 1246
	if (kafGet_monotonicClock(_result, nullptr, 0) < 0) {
		*_result = 0;
		return -1;
	}
	return 0;
}


KafIntT _kafTime_localtime(time_t _t, struct tm* _tm) { // 1289
#ifdef _WINDOWS
	KafIntT error;

	error = localtime_s(_tm, &_t);
	if (error != 0) {
		errno = error;
		//kafErr_setFromErrno(_kafExcOSError_);
		return -1;
	}
	return 0;
#else /* !MS_WINDOWS */

#if defined(_AIX) && (SIZEOF_TIME_T < 8)
	if (_t < -2145916800 /* 1902-01-01 */
		or _t > 2145916800 /* 2038-01-01 */) {
		errno = EINVAL;
		kafErr_setString(_kafExcOverflowError_,
			"معاملات التوقيت_المحلي خارج النطاق");
		return -1;
	}
#endif

	errno = 0;
	if (localtime_r(&_t, _tm) == nullptr) {
		if (errno == 0) {
			errno = EINVAL;
		}
		//kafErr_setFromErrno(_kafExcOSError_);
		return -1;
	}
	return 0;
#endif /* _WINDOWS */
}


KafTimeT _kafDeadline_get(KafTimeT _deadline) { // 1362
	KafTimeT now{};
	(void)kafTime_monotonicRaw(&now);
	return _deadline - now;
}
