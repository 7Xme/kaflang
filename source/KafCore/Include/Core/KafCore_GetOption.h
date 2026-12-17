#pragma once

extern KafIntT _kafOSOptErr_;
extern KafSizeT _kafOSOptInd_;
extern const wchar_t* _kafOSOptArg_;

extern void _kafOS_resetGetOpt(); // 12

class LongOption { // 14
public:
	const wchar_t* name;
	KafIntT hasArg;
	KafIntT val;
};

extern KafIntT _kafOS_getOpt(KafSizeT, wchar_t* const*, KafIntT*); // 20
