

#include "KafCore_ModSupport.h"


















static KafObject* tb_newImpl(KafTypeObject*, KafObject*, KafFrameObject*, KafIntT, KafIntT); // 17

static KafObject* tb_new(KafTypeObject* type, KafObject* args, KafObject* kwargs) { // 22
	KafObject* return_value = nullptr;

#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)

#define NUM_KEYWORDS 4
	static struct {
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD{};
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_ID(TBNext), &KAF_ID(TBFrame), &KAF_ID(TBLasti), &KAF_ID(TBLineno), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

#else  // !KAF_BUILD_CORE
#  define KWTUPLE nullptr
#endif  // !KAF_BUILD_CORE
	static const char* const keywords[] = { "TBNext", "TBFrame", "TBLasti", "TBLineno", nullptr };
	static KafArgParser parser = {
		.keywords = keywords,
		.fname = "تتبع_عكسي",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[4]{};
	KafObject* const* fastargs{};
	KafSizeT nargs = KAFTUPLE_GET_SIZE(args);
	KafObject* tb_next{};
	KafFrameObject* tb_frame{};
	KafIntT tb_lasti{};
	KafIntT tb_lineno{};

	fastargs = _KAFARG_UNPACKKEYWORDS(KAFTUPLE_CAST(args)->item, nargs,
		kwargs, nullptr, &parser, /*minpos*/ 4, /*maxpos*/ 4, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	tb_next = fastargs[0];
	if (!KAFOBJECT_TYPECHECK(fastargs[1], &_kafFrameType_)) {
		//_kafArg_badArgument("traceback", "argument 'tb_frame'", (&_kafFrameType_)->name, fastargs[1]);
		goto exit;
	}
	tb_frame = (KafFrameObject*)fastargs[1];
	tb_lasti = kafLong_asInt(fastargs[2]);
	if (tb_lasti == -1 and kafErr_occurred()) {
		goto exit;
	}
	tb_lineno = kafLong_asInt(fastargs[3]);
	if (tb_lineno == -1 and kafErr_occurred()) {
		goto exit;
	}
	return_value = tb_newImpl(type, tb_next, tb_frame, tb_lasti, tb_lineno);

exit:
	return return_value;
}
