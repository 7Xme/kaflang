
#include "KafCore_ModSupport.h"





// 16
#define SET_POP_METHODDEF    \
    {"اسحب", (KafCPPFunction)set_pop, METHOD_NOARGS},

static KafObject* set_popImpl(KafSetObject*); // 19


static KafObject* set_pop(KafSetObject* so, KafObject* KAF_UNUSED(ignored)) { // 22
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(so);
	returnValue = set_popImpl(so);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}


// 429
#define SET_ADD_METHODDEF    \
    {"اضف", (KafCPPFunction)set_add, METHOD_O},

static KafObject* set_addImpl(KafSetObject*, KafObject*);

static KafObject* set_add(KafSetObject* _so, KafObject* _key) {
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(_so);
	returnValue = set_addImpl(_so, _key);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}
