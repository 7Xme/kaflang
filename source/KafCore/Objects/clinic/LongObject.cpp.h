#include "KafCore_Abstract.h" 
#include "KafCore_ModSupport.h"













// 95
#define INT___FORMAT___METHODDEF    \
    {"__تنسيق__", (KafCPPFunction)int___format__, METHOD_O},

static KafObject* int___format__Impl(KafObject*, KafObject*);

static KafObject* int___format__(KafObject *self, KafObject *arg) {
	KafObject* returnValue{};
	KafObject* formatSpec{};

	if (!KAFUSTR_CHECK(arg)) {
		//_kafArg_badArgument("__تنسيق__", "argument", "str", arg);
		goto exit;
	}
	formatSpec = arg;
	returnValue = int___format__Impl(self, formatSpec);

exit:
	return returnValue;
}



// 192
#define INT_BIT_LENGTH_METHODDEF    \
    {"طول_الثنائي", (KafCPPFunction)int_bitLength, METHOD_NOARGS},

static KafObject* int_bitLengthImpl(KafObject*);

static KafObject* int_bitLength(KafObject* self,
	KafObject* KAF_UNUSED(ignored)) { // 198
	return int_bitLengthImpl(self);
}
