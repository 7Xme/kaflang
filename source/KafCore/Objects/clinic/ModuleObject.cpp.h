
#include "KafCore_ModSupport.h"



static KafIntT module___init__Impl(KafModuleObject*, KafObject*, KafObject*);

static KafIntT module___init__(KafObject* _self,
	KafObject* _args, KafObject* _kwargs) {
	KafIntT returnValue = -1;

#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)
#define NUM_KEYWORDS 2
	static struct {
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD{};
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
			.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
			.item = { &KAF_STR(Name), &KAF_ID(Doc), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

#else 
#  define KWTUPLE nullptr
#endif 

	static const char* const _keywords[] = { "اسم", "Doc", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "وحدة",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[2]{};
	KafObject* const* fastargs{};
	KafSizeT nargs = KAFTUPLE_GET_SIZE(_args);
	KafSizeT noptargs = nargs + (_kwargs ? KAFDICT_GET_SIZE(_kwargs) : 0) - 1;
	KafObject* name{};
	KafObject* doc = KAF_NONE;

	fastargs = _KAFARG_UNPACKKEYWORDS(KAFTUPLE_CAST(_args)->item, nargs, _kwargs, nullptr, &_parser,
		/*minpos*/ 1, /*maxpos*/ 2, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	if (!KAFUSTR_CHECK(fastargs[0])) {
		//_kafArg_badArgument("وحدة", "المعامل 'اسم'", "نص", fastargs[0]);
		goto exit;
	}
	name = fastargs[0];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	doc = fastargs[1];
skip_optional_pos:
	returnValue = module___init__Impl((KafModuleObject*)_self, name, doc);

exit:
	return returnValue;
}
