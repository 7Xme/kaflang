#include "KafCore_ModSupport.h"






 // 87
#define TYPE___SUBCLASSES___METHODDEF    \
    {"__subclasses__", (KafCPPFunction)type___subclasses__, METHOD_NOARGS/*, type___subclasses____doc__*/},

static KafObject* type___subclasses___impl(KafTypeObject* self); // 90

static KafObject* type___subclasses__(KafTypeObject* self,
	KafObject* KAF_UNUSED(ignored)) { // 93
	return type___subclasses___impl(self);
}




 // 207
#define OBJECT___FORMAT___METHODDEF    \
    {"__تنسيق__", (KafCPPFunction)object___format__, METHOD_O}

static KafObject* object___format__Impl(KafObject*, KafObject*); // 210

static KafObject* object___format__(KafObject* self, KafObject* arg) { // 213
	KafObject* returnValue = nullptr;
	KafObject* formatSpec{};

	if (!KAFUSTR_CHECK(arg)) {
		//_kafArg_badArgument("__format__", "argument", "str", arg);
		goto exit;
	}
	formatSpec = arg;
	returnValue = object___format__Impl(self, formatSpec);

exit:
	return returnValue;
}
