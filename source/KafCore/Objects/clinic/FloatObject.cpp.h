
#include "KafCore_ModSupport.h"




// 87
#define FLOAT___ROUND___METHODDEF    \
    {"__قرب__", KAF_CPPFUNCTION_CAST(float___round__), METHOD_FASTCALL},

static KafObject* float___round__Impl(KafObject*, KafObject*);

static KafObject* float___round__(KafObject* self,
	KafObject* const* args, KafSizeT nargs) { // 93
	KafObject* returnValue{};
	KafObject* oNDigits = KAF_NONE;

	if (!_KAFARG_CHECKPOSITIONAL("__قرب__", nargs, 0, 1)) {
		goto exit;
	}
	if (nargs < 1) {
		goto skip_optional;
	}
	oNDigits = args[0];
skip_optional:
	returnValue = float___round__Impl(self, oNDigits);

exit:
	return returnValue;
}










// 308
#define FLOAT___FORMAT___METHODDEF    \
    {"__تنسيق__", (KafCPPFunction)float___format__, METHOD_O, /*float___format____doc__*/},

static KafObject* float___format___impl(KafObject*, KafObject*); // 311

static KafObject* float___format__(KafObject* _self, KafObject* _arg) { // 314
	KafObject* returnValue = nullptr;
	KafObject* formatSpec{};

	if (!KAFUSTR_CHECK(_arg)) {
		//_kafArg_badArgument("__تنسيق__", "argument", "str", _arg);
		goto exit;
	}
	formatSpec = _arg;
	returnValue = float___format___impl(_self, formatSpec);

exit:
	return returnValue;
}
