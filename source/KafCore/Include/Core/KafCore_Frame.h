#pragma once




#include "KafCore_Code.h"
#include "KafCore_StackRef.h"






class Frame { // 21
public:
	KAFOBJECT_HEAD;
	KafFrameObject* back{};
	KafInterpreterFrame* frame{};
	KafObject* trace{};
	KafIntT lineno{};
	char traceLines{};
	char traceOpcodes{};
	KafObject* extraLocals{};
	KafObject* localsCache{};
	KafObject* frameData[1]{};
};



extern KafFrameObject* _kafFrame_newNoTrack(KafCodeObject*); // 38


enum KafFrameState_ { // 43
	Frame_Created = -3,
	Frame_Suspended = -2,
	Frame_Suspended_Yield_From = -1,
	Frame_Executing = 0,
	Frame_Completed = 1,
	Frame_Cleared = 4
};

#define FRAME_STATE_SUSPENDED(_s) ((_s) == KafFrameState_::Frame_Suspended \
	or (_s) == KafFrameState_::Frame_Suspended_Yield_From)
#define FRAME_STATE_FINISHED(_s) ((_s) >= KafFrameState_::Frame_Completed)


enum FrameOwner { // 55
	FRAME_OWNED_BY_THREAD = 0,
	FRAME_OWNED_BY_GENERATOR = 1,
	FRAME_OWNED_BY_FRAME_OBJECT = 2,
	FRAME_OWNED_BY_CSTACK = 3,
};






class KafInterpreterFrame { // 62
public:
	KafStackRef executable{};
	KafInterpreterFrame* previous{};
	KafStackRef funcObj{};
	KafObject* globals{};
	KafObject* builtins{};
	KafObject* locals{};
	KafFrameObject* frameObj{};
	KafCodeUnit* instrPtr{};
	int32_t tlbcIndex{};
	KafStackRef* stackPointer{};
	uint16_t returnOffset{};
	char owner{};
	/* Locals and stack */
	KafStackRef localsPlus[1]{};
};

// 78
#define KAFINTERPRETERFRAME_LASTI(_if) \
    ((KafIntT)((_if)->instrPtr - _kafFrame_getBytecode(_if)))


static inline KafCodeObject* _kafFrame_getCode(KafInterpreterFrame* _f) { // 85
	KafObject* executable = kafStackRef_asKafObjectBorrow(_f->executable);
	return (KafCodeObject*)executable;
}

static inline KafCodeUnit* _kafFrame_getBytecode(KafInterpreterFrame* f) { // 91
	KafCodeObject* co = _kafFrame_getCode(f);
	KafCodeArray* tlbc = (KafCodeArray*)kafAtomic_loadPtrAcquire(&co->coTlbc);
	return (KafCodeUnit*)tlbc->entries[f->tlbcIndex];
}

static inline KafFunctionObject* _kafFrame_getFunction(KafInterpreterFrame* _f) { // 87
	KafObject* func = kafStackRef_asKafObjectBorrow(_f->funcObj);
	return (KafFunctionObject*)func;
}


static inline KafStackRef* _kafFrame_stackBase(KafInterpreterFrame* _f) { // 93
	return (_f->localsPlus + _kafFrame_getCode(_f)->nLocalsPlus);
}


#define FRAME_SPECIALS_SIZE ((KafIntT)((sizeof(KafInterpreterFrame)-1)/sizeof(KafObject*))) // 107


static inline void _kafFrame_stackPush(KafInterpreterFrame* _f,
	KafStackRef _value) { // 109
	*_f->stackPointer = _value;
	_f->stackPointer++;
}


static inline KafIntT _kafFrame_numSlotsForCodeObject(KafCodeObject* _code) { // 116
	return _code->frameSize - FRAME_SPECIALS_SIZE;
}


static inline void _kafFrame_copy(KafInterpreterFrame* _src,
	KafInterpreterFrame* _dest) { // 142
	*_dest = *_src;
	KafIntT stacktop = (KafIntT)(_src->stackPointer - _src->localsPlus);
	_dest->stackPointer = _dest->localsPlus + stacktop;
	for (KafIntT i = 1; i < stacktop; i++) {
		_dest->localsPlus[i] = _src->localsPlus[i];
	}
	// Don't leave a dangling pointer to the old frame when creating generators
	// and coroutines:
	_dest->previous = nullptr;

	KafCodeObject* co = _kafFrame_getCode(_dest);
	for (KafIntT i = stacktop; i < co->nLocalsPlus + co->stackSize; i++) {
		_dest->localsPlus[i] = _kafStackRefNull_;
	}
}

static inline void _kafFrame_initializeTLBC(KafThread* _thread,
	KafInterpreterFrame* _frame, KafCodeObject* _code) { // 165
	KafCodeUnit* tlbc = _kafCode_getTLBCFast(_thread, _code);
	if (tlbc == nullptr) {
		// No thread-local bytecode exists for this thread yet; use the main
		// thread's copy, deferring thread-local bytecode creation to the
		// execution of RESUME.
		_frame->instrPtr = KAFCODE_CODE(_code);
		_frame->tlbcIndex = 0;
	}
	else {
		_frame->instrPtr = tlbc;
		_frame->tlbcIndex = ((KafThreadImpl*)_thread)->tlbcIndex;
	}
}


static inline void _kafFrame_initialize(KafThread* _thread, KafInterpreterFrame* _frame,
	KafStackRef _func, KafObject* _locals, KafCodeObject* _code,
	KafIntT _nullLocalsFrom, KafInterpreterFrame* _previous) { // 188

	_frame->previous = _previous;
	_frame->funcObj = _func;
	_frame->executable = KAFSTACKREF_FROMKAFOBJECTNEW(_code);
	KafFunctionObject* funcObj = (KafFunctionObject*)kafStackRef_asKafObjectBorrow(_func);
	_frame->builtins = funcObj->builtins;
	_frame->globals = funcObj->globals;
	_frame->locals = _locals;
	_frame->stackPointer = _frame->localsPlus + _code->nLocalsPlus;
	_frame->frameObj = nullptr;
	_kafFrame_initializeTLBC(_thread, _frame, _code);
	_frame->instrPtr = KAFCODE_CODE(_code);
	_frame->returnOffset = 0;
	_frame->owner = FrameOwner::FRAME_OWNED_BY_THREAD;

	for (KafIntT i = _nullLocalsFrom; i < _code->nLocalsPlus; i++) {
		_frame->localsPlus[i] = _kafStackRefNull_;
	}

	for (KafIntT i = _code->nLocalsPlus; i < _code->nLocalsPlus + _code->stackSize; i++) {
		_frame->localsPlus[i] = _kafStackRefNull_;
	}

}







static inline KafStackRef* _kafFrame_getLocalsArray(KafInterpreterFrame* _frame) { // 179
	return _frame->localsPlus;
}


static inline KafStackRef* _kafFrame_getStackPointer(KafInterpreterFrame* _frame) { // 188
	KafStackRef* sp = _frame->stackPointer;
	_frame->stackPointer = nullptr;
	return sp;
}


static inline void _kafFrame_setStackPointer(KafInterpreterFrame* _frame,
	KafStackRef* _stackPointer) { // 197
	_frame->stackPointer = _stackPointer;
}




static inline bool _kafFrame_isIncomplete(KafInterpreterFrame* _frame) { // 212
	if (_frame->owner == FrameOwner::FRAME_OWNED_BY_CSTACK) {
		return true;
	}
	return _frame->owner != FrameOwner::FRAME_OWNED_BY_GENERATOR and
		_frame->instrPtr < _kafFrame_getBytecode(_frame) + _kafFrame_getCode(_frame)->firstTraceable;
}

static inline KafInterpreterFrame* _kafFrame_getFirstComplete(KafInterpreterFrame* _frame) { // 222
	while (_frame and _kafFrame_isIncomplete(_frame)) {
		_frame = _frame->previous;
	}
	return _frame;
}


static inline KafInterpreterFrame* _kafThreadState_getFrame(KafThread* _thread) { // 231
	return _kafFrame_getFirstComplete(_thread->currentFrame);
}

KafFrameObject* _kafFrame_makeAndSetFrameObject(KafInterpreterFrame*); // 240

static inline KafFrameObject* _kafFrame_getFrameObject(KafInterpreterFrame* _frame) { // 245

	KafFrameObject* res = _frame->frameObj;
	if (res != nullptr) {
		return res;
	}
	return _kafFrame_makeAndSetFrameObject(_frame);
}


void _kafFrame_clearExceptCode(KafInterpreterFrame*); // 269

static inline bool _kafThreadState_hasStackSpace(KafThread* _tState, KafIntT _size) { // 282
	return _tState->dataStackTop != nullptr and
		_size < _tState->dataStackLimit - _tState->dataStackTop;
}


extern KafInterpreterFrame* _kafThreadState_pushFrame(KafThread*, KafUSizeT); // 294

KAFAPI_FUNC(void) _kafThreadState_popFrame(KafThread*, KafInterpreterFrame*); // 347


KafObject* _kafFrame_getLocals(KafInterpreterFrame*); // 330

KAFAPI_FUNC(KafInterpreterFrame*) _kafEval_framePushAndInit(KafThread* _thread, KafStackRef,
	KafObject*, KafStackRef const*, KafUSizeT, KafObject*, KafInterpreterFrame*); // 347
