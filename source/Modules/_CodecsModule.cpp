#include "kaf.h"
#include "KafCore_Codecs.h"


#ifdef _WINDOWS
#include <windows.h>
#endif








#include "clinic/_CodecsModule.cpp.h"








static KafObject* _codecs_register(KafObject* _module,
	KafObject* _searchFunction) { // 62
	if (kafCodec_register(_searchFunction))
		return nullptr;

	return KAF_NONE;
}














static KafMethodDef _codecsFunctions_[] = { // 1026
	_CODECS_REGISTER_METHODDEF
	{nullptr, nullptr}                /* sentinel */
};


static KafModuleDefSlot _codecsSlots_[] = { // 1076
	{KAF_MOD_MULTIPLE_INTERPRETERS, KAF_MOD_PER_INTERPRETER_GIL_SUPPORTED},
	{KAF_MOD_GIL, KAF_MOD_GIL_NOT_USED},
	{0, nullptr}
};

static KafModuleDef _codecsModule_ = { // 1082
	.base = KAFMODULEDEF_HEAD_INIT,
	.name = "برمجيات_ترميز",
	.methods = _codecsFunctions_,
	.slots = _codecsSlots_,
};


KAFMODINIT_FUNC kafInit__codecs(void) {
	return kafModuleDef_init(&_codecsModule_);
}
