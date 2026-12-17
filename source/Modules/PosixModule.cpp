#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Call.h"
#include "KafCore_Eval.h"
#include "KafCore_FileUtils.h"
#include "KafCore_InitConfig.h"
#include "KafCore_Long.h"
#include "KafCore_ModuleObject.h"
#include "KafCore_Object.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_State.h"
#include "KafCore_Signal.h"
#include "KafCore_Time.h"
#include "KafCore_TypeObject.h"
#include "KafCore_Memory.h"


// 28
#ifdef HAVE_UNISTD_H
#  include <unistd.h>             // symlink()
#endif

// 33
#ifdef _WINDOWS
#  include <windows.h>
#  if !defined(MS_WINDOWS_GAMES) or defined(MS_WINDOWS_DESKTOP)
#    include <pathcch.h>
#  endif
#  include <winioctl.h>
#  include <lmcons.h>
#  include "osdefs.h"
#  include <aclapi.h>
#  include <sddl.h>
#  if defined(MS_WINDOWS_DESKTOP) or defined(MS_WINDOWS_SYSTEM)
#    define HAVE_SYMLINK
#  endif /* MS_WINDOWS_DESKTOP | MS_WINDOWS_SYSTEM */
#endif

// 48
#ifndef _WINDOWS
#  include "PosixModule.h"
#else
#  include "KafCore_FileUtilsWindows.h"
//#  include "winreparse.h"
#endif

















// 340
#if defined(__DragonFly__) || \
    defined(__OpenBSD__)   || \
    defined(__FreeBSD__)   || \
    defined(__NetBSD__)    || \
    defined(__APPLE__)
#  include <sys/sysctl.h>
#endif










// 447
#ifdef HAVE_DIRENT_H
#  include <dirent.h>
#  define NAMLEN(dirent) strlen((dirent)->d_name)
#else
#  if defined(__WATCOMC__) && !defined(__QNX__)
#    include <direct.h>
#    define NAMLEN(dirent) strlen((dirent)->d_name)
#  else
#    define dirent direct
#    define NAMLEN(dirent) (dirent)->d_namlen
#  endif
#  ifdef HAVE_SYS_NDIR_H
#    include <sys/ndir.h>
#  endif
#  ifdef HAVE_SYS_DIR_H
#    include <sys/dir.h>
#  endif
#  ifdef HAVE_NDIR_H
#    include <ndir.h>
#  endif
#endif











// 517
#undef STAT
#undef FSTAT
#undef STRUCT_STAT
#ifdef _WINDOWS
#  define STAT win32_stat
#  define LSTAT win32_lstat
#  define FSTAT _kafFStat_noraise
#  define STRUCT_STAT class KafStatStruct
#else
#  define STAT stat
#  define LSTAT lstat
#  define FSTAT fstat
#  define STRUCT_STAT struct stat
#endif





// 543
#ifdef _WINDOWS
#  define INITFUNC kafInit_nt
#  define MODNAME "واجهة_نظام_ويندوز"
#  define MODNAME_OBJ &KAF_STR(nt)
#else
#  define INITFUNC kafInit_posix
#  define MODNAME "واجهة_نظام_يونكس"
#  define MODNAME_OBJ &KAF_STR(posix)
#endif


// 729
#ifdef _WINDOWS
/* defined in FileUtils.cpp */
void _kafAttribute_dataToStat(BY_HANDLE_FILE_INFORMATION*, ULONG,
	FILE_BASIC_INFO*, FILE_ID_INFO*, class KafStatStruct*);
void _kafStat_basicInfoToStat(FILE_STAT_BASIC_INFORMATION*,
		class KafStatStruct*);
#endif

// 738
#ifndef _WINDOWS
KafObject* _kafLong_fromUid(uid_t uid) { // 739
    if (uid == (uid_t)-1)
        return kafLong_fromLong(-1);
    return kafLong_fromUnsignedLong(uid);
}


KafObject* _kafLong_fromGid(gid_t gid) { // 747
    if (gid == (gid_t)-1)
        return kafLong_fromLong(-1);
    return kafLong_fromUnsignedLong(gid);
}




#endif /* _WINDOWS */ // 967


static KafObject* _kafLong_fromDev(dev_t dev) { // 970
#ifdef NODEV
    if (dev == NODEV) {
        return kafLong_fromLongLong((long long)dev);
    }
#endif
    return kafLong_fromUnsignedLongLong((unsigned long long)dev);
}




// 1017
#ifdef AT_FDCWD
/*
* Why the (int) cast?  Solaris 10 defines AT_FDCWD as 0xffd19553 (-3041965);
* without the int cast, the value gets interpreted as uint (4291925331),
* which doesn't play nicely with all the initializer lines in this file that
* look like this:
*      int dir_fd = DEFAULT_DIR_FD;
*/
#define DEFAULT_DIR_FD (int)AT_FDCWD
#else
#define DEFAULT_DIR_FD (-100)
#endif


static KafIntT _fd_converter(KafObject* o, KafIntT* p) { // 1030
	KafIntT overflow{};
	long longValue{};

	//if (KAFBOOL_CHECK(o)) {
	//	if (kafErr_warnEx(_kafExcRuntimeWarning_,
	//		"يتم استخدام نوع منطق ك واصف ملف", 1)) {
	//		return 0;
	//	}
	//}
	KafObject* index = _kafNumber_index(o);
	if (index == nullptr) {
		return 0;
	}

	longValue = kafLong_asLongAndOverflow(index, &overflow);
	KAF_DECREF(index);
	if (overflow > 0 or longValue > INT_MAX) {
		kafErr_setString(_kafExcOverflowError_,
			"واصف_الملف اكبر من أقصى قيمة");
		return 0;
	}
	if (overflow < 0 or longValue < INT_MIN) {
		kafErr_setString(_kafExcOverflowError_,
			"واصف_الملف اصغر من أدنى قيمة");
		return 0;
	}

	*p = (KafIntT)longValue;
	return 1;
}


static KafIntT dirFD_converter(KafObject* _o, void* _p) { // 1067
	if (_o == KAF_NONE) {
		*(int*)_p = DEFAULT_DIR_FD;
		return 1;
	}
	else if (kafIndex_check(_o)) {
		return _fd_converter(_o, (int*)_p);
	}
	else {
		kafErr_format(_kafExcTypeError_,
			"المعامل يجب أن يكون عدد صحيح او عدم, وليس %.200s",
			_kafType_name(KAF_TYPE(_o)));
		return 0;
	}
}




class  PosixState { // 1085
public:
	KafObject* billion{};
	KafObject* DirEntryType{};
	KafObject* ScandirIteratorType{};
#if defined(HAVE_SCHED_SETPARAM) or defined(HAVE_SCHED_SETSCHEDULER)
	or defined(POSIX_SPAWN_SETSCHEDULER) or defined(POSIX_SPAWN_SETSCHEDPARAM)
		KafObject* SchedParamType{};
#endif
	NewFunc statresult_new_orig{};
	KafObject* StatResultType{};
	KafObject* StatVFSResultType{};
	KafObject* TerminalSizeType{};
	KafObject* TimesResultType{};
	KafObject* UnameResultType{};
#if defined(HAVE_WAITID)
	KafObject* WaitidResultType{};
#endif
#if defined(HAVE_WAIT3) or defined(HAVE_WAIT4)
	KafObject* struct_rusage{};
#endif
	KafObject* st_mode;
#ifndef _WINDOWS
	// times() clock frequency in hertz; used by os.times()
	long ticks_per_second{};
#endif
};

static inline PosixState* get_posixState(KafObject* _module) { // 1112
	void* state = _kafModule_getState(_module);
	return (PosixState*)state;
}


class PathT { // 1215
public:
	// Input fields
	const char* functionName{};
	const char* argumentName{};
	KafIntT nullable{};
	KafIntT nonstrict{};
	KafIntT makeWide{};
	KafIntT suppressValueError{};
	KafIntT allowFD{};
	// Output fields
	const wchar_t* wide{};
	const char* narrow{};
	KafIntT fd{};
	KafIntT valueError{};
	KafSizeT length{};
	KafObject* object{};
	KafObject* cleanup{};
};

// 1234
#define PATH_T_INITIALIZE(functionName, argumentName, nullable, nonstrict, \
                          makeWide, suppressValueError, allowFD) \
    {functionName, argumentName, nullable, nonstrict, makeWide, \
     suppressValueError, allowFD, nullptr, nullptr, -1, 0, 0, nullptr, nullptr}
#ifdef _WINDOWS
#define PATH_T_INITIALIZE_P(functionName, argumentName, nullable, \
                            nonstrict, suppressValueError, allowFD) \
    PATH_T_INITIALIZE(functionName, argumentName, nullable, nonstrict, 1, \
                      suppressValueError, allowFD)
#else
#define PATH_T_INITIALIZE_P(functionName, argumentName, nullable, \
                            nonstrict, suppressValueError, allowFD) \
    PATH_T_INITIALIZE(functionName, argumentName, nullable, nonstrict, 0, \
                      suppressValueError, allowFD)
#endif

static void path_cleanup(PathT* path) { // 1250
	wchar_t* wide = (wchar_t*)path->wide;
	path->wide = nullptr;
	kafMem_dataFree(wide);
	KAF_CLEAR(path->object);
	KAF_CLEAR(path->cleanup);
}

static KafIntT path_converter(KafObject* o, void* p) { // 1260
	PathT* path = (PathT*)p;
	KafObject* bytes = nullptr;
	KafSizeT length = 0;
	KafIntT is_index{}, is_bytes{}, is_unicode{};
	const char* narrow{};
	KafObject* wo = nullptr;
	wchar_t* wide = nullptr;

#define FORMAT_EXCEPTION(exc, fmt) \
    kafErr_format(exc, "%s%s" fmt, \
        path->functionName ? path->functionName : "", \
        path->functionName ? ": "                : "", \
        path->argumentName ? path->argumentName : "مسار")

	/* Py_CLEANUP_SUPPORTED support */
	if (o == nullptr) {
		path_cleanup(path);
		return 1;
	}

	/* Ensure it's always safe to call path_cleanup(). */
	path->object = path->cleanup = nullptr;
	/* path->object owns a reference to the original object */
	KAF_INCREF(o);

	if ((o == KAF_NONE) and path->nullable) {
		path->wide = nullptr;
		path->narrow = nullptr;
		path->fd = -1;
		goto success_exit;
	}

	/* Only call this here so that we don't treat the return value of
	os.fspath() as an fd or buffer. */
	is_index = path->allowFD and kafIndex_check(o);
	is_bytes = KAFBYTES_CHECK(o);
	is_unicode = KAFUSTR_CHECK(o);

	if (!is_index and !is_unicode and !is_bytes) {
		/* Inline kafOS_fsPath() for better error messages. */
		KafObject* func{}, * res{};

		func = _kafObject_lookupSpecial(o, &KAF_STR(__fspath__));
		if ((nullptr == func) or (func == KAF_NONE)) {
			goto error_format;
		}
		res = _kafObject_callNoArgs(func);
		KAF_DECREF(func);
		if (nullptr == res) {
			goto error_exit;
		}
		else if (KAFUSTR_CHECK(res)) {
			is_unicode = 1;
		}
		else if (KAFBYTES_CHECK(res)) {
			is_bytes = 1;
		}
		else {
			kafErr_format(_kafExcTypeError_,
				"يتوقع %.200s.__fspath__() ليرجع نص او ثمانيات, "
				"وليس %.200s", _kafType_name(KAF_TYPE(o)),
				_kafType_name(KAF_TYPE(res)));
			KAF_DECREF(res);
			goto error_exit;
		}

		/* still owns a reference to the original object */
		KAF_SETREF(o, res);
	}

	if (is_unicode) {
		if (path->makeWide) {
			wide = kafUStr_asWideCharString(o, &length);
			if (!wide) {
				goto error_exit;
			}
		#ifdef _WINDOWS
			if (!path->nonstrict and length > 32767) {
				FORMAT_EXCEPTION(_kafExcValueError_, "%s طويل جداً بالنسبة لنظام ويندوز");
				goto error_exit;
			}
		#endif
			if (!path->nonstrict and wcslen(wide) != (size_t)length) {
				FORMAT_EXCEPTION(_kafExcValueError_,
					"يحتوي حرف فارغ في %s");
				goto error_exit;
			}

			path->wide = wide;
			path->narrow = nullptr;
			path->fd = -1;
			wide = nullptr;
			goto success_exit;
		}
		bytes = kafUStr_encodeFSDefault(o);
		if (!bytes) {
			goto error_exit;
		}
	}
	else if (is_bytes) {
		bytes = KAF_NEWREF(o);
	}
	else if (is_index) {
		if (!_fd_converter(o, &path->fd)) {
			goto error_exit;
		}
		path->wide = nullptr;
		path->narrow = nullptr;
		goto success_exit;
	}
	else {
error_format:
		kafErr_format(_kafExcTypeError_, "%s%s%s يجب أن يكون %s, وليس %.200s",
			path->functionName ? path->functionName : "",
			path->functionName ? ": " : "",
			path->argumentName ? path->argumentName : "مسار",
			path->allowFD and path->nullable ? "نص, ثمانيات, نظام_التشغيل.كمسار, "
			"عدد صحيح او عدم" :
			path->allowFD ? "نص, ثمانيات, نظام_التشغيل.كمسار او عدد صحيح" :
			path->nullable ? "نص, ثمانيات, نظام_التشغيل.كمسار او عدم" :
			"نص, ثمانيات او نظام_التشغيل.كمسار",
			_kafType_name(KAF_TYPE(o)));
		goto error_exit;
	}

	length = KAFBYTES_GET_SIZE(bytes);
	narrow = KAFBYTES_AS_STRING(bytes);
	if (!path->nonstrict and strlen(narrow) != (size_t)length) {
		FORMAT_EXCEPTION(_kafExcValueError_, "يحتوي حرف فارغ في %s");
		goto error_exit;
	}

	if (path->makeWide) {
		wo = kafUStr_decodeFSDefaultAndSize(narrow, length);
		if (!wo) {
			goto error_exit;
		}

		wide = kafUStr_asWideCharString(wo, &length);
		KAF_DECREF(wo);
		if (!wide) {
			goto error_exit;
		}
	#ifdef _WINDOWS
		if (!path->nonstrict and length > 32767) {
			FORMAT_EXCEPTION(_kafExcValueError_, "%s طويل جداً بالنسبة لنظام ويندوز");
			goto error_exit;
		}
	#endif
		if (!path->nonstrict and wcslen(wide) != (size_t)length) {
			FORMAT_EXCEPTION(_kafExcValueError_,
				"يحتوي حرف فارغ في %s");
			goto error_exit;
		}
		path->wide = wide;
		path->narrow = nullptr;
		KAF_DECREF(bytes);
		wide = nullptr;
	}
	else {
		path->wide = nullptr;
		path->narrow = narrow;
		if (bytes == o) {
			/* Still a reference owned by path->object, don't have to
			worry about path->narrow is used after free. */
			KAF_DECREF(bytes);
		}
		else {
			path->cleanup = bytes;
		}
	}
	path->fd = -1;

success_exit:
	path->valueError = 0;
	path->length = length;
	path->object = o;
	return KAF_CLEANUP_SUPPORTED;

error_exit:
	KAF_XDECREF(o);
	KAF_XDECREF(bytes);
	kafMem_dataFree(wide);
	if (!path->suppressValueError or
		!kafErr_exceptionMatches(_kafExcValueError_)) {
		return 0;
	}
	kafErr_clear();
	path->wide = nullptr;
	path->narrow = nullptr;
	path->fd = -1;
	path->valueError = 1;
	path->length = 0;
	path->object = nullptr;
	return KAF_CLEANUP_SUPPORTED;
}




static void argument_unavailableError(const char* _functionName,
	const char* _argumentName) { // 1461
	//kafErr_format(_kafExcNotImplementedError_,
	//	"%s%s%s غير متوفر على هذه المنصة",
	//	(_functionName != nullptr) ? _functionName : "",
	//	(_functionName != nullptr) ? ": " : "",
	//	_argumentName);
}

static KafIntT dirFD_unavailable(KafObject* _o, void* _p) { // 1471
	KafIntT dirFD{};
	if (!dirFD_converter(_o, &dirFD))
		return 0;
	if (dirFD != DEFAULT_DIR_FD) {
		argument_unavailableError(nullptr, "dirFD");
		return 0;
	}
	*(int*)_p = dirFD;
	return 1;
}

static KafIntT fd_specified(const char* _functionName,
	KafIntT _fd) { // 1485
	if (_fd == -1)
		return 0;

	argument_unavailableError(_functionName, "fd");
	return 1;
}

static KafIntT followSymlinks_specified(const char* _functionName,
	KafIntT _followSymlinks) { // 1495
	if (_followSymlinks)
		return 0;

	argument_unavailableError(_functionName, "follow_symlinks");
	return 1;
}




static KafIntT pathAndDirFD_invalid(const char* _functionName,
	PathT* _path, KafIntT _dirFD) { // 1505
	if (!_path->wide and (_dirFD != DEFAULT_DIR_FD) and !_path->narrow) {
		kafErr_format(_kafExcValueError_,
			"%s: لا يمكن تحديد dirFD بدون مطابقة المسار",
			_functionName);
		return 1;
	}
	return 0;
}

static KafIntT dirFDAndFD_invalid(const char* _functionName,
	KafIntT _dirFD, KafIntT _fd) { // 1517
	if ((_dirFD != DEFAULT_DIR_FD) and (_fd != -1)) {
		kafErr_format(_kafExcValueError_,
			"%s: لا يمكن تحديد لك من dirFD و fd",
			_functionName);
		return 1;
	}
	return 0;
}

static KafIntT fdAndFollowSymlinks_invalid(const char* _functionName, KafIntT _fd,
	KafIntT _followSymlinks) { // 1529
	if ((_fd > 0) and (!_followSymlinks)) {
		kafErr_format(_kafExcValueError_,
			"%s: لا يمكن إستخدام fd و followSymlinks معاً",
			_functionName);
		return 1;
	}
	return 0;
}

static KafIntT dirFDAndFollowSymlinks_invalid(const char* _functionName,
	KafIntT _dirFD, KafIntT _followSymlinks) { // 1542
	if ((_dirFD != DEFAULT_DIR_FD) and (!_followSymlinks)) {
		kafErr_format(_kafExcValueError_,
			"%s: لا يمكن إستخدام dirFD و followSymlinks معاً",
			_functionName);
		return 1;
	}
	return 0;
}






// 1658
/* Return a dictionary corresponding to the POSIX environment table */
#if defined(WITH_NEXT_FRAMEWORK) or (defined(__APPLE__) and defined(KAF_ENABLE_SHARED))
#include <crt_externs.h>
#define USE_DARWIN_NS_GET_ENVIRON 1
#elif !defined(_MSC_VER) and (!defined(__WATCOMC__) or defined(__QNX__) or defined(__VXWORKS__))
extern char** environ;
#endif /* !_MSC_VER */

static KafObject*
convertenviron(void) { // 1670
	KafObject* d{};
#ifdef _WINDOWS
	wchar_t** e{};
#else
	char** e{};
#endif

	d = kafDict_new();
	if (d == nullptr)
		return nullptr;
#ifdef _WINDOWS
	(void)_wgetenv(L"");
	e = _wenviron;
#elif defined(USE_DARWIN_NS_GET_ENVIRON)
	e = *_NSGetEnviron();
#else
	e = environ;
#endif
	if (e == nullptr)
		return d;
	for (; *e != nullptr; e++) {
		KafObject* k{};
		KafObject* v{};
	#ifdef _WINDOWS
		const wchar_t* p = wcschr(*e, L'=');
	#else
		const char* p = strchr(*e, '=');
	#endif
		if (p == nullptr)
			continue;
	#ifdef _WINDOWS
		k = kafUStr_fromWideChar(*e, (KafSizeT)(p - *e));
	#else
		k = kafBytes_fromStringAndSize(*e, (int)(p - *e));
	#endif
		if (k == nullptr) {
			KAF_DECREF(d);
			return nullptr;
		}
	#ifdef _WINDOWS
		v = kafUStr_fromWideChar(p + 1, wcslen(p + 1));
	#else
		v = kafBytes_fromStringAndSize(p + 1, strlen(p + 1));
	#endif
		if (v == nullptr) {
			KAF_DECREF(k);
			KAF_DECREF(d);
			return nullptr;
		}
		if (kafDict_setDefaultRef(d, k, v, nullptr) < 0) {
			KAF_DECREF(v);
			KAF_DECREF(k);
			KAF_DECREF(d);
			return nullptr;
		}
		KAF_DECREF(k);
		KAF_DECREF(v);
	}
	return d;
}









static KafObject* posix_pathObjectError(KafObject* _path) { // 1785
	return kafErr_setFromErrnoWithFilenameObject(_kafExcOSError_, _path);
}

static KafObject* path_objectError(KafObject* _path) {
#ifdef _WINDOWS
	return kafErr_setExcFromWindowsErrWithFilenameObject(
		_kafExcOSError_, 0, _path);
#else
	return posix_pathObjectError(_path);
#endif
}

static KafObject* path_error(PathT* _path) { // 1813
	return path_objectError(_path->object);
}







#ifdef _WINDOWS // 1895

#define HAVE_STAT_NSEC 1
#define HAVE_STRUCT_STAT_ST_FILE_ATTRIBUTES 1
#define HAVE_STRUCT_STAT_ST_REPARSE_TAG 1

static void find_dataToFileInfo(WIN32_FIND_DATAW* pFileData,
	BY_HANDLE_FILE_INFORMATION* info,
	ULONG* reparse_tag) { // 1906
	memset(info, 0, sizeof(*info));
	info->dwFileAttributes = pFileData->dwFileAttributes;
	info->ftCreationTime = pFileData->ftCreationTime;
	info->ftLastAccessTime = pFileData->ftLastAccessTime;
	info->ftLastWriteTime = pFileData->ftLastWriteTime;
	info->nFileSizeHigh = pFileData->nFileSizeHigh;
	info->nFileSizeLow = pFileData->nFileSizeLow;
	/*  info->nNumberOfLinks   = 1; */
	if (pFileData->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
		*reparse_tag = pFileData->dwReserved0;
	else
		*reparse_tag = 0;
}

static BOOL attributes_fromDir(LPCWSTR pszFile,
	BY_HANDLE_FILE_INFORMATION* info, ULONG* reparse_tag) { // 1925
	HANDLE hFindFile;
	WIN32_FIND_DATAW FileData;
	LPCWSTR filename = pszFile;
	size_t n = wcslen(pszFile);
	if (n && (pszFile[n - 1] == L'\\' || pszFile[n - 1] == L'/')) {
		// cannot use PyMem_Malloc here because we do not hold the GIL
		filename = (LPCWSTR)malloc((n + 1) * sizeof(filename[0]));
		if (!filename) {
			SetLastError(ERROR_NOT_ENOUGH_MEMORY);
			return FALSE;
		}
		wcsncpy_s((LPWSTR)filename, n + 1, pszFile, n);
		while (--n > 0 && (filename[n] == L'\\' || filename[n] == L'/')) {
			((LPWSTR)filename)[n] = L'\0';
		}
		if (!n || (n == 1 && filename[1] == L':')) {
			// Nothing left to query
			free((void*)filename);
			return FALSE;
		}
	}
	hFindFile = FindFirstFileW(filename, &FileData);
	if (pszFile != filename) {
		free((void*)filename);
	}
	if (hFindFile == INVALID_HANDLE_VALUE) {
		return FALSE;
	}
	FindClose(hFindFile);
	find_dataToFileInfo(&FileData, info, reparse_tag);
	return TRUE;
}

static void updateSTMode_fromPath(const wchar_t* _path, DWORD _attr,
	class KafStatStruct* _result) { // 1962
	if (!(_attr & FILE_ATTRIBUTE_DIRECTORY)) {
		const wchar_t* fileExtension = wcsrchr(_path, '.');
		if (fileExtension) {
			if (_wcsicmp(fileExtension, L".exe") == 0 ||
				_wcsicmp(fileExtension, L".bat") == 0 ||
				_wcsicmp(fileExtension, L".cmd") == 0 ||
				_wcsicmp(fileExtension, L".com") == 0) {
				_result->st_mode |= 0111;
			}
		}
	}
}

static KafIntT win32_xstatSlowImpl(const wchar_t* _path,
	class KafStatStruct* _result, BOOL _traverse) { // 1986
	HANDLE hFile;
	BY_HANDLE_FILE_INFORMATION fileInfo;
	FILE_BASIC_INFO basicInfo;
	FILE_BASIC_INFO* pBasicInfo = nullptr;
	FILE_ID_INFO idInfo;
	FILE_ID_INFO* pIdInfo = nullptr;
	FILE_ATTRIBUTE_TAG_INFO tagInfo = { 0 };
	DWORD fileType, error;
	BOOL isUnhandledTag = FALSE;
	int retval = 0;

	DWORD access = FILE_READ_ATTRIBUTES;
	DWORD flags = FILE_FLAG_BACKUP_SEMANTICS; /* Allow opening directories. */
	if (!_traverse) {
		flags |= FILE_FLAG_OPEN_REPARSE_POINT;
	}

	hFile = CreateFileW(_path, access, 0, nullptr, OPEN_EXISTING, flags, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		/* Either the path doesn't exist, or the caller lacks access. */
		error = GetLastError();
		switch (error) {
		case ERROR_ACCESS_DENIED:     /* Cannot sync or read attributes. */
		case ERROR_SHARING_VIOLATION: /* It's a paging file. */
			/* Try reading the parent directory. */
			if (!attributes_fromDir(_path, &fileInfo, &tagInfo.ReparseTag)) {
				/* Cannot read the parent directory. */
				switch (GetLastError()) {
				case ERROR_FILE_NOT_FOUND: /* File cannot be found */
				case ERROR_PATH_NOT_FOUND: /* File parent directory cannot be found */
				case ERROR_NOT_READY: /* Drive exists but unavailable */
				case ERROR_BAD_NET_NAME: /* Remote drive unavailable */
					break;
					/* Restore the error from CreateFileW(). */
				default:
					SetLastError(error);
				}

				return -1;
			}
			if (fileInfo.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
				if (_traverse ||
					!IsReparseTagNameSurrogate(tagInfo.ReparseTag)) {
					/* The stat call has to traverse but cannot, so fail. */
					SetLastError(error);
					return -1;
				}
			}
			break;

		case ERROR_INVALID_PARAMETER:
			/* \\.\con requires read or write access. */
			hFile = CreateFileW(_path, access | GENERIC_READ,
				FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
				OPEN_EXISTING, flags, nullptr);
			if (hFile == INVALID_HANDLE_VALUE) {
				SetLastError(error);
				return -1;
			}
			break;

		case ERROR_CANT_ACCESS_FILE:
			if (_traverse) {
				_traverse = FALSE;
				isUnhandledTag = TRUE;
				hFile = CreateFileW(_path, access, 0, nullptr, OPEN_EXISTING,
					flags | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
			}
			if (hFile == INVALID_HANDLE_VALUE) {
				SetLastError(error);
				return -1;
			}
			break;

		default:
			return -1;
		}
	}

	if (hFile != INVALID_HANDLE_VALUE) {
		/* Handle types other than files on disk. */
		fileType = GetFileType(hFile);
		if (fileType != FILE_TYPE_DISK) {
			if (fileType == FILE_TYPE_UNKNOWN && GetLastError() != 0) {
				retval = -1;
				goto cleanup;
			}
			DWORD fileAttributes = GetFileAttributesW(_path);
			memset(_result, 0, sizeof(*_result));
			if (fileAttributes != INVALID_FILE_ATTRIBUTES &&
				fileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
				/* \\.\pipe\ or \\.\mailslot\ */
				_result->st_mode = _S_IFDIR;
			}
			else if (fileType == FILE_TYPE_CHAR) {
				/* \\.\nul */
				_result->st_mode = _S_IFCHR;
			}
			else if (fileType == FILE_TYPE_PIPE) {
				/* \\.\pipe\spam */
				_result->st_mode = _S_IFIFO;
			}
			/* FILE_TYPE_UNKNOWN, e.g. \\.\mailslot\waitfor.exe\spam */
			goto cleanup;
		}

		/* Query the reparse tag, and traverse a non-link. */
		if (!_traverse) {
			if (!GetFileInformationByHandleEx(hFile, FileAttributeTagInfo,
				&tagInfo, sizeof(tagInfo))) {
				/* Allow devices that do not support FileAttributeTagInfo. */
				switch (GetLastError()) {
				case ERROR_INVALID_PARAMETER:
				case ERROR_INVALID_FUNCTION:
				case ERROR_NOT_SUPPORTED:
					tagInfo.FileAttributes = FILE_ATTRIBUTE_NORMAL;
					tagInfo.ReparseTag = 0;
					break;
				default:
					retval = -1;
					goto cleanup;
				}
			}
			else if (tagInfo.FileAttributes &
				FILE_ATTRIBUTE_REPARSE_POINT) {
				if (IsReparseTagNameSurrogate(tagInfo.ReparseTag)) {
					if (isUnhandledTag) {
						/* Traversing previously failed for either this link
						or its target. */
						SetLastError(ERROR_CANT_ACCESS_FILE);
						retval = -1;
						goto cleanup;
					}
					/* Traverse a non-link, but not if traversing already failed
					for an unhandled tag. */
				}
				else if (!isUnhandledTag) {
					CloseHandle(hFile);
					return win32_xstatSlowImpl(_path, _result, TRUE);
				}
			}
		}

		if (!GetFileInformationByHandle(hFile, &fileInfo) ||
			!GetFileInformationByHandleEx(hFile, FileBasicInfo,
				&basicInfo, sizeof(basicInfo))) {
			switch (GetLastError()) {
			case ERROR_INVALID_PARAMETER:
			case ERROR_INVALID_FUNCTION:
			case ERROR_NOT_SUPPORTED:
				/* Volumes and physical disks are block devices, e.g.
				\\.\C: and \\.\PhysicalDrive0. */
				memset(_result, 0, sizeof(*_result));
				_result->st_mode = 0x6000; /* S_IFBLK */
				goto cleanup;
			}
			retval = -1;
			goto cleanup;
		}

		/* Successfully got FileBasicInfo, so we'll pass it along */
		pBasicInfo = &basicInfo;

		if (GetFileInformationByHandleEx(hFile, FileIdInfo, &idInfo, sizeof(idInfo))) {
			/* Successfully got FileIdInfo, so pass it along */
			pIdInfo = &idInfo;
		}
	}

	_kafAttribute_dataToStat(&fileInfo, tagInfo.ReparseTag, pBasicInfo, pIdInfo, _result);
	updateSTMode_fromPath(_path, fileInfo.dwFileAttributes, _result);

cleanup:
	if (hFile != INVALID_HANDLE_VALUE) {
		/* Preserve last error if we are failing */
		error = retval ? GetLastError() : 0;
		if (!CloseHandle(hFile)) {
			retval = -1;
		}
		else if (retval) {
			/* Restore last error */
			SetLastError(error);
		}
	}

	return retval;
}

static KafIntT win32_xstatImpl(const wchar_t* _path,
	class KafStatStruct* _result, BOOL _traverse) { // 2174
	FILE_STAT_BASIC_INFORMATION statInfo{};
	if (_kaf_getFileInformationByName(_path, FileStatBasicByNameInfo,
		&statInfo, sizeof(statInfo))) {
		if (// Cannot use fast path for reparse points ...
			!(statInfo.FileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
			// ... unless it's a name surrogate (symlink) and we're not following
			or (!_traverse && IsReparseTagNameSurrogate(statInfo.ReparseTag))
			) {
			_kafStat_basicInfoToStat(&statInfo, _result);
			updateSTMode_fromPath(_path, statInfo.FileAttributes, _result);
			return 0;
		}
	}
	else {
		switch (GetLastError()) {
		case ERROR_FILE_NOT_FOUND:
		case ERROR_PATH_NOT_FOUND:
		case ERROR_NOT_READY:
		case ERROR_BAD_NET_NAME:
			/* These errors aren't worth retrying with the slow path */
			return -1;
		case ERROR_NOT_SUPPORTED:
			/* indicates the API couldn't be loaded */
			break;
		}
	}

	return win32_xstatSlowImpl(_path, _result, _traverse);
}

static KafIntT win32_xstat(const wchar_t* _path,
	class KafStatStruct* _result, BOOL _traverse) { // 2207
	/* Protocol violation: we explicitly clear errno, instead of
	setting it to a POSIX error. Callers should use GetLastError. */
	KafIntT code = win32_xstatImpl(_path, _result, _traverse);
	errno = 0;

	_result->st_ctime = _result->st_birthtime;
	_result->st_ctime_nsec = _result->st_birthtime_nsec;
	return code;
}

static KafIntT win32_lstat(const wchar_t* _path,
	class KafStatStruct* _result) { // 2230
	return win32_xstat(_path, _result, FALSE);
}

static KafIntT win32_stat(const wchar_t* _path,
	class KafStatStruct* _result) { // 2236
	return win32_xstat(_path, _result, TRUE);
}

#endif // 2242

//* kaf //* todo
static KafStructSequenceField _statResultFields_[] = { // 2255
	{"الوضع",    "ثمانيات الحماية"},
	{"st_ino",     "inode"},
	{"st_dev",     "جهاز"},
	{"st_nlink",   "عدد الروابط المتينة"},
	{"st_uid",     "هوية المالك"},
	{"st_gid",     "هوية المجموعة المالكة"},
	{"الحجم",    "الحجم الكلي, بالثمانية"},
	/* The NULL is replaced with kafStructSequence_unnamedField later. */
	{nullptr,   "integer time of last access"},
	{nullptr,   "integer time of last modification"},
	{nullptr,   "integer time of last change"},
	{"st_atime",   "time of last access"},
	{"زمن_التعديل",   "time of last modification"},
	{"st_ctime",   "time of last change"},
	{"st_atime_ns",   "time of last access in nanoseconds"},
	{"st_mtime_ns",   "time of last modification in nanoseconds"},
	{"st_ctime_ns",   "time of last change in nanoseconds"},
#ifdef HAVE_STRUCT_STAT_ST_BLKSIZE
	{"st_blksize", "blocksize for filesystem I/O"},
#endif
#ifdef HAVE_STRUCT_STAT_ST_BLOCKS
	{"st_blocks",  "number of blocks allocated"},
#endif
#ifdef HAVE_STRUCT_STAT_ST_RDEV
	{"st_rdev",    "device type (if inode device)"},
#endif
#ifdef HAVE_STRUCT_STAT_ST_FLAGS
	{"st_flags",   "user defined flags for file"},
#endif
#ifdef HAVE_STRUCT_STAT_ST_GEN
	{"st_gen",    "generation number"},
#endif
#if defined(HAVE_STRUCT_STAT_ST_BIRTHTIME) || defined(_WINDOWS)
	{"st_birthtime",   "time of creation"},
#endif
#ifdef _WINDOWS
	{"st_birthtime_ns", "time of creation in nanoseconds"},
#endif
#ifdef HAVE_STRUCT_STAT_ST_FILE_ATTRIBUTES
	{"st_file_attributes", "Windows file attribute bits"},
#endif
#ifdef HAVE_STRUCT_STAT_ST_FSTYPE
	{"st_fstype",  "Type of filesystem"},
#endif
#ifdef HAVE_STRUCT_STAT_ST_REPARSE_TAG
	{"st_reparse_tag", "Windows reparse tag"},
#endif
	{0}
};


// 2306
#ifdef HAVE_STRUCT_STAT_ST_BLKSIZE
#define ST_BLKSIZE_IDX 16
#else
#define ST_BLKSIZE_IDX 15
#endif

#ifdef HAVE_STRUCT_STAT_ST_BLOCKS
#define ST_BLOCKS_IDX (ST_BLKSIZE_IDX+1)
#else
#define ST_BLOCKS_IDX ST_BLKSIZE_IDX
#endif

#ifdef HAVE_STRUCT_STAT_ST_RDEV
#define ST_RDEV_IDX (ST_BLOCKS_IDX+1)
#else
#define ST_RDEV_IDX ST_BLOCKS_IDX
#endif

#ifdef HAVE_STRUCT_STAT_ST_FLAGS
#define ST_FLAGS_IDX (ST_RDEV_IDX+1)
#else
#define ST_FLAGS_IDX ST_RDEV_IDX
#endif

#ifdef HAVE_STRUCT_STAT_ST_GEN
#define ST_GEN_IDX (ST_FLAGS_IDX+1)
#else
#define ST_GEN_IDX ST_FLAGS_IDX
#endif

#if defined(HAVE_STRUCT_STAT_ST_BIRTHTIME) || defined(_WINDOWS)
#define ST_BIRTHTIME_IDX (ST_GEN_IDX+1)
#else
#define ST_BIRTHTIME_IDX ST_GEN_IDX
#endif

#ifdef _WINDOWS
#define ST_BIRTHTIME_NS_IDX (ST_BIRTHTIME_IDX+1)
#else
#define ST_BIRTHTIME_NS_IDX ST_BIRTHTIME_IDX
#endif

#if defined(HAVE_STRUCT_STAT_ST_FILE_ATTRIBUTES) || defined(_WINDOWS)
#define ST_FILE_ATTRIBUTES_IDX (ST_BIRTHTIME_NS_IDX+1)
#else
#define ST_FILE_ATTRIBUTES_IDX ST_BIRTHTIME_NS_IDX
#endif

#ifdef HAVE_STRUCT_STAT_ST_FSTYPE
#define ST_FSTYPE_IDX (ST_FILE_ATTRIBUTES_IDX+1)
#else
#define ST_FSTYPE_IDX ST_FILE_ATTRIBUTES_IDX
#endif

#ifdef HAVE_STRUCT_STAT_ST_REPARSE_TAG
#define ST_REPARSE_TAG_IDX (ST_FSTYPE_IDX+1)
#else
#define ST_REPARSE_TAG_IDX ST_FSTYPE_IDX
#endif
// 2364

static KafStructSequenceDesc _statResultDesc_ = { // 2366
	"نتيجة_الحالة", // stat_result /* name */
	nullptr, /* doc */
	_statResultFields_,
	10
};

static KafStructSequenceField _statvfsResultFields_[] = { // 2381
	//* todo
	{"f_bsize",  },
	{"f_frsize", },
	{"f_blocks", },
	{"f_bfree",  },
	{"f_bavail", },
	{"f_files",  },
	{"f_ffree",  },
	{"f_favail", },
	{"f_flag",   },
	{"f_namemax",},
	{"f_fsid",   },
	{0}
};

static KafStructSequenceDesc _statvfsResultDesc_ = { // 2396
	"نتيجة_حالة_ملف_النظام_الافتراضي", // statvfs_result /* name */
	nullptr, /* doc */
	_statvfsResultFields_,
	10
};


static KafObject* statResult_new(KafTypeObject* _type,
	KafObject* _args, KafObject* _kwds) { // 2429
	KafStructSequence* result{};
	KafIntT i{};

	KafObject* mod = kafImport_getModule(MODNAME_OBJ);
	if (mod == nullptr) {
		return nullptr;
	}
	PosixState* state = get_posixState(mod);
	KAF_DECREF(mod);
	if (state == nullptr) {
		return nullptr;
	}
#define STRUCTSEQ_NEW state->statresult_new_orig

	result = (KafStructSequence*)STRUCTSEQ_NEW(_type, _args, _kwds);
	if (!result)
		return nullptr;
	for (i = 7; i <= 9; i++) {
		if (result->item[i + 3] == KAF_NONE) {
			KAF_DECREF(KAF_NONE);
			result->item[i + 3] = KAF_NEWREF(result->item[i]);
		}
	}
	return (KafObject*)result;
}





static KafIntT fill_time(KafObject* module,
	KafObject* v, KafIntT s_index, KafIntT f_index,
	KafIntT ns_index, time_t sec, unsigned long nsec) { // 2519
	KafIntT res = -1;
	KafObject* s_in_ns = nullptr;
	KafObject* ns_total = nullptr;
	KafObject* float_s = nullptr;

	KafObject* s = _kafLong_fromTimeT(sec);
	KafObject* ns_fractional = kafLong_fromUnsignedLong(nsec);
	if (!(s && ns_fractional)) {
		goto exit;
	}

	s_in_ns = kafNumber_multiply(s, get_posixState(module)->billion);
	if (!s_in_ns) {
		goto exit;
	}

	ns_total = kafNumber_add(s_in_ns, ns_fractional);
	if (!ns_total)
		goto exit;

	float_s = kafFloat_fromDouble(sec + 1e-9 * nsec);
	if (!float_s) {
		goto exit;
	}

	if (s_index >= 0) {
		KAFSTRUCTSEQUENCE_SET_ITEM(v, s_index, s);
		s = nullptr;
	}
	if (f_index >= 0) {
		KAFSTRUCTSEQUENCE_SET_ITEM(v, f_index, float_s);
		float_s = nullptr;
	}
	if (ns_index >= 0) {
		KAFSTRUCTSEQUENCE_SET_ITEM(v, ns_index, ns_total);
		ns_total = nullptr;
	}

	res = 0;

exit:
	KAF_XDECREF(s);
	KAF_XDECREF(ns_fractional);
	KAF_XDECREF(s_in_ns);
	KAF_XDECREF(ns_total);
	KAF_XDECREF(float_s);
	return res;
}

#ifdef _WINDOWS
static KafObject* _kafStat_l128FromL64L64(uint64_t _low, uint64_t _high) { // 2574
	KafObject* oLow = kafLong_fromUnsignedLongLong(_low);
	if (!oLow or !_high) {
		return oLow;
	}
	KafObject* oHigh = kafLong_fromUnsignedLongLong(_high);
	KafObject* l64 = oHigh ? kafLong_fromLong(64) : nullptr;
	if (!l64) {
		KAF_XDECREF(oHigh);
		KAF_DECREF(oLow);
		return nullptr;
	}
	KAF_SETREF(oHigh, kafNumber_lshift(oHigh, l64));
	KAF_DECREF(l64);
	if (!oHigh) {
		KAF_DECREF(oLow);
		return nullptr;
	}
	KAF_SETREF(oLow, kafNumber_add(oLow, oHigh));
	KAF_DECREF(oHigh);
	return oLow;
}
#endif

static KafObject* _kafStat_fromStructStat(KafObject* _module,
	STRUCT_STAT* st) { // 2603
	KafObject* StatResultType = get_posixState(_module)->StatResultType;
	KafObject* v = kafStructSequence_new((KafTypeObject*)StatResultType);
	if (v == nullptr) {
		return nullptr;
	}

#define SET_ITEM(pos, expr) \
    do { \
        KafObject *obj = (expr); \
        if (obj == nullptr) { \
            goto error; \
        } \
        KAFSTRUCTSEQUENCE_SET_ITEM(v, (pos), obj); \
    } while (0)

	SET_ITEM(0, kafLong_fromLong((long)st->st_mode));
#ifdef _WINDOWS
	SET_ITEM(1, _kafStat_l128FromL64L64(st->st_ino, st->st_ino_high));
	SET_ITEM(2, kafLong_fromUnsignedLongLong(st->st_dev));
#else
	SET_ITEM(1, kafLong_fromUnsignedLongLong(st->st_ino));
	SET_ITEM(2, _kafLong_fromDev(st->st_dev));
#endif
	SET_ITEM(3, kafLong_fromLong((long)st->st_nlink));
#if defined(_WINDOWS)
	SET_ITEM(4, kafLong_fromLong(0));
	SET_ITEM(5, kafLong_fromLong(0));
#else
	SET_ITEM(4, _kafLong_fromUid(st->st_uid));
	SET_ITEM(5, _kafLong_fromGid(st->st_gid));
#endif
	SET_ITEM(6, kafLong_fromLongLong(st->st_size));

	// Set st_atime, st_mtime and st_ctime
	unsigned long ansec, mnsec, cnsec;
#if defined(HAVE_STAT_TV_NSEC)
	ansec = st->st_atim.tv_nsec;
	mnsec = st->st_mtim.tv_nsec;
	cnsec = st->st_ctim.tv_nsec;
#elif defined(HAVE_STAT_TV_NSEC2)
	ansec = st->st_atimespec.tv_nsec;
	mnsec = st->st_mtimespec.tv_nsec;
	cnsec = st->st_ctimespec.tv_nsec;
#elif defined(HAVE_STAT_NSEC)
	ansec = st->st_atime_nsec;
	mnsec = st->st_mtime_nsec;
	cnsec = st->st_ctime_nsec;
#else
	ansec = mnsec = cnsec = 0;
#endif
	if (fill_time(_module, v, 7, 10, 13, st->st_atime, ansec) < 0) {
		goto error;
	}
	if (fill_time(_module, v, 8, 11, 14, st->st_mtime, mnsec) < 0) {
		goto error;
	}
	if (fill_time(_module, v, 9, 12, 15, st->st_ctime, cnsec) < 0) {
		goto error;
	}

#ifdef HAVE_STRUCT_STAT_ST_BLKSIZE
	SET_ITEM(ST_BLKSIZE_IDX, kafLong_fromLong((long)st->st_blksize));
#endif
#ifdef HAVE_STRUCT_STAT_ST_BLOCKS
	SET_ITEM(ST_BLOCKS_IDX, kafLong_fromLong((long)st->st_blocks));
#endif
#ifdef HAVE_STRUCT_STAT_ST_RDEV
	SET_ITEM(ST_RDEV_IDX, kafLong_fromLong((long)st->st_rdev));
#endif
#ifdef HAVE_STRUCT_STAT_ST_GEN
	SET_ITEM(ST_GEN_IDX, kafLong_fromLong((long)st->st_gen));
#endif
#if defined(HAVE_STRUCT_STAT_ST_BIRTHTIME)
	{
		unsigned long bsec, bnsec;
		bsec = (long)st->st_birthtime;
	#ifdef HAVE_STAT_TV_NSEC2
		bnsec = st->st_birthtimespec.tv_nsec;
	#else
		bnsec = 0;
	#endif
		SET_ITEM(ST_BIRTHTIME_IDX, kafFloat_fromDouble(bsec + bnsec * 1e-9));
	}
#elif defined(_WINDOWS)
	if (fill_time(_module, v, -1, ST_BIRTHTIME_IDX, ST_BIRTHTIME_NS_IDX,
		st->st_birthtime, st->st_birthtime_nsec) < 0) {
		goto error;
	}
#endif
#ifdef HAVE_STRUCT_STAT_ST_FLAGS
	SET_ITEM(ST_FLAGS_IDX, kafLong_fromLong((long)st->st_flags));
#endif
#ifdef HAVE_STRUCT_STAT_ST_FILE_ATTRIBUTES
	SET_ITEM(ST_FILE_ATTRIBUTES_IDX,
		kafLong_fromUnsignedLong(st->st_file_attributes));
#endif
#ifdef HAVE_STRUCT_STAT_ST_FSTYPE
	SET_ITEM(ST_FSTYPE_IDX, kafUStr_fromString(st->st_fstype));
#endif
#ifdef HAVE_STRUCT_STAT_ST_REPARSE_TAG
	SET_ITEM(ST_REPARSE_TAG_IDX, kafLong_fromUnsignedLong(st->st_reparse_tag));
#endif

	return v;

error:
	KAF_DECREF(v);
	return nullptr;

#undef SET_ITEM
}

/* POSIX methods */

static KafObject* posix_doStat(KafObject* _module,
	const char* _functionName, PathT* _path,
	KafIntT _dirFD, KafIntT _followSymlinks) { // 2728
	STRUCT_STAT st{};
	KafIntT result{};

#ifdef HAVE_FSTATAT
	KafIntT fstatat_unavailable = 0;
#endif

#if !defined(_WINDOWS) and !defined(HAVE_FSTATAT) and !defined(HAVE_LSTAT)
	if (followSymlinks_specified(_functionName, _followSymlinks))
		return nullptr;
#endif

	if (pathAndDirFD_invalid("حالة", _path, _dirFD) ||
		dirFDAndFD_invalid("حالة", _dirFD, _path->fd) ||
		fdAndFollowSymlinks_invalid("حالة", _path->fd, _followSymlinks))
		return nullptr;

	KAF_BEGIN_ALLOW_THREADS
		if (_path->fd != -1)
			result = FSTAT(_path->fd, &st);
#ifdef _WINDOWS
		else if (_followSymlinks)
			result = win32_stat(_path->wide, &st);
		else
			result = win32_lstat(_path->wide, &st);
#else
		else
		#if defined(HAVE_LSTAT)
			if ((!_followSymlinks) and (_dirFD == DEFAULT_DIR_FD))
				result = LSTAT(_path->narrow, &st);
			else
			#endif /* HAVE_LSTAT */
			#ifdef HAVE_FSTATAT
				if ((_dirFD != DEFAULT_DIR_FD) or !_followSymlinks) {
					if (HAVE_FSTATAT_RUNTIME) {
						result = fstatat(_dirFD, _path->narrow, &st,
							_followSymlinks ? 0 : AT_SYMLINK_NOFOLLOW);

					}
					else {
						fstatat_unavailable = 1;
					}
				}
				else
				#endif /* HAVE_FSTATAT */
					result = STAT(_path->narrow, &st);
#endif /* _WINDOWS */
	KAF_END_ALLOW_THREADS

	#ifdef HAVE_FSTATAT
		if (fstatat_unavailable) {
			argument_unavailableError("stat", "dirFD");
			return nullptr;
		}
#endif

	if (result != 0) {
		return path_error(_path);
	}

	return _kafStat_fromStructStat(_module, &st);
}









// 2861
#ifdef HAVE_FSTATAT
#define FSTATAT_DIR_FD_CONVERTER dirFD_converter
#else
#define FSTATAT_DIR_FD_CONVERTER dirFD_unavailable
#endif

// 2873
#ifdef HAVE_MKDIRAT
#define MKDIRAT_DIR_FD_CONVERTER dirFD_converter
#else
#define MKDIRAT_DIR_FD_CONVERTER dirFD_unavailable
#endif

// 2933
#ifdef HAVE_FDOPENDIR
#define PATH_HAVE_FDOPENDIR 1
#else
#define PATH_HAVE_FDOPENDIR 0
#endif















static KafObject* os_statImpl(KafObject* _module,
	PathT* path, KafIntT _dirFD, KafIntT _followSymlinks) { // 3160
	return posix_doStat(_module, "حالة", path, _dirFD, _followSymlinks);
}


// 3322
#ifndef F_OK
#define F_OK 0
#endif
#ifndef R_OK
#define R_OK 4
#endif
#ifndef W_OK
#define W_OK 2
#endif
#ifndef X_OK
#define X_OK 1
#endif



static KafObject* posix_getcwd(KafIntT _useBytes) { // 4125
#ifdef _WINDOWS
	wchar_t wbuf[MAXPATHLEN]{};
	wchar_t* wbuf2 = wbuf;
	DWORD len{};

	KAF_BEGIN_ALLOW_THREADS
		len = GetCurrentDirectoryW(KAF_ARRAY_LENGTH(wbuf), wbuf);
	/* If the buffer is large enough, len does not include the
	   terminating \0. If the buffer is too small, len includes
	   the space needed for the terminator. */
	if (len >= KAF_ARRAY_LENGTH(wbuf)) {
		if (len <= KAF_SIZET_MAX / sizeof(wchar_t)) {
			wbuf2 = (wchar_t*)kafMem_dataAlloc(len * sizeof(wchar_t));
		}
		else {
			wbuf2 = nullptr;
		}
		if (wbuf2) {
			len = GetCurrentDirectoryW(len, wbuf2);
		}
	}
	KAF_END_ALLOW_THREADS

		if (!wbuf2) {
			//kafErr_noMemory();
			return nullptr;
		}
	if (!len) {
		//kafErr_setFromWindowsErr(0);
		if (wbuf2 != wbuf)
			kafMem_dataFree(wbuf2);
		return nullptr;
	}

	KafObject* resobj = kafUStr_fromWideChar(wbuf2, len);
	if (wbuf2 != wbuf) {
		kafMem_dataFree(wbuf2);
	}

	if (_useBytes) {
		if (resobj == nullptr) {
			return nullptr;
		}
		KAF_SETREF(resobj, kafUStr_encodeFSDefault(resobj));
	}

	return resobj;
#else
	const size_t chunk = 1024;

	char* buf = nullptr;
	char* cwd = nullptr;
	size_t buflen = 0;

	KAF_BEGIN_ALLOW_THREADS
		do {
			char* newbuf;
			if (buflen <= KAF_SIZET_MAX - chunk) {
				buflen += chunk;
				newbuf = (char*)kafMem_dataRealloc(buf, buflen);
			}
			else {
				newbuf = nullptr;
			}
			if (newbuf == nullptr) {
				kafMem_dataFree(buf);
				buf = nullptr;
				break;
			}
			buf = newbuf;

			cwd = getcwd(buf, buflen);
		} while (cwd == nullptr && errno == ERANGE);
	KAF_END_ALLOW_THREADS

		if (buf == nullptr) {
			//return kafErr_noMemory();
		}
	if (cwd == nullptr) {
		// posix_error();
		kafMem_dataFree(buf);
		return nullptr;
	}

	KafObject* obj{};
	if (_useBytes) {
		obj = kafBytes_fromStringAndSize(buf, strlen(buf));
	}
	else {
		obj = kafUStr_decodeFSDefault(buf);
	}
#ifdef __linux__
	if (buf[0] != '/') {
		/*
		 * On Linux >= 2.6.36 with glibc < 2.27, getcwd() can return a
		 * relative pathname starting with '(unreachable)'. We detect this
		 * and fail with ENOENT, matching newer glibc behaviour.
		 */
		errno = ENOENT;
		path_objectError(obj);
		kafMem_dataFree(buf);
		return nullptr;
	}
#endif
	kafMem_dataFree(buf);

	return obj;
#endif   /* !_WINDOWS */
}

static KafObject* os_getcwdImpl(KafObject* _module) { // 4246
	return posix_getcwd(0);
}




#if defined(_WINDOWS) and !defined(HAVE_OPENDIR)
static KafObject* _listdirWindows_noOpenDir(PathT* _path,
	KafObject* _list) { // 4391
	KafObject* v{};
	HANDLE hFindFile = INVALID_HANDLE_VALUE;
	BOOL result, return_bytes;
	wchar_t namebuf[MAX_PATH + 4]{}; /* Overallocate for "\*.*" */
	/* only claim to have space for MAX_PATH */
	KafSizeT len = KAF_ARRAY_LENGTH(namebuf) - 4;
	wchar_t* wnamebuf = nullptr;

	WIN32_FIND_DATAW wFileData;
	const wchar_t* po_wchars{};

	if (!_path->wide) { /* Default arg: "." */
		po_wchars = L".";
		len = 1;
		return_bytes = 0;
	}
	else {
		po_wchars = _path->wide;
		len = wcslen(_path->wide);
		return_bytes = KAFBYTES_CHECK(_path->object);
	}
	/* The +5 is so we can append "\\*.*\0" */
	wnamebuf = KAFMEM_NEW(wchar_t, len + 5);
	if (!wnamebuf) {
		//kafErr_noMemory();
		goto exit;
	}
	wcscpy(wnamebuf, po_wchars);
	if (len > 0) {
		wchar_t wch = wnamebuf[len - 1];
		if (wch != SEP && wch != ALTSEP && wch != L':')
			wnamebuf[len++] = SEP;
		wcscpy(wnamebuf + len, L"*.*");
	}
	if ((_list = kafList_new(0)) == nullptr) {
		goto exit;
	}
	KAF_BEGIN_ALLOW_THREADS
		hFindFile = FindFirstFileW(wnamebuf, &wFileData);
	KAF_END_ALLOW_THREADS
		if (hFindFile == INVALID_HANDLE_VALUE) {
			int error = GetLastError();
			if (error == ERROR_FILE_NOT_FOUND)
				goto exit;
			path_error(_path);
			KAF_CLEAR(_list);
			goto exit;
		}
	do {
		/* Skip over . and .. */
		if (wcscmp(wFileData.cFileName, L".") != 0 &&
			wcscmp(wFileData.cFileName, L"..") != 0) {
			v = kafUStr_fromWideChar(wFileData.cFileName,
				wcslen(wFileData.cFileName));
			if (return_bytes && v) {
				KAF_SETREF(v, kafUStr_encodeFSDefault(v));
			}
			if (v == nullptr) {
				KAF_CLEAR(_list);
				break;
			}
			if (kafList_append(_list, v) != 0) {
				KAF_DECREF(v);
				KAF_CLEAR(_list);
				break;
			}
			KAF_DECREF(v);
		}
		KAF_BEGIN_ALLOW_THREADS
			result = FindNextFileW(hFindFile, &wFileData);
		KAF_END_ALLOW_THREADS
			/* FindNextFile sets error to ERROR_NO_MORE_FILES if
			it got to the end of the directory. */
			if (!result and GetLastError() != ERROR_NO_MORE_FILES) {
				path_error(_path);
				KAF_CLEAR(_list);
				goto exit;
			}
	}
	while (result == TRUE);

exit:
	if (hFindFile != INVALID_HANDLE_VALUE) {
		if (FindClose(hFindFile) == FALSE) {
			if (_list != nullptr) {
				path_error(_path);
				KAF_CLEAR(_list);
			}
		}
	}
	kafMem_dataFree(wnamebuf);

	return _list;
}  /* end of _listdir_windows_no_opendir */

#else  /* thus POSIX, ie: not (_WINDOWS and not HAVE_OPENDIR) */ // 4487
static KafObject* _posix_listdir(PathT *path, KafObject *list) {
    KafObject* v{};
    DIR *dirp = nullptr;
    struct dirent *ep;
    KafIntT return_str; /* if false, return bytes */
#ifdef HAVE_FDOPENDIR
    KafIntT fd = -1;
#endif

    errno = 0;
#ifdef HAVE_FDOPENDIR
    if (path->fd != -1) {
      if (HAVE_FDOPENDIR_RUNTIME) {
        /* closedir() closes the FD, so we duplicate it */
        fd = _kaf_dup(path->fd);
        if (fd == -1)
            return nullptr;

        return_str = 1;

        KAF_BEGIN_ALLOW_THREADS
        dirp = fdopendir(fd);
        KAF_END_ALLOW_THREADS
      } else {
        kafErr_setString(_kafExcTypeError_,
            "listdir: path should be string, bytes, os.PathLike or None, not int");
        return nullptr;
      }
    }
    else
#endif
    {
        const char *name;
        if (path->narrow) {
            name = path->narrow;
            /* only return bytes if they specified a bytes object */
            return_str = !KAFBYTES_CHECK(path->object);
        }
        else {
            name = ".";
            return_str = 1;
        }

        KAF_BEGIN_ALLOW_THREADS
        dirp = opendir(name);
        KAF_END_ALLOW_THREADS
    }

    if (dirp == nullptr) {
         path_error(path);
        list = nullptr;
#ifdef HAVE_FDOPENDIR
        if (fd != -1) {
            KAF_BEGIN_ALLOW_THREADS
            close(fd);
            KAF_END_ALLOW_THREADS
        }
#endif
        goto exit;
    }
    if ((list = kafList_new(0)) == nullptr) {
        goto exit;
    }
    for (;;) {
        errno = 0;
        KAF_BEGIN_ALLOW_THREADS
        ep = readdir(dirp);
        KAF_END_ALLOW_THREADS
        if (ep == nullptr) {
            if (errno == 0) {
                break;
            } else {
                 path_error(path);
                KAF_CLEAR(list);
                goto exit;
            }
        }
        if (ep->d_name[0] == '.' &&
            (NAMLEN(ep) == 1 ||
             (ep->d_name[1] == '.' && NAMLEN(ep) == 2)))
            continue;
        if (return_str)
            v = kafUStr_decodeFSDefaultAndSize(ep->d_name, NAMLEN(ep));
        else
            v = kafBytes_fromStringAndSize(ep->d_name, NAMLEN(ep));
        if (v == nullptr) {
            KAF_CLEAR(list);
            break;
        }
        if (kafList_append(list, v) != 0) {
            KAF_DECREF(v);
            KAF_CLEAR(list);
            break;
        }
        KAF_DECREF(v);
    }

exit:
    if (dirp != nullptr) {
        KAF_BEGIN_ALLOW_THREADS
#ifdef HAVE_FDOPENDIR
        if (fd > -1)
            rewinddir(dirp);
#endif
        closedir(dirp);
        KAF_END_ALLOW_THREADS
    }

    return list;
}  /* end of _posix_listdir */
#endif  /* which OS */ // 4601



static KafObject* os_listdirImpl(KafObject* _module, PathT* _path) { // 4625
	//if (kafSys_audit("نظام_التشغيل.محتويات_المجلد", "O",
	//	_path->object ? _path->object : KAF_NONE) < 0) {
	//	return nullptr;
	//}
#if defined(_WINDOWS) and !defined(HAVE_OPENDIR)
	return _listdirWindows_noOpenDir(_path, nullptr);
#else
	return _posix_listdir(_path, nullptr);
#endif
}

#ifdef _WINDOWS // 4641





KafIntT _kafOS_getFullPathName(const wchar_t* _path, wchar_t** _absPathP) { // 4921
	wchar_t woutbuf[MAX_PATH], * woutbufp = woutbuf;
	DWORD result{};

	result = GetFullPathNameW(_path,
		KAF_ARRAY_LENGTH(woutbuf), woutbuf, nullptr);
	if (!result) {
		return -1;
	}

	if (result >= KAF_ARRAY_LENGTH(woutbuf)) {
		if ((KafUSizeT)result <= (KafUSizeT)KAF_SIZET_MAX / sizeof(wchar_t)) {
			woutbufp = (wchar_t*)kafMem_dataAlloc((KafUSizeT)result * sizeof(wchar_t));
		}
		else {
			woutbufp = nullptr;
		}
		if (!woutbufp) {
			*_absPathP = nullptr;
			return 0;
		}

		result = GetFullPathNameW(_path, result, woutbufp, nullptr);
		if (!result) {
			kafMem_dataFree(woutbufp);
			return -1;
		}
	}

	if (woutbufp != woutbuf) {
		*_absPathP = woutbufp;
		return 0;
	}

	*_absPathP = kafMem_wcsDup(woutbufp);
	return 0;
}





static KafObject* os__pathSplitRootImpl(KafObject* _module,
	PathT* _path) { // 5163
	wchar_t* buffer{};
	wchar_t* end{};
	KafObject* result{};
	HRESULT ret{};

	buffer = (wchar_t*)kafMem_dataAlloc(sizeof(wchar_t) * (wcslen(_path->wide) + 1));
	if (!buffer) {
		return nullptr;
	}
	wcscpy(buffer, _path->wide);
	for (wchar_t* p = wcschr(buffer, L'/'); p; p = wcschr(p, L'/')) {
		*p = L'\\';
	}

	KAF_BEGIN_ALLOW_THREADS
	ret = PathCchSkipRoot(buffer, &end);
	KAF_END_ALLOW_THREADS
		if (FAILED(ret)) {
			result = kaf_buildValue("sO", "", _path->object);
		}
		else if (end != buffer) {
			size_t rootLen = (size_t)(end - buffer);
			result = kaf_buildValue("NN",
				kafUStr_fromWideChar(_path->wide, rootLen),
				kafUStr_fromWideChar(_path->wide + rootLen, -1)
			);
		}
		else {
			result = kaf_buildValue("Os", _path->object, "");
		}
	kafMem_dataFree(buffer);

	return result;
}



#endif // 5494






static KafObject* os_mkdirImpl(KafObject* _module,
	PathT* _path, KafIntT _mode, KafIntT _dirFD) { // 5648
	KafIntT result{};
#ifdef _WINDOWS
	KafIntT error = 0;
	KafIntT pathError = 0;
	SECURITY_ATTRIBUTES secAttr = { sizeof(secAttr) };
	SECURITY_ATTRIBUTES* pSecAttr{};
#endif
#ifdef HAVE_MKDIRAT
	KafIntT mkdirat_unavailable = 0;
#endif

	//if (kafSys_audit("نظام_التشغيل.اوجد_مجلد", "Oii", _path->object, _mode,
	//	_dirFD == DEFAULT_DIR_FD ? -1 : _dirFD) < 0) {
	//	return nullptr;
	//}

#ifdef _WINDOWS
	KAF_BEGIN_ALLOW_THREADS
		if (_mode == 0700 /* 0o700 */) {
			ULONG sdSize;
			pSecAttr = &secAttr;
			// Set a discretionary ACL (D) that is protected (P) and includes
			// inheritable (OICI) entries that allow (A) full control (FA) to
			// SYSTEM (SY), Administrators (BA), and the owner (OW).
			if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
				L"D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;FA;;;OW)",
				SDDL_REVISION_1,
				&secAttr.lpSecurityDescriptor,
				&sdSize
			)) {
				error = GetLastError();
			}
		}
	if (!error) {
		result = CreateDirectoryW(_path->wide, pSecAttr);
		if (secAttr.lpSecurityDescriptor &&
			// uncommonly, LocalFree returns non-zero on error, but still uses
			// GetLastError() to see what the error code is
			LocalFree(secAttr.lpSecurityDescriptor)) {
			error = GetLastError();
		}
	}
	KAF_END_ALLOW_THREADS

		if (error) {
			//return kafErr_setFromWindowsErr(error);
			printf("خطأ اثناء إنشاء مجلد جديد");
			return nullptr;
		}
	if (!result) {
		return path_error(_path);
	}
#else
	KAF_BEGIN_ALLOW_THREADS
	#if HAVE_MKDIRAT
		if (_dirFD != DEFAULT_DIR_FD) {
			if (HAVE_MKDIRAT_RUNTIME) {
				result = mkdirat(_dirFD, _path->narrow, _mode);

			}
			else {
				mkdirat_unavailable = 1;
			}
		}
		else
		#endif
		#if defined(__WATCOMC__) && !defined(__QNX__)
			result = mkdir(path->narrow);
#else
			result = mkdir(_path->narrow, _mode);
#endif
	KAF_END_ALLOW_THREADS

	#if HAVE_MKDIRAT
		if (mkdirat_unavailable) {
			argument_unavailableError(nullptr, "مجلد_واصف_ملف");
			return nullptr;
		}
#endif

	if (result < 0) {
		return path_error(_path);
	}
#endif /* _WINDOWS */
	return KAF_NONE;
}






static KafStructSequenceField _unameResultFields_[] = { // 6217
	//* todo
	{"sysname",    "operating system name"},
	{"nodename",   "name of machine on network (implementation-defined)"},
	{"release",    "operating system release"},
	{"version",    "operating system version"},
	{"machine",    "hardware identifier"},
	{nullptr}
};

static KafStructSequenceDesc _unameResultDesc_ = { // 6234
	MODNAME ".نتيجة_بدون_اسم", // uname_result /* name */
	nullptr, /* doc */
	_unameResultFields_,
	5
};















static KafStructSequenceField _timesResultFields_[] = { // 10594
	//* todo
	{"user",    "user time"},
	{"system",   "system time"},
	{"children_user",    "user time of children"},
	{"children_system",    "system time of children"},
	{"elapsed",    "elapsed time since an arbitrary point in the past"},
	{nullptr}
};

static KafStructSequenceDesc _timesResultDesc_ = { // 10612
	"نتيجة_الوقت", // times_result /* name */
	nullptr, /* doc */
	_timesResultFields_,
	5
};






/* Return -1 on failure, 0 on success. */
static KafIntT setup_confNameTables(KafObject* module) { // 14547
#if defined(HAVE_FPATHCONF) or defined(HAVE_PATHCONF)
	if (setup_confNameTable(posix_constants_pathconf,
		sizeof(posix_constants_pathconf)
		/ sizeof(struct constdef),
		"pathconf_names", module))
		return -1;
#endif
#ifdef HAVE_CONFSTR
	if (setup_confNameTable(posix_constants_confstr,
		sizeof(posix_constants_confstr)
		/ sizeof(struct constdef),
		"confstr_names", module))
		return -1;
#endif
#ifdef HAVE_SYSCONF
	if (setup_confNameTable(posix_constants_sysconf,
		sizeof(posix_constants_sysconf)
		/ sizeof(struct constdef),
		"sysconf_names", module))
		return -1;
#endif
	return 0;
}



static KafStructSequenceField _terminalSizeFields_[] = { // 15253
	//* todo
	{"columns", "width of the terminal window in characters"},
	{"lines", "height of the terminal window in characters"},
	{nullptr, nullptr}
};

static KafStructSequenceDesc _terminalSizeDesc_ = { // 15259
	"نظام_التشغيل.حجم_الطرفية", // os.terminal_size
	nullptr,
	_terminalSizeFields_,
	2,
};



static KafObject* os_cpuCountImpl(KafObject* _module) { // 15362
	const KafConfig* config = _kaf_getConfig();
	if (config->cpuCount > 0) {
		return kafLong_fromLong(config->cpuCount);
	}

	KafIntT ncpu = 0;
#ifdef _WINDOWS
# ifdef MS_WINDOWS_DESKTOP
	ncpu = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
# else
	ncpu = 0;
# endif

#elif defined(__hpux)
	ncpu = mpctl(MPC_GETNUMSPUS, nullptr, nullptr);

#elif defined(HAVE_SYSCONF) && defined(_SC_NPROCESSORS_ONLN)
	ncpu = sysconf(_SC_NPROCESSORS_ONLN);

#elif defined(__VXWORKS__)
	ncpu = _kaf_popcount32(vxCpuEnabledGet());

#elif defined(__DragonFly__) or \
      defined(__OpenBSD__)   or \
      defined(__FreeBSD__)   or \
      defined(__NetBSD__)    or \
      defined(__APPLE__)
	ncpu = 0;
	size_t len = sizeof(ncpu);
	int mib[2] = { CTL_HW, HW_NCPU };
	if (sysctl(mib, 2, &ncpu, &len, nullptr, 0) != 0) {
		ncpu = 0;
	}
#endif

	if (ncpu < 1) {
		return KAF_NONE;
	}
	return kafLong_fromLong(ncpu);
}




class DirEntry { // 15555
public:
	KAFOBJECT_HEAD;
	KafObject* name{};
	KafObject* path{};
	KafObject* stat{};
	KafObject* lstat{};
#ifdef _WINDOWS
	class KafStatStruct win32_lstat{};
	uint64_t win32_file_index{};
	uint64_t win32_file_index_high{};
	KafIntT got_file_index{};
#else /* POSIX */
#ifdef HAVE_DIRENT_D_TYPE
	unsigned char d_type{};
#endif
	ino_t d_ino{};
	KafIntT dir_fd{};
#endif
};



static KafMemberDef _dirEntryMembers_[] = {
	{"اسم", KAF_T_OBJECT_EX, offsetof(DirEntry, name), KAF_READONLY},
	{"مسار", KAF_T_OBJECT_EX, offsetof(DirEntry, path), KAF_READONLY},
	{nullptr}
};

#include "clinic/PosixModule.cpp.h" // 15935

static KafMethodDef _dirEntryMethods_[] = { // 15937
	{nullptr}
};

static KafTypeSlot _dirEntryTypeSlots_[] = { // 15950
	{KAF_TP_METHODS, _dirEntryMethods_},
	{KAF_TP_MEMBERS, _dirEntryMembers_},
	{0, 0},
};

static KafTypeSpec _dirEntryTypeSpec_ = { // 15958
	MODNAME ".مدخل_مجلد", // .DirEntry
	sizeof(DirEntry),
	0,
	KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_DISALLOW_INSTANTIATION,
	_dirEntryTypeSlots_
};



class ScanDirIterator { // 16158
public:
	KAFOBJECT_HEAD;
	PathT path{};
#ifdef _WINDOWS
	HANDLE handle;
	WIN32_FIND_DATAW file_data;
	KafIntT first_time{};
#else /* POSIX */
	DIR* dirp;
#endif
#ifdef HAVE_FDOPENDIR
	KafIntT fd;
#endif
};


static KafMethodDef _scanDirIteratorMethods_[] = { // 16376
	//{"__enter__", (KafCPPFunction)ScandirIterator_enter, METHOD_NOARGS},
	//{"__exit__", (KafCPPFunction)ScandirIterator_exit, METHOD_VARARGS},
	//{"close", (KafCPPFunction)ScandirIterator_close, METHOD_NOARGS},
	{nullptr}
};

static KafTypeSlot _scanDirIteratorTypeSlots_[] = { // 16383
	//{KAF_TP_DEALLOC, ScandirIterator_dealloc},
	//{KAF_TP_FINALIZE, ScandirIterator_finalize},
	//{KAF_TP_ITER, kafObject_selfIter},
	//{KAF_TP_ITERNEXT, ScandirIterator_iternext},
	{KAF_TP_METHODS, _scanDirIteratorMethods_},
	{0, 0},
};

static KafTypeSpec _scanDirIteratorTypeSpec_ = { // 16392
	MODNAME ".مسح_المجلد_بالتكرار", // ScandirIterator
	sizeof(ScanDirIterator),
	0,
	(KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_FINALIZE
		| KAF_TPFLAGS_DISALLOW_INSTANTIATION),
	_scanDirIteratorTypeSlots_
};










KafObject* kafOS_fsPath(KafObject* path) { // 16477
	KafObject* func = nullptr;
	KafObject* pathRepr = nullptr;

	if (KAFUSTR_CHECK(path) or KAFBYTES_CHECK(path)) {
		return KAF_NEWREF(path);
	}

	//func = _kafObject_lookupSpecial(path, &KAF_ID(__fspath__));
	//if ((func == nullptr) or (func == KAF_NONE)) {
	//	return kafErr_format(_kafExcTypeError_,
	//		"expected str, bytes or os.PathLike object, "
	//		"not %.200s",
	//		_kafType_name(KAF_TYPE(path)));
	//}

	//pathRepr = _kafObject_callNoArgs(func);
	//KAF_DECREF(func);
	//if (nullptr == pathRepr) {
	//	return nullptr;
	//}

	if (!(KAFUSTR_CHECK(pathRepr) or KAFBYTES_CHECK(pathRepr))) {
		kafErr_format(_kafExcTypeError_,
			"يتوقع %.200s.__fspath__() ان يرجع نص او ثمانيات, "
			"وليس %.200s", _kafType_name(KAF_TYPE(path)),
			_kafType_name(KAF_TYPE(pathRepr)));
		KAF_DECREF(pathRepr);
		return nullptr;
	}

	return pathRepr;
}













static KafMethodDef _posixMethods_[] = { // 16898
	OS_STAT_METHODDEF

	OS_GETCWD_METHODDEF

	OS_LISTDIR_METHODDEF

	OS__PATH_SPLITROOT_METHODDEF

	OS_MKDIR_METHODDEF

	OS_CPU_COUNT_METHODDEF
	{nullptr, nullptr}            /* Sentinel */
};

static KafIntT all_ins(KafObject* m) { // 17116
#ifdef F_OK
	if (KAFMODULE_ADDINTMACRO(m, F_OK, F_OK)) return -1;
#endif
	//* kaf //* todo


	return 0;
};


static const class HaveFunction {
public:
	const char * const label;
	KafIntT (*probe)(void);
} _haveFunctions_[] = {

	//* todo

#ifdef _WINDOWS
	{ "MS_WINDOWS", nullptr },
#endif

	{ nullptr, nullptr }
};



static KafIntT posixModule_exec(KafObject* m) { // 17979
	PosixState* state = get_posixState(m);

#if defined(HAVE_PWRITEV)
	if (HAVE_PWRITEV_RUNTIME) {}
	else {
		KafObject* dct = kafModule_getDict(m);

		if (dct == nullptr) {
			return -1;
		}

		if (kafDict_popString(dct, "pwritev", nullptr) < 0) {
			return -1;
		}
		if (kafDict_popString(dct, "preadv", nullptr) < 0) {
			return -1;
		}
	}
#endif

	/* Initialize environ dictionary */
	if (kafModule_add(m, "environ", convertenviron()) != 0) {
		return -1;
	}

	if (all_ins(m))
		return -1;

	if (setup_confNameTables(m))
		return -1;

	if (kafModule_addObjectRef(m, "error", _kafExcOSError_) < 0) {
		return -1;
	}

#if defined(HAVE_WAITID)
	waitid_result_desc.name = MODNAME ".waitid_result";
	state->WaitidResultType = (KafObject*)kafStructSequence_newType(&waitid_result_desc);
	if (kafModule_addObjectRef(m, "waitid_result", state->WaitidResultType) < 0) {
		return -1;
	}
#endif

	_statResultDesc_.name = "نظام_التشغيل.نتيجة_الحالة"; 
	_statResultDesc_.fields[7].name = _kafStructSequenceUnnamedField_;
	_statResultDesc_.fields[8].name = _kafStructSequenceUnnamedField_;
	_statResultDesc_.fields[9].name = _kafStructSequenceUnnamedField_;
	state->StatResultType = (KafObject*)kafStructSequence_newType(&_statResultDesc_);
	if (kafModule_addObjectRef(m, "نتيجة_الحالة", state->StatResultType) < 0) {
		return -1;
	}
	state->statresult_new_orig = ((KafTypeObject*)state->StatResultType)->new_;
	((KafTypeObject*)state->StatResultType)->new_ = statResult_new;

	_statvfsResultDesc_.name = "نظام_التشغيل.نتيجة_حالة_ملف_النظام_الافتراضي";
	state->StatVFSResultType = (KafObject*)kafStructSequence_newType(&_statvfsResultDesc_);
	if (kafModule_addObjectRef(m, "نتيجة_حالة_ملف_النظام_الافتراضي", state->StatVFSResultType) < 0) {
		return -1;
	}

#if defined(HAVE_SCHED_SETPARAM) or defined(HAVE_SCHED_SETSCHEDULER) or defined(POSIX_SPAWN_SETSCHEDULER) || defined(POSIX_SPAWN_SETSCHEDPARAM)
	_schedParamDesc_.name = MODNAME ".sched_param";
	state->SchedParamType = (KafObject*)kafStructSequence_newType(&_schedParamDesc_);
	if (kafModule_addObjectRef(m, "sched_param", state->SchedParamType) < 0) {
		return -1;
	}
	((KafTypeObject*)state->SchedParamType)->new_ = os_sched_param;
	if (_kafType_addMethod((KafTypeObject*)state->SchedParamType,
		&os_sched_param_reduce_method) < 0) {
		return -1;
	}
	kafType_modified((KafTypeObject*)state->SchedParamType);
#endif

	/* initialize TerminalSize_info */
	state->TerminalSizeType = (KafObject*)kafStructSequence_newType(&_terminalSizeDesc_);
	if (kafModule_addObjectRef(m, "حجم_الطرفية", state->TerminalSizeType) < 0) {
		return -1;
	}

	/* initialize scandir types */
	KafObject* ScandirIteratorType = kafType_fromModuleAndSpec(m, &_scanDirIteratorTypeSpec_, nullptr);
	if (ScandirIteratorType == nullptr) {
		return -1;
	}
	state->ScandirIteratorType = ScandirIteratorType;

	state->DirEntryType = kafType_fromModuleAndSpec(m, &_dirEntryTypeSpec_, nullptr);
	if (kafModule_addObjectRef(m, "مدخل_مجلد", state->DirEntryType) < 0) {
		return -1;
	}

	_timesResultDesc_.name = MODNAME ".نتيجة_الوقت";
	state->TimesResultType = (KafObject*)kafStructSequence_newType(&_timesResultDesc_);
	if (kafModule_addObjectRef(m, "نتيجة_الوقت", state->TimesResultType) < 0) {
		return -1;
	}

	state->UnameResultType = (KafObject*)kafStructSequence_newType(&_unameResultDesc_);
	if (kafModule_addObjectRef(m, "نتيجة_بدون_اسم", state->UnameResultType) < 0) {
		return -1;
	}

	if ((state->billion = kafLong_fromLong(1000000000)) == nullptr)
		return -1;
#if defined(HAVE_WAIT3) || defined(HAVE_WAIT4)
	state->struct_rusage = kafUStr_internFromString("struct_rusage");
	if (state->struct_rusage == nullptr)
		return -1;
#endif
	state->st_mode = kafUStr_internFromString("الوضع");
	if (state->st_mode == nullptr)
		return -1;
	/* suppress "function not used" warnings */
	{
		int ignored;
		fd_specified("", -1);
		followSymlinks_specified("", 1);
		dirFDAndFollowSymlinks_invalid("chmod", DEFAULT_DIR_FD, 1);
		dirFD_converter(KAF_NONE, &ignored);
		dirFD_unavailable(KAF_NONE, &ignored);
	}

	KafObject* list = kafList_new(0);
	if (!list) {
		return -1;
	}
	for (const HaveFunction* trace = _haveFunctions_; trace->label; trace++) {
		KafObject* unicode{};
		if (trace->probe and !trace->probe()) continue;
		unicode = kafUStr_decodeASCII(trace->label, strlen(trace->label), nullptr);
		if (!unicode)
			return -1;
		if (kafList_append(list, unicode))
			return -1;
		KAF_DECREF(unicode);
	}

#ifndef _WINDOWS
	if (_kaf_getTicksPerSecond(&state->ticks_per_second) < 0) {
		kafErr_setString(_kafExcRuntimeError_,
			"لم يتمكن من قراءة ticks_per_second");
		return -1;
	}
#endif

	return kafModule_add(m, "_have_functions", list);
}


static KafModuleDefSlot _posixModuleSlots_[] = { // 18138
	{KAF_MOD_EXEC, (void*)posixModule_exec},
	{KAF_MOD_MULTIPLE_INTERPRETERS, KAF_MOD_PER_INTERPRETER_GIL_SUPPORTED},
	{KAF_MOD_GIL, KAF_MOD_GIL_NOT_USED},
	{0, nullptr}
};

static KafModuleDef _posixModule_ = { // 18145
	.base = KAFMODULEDEF_HEAD_INIT,
	.name = MODNAME,
	.size = sizeof(PosixState),
	.methods = _posixMethods_,
	.slots = _posixModuleSlots_,
	//.traverse = _posix_traverse,
	//.clear = _posix_clear,
	//.free = _posix_free,
};



KAFMODINIT_FUNC
INITFUNC(void) { // 18157
	return kafModuleDef_init(&_posixModule_);
}


