#pragma once




#define KAF_HASH_EXTERNAL 0
#define KAF_HASH_SIPHASH24 1
#define KAF_HASH_FNV 2
#define KAF_HASH_SIPHASH13 3


#ifndef KAF_HASH_ALGORITHM
#  ifndef HAVE_ALIGNED_REQUIRED
#    define KAF_HASH_ALGORITHM KAF_HASH_SIPHASH13
#  else
#    define KAF_HASH_ALGORITHM KAF_HASH_FNV
#  endif /* uint64_t && uint32_t && aligned */
#endif









/* ---------------------------------------------------------------------------------------- */




#if SIZEOF_VOID_P >= 8
#define KAFHASH_BITS 61
#else
#define KAFHASH_BITS 31
#endif


#define KAFHASH_MODULUS (((KafUSizeT)1 << KAFHASH_BITS) - 1)
#define KAFHASH_INF 314159


KAFAPI_FUNC(KafHashT) _kaf_hashDouble(KafObject*, double); // 30


/* hash function definition */
class KafHashFuncDef { // 37
public:
	KafHashT(* const hash)(const void*, KafSizeT) {};
	const char* name{};
	const KafIntT hashBits{};
	const KafIntT seedBits{};
};


KAFAPI_FUNC(KafHashT) kaf_hashPointer(const void*); // 46
KAFAPI_FUNC(KafHashT) kafObject_genericHash(KafObject*); // 47
