#pragma once


#include "KafCore_State.h"


#define KAF_FASTCALL_SMALL_STACK 5 // 22


KAFAPI_FUNC(KafObject*) _kaf_checkFunctionResult(KafThread*, KafObject*, KafObject*, const wchar_t*); // 27 


extern KafObject* _kafObject_callPrepend(KafThread*, KafObject*,
	KafObject*, KafObject*, KafObject*); // 33


extern KafObject* _kafObject_call(KafThread*, KafObject*, KafObject*, KafObject*); // 47


KAFAPI_FUNC(KafObject*) _kafObject_callMethod(KafObject*, KafObject*, const char*, ...); // 60


KAFAPI_FUNC(KafObject*) kafObject_makeTpCall(KafThread*, KafObject*, KafObject* const*, KafSizeT, KafObject*); // 106


static inline VectorCallFunc _kafVectorCall_functionInline(KafObject* callable) { // 113 

	KafTypeObject* tp = KAF_TYPE(callable);
	if (!kafType_hasFeature(tp, KAF_TPFLAGS_HAVE_VECTORCALL)) {
		return nullptr;
	}

	KafSizeT offset = tp->vectorCallOffset;

	VectorCallFunc ptr{};
	memcpy(&ptr, (char*)callable + offset, sizeof(ptr));
	return ptr;
}



static inline KafObject* _kafObject_vectorCallThread(KafThread* _thread,
	KafObject* _callable, KafObject* const* _args,
	KafUSizeT _nArgsF, KafObject* _kWNames) {  // 151
	VectorCallFunc func{};
	KafObject* res_{};

	func = _kafVectorCall_functionInline(_callable);
	if (func == nullptr) {
		KafSizeT nargs = KAFVECTORCALL_NARGS(_nArgsF);
		return kafObject_makeTpCall(_thread, _callable, _args, nargs, _kWNames);
	}
	res_ = func(_callable, _args, _nArgsF, _kWNames);
	return _kaf_checkFunctionResult(_thread, _callable, res_, nullptr);
}

static inline KafObject* _kafObject_callNoArgsThread(KafThread* _thread, KafObject* _func) { // 172
	return _kafObject_vectorCallThread(_thread, _func, nullptr, 0, nullptr);
}

static inline KafObject* _kafObject_callNoArgs(KafObject* _func) { // 179
	KafThread* thread = _kafThread_get();
	return _kafObject_vectorCallThread(thread, _func, nullptr, 0, nullptr);
}


extern KafObject* const* _kafStack_unpackDict(KafThread*,
	KafObject* const*, KafSizeT, KafObject*, KafObject**); // 187

extern void _kafStack_unpackDictFree(KafObject* const*, KafSizeT, KafObject*); // 192

extern void _kafStack_unpackDictFreeNoDecRef(KafObject* const*, KafObject*); // 197



