#pragma once




enum KafErrorHandler_ { // 26
	Kaf_Error_Unknown = 0,
	Kaf_Error_Strict,
	Kaf_Error_SurrogateEscape,
	Kaf_Error_Replace,
	Kaf_Error_Ignore,
	Kaf_Error_BackSlashReplace,
	Kaf_Error_SurrogatePass,
	Kaf_Error_XMLCharRefReplace,
	Kaf_Error_Other
};


KAFAPI_FUNC(KafErrorHandler_) kaf_getErrorHandler(const char*); // 39


KAFAPI_FUNC(KafIntT) kaf_decodeLocaleEx(const char*, wchar_t**, KafUSizeT*,
	const char**, KafIntT, KafErrorHandler_); // 42


KafIntT _kaf_encodeLocaleEx(const wchar_t*, char**,
	KafUSizeT*, const char**, KafIntT, KafErrorHandler_); // 51

extern char* _kaf_encodeLocaleRaw(const wchar_t*, KafUSizeT*); // 59

// 65
#if defined(_WINDOWS) or defined(__APPLE__)
#   define KAF_READ_MAX  INT_MAX
#   define KAF_WRITE_MAX INT_MAX
#else
#   define KAF_READ_MAX  KAF_SIZET_MAX
#   define KAF_WRITE_MAX KAF_SIZET_MAX
#endif


// هذا الصنف تابع لصنف من النظام في لينكس 
// stat وهو
// لذلك لا يمكن اتباع قواعد تسمية المتغيرات فيه
// 78
#ifdef _WINDOWS
class KafStatStruct {
public:
	uint64_t st_dev{};
	uint64_t st_ino{};
	unsigned short st_mode{};
	KafIntT st_nlink{};
	KafIntT st_uid{};
	KafIntT st_gid{};
	unsigned long st_rdev{};
	__int64 st_size{};
	time_t st_atime{};
	KafIntT st_atime_nsec{};
	time_t st_mtime{};
	KafIntT st_mtime_nsec{};
	time_t st_ctime{};
	KafIntT st_ctime_nsec{};
	time_t st_birthtime{};
	KafIntT st_birthtime_nsec{};
	unsigned long st_file_attributes{};
	unsigned long st_reparse_tag{};
	uint64_t st_ino_high{};
};
#else
#define KafStatStruct stat
#endif


KAFAPI_FUNC(KafIntT) _kaf_fStat(KafIntT, class KafStatStruct*); // 105

KAFAPI_FUNC(KafIntT) _kafFStat_noraise(KafIntT, class KafStatStruct*); // 110

KAFAPI_FUNC(KafIntT) _kaf_open(const char*, KafIntT); // 120
KAFAPI_FUNC(KafIntT) _kafOpen_noraise(const char*, KafIntT); // 125

extern FILE* _kaf_wfOpen(const wchar_t*, const wchar_t*); // 129

extern KafSizeT _kaf_read(KafIntT, void*, KafUSizeT); // 133

KAFAPI_FUNC(KafSizeT) _kaf_write(KafIntT, const void*, KafUSizeT); // 139

KAFAPI_FUNC(KafSizeT) _kaf_writeNoRaise(KafIntT, const void*, KafUSizeT); // 144

#ifdef HAVE_READLINK
extern int kaf_wReadLink(const wchar_t*, wchar_t*, KafUSizeT); // 151
#endif

#ifdef HAVE_REALPATH
extern wchar_t* kaf_wRealPath(const wchar_t*, wchar_t*, KafUSizeT); // 160
#endif

extern wchar_t* _kaf_wGetCWD(wchar_t*, KafUSizeT); // 168

KAFAPI_FUNC(KafIntT) _kaf_dup(KafIntT); // 185

#ifdef _WINDOWS
extern void* _kafGet_osfHandleNoRaise(KafIntT); // 192

KAFAPI_FUNC(void*) _kafGet_osfHandle(KafIntT); // 195

extern KafIntT _kafOpen_osfHandleNoRaise(void*, KafIntT); // 197

#endif  /* _WINDOWS */

#define DECODE_LOCALE_ERR(_name, _len) \
    if(_len == (KafUSizeT)-2) { \
     return KAFSTATUS_ERR("cannot decode " _name); \
     } else return KAFSTATUS_NO_MEMORY()

extern KafIntT kaf_decodeUTF8Ex(const char*, KafSizeT,
	wchar_t**, KafUSizeT*, const char**, KafErrorHandler_); // 210

extern KafIntT _kaf_encodeUTF8Ex(const wchar_t*, char**, KafUSizeT*,
	const char**, KafIntT, KafErrorHandler_); // 218

extern wchar_t* _kafDecodeUTF8_surrogateEscape(const char*, KafSizeT, KafUSizeT*); // 226

extern KafIntT _kaf_wStat(const wchar_t*, struct stat*); // 231

extern KafIntT _kaf_getLocaleConvNumeric(lconv*, KafObject**, KafObject**); // 244

extern wchar_t* _kaf_getLocaleEncoding(void); // 252
extern KafObject* _kaf_getLocaleEncodingObject(void); // 253

extern KafIntT _kaf_isAbs(const wchar_t*); // 267
extern KafIntT _kaf_absPath(const wchar_t*, wchar_t**); // 268
#ifdef _WINDOWS
extern KafIntT _kafOS_getFullPathName(const wchar_t*, wchar_t**); // 270
#endif

extern KafIntT _kaf_addRelfile(wchar_t*, const wchar_t*, KafUSizeT); // 274

KAFAPI_FUNC(wchar_t*) _kaf_normPath(wchar_t*, KafSizeT); // 280

// 302
#if defined _MSC_VER && _MSC_VER >= 1900

#include <stdlib.h>   // _set_thread_local_invalid_parameter_handler()

extern _invalid_parameter_handler _kafSilentInvalidParameterHandler_;
#define KAF_BEGIN_SUPPRESS_IPH \
    { _invalid_parameter_handler _kafOldHandler_ = \
      _set_thread_local_invalid_parameter_handler(_kafSilentInvalidParameterHandler_);
#define KAF_END_SUPPRESS_IPH \
    _set_thread_local_invalid_parameter_handler(_kafOldHandler_); }
#else
#define KAF_BEGIN_SUPPRESS_IPH
#define KAF_END_SUPPRESS_IPH
#endif /* _MSC_VER >= 1900 */



KAFAPI_FUNC(char*) _kafUniversal_newLineFGetsWithSize(char*, KafIntT, FILE*, KafObject*, KafUSizeT*); // 321

extern KafIntT _kafFile_flush(KafObject*); // 323

#ifndef _WINDOWS
extern KafIntT _kaf_getTicksPerSecond(long* ticks_per_second); // 325
#endif

KAFAPI_FUNC(KafIntT) _kaf_isValidFD(KafIntT); // 330
