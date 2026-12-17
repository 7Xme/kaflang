#pragma once



/* Declarations for symbol visibility.

KAFAPI_FUNC(type): Declares a public Kaf API function and return type
KAFAPI_DATA(type): Declares public Kaf data and its type
KAFMODINIT_FUNC:   A Kaf module init function.  If these functions are
inside Kaf core, they are private to the core.
If in an extension module, it may be declared with
external linkage depending on the platform.

As a number of platforms support/require "__declspec(dllimport/dllexport)",
we support a HAVE_DECLSPEC_DLL macro to save duplication.
*/

/*
All windows ports, except cygwin, are handled in KafConfig.h.

Cygwin is the only other autoconf platform requiring special
linkage handling and it uses __declspec().
*/
#if defined(__CYGWIN__)
#       define HAVE_DECLSPEC_DLL
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(KAF_ENABLE_SHARED)
#define KAF_IMPORTED_SYMBOL __declspec(dllimport)
#define KAF_EXPORTED_SYMBOL __declspec(dllexport)
#define KAF_LOCAL_SYMBOL
#else
#define KAF_IMPORTED_SYMBOL
#define KAF_EXPORTED_SYMBOL
#define KAF_LOCAL_SYMBOL
#endif
#else
/*
* If we only ever used gcc >= 5, we could use __has_attribute(visibility)
* as a cross-platform way to determine if visibility is supported. However,
* we may still need to support gcc >= 4, as some Ubuntu LTS and Centos versions
* have 4 < gcc < 5.
*/
#if (defined(__GNUC__) && (__GNUC__ >= 4)) ||\
        (defined(__clang__) && KAF_HAS_ATTRIBUTE(visibility))
#define KAF_IMPORTED_SYMBOL __attribute__ ((visibility ("default")))
#define KAF_EXPORTED_SYMBOL __attribute__ ((visibility ("default")))
#define KAF_LOCAL_SYMBOL  __attribute__ ((visibility ("hidden")))
#else
#define KAF_IMPORTED_SYMBOL
#define KAF_EXPORTED_SYMBOL
#define KAF_LOCAL_SYMBOL
#endif
#endif

/* only get special linkage if built as shared or platform is Cygwin */
#if defined(KAF_ENABLE_SHARED) || defined(__CYGWIN__)
#       if defined(HAVE_DECLSPEC_DLL)
#               if defined(KAF_BUILD_CORE) && !defined(KAF_BUILD_CORE_MODULE)
#                       define KAFAPI_FUNC(RTYPE) KAF_EXPORTED_SYMBOL RTYPE
#                       define KAFAPI_DATA(RTYPE) extern KAF_EXPORTED_SYMBOL RTYPE
/* module init functions inside the core need no external linkage */
/* except for Cygwin to handle embedding */
#                       if defined(__CYGWIN__)
#                               define KAFMODINIT_FUNC KAF_EXPORTED_SYMBOL KafObject*
#                       else /* __CYGWIN__ */
#                               define KAFMODINIT_FUNC KafObject*
#                       endif /* __CYGWIN__ */
#               else /* KAF_BUILD_CORE */
/* Building an extension module, or an embedded situation */
/* public Kaf functions and data are imported */
/* Under Cygwin, auto-import functions to prevent compilation */
/* failures similar to those described at the bottom of 4.1: */
#                       if !defined(__CYGWIN__)
#                               define KAFAPI_FUNC(RTYPE) KAF_IMPORTED_SYMBOL RTYPE
#                       endif /* !__CYGWIN__ */
#                       define KAFAPI_DATA(RTYPE) extern KAF_IMPORTED_SYMBOL RTYPE
/* module init functions outside the core must be exported */
#                       if defined(__cplusplus)
#                               define KAFMODINIT_FUNC extern "C" KAF_EXPORTED_SYMBOL KafObject*
#                       else /* __cplusplus */
#                               define KAFMODINIT_FUNC KAF_EXPORTED_SYMBOL KafObject*
#                       endif /* __cplusplus */
#               endif /* KAF_BUILD_CORE */
#       endif /* HAVE_DECLSPEC_DLL */
#endif /* KAF_ENABLE_SHARED */

/* If no external linkage macros defined by now, create defaults */
#ifndef KAFAPI_FUNC
#       define KAFAPI_FUNC(RTYPE) KAF_EXPORTED_SYMBOL RTYPE
#endif
#ifndef KAFAPI_DATA
#       define KAFAPI_DATA(RTYPE) extern KAF_EXPORTED_SYMBOL RTYPE
#endif
#ifndef KAFMODINIT_FUNC
#       if defined(__cplusplus)
#               define KAFMODINIT_FUNC extern "C" KAF_EXPORTED_SYMBOL KafObject*
#       else /* __cplusplus */
#               define KAFMODINIT_FUNC KAF_EXPORTED_SYMBOL KafObject*
#       endif /* __cplusplus */
#endif
