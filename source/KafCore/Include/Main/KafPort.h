#pragma once

#ifndef UCHAR_MAX
#  error "<limits.h> header must define UCHAR_MAX"
#endif
#if UCHAR_MAX != 255
#  error "Kaf's source code assumes Cpp's unsigned char is an 8-bit type"
#endif


#ifdef __has_builtin
#  define KAF_HAS_BUILTIN(x) __has_builtin(x)
#else
#  define KAF_HAS_BUILTIN(x) 0
#endif

#ifdef __has_attribute
#  define KAF_HAS_ATTRIBUTE(x) __has_attribute(x)
#else
#  define KAF_HAS_ATTRIBUTE(x) 0
#endif

/*
	من الأفضل إستخدام KAF_STATIC_CAST
	بدلا من KAF_CAST
	لانها خاصة ب cpp
	ولأنها اكثر أمان
*/
#define KAF_STATIC_CAST(_type, _expr) static_cast<_type>(_expr)
#define KAF_CAST(_type, _expr) ((_type)(_expr))






#ifndef KAFLONG_BITS_IN_DIGIT
#define KAFLONG_BITS_IN_DIGIT 30
#endif





#define KAF_SIZET_MIN (-KAF_SIZET_MAX-1) // 155

typedef KafSizeT KafHashT;
#define SIZEOF_KAF_UHASH_T SIZEOF_SIZE_T
typedef KafUSizeT KafUHashT;






#if defined(_MSC_VER)
/* ignore warnings if the compiler decides not to inline a function */
#  pragma warning(disable: 4710)
   /* fastest possible local call under MSVC */
#  define KAF_LOCAL(_type) static _type __fastcall
#  define KAF_LOCAL_INLINE(_type) static __inline _type __fastcall
#else
#  define KAF_LOCAL(_type) static _type
#  define KAF_LOCAL_INLINE(_type) static inline _type
#endif



#ifdef SIGNED_RIGHT_SHIFT_ZERO_FILLS
#define KAF_ARITHMETIC_RIGHT_SHIFT(TYPE, I, J) \
    ((I) < 0 ? -1-((-1-(I)) >> (J)) : (I) >> (J))
#else
#define KAF_ARITHMETIC_RIGHT_SHIFT(TYPE, I, J) ((I) >> (J))
#endif


#define KAF_SAFE_DOWNCAST(_val, _wide, _narrow) KAF_STATIC_CAST(_narrow, (_val)) // 256

// 287
#if defined(__clang__)
#define KAF_COMP_DIAG_PUSH _Pragma("clang diagnostic push")
#define KAF_COMP_DIAG_IGNORE_DEPR_DECLS \
    _Pragma("clang diagnostic ignored \"-Wdeprecated-declarations\"")
#define KAF_COMP_DIAG_POP _Pragma("clang diagnostic pop")
#elif defined(__GNUC__) \
    && ((__GNUC__ >= 5) || (__GNUC__ == 4) && (__GNUC_MINOR__ >= 6))
#define KAF_COMP_DIAG_PUSH _Pragma("GCC diagnostic push")
#define KAF_COMP_DIAG_IGNORE_DEPR_DECLS \
    _Pragma("GCC diagnostic ignored \"-Wdeprecated-declarations\"")
#define KAF_COMP_DIAG_POP _Pragma("GCC diagnostic pop")
#elif defined(_MSC_VER)
#define KAF_COMP_DIAG_PUSH __pragma(warning(push))
#define KAF_COMP_DIAG_IGNORE_DEPR_DECLS __pragma(warning(disable: 4996))
#define KAF_COMP_DIAG_POP __pragma(warning(pop))
#else
#define KAF_COMP_DIAG_PUSH
#define KAF_COMP_DIAG_IGNORE_DEPR_DECLS
#define KAF_COMP_DIAG_POP
#endif

// 323 
#if defined(__GNUC__) \
    and ((__GNUC__ >= 5) or (__GNUC__ == 4) and (__GNUC_MINOR__ >= 3))
#define KAF_HOT_FUNCTION __attribute__((hot))
#else
#define KAF_HOT_FUNCTION
#endif


#if defined(__GNUC__) or defined(__clang__) or defined(__INTEL_COMPILER)
#  define KAF_ALWAYS_INLINE __attribute__((always_inline))
#elif defined(_MSC_VER)
#  define KAF_ALWAYS_INLINE __forceinline
#else
#  define KAF_ALWAYS_INLINE
#endif


#include "Exports.h" // 377


#if defined(__GNUC__) or defined(__clang__) or defined(__INTEL_COMPILER)
#  define KAF_NO_INLINE __attribute__ ((noinline))
#elif defined(_MSC_VER)
#  define KAF_NO_INLINE __declspec(noinline)
#else
#  define KAF_NO_INLINE
#endif



/*
* Hide GCC attributes from compilers that don't support them.
*/
#if (!defined(__GNUC__) or __GNUC__ < 2 or \
     (__GNUC__ == 2 and __GNUC_MINOR__ < 7) )
#define KAF_GCC_ATTRIBUTE(x)
#else
#define KAF_GCC_ATTRIBUTE(x) __attribute__(x)
#endif



#ifdef WORDS_BIGENDIAN
#  define KAF_BIG_ENDIAN 1
#  define KAF_LITTLE_ENDIAN 0
#else
#  define KAF_BIG_ENDIAN 0
#  define KAF_LITTLE_ENDIAN 1
#endif


#define KAF_DWORD_MAX 4294967295U



#ifndef WITH_THREAD
#define WITH_THREAD
#endif


#ifdef WITH_THREAD
#    ifdef HAVE_LOCAL_THREAD
#      error "HAVE_LOCAL_THREAD معرف بالفعل"
#    endif
#    define HAVE_LOCAL_THREAD 1
#    ifdef thread_local
#      define KAF_LOCAL_THREAD thread_local
#    elif __STDC_VERSION__ >= 201112L and !defined(__STDC_NO_THREADS__)
#      define KAF_LOCAL_THREAD _Thread_local
#    elif defined(_MSC_VER) 
#      define KAF_LOCAL_THREAD __declspec(thread)
#    elif defined(__GNUC__)  /* includes clang */
#      define KAF_LOCAL_THREAD __thread
#    else
#      undef HAVE_LOCAL_THREAD
#    endif
#endif




#if defined(__ANDROID__) || defined(__VXWORKS__)
#  define KAF_FORCE_UTF8_LOCALE
#endif

#if defined(KAF_FORCE_UTF8_LOCALE) || defined(__APPLE__)
#  define KAF_FORCE_UTF8_FS_ENCODING
#endif





#ifndef KAF_NO_RETURN
#if defined(__clang__) or \
    (defined(__GNUC__) and \
     ((__GNUC__ >= 3) or \
      (__GNUC__ == 2) and (__GNUC_MINOR__ >= 5)))
#  define KAF_NO_RETURN __attribute__((__noreturn__))
#elif defined(_MSC_VER)
#  define KAF_NO_RETURN __declspec(noreturn)
#else
#  define KAF_NO_RETURN
#endif
#endif










// 629
#if KAF_HAS_ATTRIBUTE(fallthrough)
#  define KAF_FALLTHROUGH __attribute__((fallthrough))
#else
#  define KAF_FALLTHROUGH do { } while (0)
#endif
