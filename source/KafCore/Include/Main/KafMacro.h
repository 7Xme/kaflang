#pragma once

#define KAF_ABS(_x)	((_x) < 0 ? -(_x) : (_x))
#define KAF_MAX(_a,_b)	(((_a) > (_b)) ? (_a) : (_b))
#define KAF_MIN(_a,_b) (((_a) < (_b)) ? (_a) : (_b))

#define KAF_XSTRINGIFY(_x) #_x
/* Convert the argument to a string. For example, KAF_STRINGIFY(123) is replaced
   with "123" by the preprocessor. Defines are also replaced by their value.
   For example KAF_STRINGIFY(__KAF__) is replaced by the line number, not
   by "__KAF__". */
#define KAF_STRINGIFY(_x) KAF_XSTRINGIFY(_x)

/* Get the size of a structure member in bytes */
#define KAF_MEMBER_SIZE(_type, _member) sizeof(((_type *)0)->_member)

/* Argument must be a char or an int in [-128, 127] or [0, 255]. */
#define KAF_CHARMASK(_c) ((unsigned char)((_c) & 0xff))

#define KAF_ARRAY_LENGTH(array) (sizeof(array) / sizeof((array)[0]))

#define KAFDOC_VAR(_name) static const char _name[] // 110
#define KAFDOC_STRVAR(_name,_str) KAFDOC_VAR(_name) = KAFDOC_STR(_str) // 111
#ifdef WITH_DOC_STRINGS
#define KAFDOC_STR(_str) _str
#else
#define KAFDOC_STR(_str) ""
#endif


/* Below "a" is a power of 2. */
/* Round down size "n" to be a multiple of "a". */
#define KAF_SIZE_ROUND_DOWN(_n, _a) ((size_t)(_n) & ~(size_t)((_a) - 1))
/* Round up size "n" to be a multiple of "a". */
#define KAF_SIZE_ROUND_UP(_n, _a) (((size_t)(_n) + \
        (size_t)((_a) - 1)) & ~(size_t)((_a) - 1))
/* Round pointer "p" down to the closest "a"-aligned address <= "p". */
#define KAF_ALIGN_DOWN(_p, _a) ((void *)((uintptr_t)(_p) & ~(uintptr_t)((_a) - 1)))
/* Round pointer "p" up to the closest "a"-aligned address >= "p". */
#define KAF_ALIGN_UP(_p, _a) ((void *)(((uintptr_t)(_p) + (uintptr_t)((_a) - 1)) & ~(uintptr_t)((_a) - 1)))
/* Check if pointer "p" is aligned to "a"-bytes boundary. */
#define KAF_IS_ALIGNED(_p, _a) (!((uintptr_t)(_p) & (uintptr_t)((_a) - 1)))


/* Use this for unused arguments in a function definition to silence compiler
 * warnings. Example:
 *
 * int func(int a, int KAF_UNUSED(b)) { return a; }
 */
#if defined(__GNUC__) || defined(__clang__)
#  define KAF_UNUSED(_name) _unused_ ## _name __attribute__((unused))
#elif defined(_MSC_VER)
// Disable warning C4100: unreferenced formal parameter,
// declare the parameter,
// restore old compiler warnings.
#  define KAF_UNUSED(_name) \
        __pragma(warning(push)) \
        __pragma(warning(suppress: 4100)) \
        _unused_ ## _name \
        __pragma(warning(pop))
#else
#  define KAF_UNUSED(_name) _unused_ ## _name
#endif


#if defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 5))
#  define KAF_UNREACHABLE() __builtin_unreachable()
#elif defined(__clang__) || defined(__INTEL_COMPILER)
#  define KAF_UNREACHABLE() __builtin_unreachable()
#elif defined(_MSC_VER)
#  define KAF_UNREACHABLE() __assume(0)
#endif


#define KAF_CONTAINER_OF(_ptr, _type, _member) \
    (_type*)((char*)_ptr - offsetof(_type, _member))

#define KAF_RVALUE(_expr) ((void)0, (_expr))

 // Return non-zero if the type is signed, return zero if it's unsigned.
 // Use "<= 0" rather than "< 0" to prevent the compiler warning:
 // "comparison of unsigned expression in '< 0' is always false".
#define KAF_IS_TYPE_SIGNED(_type) ((_type)(-1) <= 0)
