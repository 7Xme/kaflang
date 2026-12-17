#pragma once







extern KafErrStackItem* _kafErr_getTopMostException(KafThread*); // 14


KAFAPI_FUNC(void) _kafErr_setKeyError(KafObject*); // 20

extern KafIntT _kafException_addNote(KafObject*, KafObject*); // 32


KAFAPI_FUNC(KafObject*) _kafErr_programDecodedTextObject(KafObject*, KafIntT, const char*); // 41


extern void KAF_NO_RETURN _kaf_fatalErrorFormat(const char*, const char*, ...); // 53

static inline KafObject* _kafErr_occurred(KafThread* _thread) { // 73
	if (_thread->currentException == nullptr) {
		return nullptr;
	}
	return (KafObject*)KAF_TYPE(_thread->currentException);
}

static inline void _kafErr_clearExcState(KafErrStackItem* _excState) { // 82
	KAF_CLEAR(_excState->excValue);
}


extern KafObject* _kafErr_getRaisedException(KafThread*); // 96

KAFAPI_FUNC(KafIntT) _kafErr_exceptionMatches(KafThread*, KafObject*); // 98

extern void _kafErr_setRaisedException(KafThread*, KafObject*); // 102


extern void _kafErr_setObject(KafThread*, KafObject*, KafObject*); // 110

extern void _kafErr_chainStackItem(void); // 115

KAFAPI_FUNC(void) _kafErr_clear(KafThread*); // 117


KAFAPI_FUNC(void) _kafErr_setString(KafThread*, KafObject*, const char*); // 128

extern void _kafErr_raiseSyntaxError(KafObject*, KafObject*,
	KafIntT, KafIntT, KafIntT, KafIntT); // 152

KafObject* _kafErr_format(KafThread*, KafObject*, const char*, ...); // 128



extern KafObject* _kafExc_createExceptionGroup(const char*, KafObject*); // 151



extern KafObject* _kaf_calculateSuggestions(KafObject*, KafObject*); // 162
