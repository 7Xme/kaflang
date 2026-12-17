#include "kaf.h"

#include "KafCore_Hash.h"






KafHashSecretT _kafHashSecret_ = { {0} }; // 17

// 19
//#if KAF_HASH_ALGORITHM == KAF_HASH_EXTERNAL // need review
extern KafHashFuncDef _kafHashFunc_;
//#else
//static KafHashFuncDef _kafHashFunc_;
//#endif


KafHashT _kaf_hashDouble(KafObject* _inst, double _v) { // 86
	KafIntT e{}, sign{};
	double m{};
	KafUHashT x{}, y{};

	if (!isfinite(_v)) {
		if (isinf(_v))
			return _v > 0 ? KAFHASH_INF : -KAFHASH_INF;
		else
			return kafObject_genericHash(_inst);
	}

	m = frexp(_v, (int*)&e);

	sign = 1;
	if (m < 0) {
		sign = -1;
		m = -m;
	}

	/* process 28 bits at a time;  this should work well both for binary
	   and hexadecimal floating point. */
	x = 0;
	while (m) {
		x = ((x << 28) & KAFHASH_MODULUS) | x >> (KAFHASH_BITS - 28);
		m *= 268435456.0;  /* 2**28 */
		e -= 28;
		y = (KafUHashT)m;  /* pull out integer part */
		m -= y;
		x += y;
		if (x >= KAFHASH_MODULUS)
			x -= KAFHASH_MODULUS;
	}

	/* adjust for the exponent;  first reduce it modulo KAFHASH_BITS */
	e = e >= 0 ? e % KAFHASH_BITS : KAFHASH_BITS - 1 - ((-1 - e) % KAFHASH_BITS);
	x = ((x << e) & KAFHASH_MODULUS) | x >> (KAFHASH_BITS - e);

	x = x * sign;
	if (x == (KafUHashT)-1)
		x = (KafUHashT)-2;
	return (KafHashT)x;
}


KafHashT kaf_hashPointer(const void* _ptr) { // 132
	KafHashT hash = kaf_hashPointerRaw(_ptr);
	if (hash == -1) {
		hash = -2;
	}
	return hash;
}

KafHashT kafObject_genericHash(KafObject* _obj) { // 142
	return kaf_hashPointer(_obj);
}



KafHashT kaf_hashBuffer(const void* _ptr, KafSizeT _len) { // 148
	KafHashT x{};
	/*
	  We make the hash of the empty string be 0, rather than using
	  (prefix ^ suffix), since this slightly obfuscates the hash secret
	*/
	if (_len == 0) {
		return 0;
	}

#ifdef KAF_HASH_STATS
	hashstats[(_len <= KAF_HASH_STATS_MAX) ? _len : 0]++;
#endif

#if KAF_HASH_CUTOFF > 0
	if (_len < KAF_HASH_CUTOFF) {
		/* Optimize hashing of very small strings with inline DJBX33A. */
		KafUHashT hash;
		const unsigned char* p = _ptr;
		hash = 5381;

		switch (_len) {
			/* ((hash << 5) + hash) + *p == hash * 33 + *p */
		case 7: hash = ((hash << 5) + hash) + *p++; KAF_FALLTHROUGH;
		case 6: hash = ((hash << 5) + hash) + *p++; KAF_FALLTHROUGH;
		case 5: hash = ((hash << 5) + hash) + *p++; KAF_FALLTHROUGH;
		case 4: hash = ((hash << 5) + hash) + *p++; KAF_FALLTHROUGH;
		case 3: hash = ((hash << 5) + hash) + *p++; KAF_FALLTHROUGH;
		case 2: hash = ((hash << 5) + hash) + *p++; KAF_FALLTHROUGH;
		case 1: hash = ((hash << 5) + hash) + *p++; break;
		default:
			KAF_UNREACHABLE();
		}
		hash ^= _len;
		hash ^= (KafUHashT)_kafHashSecret_.djbx33a.suffix;
		x = (KafHashT)hash;
	}
	else
#endif
	{
		x = _kafHashFunc_.hash(_ptr, _len);
	}

	if (x == -1) {
		return -2;
	}
	return x;
}





// 328
#if KAF_LITTLE_ENDIAN
#  define _LE64TOH(x) ((uint64_t)(x))
#elif defined(__APPLE__)
#  define _LE64TOH(x) OSSwapLittleToHostInt64(x)
#elif defined(HAVE_LETOH64)
#  define _LE64TOH(x) le64toh(x)
#else
#  define _LE64TOH(x) (((uint64_t)(x) << 56) | \
                      (((uint64_t)(x) << 40) & 0xff000000000000ULL) | \
                      (((uint64_t)(x) << 24) & 0xff0000000000ULL) | \
                      (((uint64_t)(x) << 8)  & 0xff00000000ULL) | \
                      (((uint64_t)(x) >> 8)  & 0xff000000ULL) | \
                      (((uint64_t)(x) >> 24) & 0xff0000ULL) | \
                      (((uint64_t)(x) >> 40) & 0xff00ULL) | \
                      ((uint64_t)(x)  >> 56))
#endif

#ifdef _MSC_VER
#  define ROTATE(x, b)  _rotl64(x, b)
#else
#  define ROTATE(x, b) (uint64_t)( ((x) << (b)) | ( (x) >> (64 - (b))) )
#endif

#define HALF_ROUND(a,b,c,d,s,t)     \
    a += b; c += d;                 \
    b = ROTATE(b, s) ^ a;           \
    d = ROTATE(d, t) ^ c;           \
    a = ROTATE(a, 32);

#define SINGLE_ROUND(v0,v1,v2,v3)   \
    HALF_ROUND(v0,v1,v2,v3,13,16);  \
    HALF_ROUND(v2,v1,v0,v3,17,21);

#define DOUBLE_ROUND(v0,v1,v2,v3)   \
    SINGLE_ROUND(v0,v1,v2,v3);      \
    SINGLE_ROUND(v0,v1,v2,v3);


static uint64_t sipHash_13(uint64_t _k0, uint64_t _k1,
	const void* _src, KafSizeT _srcSZ) { // 367
	uint64_t b = (uint64_t)_srcSZ << 56;
	const uint8_t* in = (const uint8_t*)_src;

	uint64_t v0 = _k0 ^ 0x736f6d6570736575ULL;
	uint64_t v1 = _k1 ^ 0x646f72616e646f6dULL;
	uint64_t v2 = _k0 ^ 0x6c7967656e657261ULL;
	uint64_t v3 = _k1 ^ 0x7465646279746573ULL;

	uint64_t t{};
	uint8_t* pt{};

	while (_srcSZ >= 8) {
		uint64_t mi;
		memcpy(&mi, in, sizeof(mi));
		mi = _LE64TOH(mi);
		in += sizeof(mi);
		_srcSZ -= sizeof(mi);
		v3 ^= mi;
		SINGLE_ROUND(v0, v1, v2, v3);
		v0 ^= mi;
	}

	t = 0;
	pt = (uint8_t*)&t;
	switch (_srcSZ) {
	case 7: pt[6] = in[6]; KAF_FALLTHROUGH;
	case 6: pt[5] = in[5]; KAF_FALLTHROUGH;
	case 5: pt[4] = in[4]; KAF_FALLTHROUGH;
	case 4: memcpy(pt, in, sizeof(uint32_t)); break;
	case 3: pt[2] = in[2]; KAF_FALLTHROUGH;
	case 2: pt[1] = in[1]; KAF_FALLTHROUGH;
	case 1: pt[0] = in[0]; break;
	}
	b |= _LE64TOH(t);

	v3 ^= b;
	SINGLE_ROUND(v0, v1, v2, v3);
	v0 ^= b;
	v2 ^= 0xff;
	SINGLE_ROUND(v0, v1, v2, v3);
	SINGLE_ROUND(v0, v1, v2, v3);
	SINGLE_ROUND(v0, v1, v2, v3);

	/* modified */
	t = (v0 ^ v1) ^ (v2 ^ v3);
	return t;
}


#if KAF_HASH_ALGORITHM == KAF_HASH_SIPHASH13
static KafHashT kaf_sipHash(const void* _src, KafSizeT _srcSZ) { // 477
	return (KafHashT)sipHash_13(
		_LE64TOH(_kafHashSecret_.sipHash.k0), _LE64TOH(_kafHashSecret_.sipHash.k1),
		_src, _srcSZ);
}
KafHashFuncDef _kafHashFunc_ = {.hash = kaf_sipHash,
										 .name = "sipHash_13",
										 .hashBits = 64,
										 .seedBits = 128 };
// need review
//static KafHashFuncDef _kafHashFunc_ = {.hash = kaf_sipHash,
//										 .name = "sipHash_13",
//										 .hashBits = 64,
//										 .seedBits = 128 };
#endif
