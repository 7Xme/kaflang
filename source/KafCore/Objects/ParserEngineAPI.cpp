#include "kaf.h"

#include "KafParserEngine.h"



ModuleTy _kafParser_astFromString(const char* _str, KafObject* _filename, KafIntT _mode,
	KafCompilerFlags* _flags, KafASTMem* _astMem) {
	//if (kafSys_audit("compile", "yO", _str, _filename) < 0) {
	//	return nullptr;
	//}

	ModuleTy result = _kafParserEngine_runParserFromString(_str, _mode,
		_filename, _flags, _astMem);
	return result;
}
