#include "kaf.h"

#include "KafCore_ModuleObject.h"
#include "KafCore_Object.h"
#include "KafCore_Runtime.h"
#include "KafCore_SetObject.h"
#include "KafCore_WeakRef.h"

#include "clinic/_abc.cpp.h"




class ABCModuleState { // 22
public:
	KafTypeObject* abcDataType{};
	uint64_t abcInvalidationCounter{};
};












//static KafMethodDef _abcModuleMethods_[] = {
//	_ABC__ABC_REGISTER_METHODDEF
//	{nullptr, nullptr}          /* sentinel */
//};
//
//
//
//static KafModuleDef _abcModule_ = { // 977
//	.base = KAFMODULEDEF_HEAD_INIT,
//	.name = "صنف_اساس_مجرد",
//	.doc = nullptr,
//	.size = sizeof(ABCModuleState),
//	.methods = _abcModuleMethods_,
//	//.slots = _abcModuleSlots_,
//	//.traverse = _abcmodule_traverse,
//	//.clear = _abcmodule_clear,
//	//.free = _abcmodule_free,
//};
//
//KafObject* kafInit__abc(void) { // 990
//	return kafModuleDef_init(&_abcModule_);
//}
