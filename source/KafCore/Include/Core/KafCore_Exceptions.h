#pragma once






extern KafIntT _kafExc_initTypes(KafInterpreter*); // 16




class KafExcState { // 22
public:
	KafObject* errNoMap{};
	KafBaseExceptionObject* memErrorsFreeList{};
	KafIntT memErrorsNumFree{};
	// The ExceptionGroup type
	KafObject* kafExcExceptionGroup{};
};
