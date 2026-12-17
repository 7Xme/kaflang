#include "KafCore_CriticalSection.h"
#include "KafCore_ModSupport.h"



#define _RANDOM_RANDOM_RANDOM_METHODDEF    \
    {"عشوائي", (KafCPPFunction)_random_randomRandom, METHOD_NOARGS}

static KafObject* _random_randomRandomImpl(RandomObject*);

static KafObject * _random_randomRandom(RandomObject *_self,
	KafObject *KAF_UNUSED(ignored)) { // 20
	KafObject *returnValue{};

	KAF_BEGIN_CRITICAL_SECTION(_self);
	returnValue = _random_randomRandomImpl(_self);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}


// البذرة seed
// كتعريف: البذرة التي سيتفرع منها عدة فروع بعد نموها
// أي نقطة البداية لما بعدها من خيارات
// 41
#define _RANDOM_RANDOM_SEED_METHODDEF    \
    {"بذرة", KAF_CPPFUNCTION_CAST(_random_randomSeed), METHOD_FASTCALL}

static KafObject* _random_randomSeedImpl(RandomObject*, KafObject*);

static KafObject* _random_randomSeed(RandomObject *_self,
	KafObject *const *_args, KafSizeT _nargs) { // 47
	KafObject *returnValue = nullptr;
	KafObject *n = KAF_NONE;

	if (!_KAFARG_CHECKPOSITIONAL("بذرة", _nargs, 0, 1)) {
		goto exit;
	}
	if (_nargs < 1) {
		goto skip_optional;
	}
	n = _args[0];
skip_optional:
	KAF_BEGIN_CRITICAL_SECTION(_self);
	returnValue = _random_randomSeedImpl(_self, n);
	KAF_END_CRITICAL_SECTION();

exit:
	return returnValue;
}










// 123
#define _RANDOM_RANDOM_GETRANDBITS_METHODDEF    \
    {"اجلب_بتات_عشوائي", (KafCPPFunction)_random_randomGetRandBits, METHOD_O}

static KafObject*
_random_randomGetRandBitsImpl(RandomObject*, KafIntT);

static KafObject* _random_randomGetRandBits(RandomObject* self,
	KafObject* arg) { // 129
	KafObject* returnValue{};
	KafIntT k{};

	k = kafLong_asInt(arg);
	if (k == -1 and kafErr_occurred()) {
		goto exit;
	}
	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _random_randomGetRandBitsImpl(self, k);
	KAF_END_CRITICAL_SECTION();

exit:
	return returnValue;
}
