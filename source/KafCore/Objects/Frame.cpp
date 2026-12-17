#include "kaf.h"

#include "FrameObject.h"
#include "KafCore_Code.h"
#include "KafCore_Frame.h"
#include "KafCore_Object.h"

#include "Opcode.h"





KafFrameObject* _kafFrame_makeAndSetFrameObject(KafInterpreterFrame* _frame) { // 21
	KafObject* exc = kafErr_getRaisedException();

	KafFrameObject* f = _kafFrame_newNoTrack(_kafFrame_getCode(_frame));
	if (f == nullptr) {
		KAF_XDECREF(exc);
		return nullptr;
	}
	kafErr_setRaisedException(exc);
	f->frame = _frame;
	_frame->frameObj = f;
	return f;
}



static void take_ownership(KafFrameObject* _f, KafInterpreterFrame* _frame) { // 49
	KafSizeT size = ((char*)_frame->stackPointer) - (char*)_frame;
	memcpy((KafInterpreterFrame*)_f->frameData, _frame, size);
	_frame = (KafInterpreterFrame*)_f->frameData;
	_frame->stackPointer = (KafStackRef*)(((char*)_frame) + size);
	_frame->executable = kafStackRef_dup(_frame->executable);
	_f->frame = _frame;
	_frame->owner = FrameOwner::FRAME_OWNED_BY_FRAME_OBJECT;
	if (_kafFrame_isIncomplete(_frame)) {
		KafCodeObject* code = _kafFrame_getCode(_frame);
		_frame->instrPtr = _kafFrame_getBytecode(_frame) + code->firstTraceable + 1;
	}

	KafInterpreterFrame* prev = _kafFrame_getFirstComplete(_frame->previous);
	_frame->previous = nullptr;
	if (prev) {
		KafFrameObject* back = _kafFrame_getFrameObject(prev);
		if (back == nullptr) {
			kafErr_clear();
		}
		else {
			_f->back = (KafFrameObject*)KAF_NEWREF(back);
		}
	}
	if (!KAFOBJECT_GC_IS_TRACKED((KafObject*)_f)) {
		KAFOBJECT_GC_TRACK((KafObject*)_f);
	}
}


void _kafFrame_clearLocals(KafInterpreterFrame* _frame) { // 91
	KafStackRef* sp = _frame->stackPointer;
	KafStackRef* locals = _frame->localsPlus;
	_frame->stackPointer = locals;
	while (sp > locals) {
		sp--;
		KAFSTACKREF_XCLOSE(*sp);
	}
	KAF_CLEAR(_frame->locals);
}


void _kafFrame_clearExceptCode(KafInterpreterFrame* _frame) { // 105
	if (_frame->frameObj) {
		KafFrameObject* f = _frame->frameObj;
		_frame->frameObj = nullptr;
		if (KAF_REFCNT(f) > 1) {
			take_ownership(f, _frame);
			KAF_DECREF(f);
			return;
		}
		KAF_DECREF(f);
	}
	_kafFrame_clearLocals(_frame);
	KAFSTACKREF_CLEAR(_frame->funcObj);
}






KafIntT kafUnstable_interpreterFrameGetLine(KafInterpreterFrame* _frame) { // 143
	KafIntT addr = KAFINTERPRETERFRAME_LASTI(_frame) * sizeof(KafCodeUnit);
	return kafCode_addr2Line(_kafFrame_getCode(_frame), addr);
}
