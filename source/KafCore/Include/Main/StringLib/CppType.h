
#include "KafCore_BytesMethods.h"








static KafObject* stringLib_lower(KafObject* self,
	KafObject* KAF_UNUSED(ignored)) { // 58
	KafObject* newobj{};
	newobj = STRINGLIB_NEW(nullptr, STRINGLIB_LEN(self));
	if (!newobj)
		return nullptr;
	_kafBytes_lower(STRINGLIB_STR(newobj), STRINGLIB_STR(self),
		STRINGLIB_LEN(self));
	return newobj;
}
