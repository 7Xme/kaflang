#include "kaf.h"

#include "KafCore_InitConfig.h"
#include "KafCore_FileUtils.h"
#include "KafCore_Memory.h"
#include "KafCore_PathConfig.h"


#include "OSDefs.h"



class KafPathConfig { // 23
public:
	wchar_t* programFullPath{};
	wchar_t* prefix{};
	wchar_t* execPrefix{};
	wchar_t* stdLibDir{};
	wchar_t* moduleSearchPath{};
	wchar_t* calculatedModuleSearchPath{};
	wchar_t* programName{};
	wchar_t* home{};
	KafIntT isKafBuild{};
};

#  define KAFPATHCONFIG_INIT \
      {.moduleSearchPath = nullptr, .isKafBuild = 0}


KafPathConfig _kafPathConfig_ = KAFPATHCONFIG_INIT;

const wchar_t* _kafPathConfig_getGlobalModuleSearchPath(void) { // 47
	return _kafPathConfig_.moduleSearchPath;
}


KafStatus _kafPathConfig_readGlobal(KafConfig* _config) { // 81
	KafStatus status = KAFSTATUS_OK();

#define COPY(ATTR) \
    do { \
        if (_kafPathConfig_.ATTR and !_config->ATTR) { \
            status = kafConfig_setString(_config, &_config->ATTR, _kafPathConfig_.ATTR); \
            if (KAFSTATUS_EXCEPTION(status)) goto done; \
        } \
    } while (0)

#define COPY2(ATTR, SRCATTR) \
    do { \
        if (_kafPathConfig_.SRCATTR and !_config->ATTR) { \
            status = kafConfig_setString(_config, &_config->ATTR, _kafPathConfig_.SRCATTR); \
            if (KAFSTATUS_EXCEPTION(status)) goto done; \
        } \
    } while (0)

#define COPY_INT(ATTR) \
    do { \
        if ((_kafPathConfig_.ATTR >= 0) and (_config->ATTR <= 0)) { \
            _config->ATTR = _kafPathConfig_.ATTR; \
        } \
    } while (0)

	COPY(prefix);
	COPY(execPrefix);
	COPY(stdLibDir);
	COPY(programName);
	COPY(home);
	COPY2(executable, programFullPath);
	COPY_INT(isKafBuild);
	// module_search_path must be initialised - not read
#undef COPY
#undef COPY2
#undef COPY_INT

	done :
	return status;
}



KafStatus _kafPathConfig_updateGlobal(const KafConfig* _config) { // 126

#define COPY(_attr) \
    do { \
        if (_config->_attr) { \
            kafMem_dataFree(_kafPathConfig_._attr); \
            _kafPathConfig_._attr = kafMem_wcsDup(_config->_attr); \
            if (!_kafPathConfig_._attr) goto error; \
        } \
    } while (0)

#define COPY2(_attr, _srcAttr) \
    do { \
        if (_config->_srcAttr) { \
            kafMem_dataFree(_kafPathConfig_._attr); \
            _kafPathConfig_._attr = kafMem_wcsDup(_config->_srcAttr); \
            if (!_kafPathConfig_._attr) goto error; \
        } \
    } while (0)

#define COPY_INT(_attr) \
    do { \
        if (_config->_attr > 0) { \
            _kafPathConfig_._attr = _config->_attr; \
        } \
    } while (0)

	COPY(prefix);
	COPY(execPrefix);
	COPY(stdLibDir);
	COPY(programName);
	COPY(home);
	COPY2(programFullPath, executable);
	COPY_INT(isKafBuild);
#undef COPY
#undef COPY2
#undef COPY_INT

	kafMem_dataFree(_kafPathConfig_.moduleSearchPath);
	_kafPathConfig_.moduleSearchPath = nullptr;
	kafMem_dataFree(_kafPathConfig_.calculatedModuleSearchPath);
	_kafPathConfig_.calculatedModuleSearchPath = nullptr;

	do {
		KafUSizeT cch = 1;
		for (KafSizeT i = 0; i < _config->moduleSearchPaths.length; ++i) {
			cch += 1 + wcslen(_config->moduleSearchPaths.items[i]);
		}

		wchar_t* path = (wchar_t*)kafMem_dataAlloc(sizeof(wchar_t) * cch);
		if (!path) {
			goto error;
		}
		wchar_t* p = path;
		for (KafSizeT i = 0; i < _config->moduleSearchPaths.length; ++i) {
			wcscpy(p, _config->moduleSearchPaths.items[i]);
			p = wcschr(p, L'\0');
			*p++ = DELIM;
			*p = L'\0';
		}

		do {
			*p = L'\0';
		}
		while (p != path && *--p == DELIM);
		_kafPathConfig_.calculatedModuleSearchPath = path;
	}
	while (0);

	return KAFSTATUS_OK();

error:
	return KAFSTATUS_NO_MEMORY();
}









KafIntT _kafPathConfig_computeSysPath0(const KafWStringList* _argv,
	KafObject** _path0P) { // 370
	if (_argv->length == 0) {
		return 0;
	}

	wchar_t* argv0 = _argv->items[0];
	KafIntT haveModuleArg = (wcscmp(argv0, L"-m") == 0); //* todo
	KafIntT haveScriptArg = (!haveModuleArg and (wcscmp(argv0, L"-c") != 0)); //* todo

	wchar_t* path0 = argv0;
	KafSizeT n = 0;

#ifdef HAVE_REALPATH
	wchar_t fullpath[MAXPATHLEN];
#elif defined(_WINDOWS)
	wchar_t fullpath[MAX_PATH];
#endif

	if (haveModuleArg) {
	#if defined(HAVE_REALPATH) or defined(_WINDOWS)
		if (!_kaf_wGetCWD(fullpath, KAF_ARRAY_LENGTH(fullpath))) {
			return 0;
		}
		path0 = fullpath;
	#else
		path0 = (wchar_t*)L".";
	#endif
		n = wcslen(path0);
	}

#ifdef HAVE_READLINK
	wchar_t link[MAXPATHLEN + 1];
	int nr = 0;
	wchar_t path0copy[2 * MAXPATHLEN + 1];

	if (haveScriptArg) {
		nr = kaf_wReadLink(path0, link, KAF_ARRAY_LENGTH(link));
	}
	if (nr > 0) {
		/* It's a symlink */
		link[nr] = '\0';
		if (link[0] == SEP) {
			path0 = link; /* Link to absolute path */
		}
		else if (wcschr(link, SEP) == nullptr) {
			/* Link without path */
		}
		else {
			/* Must join(dirname(path0), link) */
			wchar_t* q = wcsrchr(path0, SEP);
			if (q == nullptr) {
				/* path0 without path */
				path0 = link;
			}
			else {
				/* Must make a copy, path0copy has room for 2 * MAXPATHLEN */
				wcsncpy(path0copy, path0, MAXPATHLEN);
				q = wcsrchr(path0copy, SEP);
				wcsncpy(q + 1, link, MAXPATHLEN);
				q[MAXPATHLEN + 1] = L'\0';
				path0 = path0copy;
			}
		}
	}
#endif /* HAVE_READLINK */

	wchar_t* p = nullptr;

#if SEP == '\\'
	/* Special case for Microsoft filename syntax */
	if (haveScriptArg) {
		wchar_t* q{};
	#if defined(_WINDOWS)
		/* Replace the first element in argv with the full path. */
		wchar_t* ptemp;
		if (GetFullPathNameW(path0,
			KAF_ARRAY_LENGTH(fullpath),
			fullpath,
			&ptemp)) {
			path0 = fullpath;
		}
	#endif
		p = wcsrchr(path0, SEP);
		/* Test for alternate separator */
		q = wcsrchr(p ? p : path0, '/');
		if (q != nullptr)
			p = q;
		if (p != nullptr) {
			n = p + 1 - path0;
			if (n > 1 and p[-1] != ':')
				n--; /* Drop trailing separator */
		}
	}
#else
	/* All other filename syntaxes */
	if (haveScriptArg) {
	#if defined(HAVE_REALPATH)
		if (kaf_wRealPath(path0, fullpath, KAF_ARRAY_LENGTH(fullpath))) {
			path0 = fullpath;
		}
	#endif
		p = wcsrchr(path0, SEP);
	}
	if (p != nullptr) {
		n = p + 1 - path0;
	#if SEP == '/' /* Special case for Unix filename syntax */
		if (n > 1) {
			/* Drop trailing separator */
			n--;
		}
	#endif /* Unix */
	}
#endif /* All others */

	KafObject* path0_obj = kafUStr_fromWideChar(path0, n);
	if (path0_obj == nullptr) {
		return -1;
	}

	*_path0P = path0_obj;
	return 1;
}
