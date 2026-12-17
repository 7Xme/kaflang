#pragma once







extern KafIntT _kafStructSequence_initBuiltinWithFlags(KafInterpreter*,
	KafTypeObject*, KafStructSequenceDesc*, unsigned long); // 19

static inline KafIntT _kafStructSequence_initBuiltin(KafInterpreter* interp,
	KafTypeObject* type, KafStructSequenceDesc* desc) { // 25
	return _kafStructSequence_initBuiltinWithFlags(interp, type, desc, 0);
}
