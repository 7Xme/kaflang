#pragma once


#ifdef HAVE_SYS_STAT_H
#  include <sys/stat.h>           // S_ISREG()
#elif defined(HAVE_STAT_H)
#  include <stat.h>               // S_ISREG()
#endif

// 14
#ifndef S_IFMT
#  define S_IFMT 0170000
#endif
#ifndef S_IFLNK
#  define S_IFLNK 0120000
#endif
#ifndef S_ISREG
#  define S_ISREG(x) (((x) & S_IFMT) == S_IFREG)
#endif
#ifndef S_ISDIR
#  define S_ISDIR(x) (((x) & S_IFMT) == S_IFDIR)
#endif
#ifndef S_ISCHR
#  define S_ISCHR(x) (((x) & S_IFMT) == S_IFCHR)
#endif
#ifndef S_ISLNK
#  define S_ISLNK(x) (((x) & S_IFMT) == S_IFLNK)
#endif



KAFAPI_FUNC(wchar_t*) kaf_decodeLocale(const char*, KafUSizeT*); // 44







/* --------------------------------------------------------------------------------------------- */






KAFAPI_FUNC(FILE*) _kaf_fOpenObj(KafObject*, const char*);
