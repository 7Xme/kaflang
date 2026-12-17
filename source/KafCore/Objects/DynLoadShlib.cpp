#include "kaf.h"
#include "KafCore_Interpreter.h"
#include "KafCore_State.h"
#include "KafCore_ImportDL.h"

#include <sys/types.h>
#include <sys/stat.h>

#if defined(__NetBSD__)
#include <sys/param.h>
#if (NetBSD < 199712)
#include <nlist.h>
#include <link.h>
#define dlerror() "error in dynamic linking"
#endif
#endif /* NetBSD */

#ifdef HAVE_DLFCN_H
#include <dlfcn.h>
#endif

#if (defined(__OpenBSD__) || defined(__NetBSD__)) && !defined(__ELF__)
#define LEAD_UNDERSCORE "_"
#else
#define LEAD_UNDERSCORE ""
#endif


const char *_kafImportDynLoadFiletab_[] = {
#ifdef __CYGWIN__
	".dll",
#else  /* !__CYGWIN__ */
	"." SOABI ".so",
#ifdef ALT_SOABI
	"." ALT_SOABI ".so",
#endif
	".abi" KAF_ABI_STRING ".so",
	".so",
#endif  /* __CYGWIN__ */
	nullptr,
};


DLFuncPtr _kafImport_findSharedFuncptr(const char *prefix,
	const char *shortname, const char *pathname, FILE *fp) {
	DLFuncPtr p{};
	void *handle{};
	char funcname[258]{};
	char pathbuf[260]{};
	KafIntT dlopenflags=0;

	if (strchr(pathname, '/') == nullptr) {
		kafOS_snprintf(pathbuf, sizeof(pathbuf), "./%-.255s", pathname);
		pathname = pathbuf;
	}

	kafOS_snprintf(funcname, sizeof(funcname),
		LEAD_UNDERSCORE "%.20s_%.200s", prefix, shortname);

	if (fp != nullptr) {
		class KafStatStruct status{};
		if (_kaf_fStat(fileno(fp), &status) == -1)
			return nullptr;
	}

	dlopenflags = _kafImport_getDLOpenFlags(_kafInterpreter_get());

	handle = dlopen(pathname, dlopenflags);

	if (handle == nullptr) {
		KafObject* modName{};
		KafObject* path{};
		KafObject* error_ob{};
		const char *error = dlerror();
		if (error == nullptr)
			error = "unknown dlopen() error";
		error_ob = kafUStr_decodeLocale(error, "surrogateescape");
		if (error_ob == nullptr)
			return nullptr;
		modName = kafUStr_fromString(shortname);
		if (modName == nullptr) {
			KAF_DECREF(error_ob);
			return nullptr;
		}
		path = kafUStr_decodeFSDefault(pathname);
		if (path == nullptr) {
			KAF_DECREF(error_ob);
			KAF_DECREF(modName);
			return nullptr;
		}
		kafErr_setImportError(error_ob, modName, path);
		KAF_DECREF(error_ob);
		KAF_DECREF(modName);
		KAF_DECREF(path);
		return nullptr;
	}
	p = (DLFuncPtr)dlsym(handle, funcname);
	return p;
}
