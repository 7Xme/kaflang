#include "kaf.h"

#include "KafCore_Call.h"         
#include "KafCore_Eval.h"        
#include "KafCore_Frame.h"        
#include "KafCore_FreeList.h"
#include "KafCore_GC.h"           
#include "KafCore_ModSupport.h"   
#include "KafCore_Object.h"       
#include "KafCore_OpcodeUtils.h"
#include "KafCore_Errors.h"
#include "KafCore_State.h"



// 26
#define KAFGEN_CAST(_op) \
    KAF_CAST(KafGenObject*, (_op))
#define KAFCOROOBJECT_CAST(_op) \
     KAF_CAST(KafCoroObject*, (_op)))
#define KAFASYNCGENOBJECT_CAST(_op) \
    KAF_CAST(KafAsyncGenObject*, (_op))



static const char* _nonInitCoroMsg_ = "can't send non-None value to a "
"just-started coroutine"; // 35




static void gen_dealloc(KafObject* self) { // 137
	KafGenObject* gen = KAFGEN_CAST(self);

	KAFOBJECT_GC_UNTRACK(gen);

	if (gen->giWeakRefList != nullptr)
		kafObject_clearWeakRefs(self);

	KAFOBJECT_GC_TRACK(self);

	if (kafObject_callFinalizerFromDealloc(self))
		return;                     /* resurrected.  :( */

	KAFOBJECT_GC_UNTRACK(self);
	if (KAFASYNCGEN_CHECKEXACT(gen)) {
		KAF_CLEAR(((KafAsyncGenObject*)gen)->agOriginOrFinalizer);
	}
	if (KAFCORO_CHECKEXACT(gen)) {
		KAF_CLEAR(((KafCoroObject*)gen)->crOriginOrFinalizer);
	}
	if (gen->giFrameState != KafFrameState_::Frame_Cleared) {
		KafInterpreterFrame* frame = &gen->giIFrame;
		gen->giFrameState = KafFrameState_::Frame_Cleared;
		frame->previous = nullptr;
		_kafFrame_clearExceptCode(frame);
		_kafErr_clearExcState(&gen->giExcState);
	}
	KAFSTACKREF_CLEAR(gen->giIFrame.executable);
	KAF_CLEAR(gen->giName);
	KAF_CLEAR(gen->giQualname);

	kafObject_gcDel(gen);
}


static KafSendResult gen_sendEx2(KafGenObject* gen, KafObject* arg,
	KafObject** presult, KafIntT exc, KafIntT closing) { // 177
	KafThread* thread = _kafThread_get();
	KafInterpreterFrame* frame = &gen->giIFrame;

	*presult = nullptr;
	if (gen->giFrameState == KafFrameState_::Frame_Created and arg and arg != KAF_NONE) {
		const char* msg = "can't send non-None value to a "
			"just-started generator";
		if (KAFCORO_CHECKEXACT(gen)) {
			msg = _nonInitCoroMsg_;
		}
		else if (KAFASYNCGEN_CHECKEXACT(gen)) {
			msg = "can't send non-None value to a "
				"just-started async generator";
		}
		kafErr_setString(_kafExcTypeError_, msg);
		return KafSendResult::KafGen_Error;
	}
	if (gen->giFrameState == KafFrameState_::Frame_Executing) {
		const char* msg = "generator already executing";
		if (KAFCORO_CHECKEXACT(gen)) {
			msg = "coroutine already executing";
		}
		else if (KAFASYNCGEN_CHECKEXACT(gen)) {
			msg = "async generator already executing";
		}
		kafErr_setString(_kafExcValueError_, msg);
		return KafSendResult::KafGen_Error;
	}
	if (FRAME_STATE_FINISHED(gen->giFrameState)) {
		if (KAFCORO_CHECKEXACT(gen) && !closing) {
			kafErr_setString(
				_kafExcRuntimeError_,
				"لا يمكن إعادة الإستخدام لأن إجراء فرعي ينتظر بالفعل");
		}
		else if (arg and !exc) {
			*presult = KAF_NEWREF(KAF_NONE);
			return KafSendResult::KafGen_Return;
		}
		return KafSendResult::KafGen_Error;
	}

	KafObject* argObj = arg ? arg : KAF_NONE;
	_kafFrame_stackPush(frame, KAFSTACKREF_FROMKAFOBJECTNEW(argObj));

	KafErrStackItem* prevExcInfo = thread->excInfo;
	gen->giExcState.previousItem = prevExcInfo;
	thread->excInfo = &gen->giExcState;

	if (exc) {
		_kafErr_chainStackItem();
	}

	gen->giFrameState = KafFrameState_::Frame_Executing;
	KafObject* result = kafEval_evalFrame(thread, frame, exc);

	if (result) {
		if (FRAME_STATE_SUSPENDED(gen->giFrameState)) {
			*presult = result;
			return KafSendResult::KafGen_Next;
		}
		if (result == KAF_NONE and !KAFASYNCGEN_CHECKEXACT(gen) && !arg) {
			KAF_CLEAR(result);
		}
	}
	else {
	}

	*presult = result;
	return result ? KafSendResult::KafGen_Return : KafSendResult::KafGen_Error;
}




static KafObject* gen_iterNext(KafObject* _self) { // 605
	KafGenObject* gen = KAFGEN_CAST(_self);

	KafObject* result{};
	if (gen_sendEx2(gen, nullptr, &result, 0, 0) == KafSendResult::KafGen_Return) {
		if (result != KAF_NONE) {
			_kafGen_setStopIterationValue(result);
		}
		KAF_CLEAR(result);
	}
	return result;
}


KafIntT _kafGen_setStopIterationValue(KafObject* _value) { // 627
	KafObject* e{};

	if (_value == nullptr or
		(!KAFTUPLE_CHECK(_value) and !KAFEXCEPTIONINSTANCE_CHECK(_value))) {
		kafErr_setObject(_kafExcStopIteration_, _value);
		return 0;
	}
	e = kafObject_callOneArg(_kafExcStopIteration_, _value);
	if (e == nullptr) {
		return -1;
	}
	kafErr_setObject(_kafExcStopIteration_, e);
	KAF_DECREF(e);
	return 0;
}


static KafObject* gen_repr(KafObject* self) { // 684
	KafGenObject* gen = KAFGEN_CAST(self);
	return kafUStr_fromFormat("<كائن مولد %S في %p>",
		gen->giQualname, gen);
}





KafTypeObject _kafGenType_ = { // 847
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مولد",
	.basicSize = offsetof(KafGenObject, giIFrame.localsPlus),
	.itemSize = sizeof(KafObject*),
	/* methods */
	.dealloc = gen_dealloc,
	//&_genAsAsync_,                              /* tp_as_async */
	.repr = gen_repr,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = gen_traverse,
	.weakListOffset = offsetof(KafGenObject, giWeakRefList),
	.iter = kafObject_selfIter,
	.iterNext = gen_iterNext,
	//.methods = _genMethods_,
	//.members = gen_memberlist,
	//.getSet = gen_getsetlist,
	//.finalize = _kafGen_finalize,
};

static KafObject* make_gen(KafTypeObject* type, KafFunctionObject* func) { // 900
	KafCodeObject* code = (KafCodeObject*)func->code;
	KafIntT slots = _kafFrame_numSlotsForCodeObject(code);
	KafGenObject* gen = KAFOBJECT_GC_NEWVAR(KafGenObject, type, slots);
	if (gen == nullptr) {
		return nullptr;
	}
	gen->giFrameState = KafFrameState_::Frame_Cleared;
	gen->giWeakRefList = nullptr;
	gen->giExcState.excValue = nullptr;
	gen->giExcState.previousItem = nullptr;
	gen->giName = KAF_NEWREF(func->name);
	gen->giQualname = KAF_NEWREF(func->qualname);
	KAFOBJECT_GC_TRACK(gen);
	return (KafObject*)gen;
}

static KafObject* compute_crOrigin(KafIntT, KafInterpreterFrame*); // 922

KafObject* _kaf_makeCoro(KafFunctionObject* _func) { // 924
	KafIntT coro_flags = ((KafCodeObject*)_func->code)->flags &
		(CO_GENERATOR | CO_COROUTINE | CO_ASYNC_GENERATOR);
	if (coro_flags == CO_GENERATOR) {
		return make_gen(&_kafGenType_, _func);
	}
	if (coro_flags == CO_ASYNC_GENERATOR) {
		KafAsyncGenObject* ag{};
		ag = (KafAsyncGenObject*)make_gen(&_kafAsyncGenType_, _func);
		if (ag == nullptr) {
			return nullptr;
		}
		ag->agOriginOrFinalizer = nullptr;
		ag->agClosed = 0;
		ag->agHooksInited = 0;
		ag->agRunningAsync = 0;
		return (KafObject*)ag;
	}

	KafObject* coro = make_gen(&_kafCoroType_, _func);
	if (!coro) {
		return nullptr;
	}
	KafThread* thread = _kafThread_get();
	KafIntT originDepth = thread->coroutineOriginTrackingDepth;

	if (originDepth == 0) {
		((KafCoroObject*)coro)->crOriginOrFinalizer = nullptr;
	}
	else {
		KafInterpreterFrame* frame = thread->currentFrame;
		frame = _kafFrame_getFirstComplete(frame->previous);
		KafObject* cr_origin = compute_crOrigin(originDepth, frame);
		((KafCoroObject*)coro)->crOriginOrFinalizer = cr_origin;
		if (!cr_origin) {
			KAF_DECREF(coro);
			return nullptr;
		}
	}
	return coro;
}






KafTypeObject _kafCoroType_ = { // 1207
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "الإجراء_الفرعي",
	.basicSize = offsetof(KafCoroObject, crIFrame.localsPlus),
	.itemSize = sizeof(KafObject*),
	/* methods */
	//.dealloc = gen_dealloc,
	//&_coroAsAsync_,                             /* tp_as_async */
	//.repr = coro_repr,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = gen_traverse,
	.weakListOffset = offsetof(KafCoroObject, crWeakRefList),
	//.methods = _coroMethods_,
	//.members = _coroMemberList_,
	//.getSet = _coroGetSetList_,
	//.finalize = _kafGen_Finalize,
};







static KafObject* compute_crOrigin(KafIntT _originDepth,
	KafInterpreterFrame* _currentFrame) { // 1354
	KafInterpreterFrame* frame = _currentFrame;
	/* First count how many frames we have */
	KafIntT frameCount = 0;
	for (; frame and frameCount < _originDepth; ++frameCount) {
		frame = _kafFrame_getFirstComplete(frame->previous);
	}

	/* Now collect them */
	KafObject* crOrigin = kafTuple_new(frameCount);
	if (crOrigin == nullptr) {
		return nullptr;
	}
	frame = _currentFrame;
	for (KafIntT i = 0; i < frameCount; ++i) {
		KafCodeObject* code = _kafFrame_getCode(frame);
		KafIntT line = kafUnstable_interpreterFrameGetLine(frame);
		KafObject* frameinfo = kaf_buildValue("OiO", code->filename, line,
			code->name);
		if (!frameinfo) {
			KAF_DECREF(crOrigin);
			return nullptr;
		}
		KAFTUPLE_SET_ITEM(crOrigin, i, frameinfo);
		frame = _kafFrame_getFirstComplete(frame->previous);
	}

	return crOrigin;
}








KafTypeObject _kafAsyncGenType_ = { // 1638
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مولد_متزامن",
	.basicSize = offsetof(KafAsyncGenObject, agIFrame.localsPlus),
	.itemSize = sizeof(KafObject*),
	/* methods */
	//.dealloc = gen_dealloc,
	//&_asyncGenAsAsync_,                        /* tp_as_async */
	//.repr = async_genRepr,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = async_genTraverse,
	.weakListOffset = offsetof(KafAsyncGenObject, agWeakRefList),
	//.methods = _asyncGenMethods_,
	//.members = _asyncGenMemberList_,
	//.getSet = _asyncGenGetSetList_,
	//.finalize = _kafGen_finalize,
};
