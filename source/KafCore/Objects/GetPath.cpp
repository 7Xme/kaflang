#include "kaf.h"

#include "KafCore_FileUtils.h"
#include "KafCore_InitConfig.h"
#include "KafCore_PathConfig.h"
#include "KafCore_Memory.h"
#include "KafCore_State.h"

#include "Marshal.h"
#include "OSDefs.h"

#ifdef _WINDOWS
#include <windows.h>
#include <pathcch.h>
#endif

#ifdef __APPLE__
#  include <dlfcn.h>
#  include <mach-o/dyld.h>
#endif

#include "FrozenModules/GetPath.h"

//* kaf
#ifdef _WINDOWS
#define PREFIX nullptr
#define EXEC_PREFIX nullptr
#define VERSION nullptr
#define KAFPATH nullptr
#define VPATH "..\\..\\.."
#define PLATLIBDIR "DLLs"
#define KAFDEBUGEXT ""
#else
#define PREFIX nullptr
#define EXEC_PREFIX nullptr
#define VERSION nullptr
#define KAFPATH nullptr
#define VPATH ".."
#define PLATLIBDIR "lib"
#define KAFDEBUGEXT ""
#endif
//* kaf

#if (!defined(PREFIX) or !defined(EXEC_PREFIX) \
        or !defined(VERSION) or !defined(VPATH) \
        or !defined(PLATLIBDIR))
#error "PREFIX, EXEC_PREFIX, VERSION, VPATH and PLATLIBDIR macros must be defined"
#endif

#if !defined(KAFDEBUGEXT)
#define KAFDEBUGEXT nullptr
#endif

#if !defined(KAFWINVER)
#ifdef MS_DLL_ID
#define KAFWINVER MS_DLL_ID
#else
#define KAFWINVER nullptr
#endif
#endif

#if !defined(EXE_SUFFIX)
#if defined(_WINDOWS) or defined(__CYGWIN__) or defined(__MINGW32__)
#define EXE_SUFFIX L".exe"
#else
#define EXE_SUFFIX nullptr
#endif
#endif





/* HELPER FUNCTIONS for getpath.lkaf */

static KafObject* getPath_absPath(KafObject* KAF_UNUSED(self), KafObject* _args) { // 60
	KafObject* r = nullptr;
	KafObject* pathobj;
	wchar_t* path{};
	if (!kafArg_parseTuple(_args, "U", &pathobj)) {
		return nullptr;
	}
	KafSizeT len{};
	path = kafUStr_asWideCharString(pathobj, &len);
	if (path) {
		wchar_t* abs{};
		if (_kaf_absPath((const wchar_t*)_kaf_normPath(path, -1), &abs) == 0 && abs) {
			r = kafUStr_fromWideChar(abs, -1);
			kafMem_dataFree((void*)abs);
		}
		else {
			kafErr_setString(_kafExcOSError_, "فشلت عملية تحويل المسار إلى مسار مطلق");
		}
		kafMem_dataFree((void*)path);
	}
	return r;
}

static KafObject* getPath_baseName(KafObject* KAF_UNUSED(self), KafObject* _args) { // 85
	KafObject* path{};
	if (!kafArg_parseTuple(_args, "U", &path)) {
		return nullptr;
	}
	KafSizeT end = KAFUSTR_GET_LENGTH(path);
	KafSizeT pos = kafUStr_findChar(path, SEP, 0, end, -1);
	if (pos < 0) {
		return KAF_NEWREF(path);
	}
	return kafUStr_subString(path, pos + 1, end);
}

static KafObject* getPath_dirName(KafObject* KAF_UNUSED(self), KafObject* args) { // 101
	KafObject* path{};
	if (!kafArg_parseTuple(args, "U", &path)) {
		return nullptr;
	}
	KafSizeT end = KAFUSTR_GET_LENGTH(path);
	KafSizeT pos = kafUStr_findChar(path, SEP, 0, end, -1);
	if (pos < 0) {
		return kaf_getConstant(KAF_CONSTANT_EMPTY_STR);
	}
	return kafUStr_subString(path, 0, pos);
}

static KafObject* getPath_isAbs(KafObject* KAF_UNUSED(self), KafObject* _args) { // 117
	KafObject* r = nullptr;
	KafObject* pathObj{};
	const wchar_t* path{};
	if (!kafArg_parseTuple(_args, "U", &pathObj)) {
		return nullptr;
	}
	path = kafUStr_asWideCharString(pathObj, nullptr);
	if (path) {
		r = _kaf_isAbs(path) ? KAF_TRUE : KAF_FALSE;
		kafMem_dataFree((void*)path);
	}
	return KAF_XNEWREF(r);
}

static KafObject* getPath_hasSuffix(KafObject* KAF_UNUSED(self), KafObject* args) { // 135
	KafObject* r = nullptr;
	KafObject* pathobj{};
	KafObject* suffixobj{};
	const wchar_t* path{};
	const wchar_t* suffix{};
	if (!kafArg_parseTuple(args, "UU", &pathobj, &suffixobj)) {
		return nullptr;
	}
	KafSizeT len{}, suffixLen{};
	path = kafUStr_asWideCharString(pathobj, &len);
	if (path) {
		suffix = kafUStr_asWideCharString(suffixobj, &suffixLen);
		if (suffix) {
			if (suffixLen > len or
			#ifdef _WINDOWS
				wcsicmp(&path[len - suffixLen], suffix) != 0
			#else
				wcscmp(&path[len - suffixLen], suffix) != 0
			#endif
				) {
				r = KAF_NEWREF(KAF_FALSE);
			}
			else {
				r = KAF_NEWREF(KAF_TRUE);
			}
			kafMem_dataFree((void*)suffix);
		}
		kafMem_dataFree((void*)path);
	}
	return r;
}


static KafObject* getPath_isDir(KafObject* KAF_UNUSED(self), KafObject* _args) { // 170
	KafObject* r = nullptr;
	KafObject* pathObj{};
	const wchar_t* path{};
	if (!kafArg_parseTuple(_args, "U", &pathObj)) {
		return nullptr;
	}
	path = kafUStr_asWideCharString(pathObj, nullptr);
	if (path) {
	#ifdef _WINDOWS
		DWORD attr = GetFileAttributesW(path);
		r = (attr != INVALID_FILE_ATTRIBUTES) and
			(attr & FILE_ATTRIBUTE_DIRECTORY) ? KAF_TRUE : KAF_FALSE;
	#else
		struct stat st;
		r = (_kaf_wStat(path, &st) == 0) && S_ISDIR(st.st_mode) ? KAF_TRUE : KAF_FALSE;
	#endif
		kafMem_dataFree((void*)path);
	}
	return KAF_XNEWREF(r);
}


static KafObject* getPath_isFile(KafObject* KAF_UNUSED(self), KafObject* _args) { // 195
	KafObject* r = nullptr;
	KafObject* pathObj{};
	const wchar_t* path{};
	if (!kafArg_parseTuple(_args, "U", &pathObj)) {
		return nullptr;
	}
	path = kafUStr_asWideCharString(pathObj, nullptr);
	if (path) {
	#ifdef _WINDOWS
		DWORD attr = GetFileAttributesW(path);
		r = (attr != INVALID_FILE_ATTRIBUTES) and
			!(attr & FILE_ATTRIBUTE_DIRECTORY) ? KAF_TRUE : KAF_FALSE;
	#else
		struct stat st;
		r = (_kaf_wStat(path, &st) == 0) and S_ISREG(st.st_mode) ? KAF_TRUE : KAF_FALSE;
	#endif
		kafMem_dataFree((void*)path);
	}
	return KAF_XNEWREF(r);
}


static KafObject* getPath_isXFile(KafObject* KAF_UNUSED(self), KafObject* args) { // 220
	KafObject* r = nullptr;
	KafObject* pathobj{};
	const wchar_t* path{};
	KafSizeT cchPath{};
	if (!kafArg_parseTuple(args, "U", &pathobj)) {
		return nullptr;
	}
	path = kafUStr_asWideCharString(pathobj, &cchPath);
	if (path) {
	#ifdef _WINDOWS
		DWORD attr = GetFileAttributesW(path);
		r = (attr != INVALID_FILE_ATTRIBUTES) &&
			!(attr & FILE_ATTRIBUTE_DIRECTORY) &&
			(cchPath >= 4) &&
			(CompareStringOrdinal(path + cchPath - 4, -1, L".exe", -1, 1 /* ignore case */) == CSTR_EQUAL)
			? KAF_TRUE : KAF_FALSE;
	#else
		struct stat st;
		r = (_kaf_wStat(path, &st) == 0) and
			S_ISREG(st.st_mode) and
			(st.st_mode & 0111)
			? KAF_TRUE : KAF_FALSE;
	#endif
		kafMem_dataFree((void*)path);
	}
	return KAF_XNEWREF(r);
}



static KafObject* getPath_joinPath(KafObject* KAF_UNUSED(self), KafObject* args) { // 252
	if (!KAFTUPLE_CHECK(args)) {
		kafErr_setString(_kafExcTypeError_, "requires tuple of arguments");
		return nullptr;
	}
	KafSizeT n = KAFTUPLE_GET_SIZE(args);
	if (n == 0) {
		return kaf_getConstant(KAF_CONSTANT_EMPTY_STR);
	}
	/* Convert all parts to wchar and accumulate max final length */
	wchar_t** parts = (wchar_t**)kafMem_dataAlloc(n * sizeof(wchar_t*));
	if (parts == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	memset(parts, 0, n * sizeof(wchar_t*));
	KafSizeT cchFinal = 0;
	KafSizeT first = 0;

	for (KafSizeT i = 0; i < n; ++i) {
		KafObject* s = KAFTUPLE_GET_ITEM(args, i);
		KafSizeT cch;
		if (s == KAF_NONE) {
			cch = 0;
		}
		else if (KAFUSTR_CHECK(s)) {
			parts[i] = kafUStr_asWideCharString(s, &cch);
			if (!parts[i]) {
				cchFinal = -1;
				break;
			}
			if (_kaf_isAbs(parts[i])) {
				first = i;
			}
		}
		else {
			kafErr_setString(_kafExcTypeError_, "جميع الوسيطات الممررة لدالة ضم_المسار() يجب أن تكون من نوع نص او عدم");
			cchFinal = -1;
			break;
		}
		cchFinal += cch + 1;
	}

	wchar_t* final = cchFinal > 0 ? (wchar_t*)kafMem_dataAlloc(cchFinal * sizeof(wchar_t)) : nullptr;
	if (!final) {
		for (KafSizeT i = 0; i < n; ++i) {
			kafMem_dataFree(parts[i]);
		}
		kafMem_dataFree(parts);
		if (cchFinal) {
			//kafErr_noMemory();
			return nullptr;
		}
		return kaf_getConstant(KAF_CONSTANT_EMPTY_STR);
	}

	final[0] = '\0';
	/* Now join all the paths. The final result should be shorter than the buffer */
	for (KafSizeT i = 0; i < n; ++i) {
		if (!parts[i]) {
			continue;
		}
		if (i >= first and final) {
			if (!final[0]) {
				/* final is definitely long enough to fit any individual part */
				wcscpy(final, parts[i]);
			}
			else if (_kaf_addRelfile(final, parts[i], cchFinal) < 0) {
				/* if we fail, keep iterating to free memory, but stop adding parts */
				kafMem_dataFree(final);
				final = nullptr;
			}
		}
		kafMem_dataFree(parts[i]);
	}
	kafMem_dataFree(parts);
	if (!final) {
		kafErr_setString(_kafExcSystemError_, "فشل ضم المسار");
		return nullptr;
	}
	KafObject* r = kafUStr_fromWideChar(_kaf_normPath(final, -1), -1);
	kafMem_dataFree(final);
	return r;
}


static KafObject* getPath_readLines(KafObject* KAF_UNUSED(self), KafObject* _args) { // 337
	KafObject* r = nullptr;
	KafObject* pathObj{};
	const wchar_t* path{};
	if (!kafArg_parseTuple(_args, "U", &pathObj)) {
		return nullptr;
	}
	path = kafUStr_asWideCharString(pathObj, nullptr);
	if (!path) {
		return nullptr;
	}
	FILE* fp = _kaf_wfOpen(path, L"rb");
	if (!fp) {
		//kafErr_setFromErrno(_kafExcOSError_);
		kafMem_dataFree((void*)path);
		return nullptr;
	}
	kafMem_dataFree((void*)path);

	r = kafList_new(0);
	if (!r) {
		fclose(fp);
		return nullptr;
	}
	const KafUSizeT MAX_FILE = 32 * 1024;
	char* buffer = (char*)kafMem_dataAlloc(MAX_FILE);
	if (!buffer) {
		KAF_DECREF(r);
		fclose(fp);
		return nullptr;
	}

	KafUSizeT cb = fread(buffer, 1, MAX_FILE, fp);
	fclose(fp);
	if (!cb) {
		return r;
	}
	if (cb >= MAX_FILE) {
		KAF_DECREF(r);
		//kafErr_setString(_kafExcMemoryError_,
		//	"cannot read file larger than 32KB during initialization");
		return nullptr;
	}
	buffer[cb] = '\0';

	KafUSizeT len{};
	wchar_t* wbuffer = _kafDecodeUTF8_surrogateEscape(buffer, cb, &len);
	kafMem_dataFree((void*)buffer);
	if (!wbuffer) {
		KAF_DECREF(r);
		//kafErr_noMemory();
		return nullptr;
	}

	wchar_t* p1 = wbuffer;
	wchar_t* p2 = p1;
	while ((p2 = wcschr(p1, L'\n')) != nullptr) {
		KafSizeT cb = p2 - p1;
		while (cb >= 0 and (p1[cb] == L'\n' or p1[cb] == L'\r')) {
			--cb;
		}
		KafObject* u = kafUStr_fromWideChar(p1, cb >= 0 ? cb + 1 : 0);
		if (!u or kafList_append(r, u) < 0) {
			KAF_XDECREF(u);
			KAF_CLEAR(r);
			break;
		}
		KAF_DECREF(u);
		p1 = p2 + 1;
	}
	if (r and p1 and *p1) {
		KafObject* u = kafUStr_fromWideChar(p1, -1);
		if (!u or kafList_append(r, u) < 0) {
			KAF_CLEAR(r);
		}
		KAF_XDECREF(u);
	}
	kafMem_dataFree(wbuffer);
	return r;
}

static KafObject* getPath_realPath(KafObject* KAF_UNUSED(self), KafObject* args) { // 421
	KafObject* pathobj{};
	if (!kafArg_parseTuple(args, "U", &pathobj)) {
		return nullptr;
	}
#if defined(HAVE_READLINK)
	KafObject* r = nullptr;
	KafIntT nlink = 0;
	wchar_t* path = kafUStr_asWideCharString(pathobj, nullptr);
	if (!path) {
		goto done;
	}
	wchar_t* path2 = kafMem_wcsDup(path);
	kafMem_dataFree((void*)path);
	path = path2;
	while (path) {
		wchar_t resolved[MAXPATHLEN + 1];
		int linklen = _kaf_wReadLink(path, resolved, KAF_ARRAY_LENGTH(resolved));
		if (linklen == -1) {
			r = kafUStr_fromWideChar(path, -1);
			break;
		}
		if (_kaf_isAbs(resolved)) {
			kafMem_dataFree((void*)path);
			path = kafMem_wcsDup(resolved);
		}
		else {
			wchar_t* s = wcsrchr(path, SEP);
			if (s) {
				*s = L'\0';
			}
			path2 = _kaf_joinRelFile(path, resolved);
			if (path2) {
				path2 = _kaf_normPath(path2, -1);
			}
			kafMem_dataFree((void*)path);
			path = path2;
		}
		nlink++;
		/* 40 is the Linux kernel 4.2 limit */
		if (nlink >= 40) {
			kafErr_setString(_kafExcOSError_, "تم الوصول إلى الحد الأقصى من الروابط الرمزية");
			break;
		}
	}
	if (!path) {
		//kafErr_noMemory();
	}
done:
	kafMem_dataFree((void*)path);
	return r;

#elif defined(HAVE_REALPATH)
	KafObject* r = nullptr;
	struct stat st {};
	const char* narrow = nullptr;
	wchar_t* path = PyUnicode_AsWideCharString(pathobj, nullptr);
	if (!path) {
		goto done;
	}
	narrow = kaf_encodeLocale(path, nullptr);
	if (!narrow) {
		//kafErr_noMemory();
		goto done;
	}
	if (lstat(narrow, &st)) {
		//kafErr_setFromErrno(_kafExcOSError_);
		goto done;
	}
	if (!S_ISLNK(st.st_mode)) {
		r = KAF_NEWREF(pathobj);
		goto done;
	}
	wchar_t resolved[MAXPATHLEN + 1];
	if (_kaf_wRealPath(path, resolved, MAXPATHLEN) == nullptr) {
		//kafErr_setFromErrno(_kafExcOSError_);
	}
	else {
		r = kafUStr_fromWideChar(resolved, -1);
	}
done:
	kafMem_dataFree((void*)path);
	kafMem_dataFree((void*)narrow);
	return r;
#elif defined(_WINDOWS)
	HANDLE hFile;
	wchar_t resolved[MAXPATHLEN + 1];
	int len = 0, err;
	KafSizeT pathlen{};
	KafObject* result{};

	wchar_t* path = kafUStr_asWideCharString(pathobj, &pathlen);
	if (!path) {
		return nullptr;
	}
	if (wcslen(path) != pathlen) {
		kafErr_setString(_kafExcValueError_, "path contains embedded nulls");
		return nullptr;
	}

	KAF_BEGIN_ALLOW_THREADS
		hFile = CreateFileW(path, 0, 0, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
	if (hFile != INVALID_HANDLE_VALUE) {
		len = GetFinalPathNameByHandleW(hFile, resolved, MAXPATHLEN, VOLUME_NAME_DOS);
		err = len ? 0 : GetLastError();
		CloseHandle(hFile);
	}
	else {
		err = GetLastError();
	}
	KAF_END_ALLOW_THREADS

		if (err) {
			//kafErr_setFromWindowsErr(err);
			result = nullptr;
		}
		else if (len <= MAXPATHLEN) {
			const wchar_t* p = resolved;
			if (0 == wcsncmp(p, L"\\\\?\\", 4)) {
				if (GetFileAttributesW(&p[4]) != INVALID_FILE_ATTRIBUTES) {
					p += 4;
					len -= 4;
				}
			}
			if (CompareStringOrdinal(path, (int)pathlen, p, len, TRUE) == CSTR_EQUAL) {
				result = KAF_NEWREF(pathobj);
			}
			else {
				result = kafUStr_fromWideChar(p, len);
			}
		}
		else {
			result = KAF_NEWREF(pathobj);
		}
	kafMem_dataFree(path);
	return result;
#endif

	return KAF_NEWREF(pathobj);
}

static KafMethodDef _getPathMethods_[] = { // 563
	{"مسار_مطلق", getPath_absPath, METHOD_VARARGS/*, nullptr*/},
	{"اسم_الاساس", getPath_baseName, METHOD_VARARGS/*, nullptr*/},
	{"اسم_المجلد", getPath_dirName, METHOD_VARARGS/*, nullptr*/},
	{"يملك_لاحقة", getPath_hasSuffix, METHOD_VARARGS/*, nullptr*/},
	{"هل_مطلق", getPath_isAbs, METHOD_VARARGS/*, nullptr*/},
	{"هل_مجلد", getPath_isDir, METHOD_VARARGS/*, nullptr*/},
	{"هل_ملف", getPath_isFile, METHOD_VARARGS/*, nullptr*/},
	{"هل_ملف_تنفيذي", getPath_isXFile, METHOD_VARARGS/*, nullptr*/},
	{"ضم_المسار", getPath_joinPath, METHOD_VARARGS/*, nullptr*/},
	{"قراءة_الاسطر", getPath_readLines, METHOD_VARARGS/*, nullptr*/},
	{"مسار_حقيقي", getPath_realPath, METHOD_VARARGS/*, nullptr*/},
	{nullptr, nullptr, 0/*, nullptr*/}
};

static KafObject* getPath_warn(KafObject* KAF_UNUSED(self), KafObject* _args) { // 583
	KafObject* msgobj{};
	if (!kafArg_parseTuple(_args, "U", &msgobj)) {
		return nullptr;
	}
	fprintf(stderr, "%s\n", kafUStr_asUTF8(msgobj));
	return KAF_NONE;
}


static KafObject* getPath_nowarn(KafObject* KAF_UNUSED(self), KafObject* _args) {
	return KAF_NONE;
}


static KafMethodDef _getPathWarnMethod_ = { "تحذير", getPath_warn, METHOD_VARARGS/*, nullptr*/ };
static KafMethodDef _getPathNowarnMethod_ = { "تحذير", getPath_nowarn, METHOD_VARARGS/*, nullptr*/ };

static KafIntT funcs_toDict(KafObject* dict, KafIntT warnings) { // 605
	for (KafMethodDef* m = _getPathMethods_; m->name; ++m) {
		KafObject* f = KAFCPPFUNCTION_NEWEX(m, nullptr, nullptr);
		if (!f) {
			return 0;
		}
		if (kafDict_setItemString(dict, m->name, f) < 0) {
			KAF_DECREF(f);
			return 0;
		}
		KAF_DECREF(f);
	}
	KafMethodDef* m2 = warnings ? &_getPathWarnMethod_ : &_getPathNowarnMethod_;
	KafObject* f = KAFCPPFUNCTION_NEWEX(m2, nullptr, nullptr);
	if (!f) {
		return 0;
	}
	if (kafDict_setItemString(dict, m2->name, f) < 0) {
		KAF_DECREF(f);
		return 0;
	}
	KAF_DECREF(f);
	return 1;
}


static KafIntT wchar_toDict(KafObject* _dict, const char* _key, const wchar_t* _s) { // 634
	KafObject* u{};
	KafIntT r{};
	if (_s and _s[0]) {
		u = kafUStr_fromWideChar(_s, -1);
		if (!u) {
			return 0;
		}
	}
	else {
		u = KAF_NEWREF(KAF_NONE);
	}
	r = kafDict_setItemString(_dict, _key, u) == 0;
	KAF_DECREF(u);
	return r;
}

static KafIntT decode_toDict(KafObject* _dict, const char* _key, const char* _s) { // 654
	KafObject* u = nullptr;
	KafIntT r{};
	if (_s and _s[0]) {
		KafUSizeT len{};
		const wchar_t* w = kaf_decodeLocale(_s, &len);
		if (w) {
			u = kafUStr_fromWideChar(w, len);
			kafMem_dataFree((void*)w);
		}
		if (!u) {
			return 0;
		}
	}
	else {
		u = KAF_NEWREF(KAF_NONE);
	}
	r = kafDict_setItemString(_dict, _key, u) == 0;
	KAF_DECREF(u);
	return r;
}



static KafIntT env_toDict(KafObject* dict,
	const char* key, KafIntT andClear) { // 678
	KafObject* u = nullptr;
	KafIntT r = 0;
#ifdef _WINDOWS
	wchar_t wkey[64];
	// Quick convert to wchar_t, since we know key is ASCII
	wchar_t* wp = wkey;
	for (const char* p = &key[4]; *p; ++p) {
		*wp++ = *p;
	}
	*wp = L'\0';
	const wchar_t* v = _wgetenv(wkey);
	if (v) {
		u = kafUStr_fromWideChar(v, -1);
		if (!u) {
			kafErr_clear();
		}
	}
#else
	const char* v = getenv(&key[4]);
	if (v) {
		KafUSizeT len{};
		const wchar_t* w = kaf_decodeLocale(v, &len);
		if (w) {
			u = kafUStr_fromWideChar(w, len);
			if (!u) {
				kafErr_clear();
			}
			kafMem_dataFree((void*)w);
		}
	}
#endif
	if (u) {
		r = kafDict_setItemString(dict, key, u) == 0;
		KAF_DECREF(u);
	}
	else {
		r = kafDict_setItemString(dict, key, KAF_NONE) == 0;
	}
	if (r and andClear) {
	#ifdef _WINDOWS
		_wputenv_s(wkey, L"");
	#else
		unsetenv(&key[4]);
	#endif
	}
	return r;
}


static KafIntT int_toDict(KafObject* _dict, const char* _key, KafIntT _v) { // 733
	KafObject* o{};
	KafIntT r{};
	o = kafLong_fromLong(_v);
	if (!o) {
		return 0;
	}
	r = kafDict_setItemString(_dict, _key, o) == 0;
	KAF_DECREF(o);
	return r;
}

#ifdef _WINDOWS
static KafIntT winModule_toDict(KafObject* _dict, const char* _key, HMODULE _mod) { // 748
	wchar_t* buffer = nullptr;
	for (DWORD cch = 256; buffer == nullptr and cch < (1024 * 1024); cch *= 2) {
		buffer = (wchar_t*)kafMem_dataAlloc(cch * sizeof(wchar_t));
		if (buffer) {
			if (GetModuleFileNameW(_mod, buffer, cch) == cch) {
				kafMem_dataFree(buffer);
				buffer = nullptr;
			}
		}
	}
	KafIntT r = wchar_toDict(_dict, _key, buffer);
	kafMem_dataFree(buffer);
	return r;
}
#endif

static KafIntT progname_toDict(KafObject* _dict, const char* _key) { // 770
#ifdef _WINDOWS
	return winModule_toDict(_dict, _key, nullptr);
#elif defined(__APPLE__)
	char* path;
	uint32_t pathLen = 256;
	while (pathLen) {
		path = (char*)kafMem_dataAlloc((pathLen + 1) * sizeof(char));
		if (!path) {
			return 0;
		}
		if (_NSGetExecutablePath(path, &pathLen) != 0) {
			kafMem_dataFree(path);
			continue;
		}
		// Only keep if the path is absolute
		if (path[0] == SEP) {
			KafIntT r = decode_toDict(_dict, _key, path);
			kafMem_dataFree(path);
			return r;
		}
		// Fall back and store None
		kafMem_dataFree(path);
		break;
	}
#endif
	return kafDict_setItemString(_dict, _key, KAF_NONE) == 0;
}

static KafIntT library_toDict(KafObject* _dict, const char* _key) { // 803
#ifdef _WINDOWS
#ifdef KAF_ENABLE_SHARED
	extern HMODULE _kafWinDLLhModule_;
	if (_kafWinDLLhModule_) {
		return winModule_toDict(_dict, _key, _kafWinDLLhModule_);
	}
#endif
#elif defined(WITH_NEXT_FRAMEWORK)
	static char modPath[MAXPATHLEN + 1];
	static int modPathInitialized = -1;
	if (modPathInitialized < 0) {
		modPathInitialized = 0;

		Dl_info kafInfo;
		if (dladdr(&kaf_initialize, &kafInfo)) {
			if (kafInfo.dli_fname) {
				strncpy(modPath, kafInfo.dli_fname, MAXPATHLEN);
				modPathInitialized = 1;
			}
		}
	}
	if (modPathInitialized > 0) {
		return decode_toDict(_dict, _key, modPath);
	}
#endif
	return kafDict_setItemString(_dict, _key, KAF_NONE) == 0;
}

KafObject* _kafGet_getPathCodeObject(void) { // 841
	return kafMarshal_readObjectFromString(
		(const char*)_KAF_M__GetPath, sizeof(_KAF_M__GetPath));
}

KafStatus _kafConfig_initPathConfig(KafConfig* _config, KafIntT _computePathConfig) { // 863
	KafStatus status = _kafPathConfig_readGlobal(_config);

	if (KAFSTATUS_EXCEPTION(status) or !_computePathConfig) {
		return status;
	}

	if (!_kafThread_get()) {
		return kafStatus_error("لا يمكن إيجاد المسارات");
	}

	KafObject* configDict = _kafConfig_asDict(_config);
	if (!configDict) {
		kafErr_clear();
		return kafStatus_noMemory();
	}

	KafObject* dict = kafDict_new();
	if (!dict) {
		kafErr_clear();
		KAF_DECREF(configDict);
		return kafStatus_noMemory();
	}

	if (kafDict_setItemString(dict, "التكوين", configDict) < 0) {
		kafErr_clear();
		KAF_DECREF(configDict);
		KAF_DECREF(dict);
		return kafStatus_noMemory();
	}
	/* reference now held by dict */
	KAF_DECREF(configDict);

	KafObject* co = _kafGet_getPathCodeObject();
	if (!co or !KAFCODE_CHECK(co)) {
		kafErr_clear();
		KAF_XDECREF(co);
		KAF_DECREF(dict);
		return kafStatus_error("error reading frozen getpath.lkaf");
	}

#ifdef _WINDOWS
	//KafObject* winreg = kafImport_importModule("winreg");
	//if (!winreg or kafDict_setItemString(dict, "winreg", winreg) < 0) {
	//	kafErr_clear();
	//	KAF_XDECREF(winreg);
	//	if (kafDict_setItemString(dict, "winreg", KAF_NONE) < 0) {
	//		kafErr_clear();
	//		KAF_DECREF(co);
	//		KAF_DECREF(dict);
	//		return kafStatus_error("error importing winreg module");
	//	}
	//}
	//else {
	//	KAF_DECREF(winreg);
	//}
#endif

	if (
	#ifdef _WINDOWS
		!decode_toDict(dict, "النظام", "ويندوز") or
	#elif defined(__APPLE__)
		!decode_toDict(dict, "النظام", "ماك") or
	#else
		!decode_toDict(dict, "النظام", "يونكس") or
	#endif
	#ifdef WITH_NEXT_FRAMEWORK
		!int_toDict(dict, "مع_إطار_عمل_تالي", 1) or
	#else
		!int_toDict(dict, "مع_إطار_عمل_تالي", 0) or
	#endif
		!decode_toDict(dict, "_السابقة", PREFIX) or
		!decode_toDict(dict, "_سابقة_التنفيذي", EXEC_PREFIX) or
		!decode_toDict(dict, "_مسار_كاف", KAFPATH) or
		!decode_toDict(dict, "_مسار_افتراضي", VPATH) or
		!decode_toDict(dict, "_مجلد_مكتبة_المنصة", PLATLIBDIR) or
		!decode_toDict(dict, "KAFDEBUGEXT", KAFDEBUGEXT) or
		!int_toDict(dict, "VERSION_MAJOR", KAF_MAJOR_VERSION) or
		!int_toDict(dict, "VERSION_MINOR", KAF_MINOR_VERSION) or
		!decode_toDict(dict, "KAFWINVER", KAFWINVER) or
		!wchar_toDict(dict, "_لاحقة_التنفيذي", EXE_SUFFIX) or
		!env_toDict(dict, "_مسارات_البيئة", 0) or
		!env_toDict(dict, "_بيئة_كاف_الرئيسية", 0) or
		!env_toDict(dict, "_بيئة_كاف_تنفيذي", 0) or
		!env_toDict(dict, "_بيئة_اطلاق_بيئة_افتراضية", 1) or
		!progname_toDict(dict, "تنفيذي_حقيقي") or
		!library_toDict(dict, "مكتبة") or
		!wchar_toDict(dict, "مجلد_التنفيذي", nullptr) or
		!wchar_toDict(dict, "كاف_اضبط_المسار", _kafPathConfig_getGlobalModuleSearchPath()) or
		!funcs_toDict(dict, _config->pathConfigWarnings) or

		!decode_toDict(dict, "ABI_THREAD", "t") or

	#ifndef _WINDOWS
		kafDict_setItemString(dict, "winreg", KAF_NONE) < 0 or
	#endif
		kafDict_setItemString(dict, "__builtins__", kafEval_getBuiltins()) < 0
		) {
		KAF_DECREF(co);
		KAF_DECREF(dict);
		//kafErr_formatUnraisable("Exception ignored in preparing getpath");
		return kafStatus_error("error evaluating initial values");
	}

	KafObject* r = kafEval_evalCode(co, dict, dict);
	KAF_DECREF(co);

	if (!r) {
		KAF_DECREF(dict);
		//kafErr_formatUnraisable("Exception ignored in running getpath");
		return kafStatus_error("error evaluating path");
	}
	KAF_DECREF(r);

	if (_kafConfig_fromDict(_config, configDict) < 0) {
		//kafErr_formatUnraisable("Exception ignored in reading getpath results");
		KAF_DECREF(dict);
		return kafStatus_error("error getting getpath results");
	}


	KAF_DECREF(dict);

	return KAFSTATUS_OK();
}

