#include "kaf.h"
#include "KafCore_Long.h"
#include "KafCore_ModSupport.h"
#include "KafCore_ModuleObject.h"
#include "KafCore_LifeCycle.h"

#ifdef HAVE_UNISTD_H
#  include <unistd.h>             // getpid()
#endif
#ifdef HAVE_PROCESS_H
#  include <process.h>            // getpid()
#endif
#ifdef _WINDOWS
#  include <windows.h>            // GetCurrentProcessId()
#endif


/* Period parameters -- These are all magic.  Don't change. */
#define N 624
#define M 397
#define MATRIX_A 0x9908b0dfU    /* constant vector a */
#define UPPER_MASK 0x80000000U  /* most significant w-r bits */
#define LOWER_MASK 0x7fffffffU  /* least significant r bits */

class RandomState { // 96
public:
	KafObject *RandomType{};
	KafObject *Long__abs__{};
};

static inline RandomState* get_randomState(KafObject *_module) { // 101
	void *state = _kafModule_getState(_module);
	return (RandomState*)state;
}

extern KafModuleDef __randomModule_; // 109

#define _RANDOMSTATE_TYPE(_type) \
    (get_randomState(kafType_getModuleByDef(_type, &__randomModule_))) // 111

class RandomObject { // 114
public:
	KAFOBJECT_HEAD{};
	KafIntT index{};
	uint32_t state[N]{};
};

#include "clinic/_RandomModule.cpp.h"

/* generates a random number on [0,0xffffffff]-interval */
static uint32_t genrand_uint32(RandomObject *_self) { // 132
	uint32_t y{};
	static const uint32_t mag01[2] = {0x0U, MATRIX_A};
	/* mag01[x] = x * MATRIX_A  for x=0,1 */
	uint32_t *mt{};

	mt = _self->state;
	if (_self->index >= N) { /* generate N words at one time */
		int kk;

		for (kk=0;kk<N-M;kk++) {
			y = (mt[kk]&UPPER_MASK)|(mt[kk+1]&LOWER_MASK);
			mt[kk] = mt[kk+M] ^ (y >> 1) ^ mag01[y & 0x1U];
		}
		for (;kk<N-1;kk++) {
			y = (mt[kk]&UPPER_MASK)|(mt[kk+1]&LOWER_MASK);
			mt[kk] = mt[kk+(M-N)] ^ (y >> 1) ^ mag01[y & 0x1U];
		}
		y = (mt[N-1]&UPPER_MASK)|(mt[0]&LOWER_MASK);
		mt[N-1] = mt[M-1] ^ (y >> 1) ^ mag01[y & 0x1U];

		_self->index = 0;
	}

	y = mt[_self->index++];
	y ^= (y >> 11);
	y ^= (y << 7) & 0x9d2c5680U;
	y ^= (y << 15) & 0xefc60000U;
	y ^= (y >> 18);
	return y;
}

static KafObject* _random_randomRandomImpl(RandomObject *_self) { // 186
	uint32_t a=genrand_uint32(_self)>>5, b=genrand_uint32(_self)>>6;
	return kafFloat_fromDouble((a*67108864.0+b)*(1.0/9007199254740992.0));
}


/* initializes mt[N] with a seed */
static void init_genRand(RandomObject *_self, uint32_t _s) { // 194
	KafIntT mti{};
	uint32_t *mt{};

	mt = _self->state;
	mt[0]= _s;
	for (mti=1; mti<N; mti++) {
		mt[mti] =
			(1812433253U * (mt[mti-1] ^ (mt[mti-1] >> 30)) + mti);
	}
	_self->index = mti;
	return;
}

/* initialize by an array with array-length */
/* _initKey is the array for initializing keys */
/* _keyLength is its length */
static void init_byArray(RandomObject *_self,
	uint32_t _initKey[], KafUSizeT _keyLength) { // 218
	KafUSizeT i{}, j{}, k{};
	uint32_t *mt{};

	mt = _self->state;
	init_genRand(_self, 19650218U);
	i=1; j=0;
	k = (N>_keyLength ? N : _keyLength);
	for (; k; k--) {
		mt[i] = (mt[i] ^ ((mt[i-1] ^ (mt[i-1] >> 30)) * 1664525U))
			+ _initKey[j] + (uint32_t)j; /* non linear */
		i++; j++;
		if (i>=N) { mt[0] = mt[N-1]; i=1; }
		if (j>=_keyLength) j=0;
	}
	for (k=N-1; k; k--) {
		mt[i] = (mt[i] ^ ((mt[i-1] ^ (mt[i-1] >> 30)) * 1566083941U))
			- (uint32_t)i; /* non linear */
		i++;
		if (i>=N) { mt[0] = mt[N-1]; i=1; }
	}

	mt[0] = 0x80000000U; /* MSB is 1; assuring non-zero initial array */
}

static KafIntT random_seedURandom(RandomObject *_self) { // 250
	uint32_t key[N]{};

	if (_kafOS_uRandomNonBlock(key, sizeof(key)) < 0) {
		return -1;
	}
	init_byArray(_self, key, KAF_ARRAY_LENGTH(key));
	return 0;
}

static KafIntT random_seedTimePID(RandomObject *_self) { // 262
	KafTimeT now{};
	if (kafTime_time(&now) < 0) {
		return -1;
	}

	uint32_t key[5];
	key[0] = (uint32_t)(now & 0xffffffffU);
	key[1] = (uint32_t)(now >> 32);

#if defined(_WINDOWS) and !defined(MS_WINDOWS_DESKTOP) and !defined(MS_WINDOWS_SYSTEM)
	key[2] = (uint32_t)GetCurrentProcessId();
#elif defined(HAVE_GETPID)
	key[2] = (uint32_t)getpid();
#else
	key[2] = 0;
#endif

	if (kafTime_monotonic(&now) < 0) {
		return -1;
	}
	key[3] = (uint32_t)(now & 0xffffffffU);
	key[4] = (uint32_t)(now >> 32);

	init_byArray(_self, key, KAF_ARRAY_LENGTH(key));
	return 0;
}

static KafIntT random_seed(RandomObject *self, KafObject *arg) { // 292
	KafIntT result = -1;
	KafObject *n{};
	uint32_t *key{};
	int64_t bits{};
	KafUSizeT keyused{};
	KafIntT res{};

	if (arg == nullptr or arg == KAF_NONE) {
		if (random_seedURandom(self) < 0) {
			kafErr_clear();

			/* Reading system entropy failed, fall back on the worst entropy:
			use the current time and process identifier. */
			if (random_seedTimePID(self) < 0) {
				return -1;
			}
		}
		return 0;
	}

	/* This algorithm relies on the number being unsigned.
	* So: if the arg is a KafLong, use its absolute value.
	* Otherwise use its hash value, cast to unsigned.
	*/
	if (KAFLONG_CHECKEXACT(arg)) {
		n = kafNumber_absolute(arg);
	} else if (KAFLONG_CHECK(arg)) {
		RandomState *state = _RANDOMSTATE_TYPE(KAF_TYPE(self));
		n = kafObject_callOneArg(state->Long__abs__, arg);
	}
	else {
		KafHashT hash = kafObject_hash(arg);
		if (hash == -1)
			goto Done;
		n = kafLong_fromSizeT((KafUSizeT)hash);
	}
	if (n == nullptr)
		goto Done;

	/* Now split n into 32-bit chunks, from the right. */
	bits = _kafLong_numBits(n);

	/* Figure out how many 32-bit chunks this gives us. */
	keyused = bits == 0 ? 1 : (KafUSizeT)((bits - 1) / 32 + 1);

	/* Convert seed to byte sequence. */
	key = (uint32_t*)kafMem_dataAlloc((KafUSizeT)4 * keyused);
	if (key == nullptr) {
		//kafErr_noMemory();
		goto Done;
	}
	res = _kafLong_asByteArray((KafLongObject*)n,
		(unsigned char *)key, keyused * 4,
		KAF_LITTLE_ENDIAN,
		0, /* unsigned */
		1); /* with exceptions */
	if (res == -1) {
		goto Done;
	}

#if KAF_BIG_ENDIAN
	{
		KafUSizeT i{}, j{};
		/* Reverse an array. */
		for (i = 0, j = keyused - 1; i < j; i++, j--) {
			uint32_t tmp = key[i];
			key[i] = key[j];
			key[j] = tmp;
		}
	}
#endif
	init_byArray(self, key, keyused);

	result = 0;

Done:
	KAF_XDECREF(n);
	kafMem_dataFree(key);
	return result;
}



static KafObject* _random_randomSeedImpl(RandomObject* _self,
	KafObject* _n) { // 394
	if (random_seed(_self, _n) < 0) {
		return nullptr;
	}
	return KAF_NONE;
}



static KafObject* _random_randomGetRandBitsImpl(RandomObject* _self,
	KafIntT _k) { // 505
	KafIntT i{}, words{};
	uint32_t r{};
	uint32_t* wordarray{};
	KafObject* result{};

	if (_k < 0) {
		kafErr_setString(_kafExcValueError_,
			"عدد البتات يجب أن يكون اكبر من صفر");
		return nullptr;
	}

	if (_k == 0)
		return kafLong_fromLong(0);

	if (_k <= 32)  /* Fast path */
		return kafLong_fromUnsignedLong(genrand_uint32(_self) >> (32 - _k));

	words = (_k - 1) / 32 + 1;
	wordarray = (uint32_t*)kafMem_dataAlloc(words * 4);
	if (wordarray == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}

	/* Fill-out bits of long integer, by 32-bit words, from least significant
	to most significant. */
#if KAF_LITTLE_ENDIAN
	for (i = 0; i < words; i++, _k -= 32)
	#else
	for (i = words - 1; i >= 0; i--, _k -= 32)
	#endif
	{
		r = genrand_uint32(_self);
		if (_k < 32)
			r >>= (32 - _k);  /* Drop least significant bits */
		wordarray[i] = r;
	}

	result = _kafLong_fromByteArray((unsigned char*)wordarray, words * 4,
		KAF_LITTLE_ENDIAN, 0 /* unsigned */);
	kafMem_dataFree(wordarray);
	return result;
}

static KafIntT random_init(RandomObject *self,
	KafObject *args, KafObject *kwds) { // 553
	KafObject *arg = nullptr;
	RandomState *state = _RANDOMSTATE_TYPE(KAF_TYPE(self));

	if ((KAF_IS_TYPE(self, (KafTypeObject *)state->RandomType) or
		KAF_TYPE(self)->init == ((KafTypeObject*)state->RandomType)->init) and
		!_KAFARG_NOKEYWORDS("عشوائية", kwds)) {
		return -1;
	}

	if (KAFTUPLE_GET_SIZE(args) > 1) {
		kafErr_setString(_kafExcTypeError_, "عشوائية() يتطلب 0 او 1 وسيطات");
		return -1;
	}

	if (KAFTUPLE_GET_SIZE(args) == 1)
		arg = KAFTUPLE_GET_ITEM(args, 0);

	return random_seed(self, arg);
}

static KafMethodDef _randomMethods_[] = { // 577
	_RANDOM_RANDOM_RANDOM_METHODDEF,
	_RANDOM_RANDOM_SEED_METHODDEF,
	_RANDOM_RANDOM_GETRANDBITS_METHODDEF,
	{nullptr,              nullptr}           /* sentinel */
};

static KafTypeSlot _randomTypeSlots_[] = { // 589
	//{KAF_TP_DOC, (void *)_randomDoc_},
	{KAF_TP_METHODS, _randomMethods_},
	{KAF_TP_NEW, (void*)kafType_genericNew},
	{KAF_TP_INIT, (void*)random_init},
	{KAF_TP_FREE, (void*)kafMem_objFree},
	{0, 0},
};

static KafTypeSpec _randomTypeSpec_ = { // 598
	.name = "عشوائي.عشوائية",
	.basicsize = sizeof(RandomObject),
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE,
	.slots = _randomTypeSlots_
};



static KafIntT random_exec(KafObject *_module) { // 609
	RandomState *state = get_randomState(_module);

	state->RandomType = kafType_fromModuleAndSpec(
		_module, &_randomTypeSpec_, nullptr);
	if (state->RandomType == nullptr) {
		return -1;
	}
	if (kafModule_addType(_module, (KafTypeObject *)state->RandomType) < 0) {
		return -1;
	}

	KafObject *longval = kafLong_fromLong(0);
	if (longval == nullptr) {
		return -1;
	}

	KafObject *longtype = kafObject_type(longval);
	KAF_DECREF(longval);
	if (longtype == nullptr) {
		return -1;
	}

	state->Long__abs__ = kafObject_getAttrString(longtype, "__مطلق__");
	KAF_DECREF(longtype);
	if (state->Long__abs__ == nullptr) {
		return -1;
	}
	return 0;
}



static KafModuleDefSlot __randomSlots_[] = { // 643
	{KAF_MOD_EXEC, (void*)random_exec},
	{KAF_MOD_MULTIPLE_INTERPRETERS, KAF_MOD_PER_INTERPRETER_GIL_SUPPORTED},
	{KAF_MOD_GIL, KAF_MOD_GIL_NOT_USED},
	{0, nullptr}
};






KafModuleDef __randomModule_ = { // 671
	.base = KAFMODULEDEF_HEAD_INIT,
	.name = "عشوائي",
	.size = sizeof(RandomState),
	.slots = __randomSlots_,
};

KAFMODINIT_FUNC kafInit__random(void) { // 683
	return kafModuleDef_init(&__randomModule_);
}
