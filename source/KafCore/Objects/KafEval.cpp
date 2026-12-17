#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Audit.h"
#include "KafCore_Backoff.h"
#include "KafCore_Call.h"
#include "KafCore_Cell.h"
#include "KafCore_Eval.h"
#include "KafCore_Code.h"

#include "KafCore_Function.h"
#include "KafCore_Instruments.h"
#include "KafCore_Intrinsics.h"
#include "KafCore_Long.h"
#include "KafCore_ModuleObject.h"
#include "KafCore_Object.h"
#include "KafCore_OpcodeMetaData.h"
#include "KafCore_Optimizer.h"
#include "KafCore_OpcodeUtils.h"
#include "KafCore_Errors.h"

#include "KafCore_State.h"
#include "KafCore_SetObject.h"
#include "KafCore_SliceObject.h"

#include "KafCore_Dict.h"

#include "KafCore_Frame.h"

#include "Opcode.h"



// 62
#undef KAF_IS_TYPE
#define KAF_IS_TYPE(_ob, _type) \
    (KAFOBJECT_CAST(_ob)->type == _type)

#undef KAF_XDECREF
#define KAF_XDECREF(_arg) \
    do { \
        KafObject *xop = KAFOBJECT_CAST(_arg); \
        if (xop != nullptr) { \
            KAF_DECREF(xop); \
        } \
    } while (0)

 // 107
#undef KAF_DECREF
#define KAF_DECREF(_arg) \
    do { \
        KafObject *op = KAFOBJECT_CAST(_arg); \
        uint32_t local = kafAtomic_loadUint32Relaxed(&op->refLocal); \
        if (local == KAF_IMMORTAL_REFCNT_LOCAL) { \
            break; \
        } \
        if (kaf_isOwnedByCurrentThread(op)) { \
            local--; \
            kafAtomic_storeUint32Relaxed(&op->refLocal, local); \
            if (local == 0) { \
                kaf_mergeZeroLocalRefcount(op); \
            } \
        } \
        else { \
            kaf_decRefShared(op); \
        } \
    } while (0)







static KafIntT get_exceptionHandler(KafCodeObject*, KafIntT, KafIntT*, KafIntT*, KafIntT*); // 277
static KafInterpreterFrame* _kafEval_framePushAndInitEx(KafThread*, KafStackRef, KafObject*,
	KafSizeT, KafObject*, KafObject*, KafInterpreterFrame*); // 279


KafIntT _kaf_checkRecursiveCall(KafThread* _thread, const char* _where) { // 305
#ifdef USE_STACKCHECK
	if (kafOS_checkStack()) {
		++_thread->cppRecursionRemaining;
		kafErr_setString(_thread, _kafExcMemoryError_, "Stack overflow");
		return -1;
	}
#endif
	if (_thread->recursionHeadroom) {
		if (_thread->cppRecursionRemaining < -50) {
			//kaf_fatalError("Cannot recover from stack overflow.");
		}
	}
	else {
		if (_thread->cppRecursionRemaining <= 0) {
			_thread->recursionHeadroom++;
			//kafErr_format(_thread, _kafExcRecursionError_,
			//	"maximum recursion depth exceeded%s",
			//	where);
			_thread->recursionHeadroom--;
			++_thread->cppRecursionRemaining;
			return -1;
		}
	}
	return 0;
}


const BinaryFunc _kafEvalBinaryOps_[] = { // 307
	kafNumber_add, // NB_ADD
	kafNumber_and, // NB_AND
	kafNumber_floorDivide, // NB_FLOOR_DIVIDE
	kafNumber_lshift, // NB_LSHIFT
	nullptr, // kafNumber_matrixMultiply, // NB_MATRIX_MULTIPLY
	kafNumber_multiply, // NB_MULTIPLY
	kafNumber_remainder, // NB_REMAINDER
	kafNumber_or, // NB_OR
	_kafNumber_powerNoMod, // NB_POWER
	kafNumber_rshift, // NB_RSHIFT
	kafNumber_subtract, // NB_SUBTRACT
	kafNumber_trueDivide, // NB_TRUE_DIVIDE
	kafNumber_xor, // NB_XOR
	kafNumber_inPlaceAdd, // NB_INPLACE_ADD
	kafNumber_inPlaceAnd, // NB_INPLACE_AND
	kafNumber_inPlaceFloorDivide, // NB_INPLACE_FLOOR_DIVIDE
	kafNumber_inPlaceLshift, // NB_INPLACE_LSHIFT
	nullptr, // kafNumber_inPlaceMatrixMultiply, // NB_INPLACE_MATRIX_MULTIPLY
	kafNumber_inPlaceMultiply, // NB_INPLACE_MULTIPLY
	kafNumber_inPlaceRemainder, // NB_INPLACE_REMAINDER
	kafNumber_inPlaceOr, // NB_INPLACE_OR
	_kafNumber_inPlacePowerNoMod, // NB_INPLACE_POWER
	kafNumber_inPlaceRshift, // NB_INPLACE_RSHIFT
	kafNumber_inPlaceSubtract, // NB_INPLACE_SUBTRACT
	kafNumber_inPlaceTrueDivide, // NB_INPLACE_TRUE_DIVIDE
	kafNumber_inPlaceXor, // NB_INPLACE_XOR
};


const KafSpecialMethod _kafSpecialMethods_[] = { // 378
	/*SPECIAL___ENTER__*/ {
		.name = &KAF_STR(__enter__),
		.error = "الكائن '%.200s' لا يدعم "
		"مدير السياق (الوظيفة __ادخل__ مفقودة)",
	},
	/*SPECIAL___EXIT__*/ {
			.name = &KAF_STR(__exit__),
			.error = "الكائن '%.200s' لا يدعم "
			"مدير السياق (الوظيفة __اخرج__ مفقودة)",
	},
	///*SPECIAL___AENTER__*/ {
	//		.name = &KAF_STR(__aenter__),
	//		.error = "'%.200s' object does not support the asynchronous "
	//		"context manager protocol (missed __aenter__ method)",
	//},
	///*SPECIAL___AEXIT__*/ {
	//		.name = &KAF_STR(__aexit__),
	//		.error = "'%.200s' object does not support the asynchronous "
	//		"context manager protocol (missed __aexit__ method)",
	//}
};

const KafUSizeT _kafFunctionAttributeOffsets_[] = { // 396 //* kaf
	0,
	offsetof(KafFunctionObject, defaults), // MAKE_FUNCTION_DEFAULTS
	offsetof(KafFunctionObject, kwDefaults), // MAKE_FUNCTION_KWDEFAULTS
	0,
	offsetof(KafFunctionObject, annotations), // MAKE_FUNCTION_ANNOTATIONS
	0,0,0,
	offsetof(KafFunctionObject, closure), // MAKE_FUNCTION_CLOSURE
	0,
	offsetof(KafFunctionObject, annotate), // MAKE_FUNCTION_ANNOTATE
};


static KafIntT do_raise(KafThread*, KafObject*, KafObject*); // 633

KafObject* kafEval_evalCode(KafObject* _co,
	KafObject* _globals, KafObject* _locals) { // 592
	KafThread* thread = _kafThread_get();
	if (_locals == nullptr) {
		_locals = _globals;
	}
	KafObject* builtins = _kafDict_loadBuiltinsFromGlobals(_globals);
	if (builtins == nullptr) {
		return nullptr;
	}
	KafFrameConstructor desc = {
		.globals = _globals,
		.builtins = builtins,
		.name = ((KafCodeObject*)_co)->name,
		.qualname = ((KafCodeObject*)_co)->name,
		.code = _co,
		.defaults = nullptr,
		.kwDefaults = nullptr,
		.closure = nullptr
	};
	KafFunctionObject* func = _kafFunction_fromConstructor(&desc);
	_kaf_decrefBuiltins(builtins);
	if (func == nullptr) {
		return nullptr;
	}
	KafObject* res = _kafEval_vector(thread, func, _locals, nullptr, 0, nullptr);
	KAF_DECREF(func);
	return res;
}



#include "KafEvalMacros.h" // 641

KafIntT _kaf_checkRecursiveCallKaf(KafThread* _thread) { // 643
	if (_thread->recursionHeadroom) {
		if (_thread->kafRecursionRemaining < -50) {
			//kaf_fatalError("Cannot recover from Kaf stack overflow.");
		}
	}
	else {
		if (_thread->kafRecursionRemaining <= 0) {
			_thread->recursionHeadroom++;
			//_kafErr_format(_thread, _kafExcRecursionError_,
			//	"maximum recursion depth exceeded");
			_thread->recursionHeadroom--;
			return -1;
		}
	}
	return 0;
}

static const KafCodeUnit _kafInterpreterTrampolineInstructions_[] = { // 664
	/* Put a NOP at the start, so that the IP points into
	* the code, rather than before it */
	{.op{.code = NOP, .arg = 0 } },
	{.op{.code = INTERPRETER_EXIT, .arg = 0 } },  /* reached on return */
	{.op{.code = NOP, .arg = 0 } },
	{.op{.code = INTERPRETER_EXIT, .arg = 0 } },  /* reached on yield */
	{.op{.code = RESUME, .arg = RESUME_OPARG_DEPTH1_MASK | RESUME_AT_FUNC_START } }
};


KafObject** _kafObjectArray_fromStackRefArray(KafStackRef* _input,
	KafSizeT _nargs, KafObject** _scratch) { // 692
	KafObject** result{};
	if (_nargs > MAX_STACKREF_SCRATCH) {
		// +1 in case KAF_VECTORCALL_ARGUMENTS_OFFSET is set.
		result = (KafObject**)kafMem_dataAlloc((_nargs + 1) * sizeof(KafObject*));
		if (result == nullptr) {
			return nullptr;
		}
		result++;
	}
	else {
		result = _scratch;
	}
	for (KafIntT i = 0; i < _nargs; i++) {
		result[i] = kafStackRef_asKafObjectBorrow(_input[i]);
	}
	return result;
}


void _kafObjectArray_free(KafObject** _array, KafObject** _scratch) { // 713
	if (_array != _scratch) {
		kafMem_dataFree(_array);
	}
}


#define KAF_EVAL_CPP_STACK_UNITS 2 // 724

//  هذه يجب أن تكون في ملف منفصل مع الأوامر
#ifdef TIER_TWO
#error "This file is for Tier 1 only"
#endif
#define TIER_ONE 1



KafObject* KAF_HOT_FUNCTION kafEval_evalFrameDefault(KafThread* _thread,
	KafInterpreterFrame* _frame, KafIntT _throwflag) { // 726

#ifdef KAF_STATS
	KafIntT lastOpcode = 0;
#endif
	uint8_t opcode{};			/* Current opcode */
	KafIntT oparg{};			/* Current opcode argument, if any */
#ifdef LLTRACE
	KafIntT lltrace = 0;
#endif

	KafInterpreterFrame  entryFrame{};

	entryFrame.executable = KAFSTACKREF_NONE;
	entryFrame.instrPtr = (KafCodeUnit*)_kafInterpreterTrampolineInstructions_ + 1;
	entryFrame.stackPointer = entryFrame.localsPlus;
	entryFrame.owner = FrameOwner::FRAME_OWNED_BY_CSTACK;
	entryFrame.returnOffset = 0;
	/* Push frame */
	entryFrame.previous = _thread->currentFrame;
	_frame->previous = &entryFrame;
	_thread->currentFrame = _frame;

	_thread->cppRecursionRemaining -= (KAF_EVAL_CPP_STACK_UNITS - 1);
	if (_kaf_enterRecursiveCallThread(_thread, "")) {
		_thread->cppRecursionRemaining--;
		_thread->kafRecursionRemaining--;
		goto exit_unwind;
	}

	if (_throwflag) {
		if (_kaf_enterRecursiveKaf(_thread)) {
			goto exit_unwind;
		}
		_kaf_instrument(_kafFrame_getCode(_frame), _thread->interpreter);
		//monitor_throw(_thread, _frame, _frame->instrPtr);
		goto resume_with_error;
	}


	KafCodeUnit* nextInstr;
	KafStackRef* stackPointer;



start_frame:
	if (_kaf_enterRecursiveKaf(_thread)) {
		goto exit_unwind;
	}

	nextInstr = _frame->instrPtr;
resume_frame:
	stackPointer = _kafFrame_getStackPointer(_frame);

	//#ifdef LLTRACE
	//	lltrace = maybe_lltrace_resume_frame(frame, &entry_frame, GLOBALS());
	//	if (lltrace < 0) {
	//		goto exit_unwind;
	//	}
	//#endif

	DISPATCH();

	{
		/* Start instructions */
	#if !USE_COMPUTED_GOTOS
		dispatch_opcode :
		switch (opcode)
		#endif
		{
			TARGET(CACHE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				//KAF_FATALERROR("Executing a cache.");
				printf("Executing a cache. error\n");
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BINARY_SLICE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef container{};
				KafStackRef start{};
				KafStackRef stop{};
				KafStackRef res{};
				// _SPECIALIZE_BINARY_SLICE
				{
					// Placeholder until we implement BINARY_SLICE specialization
				#if ENABLE_SPECIALIZATION
					OPCODE_DEFERRED_INC(BINARY_SLICE);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				// _BINARY_SLICE
				{
					stop = stackPointer[-1];
					start = stackPointer[-2];
					container = stackPointer[-3];
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafObject* slice = _kafBuildSlice_consumeRefs(kafStackRef_asKafObjectSteal(start),
						kafStackRef_asKafObjectSteal(stop));
					stackPointer = _kafFrame_getStackPointer(_frame);
					KafObject* resObj{};
					// Can't use ERROR_IF() here, because we haven't
					// DECREF'ed container yet, and we still own slice.
					if (slice == nullptr) {
						resObj = nullptr;
					}
					else {
						stackPointer += -2;
						_kafFrame_setStackPointer(_frame, stackPointer);
						resObj = kafObject_getItem(kafStackRef_asKafObjectBorrow(container), slice);
						stackPointer = _kafFrame_getStackPointer(_frame);
						KAF_DECREF(slice);
						stackPointer += 2;
					}
					KAFSTACKREF_CLOSE(container);
					if (resObj == nullptr) goto pop_3_error;
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				stackPointer[-3] = res;
				stackPointer += -2;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BINARY_SUBSCR) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				PREDICTED(BINARY_SUBSCR);
				KafCodeUnit* thisInstr = nextInstr - 2;
				KafStackRef container{};
				KafStackRef sub{};
				KafStackRef res{};
				// _SPECIALIZE_BINARY_SUBSCR
				{
					sub = stackPointer[-1];
					container = stackPointer[-2];
					//uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_binarySubscr(container, sub, nextInstr);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(BINARY_SUBSCR);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				// _BINARY_SUBSCR
				{
					KafObject* containerObj = kafStackRef_asKafObjectBorrow(container);
					KafObject* subObj = kafStackRef_asKafObjectBorrow(sub);
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafObject* resObj = kafObject_getItem(containerObj, subObj);
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(container);
					KAFSTACKREF_CLOSE(sub);
					if (resObj == nullptr) goto pop_2_error;
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				stackPointer[-2] = res;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BINARY_OP_INPLACE_ADD_UNICODE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				//INSTRUCTION_STATS(BINARY_OP_INPLACE_ADD_UNICODE);
				KafStackRef left{};
				KafStackRef right{};
				// _GUARD_BOTH_UNICODE
				{
					right = stackPointer[-1];
					left = stackPointer[-2];
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					DEOPT_IF(!KAFUSTR_CHECKEXACT(leftObj), BINARY_OP);
					DEOPT_IF(!KAFUSTR_CHECKEXACT(rightObj), BINARY_OP);
				}
				/* Skip 1 cache entry */
				// _BINARY_OP_INPLACE_ADD_UNICODE
				{
				#ifndef NDEBUG
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
				#endif
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					KafIntT nextOpArg;
				#if TIER_ONE
					nextOpArg = nextInstr->op.arg;
				#else
					nextOpArg = CURRENT_OPERAND0();
				#endif
					KafStackRef* targetLocal = &GETLOCAL(nextOpArg);
					DEOPT_IF(!KAFSTACKREF_IS(*targetLocal, left), BINARY_OP);
					KAFSTACKREF_CLOSE(left);
					KafObject* temp = kafStackRef_asKafObjectBorrow(*targetLocal);
					kafUStr_append(&temp, rightObj);
					*targetLocal = KAFSTACKREF_FROMKAFOBJECTSTEAL(temp);
					KAFSTACKREF_CLOSE_SPECIALIZED(right, _kafUStr_exactDealloc);
					if (KAFSTACKREF_ISNULL(*targetLocal)) goto pop_2_error;
				#if TIER_ONE
					// The STORE_FAST is already done. This is done here in tier one,
					// and during trace projection in tier two:
					SKIP_OVER(1);
				#endif
				}
				stackPointer += -2;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(CHECK_EG_MATCH) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef excValueSt{};
				KafStackRef matchTypeSt{};
				KafStackRef rest{};
				KafStackRef match{};
				matchTypeSt = stackPointer[-1];
				excValueSt = stackPointer[-2];
				KafObject* exc_value = kafStackRef_asKafObjectBorrow(excValueSt);
				KafObject* match_type = kafStackRef_asKafObjectBorrow(matchTypeSt);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT err = _kafEval_checkExceptStarTypeValid(_thread, match_type);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (err < 0) {
					KAFSTACKREF_CLOSE(excValueSt);
					KAFSTACKREF_CLOSE(matchTypeSt);
					if (true) goto pop_2_error;
				}
				KafObject* matchObj = nullptr;
				KafObject* restObj = nullptr;
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT res = _kafEval_exceptionGroupMatch(exc_value, match_type,
					&matchObj, &restObj);
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(excValueSt);
				KAFSTACKREF_CLOSE(matchTypeSt);
				if (res < 0) goto pop_2_error;
				if (matchObj == nullptr) goto pop_2_error;
				if (!KAF_ISNONE(matchObj)) {
					stackPointer += -2;
					_kafFrame_setStackPointer(_frame, stackPointer);
					kafErr_setHandledException(matchObj);
					stackPointer = _kafFrame_getStackPointer(_frame);
					stackPointer += 2;
				}
				rest = KAFSTACKREF_FROMKAFOBJECTSTEAL(restObj);
				match = KAFSTACKREF_FROMKAFOBJECTSTEAL(matchObj);
				stackPointer[-2] = rest;
				stackPointer[-1] = match;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(CHECK_EXC_MATCH) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef b{};
				right = stackPointer[-1];
				left = stackPointer[-2];
				KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
				KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT err = _kafEval_checkExceptTypeValid(_thread, rightObj);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (err < 0) {
					KAFSTACKREF_CLOSE(right);
					if (true) goto pop_1_error;
				}
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT res = kafErr_givenExceptionMatches(leftObj, rightObj);
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(right);
				b = res ? KAFSTACKREF_TRUE : KAFSTACKREF_FALSE;
				stackPointer[-1] = b;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(CLEANUP_THROW) {
				KafCodeUnit* const thisInstr = _frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef subIterSt{};
				KafStackRef lastSentValSt{};
				KafStackRef excValueSt{};
				KafStackRef none{};
				KafStackRef value{};
				excValueSt = stackPointer[-1];
				lastSentValSt = stackPointer[-2];
				subIterSt = stackPointer[-3];
				KafObject* excValue = kafStackRef_asKafObjectBorrow(excValueSt);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT matches = kafErr_givenExceptionMatches(excValue, _kafExcStopIteration_);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (matches) {
					none = KAFSTACKREF_NONE;
					value = KAFSTACKREF_FROMKAFOBJECTNEW(((KafStopIterationObject*)excValue)->value);
					KAFSTACKREF_CLOSE(subIterSt);
					KAFSTACKREF_CLOSE(lastSentValSt);
					KAFSTACKREF_CLOSE(excValueSt);
				}
				else {
					_kafFrame_setStackPointer(_frame, stackPointer);
					_kafErr_setRaisedException(_thread, KAF_NEWREF(excValue));
					//monitor_reraise(_thread, _frame, thisInstr);
					stackPointer = _kafFrame_getStackPointer(_frame);
					goto exception_unwind;
				}
				stackPointer[-3] = none;
				stackPointer[-2] = value;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(DELETE_SUBSCR) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef container{};
				KafStackRef sub{};
				sub = stackPointer[-1];
				container = stackPointer[-2];
				/* del container[sub] */
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT err = kafObject_delItem(kafStackRef_asKafObjectBorrow(container),
					kafStackRef_asKafObjectBorrow(sub));
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(container);
				KAFSTACKREF_CLOSE(sub);
				if (err) goto pop_2_error;
				stackPointer += -2;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(END_ASYNC_FOR) {
				KafCodeUnit* const thisInstr = _frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef awaitableSt{};
				KafStackRef excSt{};
				excSt = stackPointer[-1];
				awaitableSt = stackPointer[-2];
				KafObject* exc = kafStackRef_asKafObjectBorrow(excSt);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT matches = kafErr_givenExceptionMatches(exc, _kafExcStopAsyncIteration_);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (matches) {
					KAFSTACKREF_CLOSE(awaitableSt);
					KAFSTACKREF_CLOSE(excSt);
				}
				else {
					KAF_INCREF(exc);
					_kafFrame_setStackPointer(_frame, stackPointer);
					_kafErr_setRaisedException(_thread, exc);
					//monitor_reraise(_thread, _frame, thisInstr);
					stackPointer = _kafFrame_getStackPointer(_frame);
					goto exception_unwind;
				}
				stackPointer += -2;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(END_FOR) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				value = stackPointer[-1];
				KAFSTACKREF_CLOSE(value);
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(END_SEND) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef receiver{};
				KafStackRef value{};
				KafStackRef val{};
				value = stackPointer[-1];
				receiver = stackPointer[-2];
				val = value;
				KAFSTACKREF_CLOSE(receiver);
				stackPointer[-2] = val;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(FORMAT_SIMPLE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				KafStackRef res{};
				value = stackPointer[-1];
				KafObject* valueObj = kafStackRef_asKafObjectBorrow(value);
				/* If value is a UStr object, then we know the result
					* of format(value) is value itself. */
				if (!KAFUSTR_CHECKEXACT(valueObj)) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafObject* resObj = kafObject_format(valueObj, nullptr);
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(value);
					if (resObj == nullptr) goto pop_1_error;
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				else {
					res = value;
				}
				stackPointer[-1] = res;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(FORMAT_WITH_SPEC) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				KafStackRef fmtSpec{};
				KafStackRef res{};
				fmtSpec = stackPointer[-1];
				value = stackPointer[-2];
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* resObj = kafObject_format(kafStackRef_asKafObjectBorrow(value), kafStackRef_asKafObjectBorrow(fmtSpec));
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(value);
				KAFSTACKREF_CLOSE(fmtSpec);
				if (resObj == nullptr) goto pop_2_error;
				res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				stackPointer[-2] = res;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(GET_ITER) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef iterable{};
				KafStackRef iter{};
				iterable = stackPointer[-1];
				/* before: [obj]; after [getiter(obj)] */
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* iterObj = kafObject_getIter(kafStackRef_asKafObjectBorrow(iterable));
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(iterable);
				if (iterObj == nullptr) goto pop_1_error;
				iter = KAFSTACKREF_FROMKAFOBJECTSTEAL(iterObj);
				stackPointer[-1] = iter;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(INTERPRETER_EXIT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef retval{};
				retval = stackPointer[-1];
				/* Restore previous frame and return. */
				_thread->currentFrame = _frame->previous;
				_thread->cppRecursionRemaining += KAF_EVAL_CPP_STACK_UNITS;
				KafObject *result = kafStackRef_asKafObjectSteal(retval);
				stackPointer += -1;
				return result;
			} // ------------------------------------------------------------ //
			TARGET(LOAD_BUILD_CLASS) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef bc{};
				KafObject* bc_o{};
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT err = kafMapping_getOptionalItem(BUILTINS(), &KAF_ID(__buildClass__), &bc_o);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (err < 0) goto error;
				if (bc_o == nullptr) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					//_kafErr_setString(_thread, _kafExcNameError_,
					//	"__buildClass__ not found");
					stackPointer = _kafFrame_getStackPointer(_frame);
					if (true) goto error;
				}
				bc = KAFSTACKREF_FROMKAFOBJECTSTEAL(bc_o);
				stackPointer[0] = bc;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_LOCALS) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef locals{};
				KafObject* l = LOCALS();
				if (l == nullptr) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					_kafErr_setString(_thread, _kafExcSystemError_,
						"قيمة local فارغة");
					stackPointer = _kafFrame_getStackPointer(_frame);
					if (true) goto error;
				}
				locals = KAFSTACKREF_FROMKAFOBJECTNEW(l);
				stackPointer[0] = locals;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(MAKE_FUNCTION) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef codeObjSt{};
				KafStackRef func{};
				codeObjSt = stackPointer[-1];
				KafObject* codeobj = kafStackRef_asKafObjectBorrow(codeObjSt);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafFunctionObject* funcObj = (KafFunctionObject*)
					kafFunction_new(codeobj, GLOBALS());
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(codeObjSt);
				if (funcObj == nullptr) goto pop_1_error;
				_kafFunction_setVersion(
					funcObj, ((KafCodeObject*)codeobj)->version);
				func = KAFSTACKREF_FROMKAFOBJECTSTEAL((KafObject*)funcObj);
				stackPointer[-1] = func;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(NOP) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(POP_EXCEPT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef exc_value{};
				exc_value = stackPointer[-1];
				KafErrStackItem* exc_info = _thread->excInfo;
				_kafFrame_setStackPointer(_frame, stackPointer);
				KAF_XSETREF(exc_info->excValue,
					KAFSTACKREF_IS(exc_value, KAFSTACKREF_NONE)
					? nullptr : kafStackRef_asKafObjectSteal(exc_value));
				stackPointer = _kafFrame_getStackPointer(_frame);
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(POP_TOP) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				value = stackPointer[-1];
				KAFSTACKREF_CLOSE(value);
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(PUSH_EXC_INFO) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef exc{};
				KafStackRef prevExc{};
				KafStackRef newExc{};
				exc = stackPointer[-1];
				KafErrStackItem* excInfo = _thread->excInfo;
				if (excInfo->excValue != nullptr) {
					prevExc = KAFSTACKREF_FROMKAFOBJECTSTEAL(excInfo->excValue);
				}
				else {
					prevExc = KAFSTACKREF_NONE;
				}
				excInfo->excValue = KAFSTACKREF_ASKAFOBJECTNEW(exc);
				newExc = exc;
				stackPointer[-1] = prevExc;
				stackPointer[0] = newExc;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(PUSH_NULL) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef res{};
				res = _kafStackRefNull_;
				stackPointer[0] = res;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(RETURN_GENERATOR) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef res{};
				KafFunctionObject* func = (KafFunctionObject*)kafStackRef_asKafObjectBorrow(_frame->funcObj);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafGenObject* gen = (KafGenObject*)_kaf_makeCoro(func);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (gen == nullptr) goto error;
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafInterpreterFrame* gen_frame = &gen->giIFrame;
				_frame->instrPtr++;
				_kafFrame_copy(_frame, gen_frame);
				gen->giFrameState = KafFrameState_::Frame_Created;
				gen_frame->owner = FrameOwner::FRAME_OWNED_BY_GENERATOR;
				_kaf_leaveRecursiveCallKaf(_thread);
				KafInterpreterFrame* prev = _frame->previous;
				_kafThreadState_popFrame(_thread, _frame);
				_frame = _thread->currentFrame = prev;
				LOAD_IP(_frame->returnOffset);
				stackPointer = _kafFrame_getStackPointer(_frame);
				res = KAFSTACKREF_FROMKAFOBJECTSTEAL((KafObject*)gen);
				//LLTRACE_RESUME_FRAME();
				stackPointer[0] = res;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(RETURN_VALUE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef retval{};
				KafStackRef res{};
				retval = stackPointer[-1];
				KafStackRef temp = retval;
				stackPointer += -1;
				_kafFrame_setStackPointer(_frame, stackPointer);
				_kaf_leaveRecursiveCallKaf(_thread);
				KafInterpreterFrame* dying = _frame;
				_frame = _thread->currentFrame = dying->previous;
				_kafEval_frameClearAndPop(_thread, dying);
				stackPointer = _kafFrame_getStackPointer(_frame);
				LOAD_IP(_frame->returnOffset);
				res = temp;
				//LLTRACE_RESUME_FRAME();
				stackPointer[0] = res;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(STORE_SUBSCR) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				PREDICTED(STORE_SUBSCR);
				KafCodeUnit* thisInstr = nextInstr - 2;
				KafStackRef container{};
				KafStackRef sub{};
				KafStackRef v{};
				// _SPECIALIZE_STORE_SUBSCR
				{
					sub = stackPointer[-1];
					container = stackPointer[-2];
					//uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_storeSubscr(container, sub, nextInstr);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(STORE_SUBSCR);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				// _STORE_SUBSCR
				{
					v = stackPointer[-3];
					/* container[sub] = v */
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafIntT err = kafObject_setItem(kafStackRef_asKafObjectBorrow(container),
						kafStackRef_asKafObjectBorrow(sub), kafStackRef_asKafObjectBorrow(v));
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(v);
					KAFSTACKREF_CLOSE(container);
					KAFSTACKREF_CLOSE(sub);
					if (err) goto pop_3_error;
				}
				stackPointer += -3;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(TO_BOOL) {
				_frame->instrPtr = nextInstr;
				nextInstr += 4;
				PREDICTED(TO_BOOL);
				KafCodeUnit* const thisInstr = nextInstr - 4;
				KafStackRef value{};
				KafStackRef res{};
				// _SPECIALIZE_TO_BOOL
				{
					value = stackPointer[-1];
					//uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_toBool(value, nextInstr);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(TO_BOOL);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				/* Skip 2 cache entries */
				// _TO_BOOL
				{
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafIntT err = kafObject_isTrue(kafStackRef_asKafObjectBorrow(value));
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(value);
					if (err < 0) goto pop_1_error;
					err ? res = KAFSTACKREF_TRUE : res = KAFSTACKREF_FALSE;
				}
				stackPointer[-1] = res;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(UNARY_NEGATIVE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				KafStackRef res{};
				value = stackPointer[-1];
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* resObj = kafNumber_negative(kafStackRef_asKafObjectBorrow(value));
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(value);
				if (resObj == nullptr) goto pop_1_error;
				res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				stackPointer[-1] = res;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(UNARY_NOT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				KafStackRef res{};
				value = stackPointer[-1];
				KAFSTACKREF_IS(value, KAFSTACKREF_FALSE)
					? res = KAFSTACKREF_TRUE : res = KAFSTACKREF_FALSE;
				stackPointer[-1] = res;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(WITH_EXCEPT_START) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				//INSTRUCTION_STATS(WITH_EXCEPT_START);
				KafStackRef exit_func{};
				KafStackRef exit_self{};
				KafStackRef lasti{};
				KafStackRef val{};
				KafStackRef res{};
				val = stackPointer[-1];
				lasti = stackPointer[-3];
				exit_self = stackPointer[-4];
				exit_func = stackPointer[-5];
				KafObject *exc{}, * tb{};
				KafObject *val_o = kafStackRef_asKafObjectBorrow(val);
				KafObject *exit_func_o = kafStackRef_asKafObjectBorrow(exit_func);
				exc = KAFEXCEPTIONINSTANCE_CLASS(val_o);
				tb = kafException_getTraceback(val_o);
				if (tb == nullptr) {
					tb = KAF_NONE;
				}
				else {
					KAF_DECREF(tb);
				}
				KafObject *stack[5] = {nullptr, kafStackRef_asKafObjectBorrow(exit_self), exc, val_o, tb};
				KafIntT has_self = !KAFSTACKREF_ISNULL(exit_self);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* res_o = kafObject_vectorCall(exit_func_o, stack + 2 - has_self,
					(3 + has_self) | KAF_VECTORCALL_ARGUMENTS_OFFSET, nullptr);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (res_o == nullptr) goto error;
				res = KAFSTACKREF_FROMKAFOBJECTSTEAL(res_o);
				stackPointer[0] = res;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BINARY_OP) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				PREDICTED(BINARY_OP);
				KafCodeUnit* thisInstr = nextInstr - 2;
				KafStackRef lhs{};
				KafStackRef rhs{};
				KafStackRef res{};
				// _SPECIALIZE_BINARY_OP
				{
					rhs = stackPointer[-1];
					lhs = stackPointer[-2];
					uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION_FT
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_binaryOp(lhs, rhs, nextInstr, oparg, LOCALS_ARRAY);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					//OPCODE_DEFERRED_INC(BINARY_OP);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION_FT */
				}
				// _BINARY_OP
				{
					KafObject* lhsObj = kafStackRef_asKafObjectBorrow(lhs);
					KafObject* rhsObj = kafStackRef_asKafObjectBorrow(rhs);
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafObject* resObj = _kafEvalBinaryOps_[oparg](lhsObj, rhsObj);
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(lhs);
					KAFSTACKREF_CLOSE(rhs);
					if (resObj == nullptr) goto pop_2_error;
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				stackPointer[-2] = res;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BUILD_LIST) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef* values{};
				KafStackRef list{};
				values = &stackPointer[-oparg];
				KafObject* listObj = _kafList_fromStackRefSteal(values, oparg);
				if (listObj == nullptr) {
					stackPointer += -oparg;
					goto error;
				}
				list = KAFSTACKREF_FROMKAFOBJECTSTEAL(listObj);
				stackPointer[-oparg] = list;
				stackPointer += 1 - oparg;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BUILD_MAP) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef* values{};
				KafStackRef map{};
				values = &stackPointer[-oparg * 2];
				STACKREFS_TO_KAFOBJECTS(values, oparg * 2, valuesObj);
				if (CONVERSION_FAILED(valuesObj)) {
					for (KafIntT _i = oparg * 2; --_i >= 0;) {
						KAFSTACKREF_CLOSE(values[_i]);
					}
					if (true) {
						stackPointer += -oparg * 2;
						goto error;
					}
				}
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* mapObj = _kafDict_fromItems(
					valuesObj, 2, valuesObj + 1, 2, oparg);
				stackPointer = _kafFrame_getStackPointer(_frame);
				STACKREFS_TO_KAFOBJECTS_CLEANUP(valuesObj);
				for (KafIntT _i = oparg * 2; --_i >= 0;) {
					KAFSTACKREF_CLOSE(values[_i]);
				}
				if (mapObj == nullptr) {
					stackPointer += -oparg * 2;
					goto error;
				}
				map = KAFSTACKREF_FROMKAFOBJECTSTEAL(mapObj);
				stackPointer[-oparg * 2] = map;
				stackPointer += 1 - oparg * 2;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BUILD_SET) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef* values{};
				KafStackRef set{};
				values = &stackPointer[-oparg];
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* setObj = kafSet_new(nullptr);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (setObj == nullptr) {
					for (KafIntT _i = oparg; --_i >= 0;) {
						KAFSTACKREF_CLOSE(values[_i]);
					}
					{
						stackPointer += -oparg;
						goto error;
					}
				}
				KafIntT err = 0;
				for (KafIntT i = 0; i < oparg; i++) {
					if (err == 0) {
						_kafFrame_setStackPointer(_frame, stackPointer);
						err = kafSet_add(setObj, kafStackRef_asKafObjectBorrow(values[i]));
						stackPointer = _kafFrame_getStackPointer(_frame);
					}
					KAFSTACKREF_CLOSE(values[i]);
				}
				if (err != 0) {
					KAF_DECREF(setObj);
					{
						stackPointer += -oparg;
						goto error;
					}
				}
				set = KAFSTACKREF_FROMKAFOBJECTSTEAL(setObj);
				stackPointer[-oparg] = set;
				stackPointer += 1 - oparg;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BUILD_STRING) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef* pieces{};
				KafStackRef str{};
				pieces = &stackPointer[-oparg];
				STACKREFS_TO_KAFOBJECTS(pieces, oparg, piecesO);
				if (CONVERSION_FAILED(piecesO)) {
					for (KafIntT _i = oparg; --_i >= 0;) {
						KAFSTACKREF_CLOSE(pieces[_i]);
					}
					if (true) {
						stackPointer += -oparg;
						goto error;
					}
				}
				KafObject* strO = kafUStr_joinArray(&KAF_STR(Empty), piecesO, oparg);
				STACKREFS_TO_KAFOBJECTS_CLEANUP(piecesO);
				for (KafIntT _i = oparg; --_i >= 0;) {
					KAFSTACKREF_CLOSE(pieces[_i]);
				}
				if (strO == nullptr) {
					stackPointer += -oparg;
					goto error;
				}
				str = KAFSTACKREF_FROMKAFOBJECTSTEAL(strO);
				stackPointer[-oparg] = str;
				stackPointer += 1 - oparg;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BUILD_TUPLE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef* values{};
				KafStackRef tup{};
				values = &stackPointer[-oparg];
				KafObject* tupObj = _kafTuple_fromStackRefSteal(values, oparg);
				if (tupObj == nullptr) {
					stackPointer += -oparg;
					goto error;
				}
				tup = KAFSTACKREF_FROMKAFOBJECTSTEAL(tupObj);
				stackPointer[-oparg] = tup;
				stackPointer += 1 - oparg;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(CALL) {
				_frame->instrPtr = nextInstr;
				nextInstr += 4;
				PREDICTED(CALL);
				KafCodeUnit* thisInstr = nextInstr - 4;
				KafStackRef* callable{};
				KafStackRef* selfOrNull{};
				KafStackRef* args{};
				KafStackRef* func{};
				KafStackRef* maybeSelf{};
				KafStackRef res{};
				// _SPECIALIZE_CALL
				{
					selfOrNull = &stackPointer[-1 - oparg];
					callable = &stackPointer[-2 - oparg];
					//uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_call(callable[0], nextInstr, oparg + !KAFSTACKREF_ISNULL(self_or_null[0]));
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(CALL);
					ADVANCE_ADAPTIVE_COUNTER(this_instr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				/* Skip 2 cache entries */
				// _MAYBE_EXPAND_METHOD
				{
					args = &stackPointer[-oparg];
					func = &stackPointer[-2 - oparg];
					maybeSelf = &stackPointer[-1 - oparg];
					if (KAFSTACKREF_TYPE(callable[0]) == &_kafMethodType_ and KAFSTACKREF_ISNULL(selfOrNull[0])) {
						KafObject* callableObj = kafStackRef_asKafObjectBorrow(callable[0]);
						KafObject* self = ((KafMethodObject*)callableObj)->self;
						maybeSelf[0] = KAFSTACKREF_FROMKAFOBJECTNEW(self);
						KafObject* method = ((KafMethodObject*)callableObj)->func;
						KafStackRef temp = callable[0];
						func[0] = KAFSTACKREF_FROMKAFOBJECTNEW(method);
						KAFSTACKREF_CLOSE(temp);
					}
				}
				// _DO_CALL
				{
					args = &stackPointer[-oparg];
					selfOrNull = &stackPointer[-1 - oparg];
					callable = &stackPointer[-2 - oparg];
					KafObject* callableObj = kafStackRef_asKafObjectBorrow(callable[0]);
					// oparg counts all of the args, but *not* self:
					KafIntT totalArgs = oparg;
					if (!KAFSTACKREF_ISNULL(selfOrNull[0])) {
						args--;
						totalArgs++;
					}
					// Check if the call can be inlined or not
					if (KAF_TYPE(callableObj) == &_kafFunctionType_ and
						_thread->interpreter->evalFrame == nullptr and
						((KafFunctionObject*)callableObj)->vectorCall == kafFunction_vectorCall) {
						KafIntT codeFlags = ((KafCodeObject*)KAFFUNCTION_GET_CODE(callableObj))->flags;
						KafObject* locals = codeFlags & CO_OPTIMIZED ? nullptr : KAF_NEWREF(KAFFUNCTION_GET_GLOBALS(callableObj));
						_kafFrame_setStackPointer(_frame, stackPointer);
						KafInterpreterFrame* newFrame = _kafEval_framePushAndInit(
							_thread, callable[0], locals,
							args, totalArgs, nullptr, _frame);
						stackPointer = _kafFrame_getStackPointer(_frame);
						// Manipulate stack directly since we leave using DISPATCH_INLINED().
						stackPointer += -2 - oparg;
						// The frame has stolen all the arguments from the stack,
						// so there is no need to clean them up.
						if (newFrame == nullptr) {
							goto error;
						}
						_frame->returnOffset = 4;
						DISPATCH_INLINED(newFrame);
					}
					/* Callable is not a normal Kaf function */
					STACKREFS_TO_KAFOBJECTS(args, totalArgs, argsObj);
					if (CONVERSION_FAILED(argsObj)) {
						KAFSTACKREF_CLOSE(callable[0]);
						for (KafIntT i = 0; i < totalArgs; i++) {
							KAFSTACKREF_CLOSE(args[i]);
						}
						if (true) {
							stackPointer += -2 - oparg;
							goto error;
						}
					}
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafObject* resObj = kafObject_vectorCall(
						callableObj, argsObj,
						totalArgs | KAF_VECTORCALL_ARGUMENTS_OFFSET,
						nullptr);
					stackPointer = _kafFrame_getStackPointer(_frame);
					STACKREFS_TO_KAFOBJECTS_CLEANUP(argsObj);
					if (opcode == INSTRUMENTED_CALL) {
						KafObject* arg = totalArgs == 0 ?
							&_kafInstrumentationMissing_ : kafStackRef_asKafObjectBorrow(args[0]);
						if (resObj == nullptr) {
							_kafFrame_setStackPointer(_frame, stackPointer);
							//_kafCall_instrumentationExc2(
							//	_thread, KAF_MONITORING_EVENT_C_RAISE,
							//	_frame, this_instr, callable_o, arg);
							stackPointer = _kafFrame_getStackPointer(_frame);
						}
						else {
							_kafFrame_setStackPointer(_frame, stackPointer);
							//KafIntT err = _kafCall_instrumentation2Args(
							//	_thread, KAF_MONITORING_EVENT_C_RETURN,
							//	_frame, this_instr, callable_o, arg);
							//if (err < 0) {
							//	KAF_CLEAR(res_o);
							//}
							stackPointer = _kafFrame_getStackPointer(_frame);
						}
					}
					KAFSTACKREF_CLOSE(callable[0]);
					for (KafIntT i = 0; i < totalArgs; i++) {
						KAFSTACKREF_CLOSE(args[i]);
					}
					if (resObj == nullptr) {
						stackPointer += -2 - oparg;
						goto error;
					}
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				// _CHECK_PERIODIC
				{
					//KAF_CHECK_EMSCRIPTEN_SIGNALS_PERIODICALLY();
					QSBR_QUIESCENT_STATE(_thread);
					if (kafAtomic_loadUintptrRelaxed(&_thread->evalBreaker) & KAF_EVAL_EVENTS_MASK) {
						stackPointer[-2 - oparg] = res;
						stackPointer += -1 - oparg;
						_kafFrame_setStackPointer(_frame, stackPointer);
						//KafIntT err = _kaf_handlePending(_thread);
						stackPointer = _kafFrame_getStackPointer(_frame);
						//if (err != 0) goto error;
						stackPointer += 1 + oparg;
					}
				}
				stackPointer[-2 - oparg] = res;
				stackPointer += -1 - oparg;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(CALL_FUNCTION_EX) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				PREDICTED(CALL_FUNCTION_EX);
				KafCodeUnit* const thisInstr = nextInstr - 1;
				(void)thisInstr;
				KafStackRef func{};
				KafStackRef callargs{};
				KafStackRef kwargs_in = _kafStackRefNull_;
				KafStackRef tuple{};
				KafStackRef kwargs_out = _kafStackRefNull_;
				KafStackRef func_st{};
				KafStackRef callargs_st{};
				KafStackRef kwargs_st = _kafStackRefNull_;
				KafStackRef result{};
				// _MAKE_CALLARGS_A_TUPLE
				{
					if (oparg & 1) { kwargs_in = stackPointer[-(oparg & 1)]; }
					callargs = stackPointer[-1 - (oparg & 1)];
					func = stackPointer[-3 - (oparg & 1)];
					KafObject* callargs_o = kafStackRef_asKafObjectBorrow(callargs);
					if (KAFTUPLE_CHECKEXACT(callargs_o)) {
						tuple = callargs;
					}
					else {
						_kafFrame_setStackPointer(_frame, stackPointer);
						KafIntT err = _kafCheck_argsIterable(_thread, kafStackRef_asKafObjectBorrow(func), callargs_o);
						stackPointer = _kafFrame_getStackPointer(_frame);
						if (err < 0) {
							goto error;
						}
						_kafFrame_setStackPointer(_frame, stackPointer);
						KafObject* tuple_o = kafSequence_tuple(callargs_o);
						stackPointer = _kafFrame_getStackPointer(_frame);
						if (tuple_o == nullptr) {
							goto error;
						}
						KAFSTACKREF_CLOSE(callargs);
						tuple = KAFSTACKREF_FROMKAFOBJECTSTEAL(tuple_o);
					}
					kwargs_out = kwargs_in;
				}
				// _DO_CALL_FUNCTION_EX
				{
					kwargs_st = kwargs_out;
					callargs_st = tuple;
					func_st = func;
					KafObject* func = kafStackRef_asKafObjectBorrow(func_st);
					KafObject* callargs = kafStackRef_asKafObjectBorrow(callargs_st);
					KafObject* kwargs = kafStackRef_asKafObjectBorrow(kwargs_st);
					// DICT_MERGE is called before this opcode if there are kwargs.
					// It converts all dict subtypes in kwargs into regular dicts.
					KafObject* resultObj{};
					if (opcode == INSTRUMENTED_CALL_FUNCTION_EX) {
						KafObject* arg = KAFTUPLE_GET_SIZE(callargs) > 0 ?
							KAFTUPLE_GET_ITEM(callargs, 0) : &_kafInstrumentationMissing_;
						stackPointer[-1 - (oparg & 1)] = callargs_st;
						if (oparg & 1) stackPointer[-(oparg & 1)] = kwargs_st;
						_kafFrame_setStackPointer(_frame, stackPointer);
						//KafIntT err = _kaf_callInstrumentation2args(
						//	_thread, KAF_MONITORING_EVENT_CALL,
						//	_frame, thisInstr, func, arg);
						stackPointer = _kafFrame_getStackPointer(_frame);
						//if (err) {
						//	goto error;
						//}
						_kafFrame_setStackPointer(_frame, stackPointer);
						resultObj = kafObject_call(func, callargs, kwargs);
						stackPointer = _kafFrame_getStackPointer(_frame);
						if (!KAFFUNCTION_CHECK(func) and !KAFMETHOD_CHECK(func)) {
							if (resultObj == nullptr) {
								_kafFrame_setStackPointer(_frame, stackPointer);
								//_kaf_callInstrumentationExc2(
								//	_thread, KAF_MONITORING_EVENT_CPP_RAISE,
								//	_frame, thisInstr, func, arg);
								stackPointer = _kafFrame_getStackPointer(_frame);
							}
							else {
								_kafFrame_setStackPointer(_frame, stackPointer);
								//KafIntT err = _kaf_callInstrumentation2args(
								//	_thread, KAF_MONITORING_EVENT_C_RETURN,
								//	_frame, thisInstr, func, arg);
								//stackPointer = _kafFrame_getStackPointer(_frame);
								//if (err < 0) {
								//	KAF_CLEAR(resultObj);
								//}
							}
						}
					}
					else {
						if (KAF_TYPE(func) == &_kafFunctionType_ and
							_thread->interpreter->evalFrame == nullptr and
							((KafFunctionObject*)func)->vectorCall == kafFunction_vectorCall) {
							KafSizeT nargs = KAFTUPLE_GET_SIZE(callargs);
							KafIntT code_flags = ((KafCodeObject*)KAFFUNCTION_GET_CODE(func))->flags;
							KafObject* locals = code_flags & CO_OPTIMIZED ? nullptr : KAF_NEWREF(KAFFUNCTION_GET_GLOBALS(func));
							stackPointer[-1 - (oparg & 1)] = callargs_st;
							if (oparg & 1) stackPointer[-(oparg & 1)] = kwargs_st;
							_kafFrame_setStackPointer(_frame, stackPointer);
							KafInterpreterFrame* new_frame = _kafEval_framePushAndInitEx(
								_thread, func_st, locals,
								nargs, callargs, kwargs, _frame);
							stackPointer = _kafFrame_getStackPointer(_frame);
							// Need to sync the stack since we exit with DISPATCH_INLINED.
							stackPointer += -3 - (oparg & 1);
							if (new_frame == nullptr) {
								goto error;
							}
							_frame->returnOffset = 1;
							DISPATCH_INLINED(new_frame);
						}
						stackPointer[-1 - (oparg & 1)] = callargs_st;
						if (oparg & 1) stackPointer[-(oparg & 1)] = kwargs_st;
						_kafFrame_setStackPointer(_frame, stackPointer);
						resultObj = kafObject_call(func, callargs, kwargs);
						stackPointer = _kafFrame_getStackPointer(_frame);
					}
					_kafFrame_setStackPointer(_frame, stackPointer);
					KAFSTACKREF_XCLOSE(kwargs_st);
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(callargs_st);
					KAFSTACKREF_CLOSE(func_st);
					if (resultObj == nullptr) {
						stackPointer += -3 - (oparg & 1);
						goto error;
					}
					result = KAFSTACKREF_FROMKAFOBJECTSTEAL(resultObj);
				}
				// _CHECK_PERIODIC
				{
					//_KAF_CHECK_EMSCRIPTEN_SIGNALS_PERIODICALLY();
					QSBR_QUIESCENT_STATE(_thread);
					if (kafAtomic_loadUintptrRelaxed(&_thread->evalBreaker) & KAF_EVAL_EVENTS_MASK) {
						stackPointer[-3 - (oparg & 1)] = result;
						stackPointer += -2 - (oparg & 1);
						_kafFrame_setStackPointer(_frame, stackPointer);
						//KafIntT err = _kaf_handlePending(_thread);
						stackPointer = _kafFrame_getStackPointer(_frame);
						//if (err != 0) goto error;
						stackPointer += 2 + (oparg & 1);
					}
				}
				stackPointer[-3 - (oparg & 1)] = result;
				stackPointer += -2 - (oparg & 1);
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(CALL_INTRINSIC_1) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				KafStackRef res{};
				value = stackPointer[-1];
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* resObj = _kafIntrinsicsUnaryFunctions_[oparg].func(_thread, kafStackRef_asKafObjectBorrow(value));
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(value);
				if (resObj == nullptr) goto pop_1_error;
				res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				stackPointer[-1] = res;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(CALL_KW) {
				_frame->instrPtr = nextInstr;
				nextInstr += 4;
				PREDICTED(CALL_KW);
				KafCodeUnit* thisInstr = nextInstr - 4;
				KafStackRef* callable{};
				KafStackRef* selfOrNull{};
				KafStackRef* args{};
				KafStackRef kwnames{};
				KafStackRef kwnames_in{};
				KafStackRef* func{};
				KafStackRef* maybe_self{};
				KafStackRef kwnames_out{};
				KafStackRef res{};
				// _SPECIALIZE_CALL_KW
				{
					selfOrNull = &stackPointer[-2 - oparg];
					callable = &stackPointer[-3 - oparg];
					//uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_callKw(callable[0], nextInstr, oparg + !KAFSTACKREF_ISNULL(self_or_null[0]));
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(CALL_KW);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				/* Skip 2 cache entries */
				// _MAYBE_EXPAND_METHOD_KW
				{
					kwnames_in = stackPointer[-1];
					args = &stackPointer[-1 - oparg];
					func = &stackPointer[-3 - oparg];
					maybe_self = &stackPointer[-2 - oparg];
					if (KAFSTACKREF_TYPE(callable[0]) == &_kafMethodType_ and KAFSTACKREF_ISNULL(selfOrNull[0])) {
						KafObject* callable_o = kafStackRef_asKafObjectBorrow(callable[0]);
						KafObject* self = ((KafMethodObject*)callable_o)->self;
						maybe_self[0] = KAFSTACKREF_FROMKAFOBJECTNEW(self);
						KafObject* method = ((KafMethodObject*)callable_o)->func;
						KafStackRef temp = callable[0];
						func[0] = KAFSTACKREF_FROMKAFOBJECTNEW(method);
						KAFSTACKREF_CLOSE(temp);
					}
					kwnames_out = kwnames_in;
				}
				// _DO_CALL_KW
				{
					kwnames = kwnames_out;
					args = &stackPointer[-1 - oparg];
					selfOrNull = &stackPointer[-2 - oparg];
					callable = &stackPointer[-3 - oparg];
					KafObject* callableObj = kafStackRef_asKafObjectBorrow(callable[0]);
					KafObject* kwNamesObj = kafStackRef_asKafObjectBorrow(kwnames);
					// oparg counts all of the args, but *not* self:
					KafIntT totalArgs = oparg;
					if (!KAFSTACKREF_ISNULL(selfOrNull[0])) {
						args--;
						totalArgs++;
					}
					KafIntT positionalArgs = totalArgs - (KafIntT)KAFTUPLE_GET_SIZE(kwNamesObj);
					// Check if the call can be inlined or not
					if (KAF_TYPE(callableObj) == &_kafFunctionType_ and
						_thread->interpreter->evalFrame == nullptr and
						((KafFunctionObject*)callableObj)->vectorCall == kafFunction_vectorCall) {
						KafIntT code_flags = ((KafCodeObject*)KAFFUNCTION_GET_CODE(callableObj))->flags;
						KafObject* locals = code_flags & CO_OPTIMIZED ? nullptr : KAF_NEWREF(KAFFUNCTION_GET_GLOBALS(callableObj));
						stackPointer[-1] = kwnames;
						_kafFrame_setStackPointer(_frame, stackPointer);
						KafInterpreterFrame* new_frame = _kafEval_framePushAndInit(
							_thread, callable[0], locals,
							args, positionalArgs, kwNamesObj, _frame);
						stackPointer = _kafFrame_getStackPointer(_frame);
						KAFSTACKREF_CLOSE(kwnames);
						// Sync stack explicitly since we leave using DISPATCH_INLINED().
						stackPointer += -3 - oparg;
						// The frame has stolen all the arguments from the stack,
						// so there is no need to clean them up.
						if (new_frame == nullptr) {
							goto error;
						}
						_frame->returnOffset = 4;
						DISPATCH_INLINED(new_frame);
					}
					/* Callable is not a normal Kaf function */
					STACKREFS_TO_KAFOBJECTS(args, totalArgs, argsObj);
					if (CONVERSION_FAILED(argsObj)) {
						KAFSTACKREF_CLOSE(callable[0]);
						KAFSTACKREF_CLOSE(selfOrNull[0]);
						for (KafIntT _i = oparg; --_i >= 0;) {
							KAFSTACKREF_CLOSE(args[_i]);
						}
						KAFSTACKREF_CLOSE(kwnames);
						if (true) {
							stackPointer += -3 - oparg;
							goto error;
						}
					}
					stackPointer[-1] = kwnames;
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafObject* resObj = kafObject_vectorCall(
						callableObj, argsObj,
						positionalArgs | KAF_VECTORCALL_ARGUMENTS_OFFSET,
						kwNamesObj);
					stackPointer = _kafFrame_getStackPointer(_frame);
					STACKREFS_TO_KAFOBJECTS_CLEANUP(argsObj);
					if (opcode == INSTRUMENTED_CALL_KW) {
						KafObject* arg = totalArgs == 0 ?
							&_kafInstrumentationMissing_ : kafStackRef_asKafObjectBorrow(args[0]);
						//if (resObj == nullptr) {
						// _kafFrame_setStackPointer(_frame, stackPointer);
						//	_kafCall_instrumentationExc2(
						//		_thread, KAF_MONITORING_EVENT_CPP_RAISE,
						//		_frame, thisInstr, callableObj, arg);
						// stackPointer = _kafFrame_getStackPointer(_frame);
						//}
						//else {
						// _kafFrame_setStackPointer(_frame, stackPointer);
						//	KafIntT err = _kafCall_instrumentation2Args(
						//		_thread, KAF_MONITORING_EVENT_CPP_RETURN,
						//		_frame, thisInstr, callableObj, arg);
						// stackPointer = _kafFrame_getStackPointer(_frame);
						//	if (err < 0) {
						//		KAF_CLEAR(resObj);
						//	}
						//}
					}
					KAFSTACKREF_CLOSE(kwnames);
					KAFSTACKREF_CLOSE(callable[0]);
					for (int i = 0; i < totalArgs; i++) {
						KAFSTACKREF_CLOSE(args[i]);
					}
					if (resObj == nullptr) {
						stackPointer += -3 - oparg;
						goto error;
					}
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				stackPointer[-3 - oparg] = res;
				stackPointer += -2 - oparg;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(COMPARE_OP) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				PREDICTED(COMPARE_OP);
				KafCodeUnit* thisInstr = nextInstr - 2;
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef res{};
				// _SPECIALIZE_COMPARE_OP
				{
					right = stackPointer[-1];
					left = stackPointer[-2];
					//uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						nextOnstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_compareOp(left, right, nextInstr, oparg);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(COMPARE_OP);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				// _COMPARE_OP
				{
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafObject* resObj = kafObject_richCompare(leftObj, rightObj, oparg >> 5);
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(left);
					KAFSTACKREF_CLOSE(right);
					if (resObj == nullptr) goto pop_2_error;
					if (oparg & 16) {
						stackPointer += -2;
						_kafFrame_setStackPointer(_frame, stackPointer);
						KafIntT resBool = kafObject_isTrue(resObj);
						stackPointer = _kafFrame_getStackPointer(_frame);
						KAF_DECREF(resObj);
						if (resBool < 0) goto error;
						resBool ? res = KAFSTACKREF_TRUE : res = KAFSTACKREF_FALSE;
					}
					else {
						res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
						stackPointer += -2;
					}
				}
				stackPointer[0] = res;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(CONTAINS_OP) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				PREDICTED(CONTAINS_OP);
				KafCodeUnit* thisInstr = nextInstr - 2;
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef b{};
				// _SPECIALIZE_CONTAINS_OP
				{
					right = stackPointer[-1];
					uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION_FT
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_containsOp(right, nextInstr);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					//OPCODE_DEFERRED_INC(CONTAINS_OP);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				// _CONTAINS_OP
				{
					left = stackPointer[-2];
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafIntT res = kafSequence_contains(rightObj, leftObj);
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(left);
					KAFSTACKREF_CLOSE(right);
					if (res < 0) goto pop_2_error;
					b = (res ^ oparg) ? KAFSTACKREF_TRUE : KAFSTACKREF_FALSE;
				}
				stackPointer[-2] = b;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(COPY) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef bottom{};
				KafStackRef top{};
				bottom = stackPointer[-1 - (oparg - 1)];
				top = kafStackRef_dup(bottom);
				stackPointer[0] = top;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(COPY_FREE_VARS) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				/* Copy closure variables to free variables */
				KafCodeObject* co = _kafFrame_getCode(_frame);
				KafFunctionObject* func = (KafFunctionObject*)kafStackRef_asKafObjectBorrow(_frame->funcObj);
				KafObject* closure = func->closure;
				KafIntT offset = co->nLocalsPlus - oparg;
				for (KafIntT i = 0; i < oparg; ++i) {
					KafObject* o = KAFTUPLE_GET_ITEM(closure, i);
					_frame->localsPlus[offset + i] = KAFSTACKREF_FROMKAFOBJECTNEW(o);
				}
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(DELETE_FAST) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				//INSTRUCTION_STATS(DELETE_FAST);
				KafStackRef v = GETLOCAL(oparg);
				if (KAFSTACKREF_ISNULL(v)) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					//_kafEval_formatExcCheckArg(_thread, _kafExcUnboundLocalError_,
					//	UNBOUNDLOCAL_ERROR_MSG,
					//	kafTuple_getItem(_kafFrame_getCode(_frame)->localsPlusNames, oparg)
					//);
					stackPointer = _kafFrame_getStackPointer(_frame);
					goto error;
				}
				SETLOCAL(oparg, _kafStackRefNull_);
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(DELETE_NAME) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafObject* name = GETITEM(FRAME_CO_NAMES, oparg);
				KafObject* ns = LOCALS();
				KafIntT err{};
				if (ns == nullptr) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					_kafErr_format(_thread, _kafExcSystemError_,
						"قيمة locals اصبحت فارغة عند حذف %R", name);
					stackPointer = _kafFrame_getStackPointer(_frame);
					goto error;
				}
				_kafFrame_setStackPointer(_frame, stackPointer);
				err = kafObject_delItem(ns, name);
				stackPointer = _kafFrame_getStackPointer(_frame);
				// Can't use ERROR_IF here.
				if (err != 0) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					_kafEval_formatExcCheckArg(_thread, _kafExcNameError_,
						NAME_ERROR_MSG,
						name);
					stackPointer = _kafFrame_getStackPointer(_frame);
					goto error;
				}
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(DICT_MERGE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef callable{};
				KafStackRef dict{};
				KafStackRef update{};
				update = stackPointer[-1];
				dict = stackPointer[-2 - (oparg - 1)];
				callable = stackPointer[-5 - (oparg - 1)];
				KafObject* callableObj = kafStackRef_asKafObjectBorrow(callable);
				KafObject* dictObj = kafStackRef_asKafObjectBorrow(dict);
				KafObject* updateObj = kafStackRef_asKafObjectBorrow(update);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT err = _kafDict_mergeEx(dictObj, updateObj, 2);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (err < 0) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					//_kafEval_formatKwargsError(_thread, callableObj, updateObj);
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(update);
					goto pop_1_error;
				}
				KAFSTACKREF_CLOSE(update);
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(EXTENDED_ARG) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				opcode = nextInstr->op.code;
				oparg = oparg << 8 | nextInstr->op.arg;
				PRE_DISPATCH_GOTO();
				DISPATCH_GOTO();
			} // ------------------------------------------------------------ //
			TARGET(FOR_ITER) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				PREDICTED(FOR_ITER);
				KafCodeUnit* const thisInstr = nextInstr - 2;
				KafStackRef iter{};
				KafStackRef next{};
				// _SPECIALIZE_FOR_ITER
				{
					iter = stackPointer[-1];
					//uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_forIter(iter, nextInstr, oparg);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(FOR_ITER);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				// _FOR_ITER
				{
					/* before: [iter]; after: [iter, iter()] *or* [] (and jump over END_FOR.) */
					KafObject* iterObj = kafStackRef_asKafObjectBorrow(iter);
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafObject* nextObj = (*KAF_TYPE(iterObj)->iterNext)(iterObj);
					stackPointer = _kafFrame_getStackPointer(_frame);
					if (nextObj == nullptr) {
						if (_kafErr_occurred(_thread)) {
							_kafFrame_setStackPointer(_frame, stackPointer);
							KafIntT matches = _kafErr_exceptionMatches(_thread, _kafExcStopIteration_);
							stackPointer = _kafFrame_getStackPointer(_frame);
							if (!matches) {
								goto error;
							}
							_kafFrame_setStackPointer(_frame, stackPointer);
							// _kafEval_monitorRaise(_thread, _frame, thisInstr);
							_kafErr_clear(_thread);
							stackPointer = _kafFrame_getStackPointer(_frame);
						}
						/* iterator ended normally */
						KAFSTACKREF_CLOSE(iter);
						STACK_SHRINK(1);
						/* Jump forward oparg, then skip following END_FOR and POP_TOP instruction */
						JUMPBY(oparg + 2);
						DISPATCH();
					}
					next = KAFSTACKREF_FROMKAFOBJECTSTEAL(nextObj);
					// Common case: no jump, leave it to the code generator
				}
				stackPointer[0] = next;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(IMPORT_FROM) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef from{};
				KafStackRef res{};
				from = stackPointer[-1];
				KafObject* name = GETITEM(FRAME_CO_NAMES, oparg);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* resObj = _kafEval_importFrom(_thread, kafStackRef_asKafObjectBorrow(from), name);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (resObj == nullptr) goto error;
				res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				stackPointer[0] = res;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(IMPORT_NAME) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef level{};
				KafStackRef fromlist{};
				KafStackRef res{};
				fromlist = stackPointer[-1];
				level = stackPointer[-2];
				KafObject* name = GETITEM(FRAME_CO_NAMES, oparg);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* resObj = _kafEval_importName(_thread, _frame, name,
					kafStackRef_asKafObjectBorrow(fromlist),
					kafStackRef_asKafObjectBorrow(level));
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(level);
				KAFSTACKREF_CLOSE(fromlist);
				if (resObj == nullptr) goto pop_2_error;
				res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				stackPointer[-2] = res;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(IS_OP) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef b{};
				right = stackPointer[-1];
				left = stackPointer[-2];
				// On free-threaded builds, objects are conditionally immortalized.
				// So their bits don't always compare equally.
				KafIntT res = KAF_IS(kafStackRef_asKafObjectBorrow(left),
					kafStackRef_asKafObjectBorrow(right)) ^ oparg;

				KAFSTACKREF_CLOSE(left);
				KAFSTACKREF_CLOSE(right);
				b = res ? KAFSTACKREF_TRUE : KAFSTACKREF_FALSE;
				stackPointer[-2] = b;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(JUMP_BACKWARD) {
				KafCodeUnit* thisInstr = _frame->instrPtr = nextInstr;
				nextInstr += 2;
				// _CHECK_PERIODIC
				{
					QSBR_QUIESCENT_STATE(_thread);
					if (kafAtomic_loadUintptrRelaxed(&_thread->evalBreaker) & KAF_EVAL_EVENTS_MASK) {
						_kafFrame_setStackPointer(_frame, stackPointer);
						//KafIntT err = _kaf_handlePending(_thread);
						stackPointer = _kafFrame_getStackPointer(_frame);
						//if (err != 0) goto error;
					}
				}
				// _JUMP_BACKWARD
				{
					uint16_t the_counter = read_u16(&thisInstr[1].cache);
					JUMPBY(-oparg);
				#ifdef KAF_TIER2
				#if ENABLE_SPECIALIZATION
					KafBackoffCounter counter = thisInstr[1].counter;
					if (backoff_counterTriggers(counter) and thisInstr->op.code == JUMP_BACKWARD) {
						KafCodeUnit* start = thisInstr;
						while (oparg > 255) {
							oparg >>= 8;
							start--;
						}
						KafExecutorObject* executor{};
						_kafFrame_setStackPointer(_frame, stackPointer);
						KafIntT optimized = _kafOptimizer_optimize(_frame, start, stackPointer, &executor, 0);
						stackPointer = _kafFrame_getStackPointer(_frame);
						if (optimized <= 0) {
							thisInstr[1].counter = restart_backoffCounter(counter);
							if (optimized < 0) goto error;
						}
						else {
							_kafFrame_setStackPointer(_frame, stackPointer);
							thisInstr[1].counter = initial_jumpBackoffCounter();
							stackPointer = _kafFrame_getStackPointer(_frame);
							_thread->previousExecutor = KAF_NONE;
							GOTO_TIER_TWO(executor);
						}
					}
					else {
						ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
					}
				#endif  /* ENABLE_SPECIALIZATION */
				#endif /* KAF_TIER2 */
				}
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(JUMP_BACKWARD_NO_INTERRUPT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				JUMPBY(-oparg);
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(JUMP_FORWARD) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				JUMPBY(oparg);
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LIST_APPEND) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef list{};
				KafStackRef v{};
				v = stackPointer[-1];
				list = stackPointer[-2 - (oparg - 1)];
				KafIntT err = kafList_appendTakeRef((KafListObject*)kafStackRef_asKafObjectBorrow(list),
					kafStackRef_asKafObjectSteal(v));
				if (err < 0) goto pop_1_error;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LIST_EXTEND) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef listSt{};
				KafStackRef iterableSt{};
				iterableSt = stackPointer[-1];
				listSt = stackPointer[-2 - (oparg - 1)];
				KafObject* list = kafStackRef_asKafObjectBorrow(listSt);
				KafObject* iterable = kafStackRef_asKafObjectBorrow(iterableSt);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* none_val = _kafList_extend((KafListObject*)list, iterable);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (none_val == nullptr) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafIntT matches = _kafErr_exceptionMatches(_thread, _kafExcTypeError_);
					stackPointer = _kafFrame_getStackPointer(_frame);
					if (matches and
						(KAF_TYPE(iterable)->iter == nullptr and !kafSequence_check(iterable)))
					{
					 _kafFrame_setStackPointer(_frame, stackPointer);
						_kafErr_clear(_thread);
						_kafErr_format(_thread, _kafExcTypeError_,
							"القيمة بعد * يجب أن تكون قابلة للتكرار, وليس %.200s",
							KAF_TYPE(iterable)->name);
					 stackPointer = _kafFrame_getStackPointer(_frame);
					}
					KAFSTACKREF_CLOSE(iterableSt);
					if (true) goto pop_1_error;
				}
				KAFSTACKREF_CLOSE(iterableSt);
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_ATTR) {
				_frame->instrPtr = nextInstr;
				nextInstr += 10;
				PREDICTED(LOAD_ATTR);
				KafCodeUnit* thisInstr = nextInstr - 10;
				KafStackRef owner{};
				KafStackRef attr{};
				KafStackRef selfOrNull = _kafStackRefNull_;
				// _SPECIALIZE_LOAD_ATTR
				{
					owner = stackPointer[-1];
					//uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						KafObject* name = GETITEM(FRAME_CO_NAMES, oparg >> 1);
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_loadAttr(owner, nextInstr, name);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(LOAD_ATTR);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				/* Skip 8 cache entries */
				// _LOAD_ATTR
				{
					KafObject* name = GETITEM(FRAME_CO_NAMES, oparg >> 1);
					KafObject* attrObj{};
					if (oparg & 1) {
						attrObj = nullptr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						KafIntT is_meth = _kafObject_getMethod(kafStackRef_asKafObjectBorrow(owner), name, &attrObj);
						stackPointer = _kafFrame_getStackPointer(_frame);
						if (is_meth) {
							selfOrNull = owner;  // Transfer ownership
						}
						else {
							KAFSTACKREF_CLOSE(owner);
							if (attrObj == nullptr) goto pop_1_error;
							selfOrNull = _kafStackRefNull_;
						}
					}
					else {
						/* Classic, pushes one value. */
						_kafFrame_setStackPointer(_frame, stackPointer);
						attrObj = kafObject_getAttr(kafStackRef_asKafObjectBorrow(owner), name);
						stackPointer = _kafFrame_getStackPointer(_frame);
						KAFSTACKREF_CLOSE(owner);
						if (attrObj == nullptr) goto pop_1_error;

						/* We need to define selfOrNull on all paths */
						selfOrNull = _kafStackRefNull_;
					}
					attr = KAFSTACKREF_FROMKAFOBJECTSTEAL(attrObj);
				}
				stackPointer[-1] = attr;
				if (oparg & 1) stackPointer[0] = selfOrNull;
				stackPointer += (oparg & 1);
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_CONST) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				PREDICTED(LOAD_CONST);
				KafStackRef value{};
				value = KAFSTACKREF_FROMKAFOBJECTNEW(GETITEM(FRAME_CO_CONSTS, oparg));
				stackPointer[0] = value;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_DEREF) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				KafCellObject* cell = (KafCellObject*)kafStackRef_asKafObjectBorrow(GETLOCAL(oparg));
				KafObject* value_o = kafCell_getRef(cell);
				if (value_o == nullptr) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					//_kafEval_formatExcUnbound(_thread, _kafFrame_getCode(_frame), oparg);
					stackPointer = _kafFrame_getStackPointer(_frame);
					if (true) goto error;
				}
				value = KAFSTACKREF_FROMKAFOBJECTSTEAL(value_o);
				stackPointer[0] = value;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_FAST) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				value = kafStackRef_dup(GETLOCAL(oparg));
				stackPointer[0] = value;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_FAST_AND_CLEAR) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				value = GETLOCAL(oparg);
				// do not use SETLOCAL here, it decrefs the old value
				GETLOCAL(oparg) = _kafStackRefNull_;
				stackPointer[0] = value;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_FAST_CHECK) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				KafStackRef valueS = GETLOCAL(oparg);
				if (KAFSTACKREF_ISNULL(valueS)) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					//_kafEval_formatExcCheckArg(_thread, _kafExcUnboundLocalError_,
					//	UNBOUNDLOCAL_ERROR_MSG,
					//	kafTuple_getItem(_kafFrame_getCode(_frame)->localsPlusNames, oparg)
					//);
					stackPointer = _kafFrame_getStackPointer(_frame);
					if (1) goto error;
				}
				value = kafStackRef_dup(valueS);
				stackPointer[0] = value;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_GLOBAL) {
				_frame->instrPtr = nextInstr;
				nextInstr += 5;
				PREDICTED(LOAD_GLOBAL);
				KafCodeUnit* thisInstr = nextInstr - 5;
				KafStackRef* res{};
				KafStackRef null = _kafStackRefNull_;
				// _SPECIALIZE_LOAD_GLOBAL
				{
					//uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						KafObject* name = GETITEM(FRAME_CO_NAMES, oparg >> 1);
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_loadGlobal(GLOBALS(), BUILTINS(), nextInstr, name);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(LOAD_GLOBAL);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				// _LOAD_GLOBAL
				{
					res = &stackPointer[0];
					KafObject* name = GETITEM(FRAME_CO_NAMES, oparg >> 1);
					_kafFrame_setStackPointer(_frame, stackPointer);
					_kafEval_loadGlobalStackRef(GLOBALS(), BUILTINS(), name, res);
					stackPointer = _kafFrame_getStackPointer(_frame);
					if (KAFSTACKREF_ISNULL(*res)) goto error;
					null = _kafStackRefNull_;
				}
				if (oparg & 1) stackPointer[1] = null;
				stackPointer += 1 + (oparg & 1);
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_NAME) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef v{};
				KafObject* name = GETITEM(FRAME_CO_NAMES, oparg);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* vObj = _kafEval_loadName(_thread, _frame, name);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (vObj == nullptr) goto error;
				v = KAFSTACKREF_FROMKAFOBJECTSTEAL(vObj);
				stackPointer[0] = v;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_SMALL_INT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				KafObject *obj = (KafObject *)&KAFLONG_SMALL_INTS[KAF_NSMALLNEGINTS + oparg];
				value = KAFSTACKREF_FROMKAFOBJECTIMMORTAL(obj);
				stackPointer[0] = value;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_SPECIAL) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				//INSTRUCTION_STATS(LOAD_SPECIAL);
				KafStackRef owner{};
				KafStackRef attr{};
				KafStackRef self_or_null{};
				owner = stackPointer[-1];
				KafObject* ownerObj = kafStackRef_asKafObjectSteal(owner);
				KafObject* name = _kafSpecialMethods_[oparg].name;
				KafObject* selfOrNullObj{};
				stackPointer += -1;
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafObject* attrObj = _kafObject_lookupSpecialMethod(ownerObj, name, &selfOrNullObj);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (attrObj == nullptr) {
					if (!_kafErr_occurred(_thread)) {
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafErr_format(_thread, _kafExcTypeError_,
							_kafSpecialMethods_[oparg].error,
							KAF_TYPE(ownerObj)->name);
						stackPointer = _kafFrame_getStackPointer(_frame);
					}
					goto error;
				}
				attr = KAFSTACKREF_FROMKAFOBJECTSTEAL(attrObj);
				self_or_null = selfOrNullObj == nullptr ?
					_kafStackRefNull_ : KAFSTACKREF_FROMKAFOBJECTSTEAL(selfOrNullObj);
				stackPointer[0] = attr;
				stackPointer[1] = self_or_null;
				stackPointer += 2;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_SUPER_ATTR) { //* review
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				//INSTRUCTION_STATS(LOAD_SUPER_ATTR);
				PREDICTED(LOAD_SUPER_ATTR);
				KafCodeUnit* const thisInstr = nextInstr - 2;
				(void)thisInstr;
				KafStackRef global_super_st{};
				KafStackRef class_st{};
				KafStackRef self_st{};
				KafStackRef attr{};
				KafStackRef null = _kafStackRefNull_;
				// _SPECIALIZE_LOAD_SUPER_ATTR
				{
					class_st = stackPointer[-2];
					global_super_st = stackPointer[-3];
					uint16_t counter = read_u16(&thisInstr[1].cache);
					(void)counter;
				#if ENABLE_SPECIALIZATION
					int load_method = oparg & 1;
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_loadSuperAttr(global_super_st, class_st, next_instr, load_method);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(LOAD_SUPER_ATTR);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				// _LOAD_SUPER_ATTR
				{
					self_st = stackPointer[-1];
					KafObject* global_super = kafStackRef_asKafObjectBorrow(global_super_st);
					KafObject* class_ = kafStackRef_asKafObjectBorrow(class_st);
					KafObject* self = kafStackRef_asKafObjectBorrow(self_st);
					//if (opcode == INSTRUMENTED_LOAD_SUPER_ATTR) {
					//	KafObject *arg = oparg & 2 ? class_ : &_kafInstrumentationMissing_;
					//	_kafFrame_setStackPointer(_frame, stackPointer);
					//	int err = _kafCall_instrumentation2Args(
					//		_thread, KAF_MONITORING_EVENT_CALL,
					//		_frame, thisInstr, global_super, arg);
					//	stackPointer = _kafFrame_getStackPointer(_frame);
					//	if (err) {
					//		KAFSTACKREF_CLOSE(global_super_st);
					//		KAFSTACKREF_CLOSE(class_st);
					//		KAFSTACKREF_CLOSE(self_st);
					//		goto pop_3_error;
					//	}
					//}
					KafObject *stack[] = {class_, self};
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafObject* super = kafObject_vectorCall(global_super, stack, oparg & 2, nullptr);
					stackPointer = _kafFrame_getStackPointer(_frame);
					//if (opcode == INSTRUMENTED_LOAD_SUPER_ATTR) {
					//	KafObject* arg = oparg & 2 ? class_ : &_kafInstrumentationMissing_;
					//	if (super == nullptr) {
					//		_kafFrame_setStackPointer(_frame, stackPointer);
					//		_kafCall_instrumentationExc2(
					//			_thread, KAF_MONITORING_EVENT_C_RAISE,
					//			_frame, thisInstr, global_super, arg);
					//		stackPointer = _kafFrame_getStackPointer(_frame);
					//	}
					//	else {
					//		_kafFrame_setStackPointer(_frame, stackPointer);
					//		KafIntT err = _kafCall_instrumentation2Args(
					//			_thread, KAF_MONITORING_EVENT_C_RETURN,
					//			_frame, thisInstr, global_super, arg);
					//		stackPointer = _kafFrame_getStackPointer(_frame);
					//		if (err < 0) {
					//			KAF_CLEAR(super);
					//		}
					//	}
					//}
					KAFSTACKREF_CLOSE(global_super_st);
					KAFSTACKREF_CLOSE(class_st);
					KAFSTACKREF_CLOSE(self_st);
					if (super == nullptr) goto pop_3_error;
					KafObject* name = GETITEM(FRAME_CO_NAMES, oparg >> 2);
					stackPointer += -3;
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafObject* attr_o = kafObject_getAttr(super, name);
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAF_DECREF(super);
					if (attr_o == nullptr) goto error;
					attr = KAFSTACKREF_FROMKAFOBJECTSTEAL(attr_o);
					null = _kafStackRefNull_;
				}
				stackPointer[0] = attr;
				if (oparg & 1) stackPointer[1] = null;
				stackPointer += 1 + (oparg & 1);
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(MAKE_CELL) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				// "initial" is probably nullptr but not if it's an arg (or set
				// via the f_locals proxy before MAKE_CELL has run).
				KafObject* initial = kafStackRef_asKafObjectBorrow(GETLOCAL(oparg));
				KafObject* cell = kafCell_new(initial);
				if (cell == nullptr) {
					goto error;
				}
				SETLOCAL(oparg, KAFSTACKREF_FROMKAFOBJECTSTEAL(cell));
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(POP_JUMP_IF_FALSE) {
				KafCodeUnit* thisInstr = _frame->instrPtr = nextInstr;
				nextInstr += 2;
				KafStackRef cond{};
				/* Skip 1 cache entry */
				cond = stackPointer[-1];
				KafIntT flag = KAFSTACKREF_IS(cond, KAFSTACKREF_FALSE);
				RECORD_BRANCH_TAKEN(thisInstr[1].cache, flag);
				JUMPBY(oparg * flag);
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(POP_JUMP_IF_NONE) {
				KafCodeUnit* const thisInstr = _frame->instrPtr = nextInstr;
				(void)thisInstr;
				nextInstr += 2;
				//INSTRUCTION_STATS(POP_JUMP_IF_NONE);
				KafStackRef value{};
				KafStackRef b{};
				KafStackRef cond{};
				/* Skip 1 cache entry */
				// _IS_NONE
				{
					value = stackPointer[-1];
					if (KAFSTACKREF_IS(value, KAFSTACKREF_NONE)) {
						b = KAFSTACKREF_TRUE;
					}
					else {
						b = KAFSTACKREF_FALSE;
						KAFSTACKREF_CLOSE(value);
					}
				}
				// _POP_JUMP_IF_TRUE
				{
					cond = b;
					KafIntT flag = KAFSTACKREF_IS(cond, KAFSTACKREF_TRUE);
					RECORD_BRANCH_TAKEN(thisInstr[1].cache, flag);
					JUMPBY(oparg * flag);
				}
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(POP_JUMP_IF_NOT_NONE) {
				KafCodeUnit* const thisInstr = _frame->instrPtr = nextInstr;
				(void)thisInstr;
				nextInstr += 2;
				KafStackRef value{};
				KafStackRef b{};
				KafStackRef cond{};
				/* Skip 1 cache entry */
				// _IS_NONE
				{
					value = stackPointer[-1];
					if (KAFSTACKREF_IS(value, KAFSTACKREF_NONE)) {
						b = KAFSTACKREF_TRUE;
					}
					else {
						b = KAFSTACKREF_FALSE;
						KAFSTACKREF_CLOSE(value);
					}
				}
				// _POP_JUMP_IF_FALSE
				{
					cond = b;
					KafIntT flag = KAFSTACKREF_IS(cond, KAFSTACKREF_FALSE);
					RECORD_BRANCH_TAKEN(thisInstr[1].cache, flag);
					JUMPBY(oparg * flag);
				}
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(POP_JUMP_IF_TRUE) {
				KafCodeUnit* const thisInstr = _frame->instrPtr = nextInstr;
				nextInstr += 2;
				KafStackRef cond{};
				/* Skip 1 cache entry */
				cond = stackPointer[-1];
				KafIntT flag = KAFSTACKREF_IS(cond, KAFSTACKREF_TRUE);
				RECORD_BRANCH_TAKEN(thisInstr[1].cache, flag);
				JUMPBY(oparg * flag);
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(RAISE_VARARGS) {
				KafCodeUnit* const thisInstr = _frame->instrPtr = nextInstr;
				(void)thisInstr;
				nextInstr += 1;
				KafStackRef* args{};
				args = &stackPointer[-oparg];
				KafObject* cause = oparg == 2 ? kafStackRef_asKafObjectSteal(args[1]) : nullptr;
				KafObject* exc = oparg > 0 ? kafStackRef_asKafObjectSteal(args[0]) : nullptr;
				stackPointer += -oparg;
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT err = do_raise(_thread, exc, cause);
				stackPointer = _kafFrame_getStackPointer(_frame);
				if (err) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					//monitor_reraise(_thread, _frame, thisInstr);
					stackPointer = _kafFrame_getStackPointer(_frame);
					goto exception_unwind;
				}
				goto error;
			} // ------------------------------------------------------------ //
			TARGET(RERAISE) {
				KafCodeUnit* const thisInstr = _frame->instrPtr = nextInstr;
				(void)thisInstr;
				nextInstr += 1;
				//INSTRUCTION_STATS(RERAISE);
				KafStackRef* values{};
				KafStackRef exc_st{};
				exc_st = stackPointer[-1];
				values = &stackPointer[-1 - oparg];
				KafObject *exc = kafStackRef_asKafObjectSteal(exc_st);
				if (oparg) {
					KafObject *lasti = kafStackRef_asKafObjectBorrow(values[0]);
					if (KAFLONG_CHECK(lasti)) {
						stackPointer += -1;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_frame->instrPtr = _kafFrame_getBytecode(_frame) + kafLong_asLong(lasti);
						stackPointer = _kafFrame_getStackPointer(_frame);					}
					else {
						stackPointer += -1;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafErr_setString(_thread, _kafExcSystemError_, "lasti ليس رقم صحيح");
						stackPointer = _kafFrame_getStackPointer(_frame);
						KAF_DECREF(exc);
						goto error;
					}
					stackPointer += 1;
				}
				stackPointer += -1;
				_kafFrame_setStackPointer(_frame, stackPointer);
				_kafErr_setRaisedException(_thread, exc);
				//monitor_reraise(_thread, _frame, this_instr);
				stackPointer = _kafFrame_getStackPointer(_frame);
				goto exception_unwind;
			} // ------------------------------------------------------------ //
			TARGET(SET_ADD) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				//INSTRUCTION_STATS(SET_ADD);
				KafStackRef set{};
				KafStackRef v{};
				v = stackPointer[-1];
				set = stackPointer[-2 - (oparg-1)];
				_kafFrame_setStackPointer(_frame, stackPointer);
				int err = kafSet_add(kafStackRef_asKafObjectBorrow(set),
					kafStackRef_asKafObjectBorrow(v));
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(v);
				if (err) goto pop_1_error;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(SET_FUNCTION_ATTRIBUTE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef attrSt{};
				KafStackRef funcIn{};
				KafStackRef funcOut{};
				funcIn = stackPointer[-1];
				attrSt = stackPointer[-2];
				KafObject* func = kafStackRef_asKafObjectBorrow(funcIn);
				KafObject* attr = kafStackRef_asKafObjectSteal(attrSt);
				funcOut = funcIn;
				KafUSizeT offset = _kafFunctionAttributeOffsets_[oparg];
				KafObject** ptr = (KafObject**)(((char*)func) + offset);
				*ptr = attr;
				stackPointer[-2] = funcOut;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(SET_UPDATE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef set{};
				KafStackRef iterable{};
				iterable = stackPointer[-1];
				set = stackPointer[-2 - (oparg-1)];
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT err = _kafSet_update(kafStackRef_asKafObjectBorrow(set),
					kafStackRef_asKafObjectBorrow(iterable));
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(iterable);
				if (err < 0) goto pop_1_error;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(STORE_ATTR) {
				_frame->instrPtr = nextInstr;
				nextInstr += 5;
				PREDICTED(STORE_ATTR);
				KafCodeUnit* thisInstr = nextInstr - 5;
				KafStackRef owner{};
				KafStackRef v{};
				// _SPECIALIZE_STORE_ATTR
				{
					owner = stackPointer[-1];
					//uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						KafObject* name = GETITEM(FRAME_CO_NAMES, oparg);
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_storeAttr(owner, nextInstr, name);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(STORE_ATTR);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				/* Skip 3 cache entries */
				// _STORE_ATTR
				{
					v = stackPointer[-2];
					KafObject* name = GETITEM(FRAME_CO_NAMES, oparg);
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafIntT err = kafObject_setAttr(kafStackRef_asKafObjectBorrow(owner),
						name, kafStackRef_asKafObjectBorrow(v));
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(v);
					KAFSTACKREF_CLOSE(owner);
					if (err) goto pop_2_error;
				}
				stackPointer += -2;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(STORE_DEREF) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef v{};
				v = stackPointer[-1];
				KafCellObject* cell = (KafCellObject*)kafStackRef_asKafObjectBorrow(GETLOCAL(oparg));
				_kafFrame_setStackPointer(_frame, stackPointer);
				kafCell_setTakeRef(cell, kafStackRef_asKafObjectSteal(v));
				stackPointer = _kafFrame_getStackPointer(_frame);
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(STORE_FAST) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef value{};
				value = stackPointer[-1];
				SETLOCAL(oparg, value);
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(STORE_GLOBAL) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef v{};
				v = stackPointer[-1];
				KafObject* name = GETITEM(FRAME_CO_NAMES, oparg);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT err = kafDict_setItem(GLOBALS(), name, kafStackRef_asKafObjectBorrow(v));
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(v);
				if (err) goto pop_1_error;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(STORE_NAME) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef v{};
				v = stackPointer[-1];
				KafObject* name = GETITEM(FRAME_CO_NAMES, oparg);
				KafObject* ns = LOCALS();
				KafIntT err{};
				if (ns == nullptr) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					_kafErr_format(_thread, _kafExcSystemError_,
						"متغير locals اصبح فارغ عند تخزين %R", name);
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(v);
					if (true) goto pop_1_error;
				}
				if (KAFDICT_CHECKEXACT(ns)) {
					_kafFrame_setStackPointer(_frame, stackPointer);
					err = kafDict_setItem(ns, name, kafStackRef_asKafObjectBorrow(v));
					stackPointer = _kafFrame_getStackPointer(_frame);
				}
				else {
					_kafFrame_setStackPointer(_frame, stackPointer);
					err = kafObject_setItem(ns, name, kafStackRef_asKafObjectBorrow(v));
					stackPointer = _kafFrame_getStackPointer(_frame);
				}
				KAFSTACKREF_CLOSE(v);
				if (err) goto pop_1_error;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(SWAP) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef bottomIn{};
				KafStackRef bottomOut{};
				KafStackRef topIn{};
				KafStackRef topOut{};
				topIn = stackPointer[-1];
				bottomIn = stackPointer[-2 - (oparg - 2)];
				topOut = topIn;
				bottomOut = bottomIn;
				stackPointer[-2 - (oparg - 2)] = topOut;
				stackPointer[-1] = bottomOut;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(UNPACK_SEQUENCE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				PREDICTED(UNPACK_SEQUENCE);
				KafCodeUnit* thisInstr = nextInstr - 2;
				KafStackRef seq{};
				KafStackRef* output{};
				// _SPECIALIZE_UNPACK_SEQUENCE
				{
					seq = stackPointer[-1];
					//uint16_t counter = read_u16(&thisInstr[1].cache);
				#if ENABLE_SPECIALIZATION
					if (ADAPTIVE_COUNTER_TRIGGERS(counter)) {
						nextInstr = thisInstr;
						_kafFrame_setStackPointer(_frame, stackPointer);
						_kafSpecialize_UnpackSequence(seq, nextInstr, oparg);
						stackPointer = _kafFrame_getStackPointer(_frame);
						DISPATCH_SAME_OPARG();
					}
					OPCODE_DEFERRED_INC(UNPACK_SEQUENCE);
					ADVANCE_ADAPTIVE_COUNTER(thisInstr[1].counter);
				#endif  /* ENABLE_SPECIALIZATION */
				}
				// _UNPACK_SEQUENCE
				{
					output = &stackPointer[-1];
					KafStackRef* top = output + oparg;
					_kafFrame_setStackPointer(_frame, stackPointer);
					KafIntT res = _kafEval_unpackIterableStackRef(_thread, seq, oparg, -1, top);
					stackPointer = _kafFrame_getStackPointer(_frame);
					KAFSTACKREF_CLOSE(seq);
					if (res == 0) goto pop_1_error;
				}
				stackPointer += -1 + oparg;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(YIELD_VALUE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				KafStackRef retval{};
				KafStackRef value{};
				retval = stackPointer[-1];
				_frame->instrPtr++;
				KafGenObject* gen = _kafGen_getGeneratorFromFrame(_frame);
				gen->giFrameState = KafFrameState_::Frame_Suspended + oparg;
				KafStackRef temp = retval;
				stackPointer += -1;
				_kafFrame_setStackPointer(_frame, stackPointer);
				_thread->excInfo = gen->giExcState.previousItem;
				gen->giExcState.previousItem = nullptr;
				_kaf_leaveRecursiveCallKaf(_thread);
				KafInterpreterFrame* genFrame = _frame;
				_frame = _thread->currentFrame = _frame->previous;
				genFrame->previous = nullptr;
				stackPointer = _kafFrame_getStackPointer(_frame);
				LOAD_IP(1 + INLINE_CACHE_ENTRIES_SEND);
				value = temp;
				//LLTRACE_RESUME_FRAME();
				stackPointer[0] = value;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(RESUME) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				PREDICTED(RESUME);
				KafCodeUnit* thisInstr = nextInstr - 1;
				// _LOAD_BYTECODE
				{
					if (_frame->tlbcIndex !=
						((KafThreadImpl*)_thread)->tlbcIndex) {
						_kafFrame_setStackPointer(_frame, stackPointer);
						KafCodeUnit* bytecode =
							_kafEval_getExecutableCode(_thread, _kafFrame_getCode(_frame));
						stackPointer = _kafFrame_getStackPointer(_frame);
						if (bytecode == nullptr) goto error;
						_kafFrame_setStackPointer(_frame, stackPointer);
						ptrdiff_t off = thisInstr - _kafFrame_getBytecode(_frame);
						stackPointer = _kafFrame_getStackPointer(_frame);
						_frame->tlbcIndex = ((KafThreadImpl*)_thread)->tlbcIndex;
						_frame->instrPtr = bytecode + off;
						nextInstr = _frame->instrPtr;
						DISPATCH();
					}
				}
				// _MAYBE_INSTRUMENT
				{
					if (_thread->tracing == 0) {
						uintptr_t globalVersion = kafAtomic_loadUintptrRelaxed(&_thread->evalBreaker) & ~KAF_EVAL_EVENTS_MASK;
						uintptr_t codeVersion = kafAtomic_loadUintptrAcquire(&_kafFrame_getCode(_frame)->instrumentationVersion);
						if (codeVersion != globalVersion) {
							_kafFrame_setStackPointer(_frame, stackPointer);
							KafIntT err = _kaf_instrument(_kafFrame_getCode(_frame), _thread->interpreter);
							stackPointer = _kafFrame_getStackPointer(_frame);
							if (err) {
								goto error;
							}
							nextInstr = thisInstr;
							DISPATCH();
						}
					}
				}
				// _QUICKEN_RESUME
				{
				#if ENABLE_SPECIALIZATION_FT
					if (_thread->tracing == 0 and thisInstr->op.code == RESUME) {
						kafAtomic_storeUint8Relaxed(&thisInstr->op.code, RESUME_CHECK);
					}
				#endif  /* ENABLE_SPECIALIZATION_FT */
				}
				// _CHECK_PERIODIC_IF_NOT_YIELD_FROM
				{
					if ((oparg & RESUME_OPARG_LOCATION_MASK) < RESUME_AFTER_YIELD_FROM) {
						//KAF_CHECK_EMSCRIPTEN_SIGNALS_PERIODICALLY();
						QSBR_QUIESCENT_STATE(_thread); \
							if (kafAtomic_loadUintptrRelaxed(&_thread->evalBreaker) & KAF_EVAL_EVENTS_MASK) {
								_kafFrame_setStackPointer(_frame, stackPointer);
								//KafIntT err = _kaf_handlePending(_thread);
								stackPointer = _kafFrame_getStackPointer(_frame);
								//if (err != 0) goto error;
							}
					}
				}
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BINARY_OP_ADD_FLOAT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef res{};
				// _GUARD_BOTH_FLOAT
				{
					right = stackPointer[-1];
					left = stackPointer[-2];
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					DEOPT_IF(!KAFFLOAT_CHECKEXACT(leftObj), BINARY_OP);
					DEOPT_IF(!KAFFLOAT_CHECKEXACT(rightObj), BINARY_OP);
				}
				/* Skip 1 cache entry */
				// _BINARY_OP_ADD_FLOAT
				{
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					//STAT_INC(BINARY_OP, hit);
					double dres =
						((KafFloatObject*)leftObj)->val +
						((KafFloatObject*)rightObj)->val;
					KafObject* resObj = _kafFloat_fromDoubleConsumeInputs(left, right, dres);
					if (resObj == nullptr) goto pop_2_error;
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				stackPointer[-2] = res;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BINARY_OP_ADD_INT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				//INSTRUCTION_STATS(BINARY_OP_ADD_INT);
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef res{};
				// _GUARD_BOTH_INT
				{
					right = stackPointer[-1];
					left = stackPointer[-2];
					KafObject *leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject *rightObj = kafStackRef_asKafObjectBorrow(right);
					DEOPT_IF(!KAFLONG_CHECKEXACT(leftObj), BINARY_OP);
					DEOPT_IF(!KAFLONG_CHECKEXACT(rightObj), BINARY_OP);
				}
				/* Skip 1 cache entry */
				// _BINARY_OP_ADD_INT
				{
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					//STAT_INC(BINARY_OP, hit);
					KafObject* resObj = _kafLong_add((KafLongObject*)leftObj, (KafLongObject*)rightObj);
					KAFSTACKREF_CLOSE_SPECIALIZED(right, (Destructor)kafMem_objFree);
					KAFSTACKREF_CLOSE_SPECIALIZED(left, (Destructor)kafMem_objFree);
					if (resObj == nullptr) goto pop_2_error;
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				stackPointer[-2] = res;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BINARY_OP_ADD_UNICODE) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef res{};
				// _GUARD_BOTH_UNICODE
				{
					right = stackPointer[-1];
					left = stackPointer[-2];
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					DEOPT_IF(!KAFUSTR_CHECKEXACT(leftObj), BINARY_OP);
					DEOPT_IF(!KAFUSTR_CHECKEXACT(rightObj), BINARY_OP);
				}
				/* Skip 1 cache entry */
				// _BINARY_OP_ADD_UNICODE
				{
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					//STAT_INC(BINARY_OP, hit);
					KafObject* resObj = kafUStr_concat(leftObj, rightObj);
					KAFSTACKREF_CLOSE_SPECIALIZED(left, _kafUStr_exactDealloc);
					KAFSTACKREF_CLOSE_SPECIALIZED(right, _kafUStr_exactDealloc);
					if (resObj == nullptr) goto pop_2_error;
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				stackPointer[-2] = res;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BINARY_OP_MULTIPLY_FLOAT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef res{};
				// _GUARD_BOTH_FLOAT
				{
					right = stackPointer[-1];
					left = stackPointer[-2];
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					DEOPT_IF(!KAFFLOAT_CHECKEXACT(leftObj), BINARY_OP);
					DEOPT_IF(!KAFFLOAT_CHECKEXACT(rightObj), BINARY_OP);
				}
				/* Skip 1 cache entry */
				// _BINARY_OP_MULTIPLY_FLOAT
				{
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					//STAT_INC(BINARY_OP, hit);
					double dres =
						((KafFloatObject *)leftObj)->val *
						((KafFloatObject *)rightObj)->val;
					KafObject* resObj = _kafFloat_fromDoubleConsumeInputs(left, right, dres);
					if (resObj == nullptr) goto pop_2_error;
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				stackPointer[-2] = res;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BINARY_OP_MULTIPLY_INT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				//INSTRUCTION_STATS(BINARY_OP_MULTIPLY_INT);
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef res{};
				// _GUARD_BOTH_INT
				{
					right = stackPointer[-1];
					left = stackPointer[-2];
					KafObject *leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject *rightObj = kafStackRef_asKafObjectBorrow(right);
					DEOPT_IF(!KAFLONG_CHECKEXACT(leftObj), BINARY_OP);
					DEOPT_IF(!KAFLONG_CHECKEXACT(rightObj), BINARY_OP);
				}
				/* Skip 1 cache entry */
				// _BINARY_OP_MULTIPLY_INT
				{
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					KafObject* resObj = _kafLong_multiply((KafLongObject*)leftObj, (KafLongObject*)rightObj);
					KAFSTACKREF_CLOSE_SPECIALIZED(right, (Destructor)kafMem_objFree);
					KAFSTACKREF_CLOSE_SPECIALIZED(left, (Destructor)kafMem_objFree);
					if (resObj == nullptr) goto pop_2_error;
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				stackPointer[-2] = res;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BINARY_OP_SUBTRACT_FLOAT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef res{};
				// _GUARD_BOTH_FLOAT
				{
					right = stackPointer[-1];
					left = stackPointer[-2];
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					DEOPT_IF(!KAFFLOAT_CHECKEXACT(leftObj), BINARY_OP);
					DEOPT_IF(!KAFFLOAT_CHECKEXACT(rightObj), BINARY_OP);
				}
				/* Skip 1 cache entry */
				// _BINARY_OP_SUBTRACT_FLOAT
				{
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					//STAT_INC(BINARY_OP, hit);
					double dres =
						((KafFloatObject*)leftObj)->val -
						((KafFloatObject*)rightObj)->val;
					KafObject* resObj = _kafFloat_fromDoubleConsumeInputs(left, right, dres);
					if (resObj == nullptr) goto pop_2_error;
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				stackPointer[-2] = res;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(BINARY_OP_SUBTRACT_INT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				//INSTRUCTION_STATS(BINARY_OP_SUBTRACT_INT);
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef res{};
				// _GUARD_BOTH_INT
				{
					right = stackPointer[-1];
					left = stackPointer[-2];
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					DEOPT_IF(!KAFLONG_CHECKEXACT(leftObj), BINARY_OP);
					DEOPT_IF(!KAFLONG_CHECKEXACT(rightObj), BINARY_OP);
				}
				/* Skip 1 cache entry */
				// _BINARY_OP_SUBTRACT_INT
				{
					KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
					KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
					//STAT_INC(BINARY_OP, hit);
					KafObject* resObj = _kafLong_subtract((KafLongObject*)leftObj,
						(KafLongObject*)rightObj);
					KAFSTACKREF_CLOSE_SPECIALIZED(right, (Destructor)kafMem_objFree);
					KAFSTACKREF_CLOSE_SPECIALIZED(left, (Destructor)kafMem_objFree);
					if (resObj == nullptr) goto pop_2_error;
					res = KAFSTACKREF_FROMKAFOBJECTSTEAL(resObj);
				}
				stackPointer[-2] = res;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(CONTAINS_OP_DICT) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				//INSTRUCTION_STATS(CONTAINS_OP_DICT);
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef b{};
				/* Skip 1 cache entry */
				right = stackPointer[-1];
				left = stackPointer[-2];
				KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
				KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
				DEOPT_IF(!KAFDICT_CHECKEXACT(rightObj), CONTAINS_OP);
				//STAT_INC(CONTAINS_OP, hit);
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT res = kafDict_contains(rightObj, leftObj);
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(left);
				KAFSTACKREF_CLOSE(right);
				if (res < 0) goto pop_2_error;
				b = (res ^ oparg) ? KAFSTACKREF_TRUE : KAFSTACKREF_FALSE;
				stackPointer[-2] = b;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(CONTAINS_OP_SET) {
				_frame->instrPtr = nextInstr;
				nextInstr += 2;
				//INSTRUCTION_STATS(CONTAINS_OP_SET);
				KafStackRef left{};
				KafStackRef right{};
				KafStackRef b{};
				/* Skip 1 cache entry */
				right = stackPointer[-1];
				left = stackPointer[-2];
				KafObject* leftObj = kafStackRef_asKafObjectBorrow(left);
				KafObject* rightObj = kafStackRef_asKafObjectBorrow(right);
				DEOPT_IF(!(KAFSET_CHECKEXACT(rightObj) || KAFFROZENSET_CHECKEXACT(rightObj)), CONTAINS_OP);
				//STAT_INC(CONTAINS_OP, hit);
				// Note: both set and frozenset use the same seq_contains method!
				_kafFrame_setStackPointer(_frame, stackPointer);
				KafIntT res = _kafSet_contains((KafSetObject*)rightObj, leftObj);
				stackPointer = _kafFrame_getStackPointer(_frame);
				KAFSTACKREF_CLOSE(left);
				KAFSTACKREF_CLOSE(right);
				if (res < 0) goto pop_2_error;
				b = (res ^ oparg) ? KAFSTACKREF_TRUE : KAFSTACKREF_FALSE;
				stackPointer[-2] = b;
				stackPointer += -1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(LOAD_CONST_IMMORTAL) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				//INSTRUCTION_STATS(LOAD_CONST_IMMORTAL);
				KafStackRef value{};
				KafObject* obj = GETITEM(FRAME_CO_CONSTS, oparg);
				value = KAFSTACKREF_FROMKAFOBJECTIMMORTAL(obj);
				stackPointer[0] = value;
				stackPointer += 1;
				DISPATCH();
			} // ------------------------------------------------------------ //
			TARGET(RESUME_CHECK) {
				_frame->instrPtr = nextInstr;
				nextInstr += 1;
				//INSTRUCTION_STATS(RESUME_CHECK);
				uintptr_t eval_breaker = kafAtomic_loadUintptrRelaxed(&_thread->evalBreaker);
				uintptr_t version = kafAtomic_loadUintptrAcquire(&_kafFrame_getCode(_frame)->instrumentationVersion);
				DEOPT_IF(eval_breaker != version, RESUME);
				DEOPT_IF(_frame->tlbcIndex !=
					((KafThreadImpl*)_thread)->tlbcIndex, RESUME);
				DISPATCH();
			} // ------------------------------------------------------------ //
		}


		/* يجب أن لا يتم الوصول لهذه الحالة مطلقا.
			كل أمر يجب أن ينتهي بـ
			DISPATCH()
			او
			goto error.
		*/
		KAF_UNREACHABLE();
		//* kaf //* delete
		printf("يبدو أنه يوجد حالة غير مكتملة في مفسر اللغة،						\
		\nلغة كاف لا تزال تحت التطوير لذلك نرجو التواصل							\
		\nمع فريق تطوير اللغة على احد وسائل التواصل المدرجة في الموقع الرسمي		\
		\n\n");
		exit(-7);
		//* kaf

pop_4_error:
		STACK_SHRINK(1);
pop_3_error:
		STACK_SHRINK(1);
pop_2_error:
		STACK_SHRINK(1);
pop_1_error:
		STACK_SHRINK(1);
error:

		if (!_kafFrame_isIncomplete(_frame)) {
			KafFrameObject* f = _kafFrame_getFrameObject(_frame);
			if (f != nullptr) {
				kafTraceBack_here(f);
			}
		}

		//_kafEval_monitorRaise(_thread, _frame, nextInstr - 1);

exception_unwind:
		{
			/* We can't use _frame->instrPtr here, as RERAISE may have set it */
			KafIntT offset = INSTR_OFFSET() - 1;
			KafIntT level, handler, lasti;
			if (get_exceptionHandler(_kafFrame_getCode(_frame), offset, &level, &handler, &lasti) == 0) {
				/* Pop remaining stack entries. */
				KafStackRef* stackbase = _kafFrame_stackBase(_frame);
				while (stackPointer > stackbase) {
					KAFSTACKREF_XCLOSE(POP());
				}
				_kafFrame_setStackPointer(_frame, stackPointer);
				//monitor_unwind(_thread, _frame, nextInstr - 1);
				goto exit_unwind;
			}

			KafStackRef* new_top = _kafFrame_stackBase(_frame) + level;
			while (stackPointer > new_top) {
				KAFSTACKREF_XCLOSE(POP());
			}
			if (lasti) {
				KafIntT frame_lasti = KAFINTERPRETERFRAME_LASTI(_frame);
				KafObject* lasti = kafLong_fromLong(frame_lasti);
				if (lasti == nullptr) {
					goto exception_unwind;
				}
				PUSH(KAFSTACKREF_FROMKAFOBJECTSTEAL(lasti));
			}

			KafObject* exc = _kafErr_getRaisedException(_thread);
			PUSH(KAFSTACKREF_FROMKAFOBJECTSTEAL(exc));
			nextInstr = _kafFrame_getBytecode(_frame) + handler;

			//if (monitor_handled(_thread, _frame, nextInstr, exc) < 0) {
			//	goto exception_unwind;
			//}

			/* Resume normal execution */
			DISPATCH();
		}
	}





exit_unwind:
	_kaf_leaveRecursiveCallKaf(_thread);
	KafInterpreterFrame* dying; dying = _frame;
	_frame = _thread->currentFrame = dying->previous;
	_kafEval_frameClearAndPop(_thread, dying);
	_frame->returnOffset = 0;
	if (_frame == &entryFrame) {
		_thread->currentFrame = _frame->previous;
		_thread->cppRecursionRemaining += KAF_EVAL_CPP_STACK_UNITS;
		return nullptr;
	}

resume_with_error:
	nextInstr = _frame->instrPtr;
	stackPointer = _kafFrame_getStackPointer(_frame);
	goto error;

}


static void format_missing(KafThread* _thread, const char* _kind,
	KafCodeObject* _co, KafObject* _names, KafObject* _qualname) { // 1107
	KafIntT err{};
	KafSizeT len = KAFLIST_GET_SIZE(_names);
	KafObject* nameStr{}, * comma{}, * tail{}, * tmp{};

	switch (len) {
	case 1:
		nameStr = KAFLIST_GET_ITEM(_names, 0);
		KAF_INCREF(nameStr);
		break;
	case 2:
		nameStr = kafUStr_fromFormat("%U و %U",
			KAFLIST_GET_ITEM(_names, len - 2),
			KAFLIST_GET_ITEM(_names, len - 1));
		break;
	default:
		tail = kafUStr_fromFormat(", %U, و %U",
			KAFLIST_GET_ITEM(_names, len - 2),
			KAFLIST_GET_ITEM(_names, len - 1));
		if (tail == nullptr)
			return;

		err = kafList_setSlice(_names, len - 2, len, nullptr);
		if (err == -1) {
			KAF_DECREF(tail);
			return;
		}
		comma = kafUStr_fromString(", ");
		if (comma == nullptr) {
			KAF_DECREF(tail);
			return;
		}
		tmp = kafUStr_join(comma, _names);
		KAF_DECREF(comma);
		if (tmp == nullptr) {
			KAF_DECREF(tail);
			return;
		}
		nameStr = kafUStr_concat(tmp, tail);
		KAF_DECREF(tmp);
		KAF_DECREF(tail);
		break;
	}
	if (nameStr == nullptr)
		return;
	_kafErr_format(_thread, _kafExcTypeError_,
		"%U() مفقود %i معامل%s %s%s: %U",
		_qualname, len,
		len <= 2 ? "" : "ات", _kind,
		len <= 2 ? "" : "ات", nameStr);
	KAF_DECREF(nameStr);
}


static void missing_arguments(KafThread* _thread, KafCodeObject* _co,
	KafSizeT _missing, KafSizeT _defcount,
	KafStackRef* _localsPlus, KafObject* _qualname) { // 1170
	KafSizeT i{}, j = 0;
	KafSizeT start{}, end{};
	KafIntT positional = (_defcount != -1);
	const char* kind = positional ? "مكاني" : "كلمة-مفتاحية";
	KafObject* missingNames{};

	/* Compute the names of the arguments that are missing. */
	missingNames = kafList_new(_missing);
	if (missingNames == nullptr)
		return;
	if (positional) {
		start = 0;
		end = _co->argCount - _defcount;
	}
	else {
		start = _co->argCount;
		end = start + _co->kwOnlyArgCount;
	}
	for (i = start; i < end; i++) {
		if (KAFSTACKREF_ISNULL(_localsPlus[i])) {
			KafObject* raw = KAFTUPLE_GET_ITEM(_co->localsPlusNames, i);
			KafObject* name = kafObject_repr(raw);
			if (name == nullptr) {
				KAF_DECREF(missingNames);
				return;
			}
			KAFLIST_SET_ITEM(missingNames, j++, name);
		}
	}
	format_missing(_thread, kind, _co, missingNames, _qualname);
	KAF_DECREF(missingNames);
}


static void tooMany_positional(KafThread* _thread, KafCodeObject* _co,
	KafSizeT _given, KafObject* _defaults,
	KafStackRef* _localsPlus, KafObject* _qualname) { // 1209
	KafIntT plural{};
	KafSizeT kwOnlyGiven = 0;
	KafSizeT i{};
	KafObject* sig{}, * kwOnlySig{};
	KafSizeT coArgCount = _co->argCount;

	/* Count missing keyword-only args. */
	for (i = coArgCount; i < coArgCount + _co->kwOnlyArgCount; i++) {
		if (kafStackRef_asKafObjectBorrow(_localsPlus[i]) != nullptr) {
			kwOnlyGiven++;
		}
	}
	KafSizeT defcount = _defaults == nullptr ? 0 : KAFTUPLE_GET_SIZE(_defaults);
	if (defcount) {
		KafSizeT atleast = coArgCount - defcount;
		plural = 1;
		sig = kafUStr_fromFormat("من %zd إلى %zd", atleast, coArgCount);
	}
	else {
		plural = (coArgCount != 1);
		sig = kafUStr_fromFormat("%zd", coArgCount);
	}
	if (sig == nullptr)
		return;
	if (kwOnlyGiven) {
		const char* format = " معامل مكاني%s (و %zd معامل مفتاحي فقط%s)";
		kwOnlySig = kafUStr_fromFormat(format,
			_given != 1 ? "ات" : "",
			kwOnlyGiven
			,kwOnlyGiven != 1 ? "ات" : "");
		if (kwOnlySig == nullptr) {
			KAF_DECREF(sig);
			return;
		}
	}
	else {
		/* This will not fail. */
		kwOnlySig = kaf_getConstant(KAF_CONSTANT_EMPTY_STR);
	}
	_kafErr_format(_thread, _kafExcTypeError_,
		"%U() تحتاج %U معامل مكاني%s ولكن تم تمرير %zd%U %s",
		_qualname, sig, plural ? "ات" : "", _given, kwOnlySig
		/*,_given == 1 and !kwOnlyGiven ? "كان" : "كانوا"*/);
	KAF_DECREF(sig);
	KAF_DECREF(kwOnlySig);
}


static KafIntT positionalOnly_passedAsKeyword(KafThread* _tstate,
	KafCodeObject* _co, KafSizeT _kWCount,
	KafObject* _kWNames, KafObject* _qualname) { // 1267
	KafIntT posOnlyConflicts = 0;
	KafObject* posOnlyNames = kafList_new(0);
	if (posOnlyNames == nullptr) {
		goto fail;
	}
	for (KafIntT k = 0; k < _co->posOnlyArgCount; k++) {
		KafObject* posOnlyName = KAFTUPLE_GET_ITEM(_co->localsPlusNames, k);

		for (KafIntT k2 = 0; k2 < _kWCount; k2++) {
			KafObject* kWName = KAFTUPLE_GET_ITEM(_kWNames, k2);
			if (kWName == posOnlyName) {
				if (kafList_append(posOnlyNames, kWName) != 0) {
					goto fail;
				}
				posOnlyConflicts++;
				continue;
			}

			KafIntT cmp_ = kafObject_richCompareBool(posOnlyName, kWName, KAF_EQ);

			if (cmp_ > 0) {
				if (kafList_append(posOnlyNames, kWName) != 0) {
					goto fail;
				}
				posOnlyConflicts++;
			}
			else if (cmp_ < 0) {
				goto fail;
			}

		}
	}
	if (posOnlyConflicts) {
		KafObject* comma = kafUStr_fromString(", ");
		if (comma == nullptr) {
			goto fail;
		}
		KafObject* errorNames = kafUStr_join(comma, posOnlyNames);
		KAF_DECREF(comma);
		if (errorNames == nullptr) {
			goto fail;
		}
		_kafErr_format(_tstate, _kafExcTypeError_,
			"%U() تم تمرير معاملات مكانية-فقط "
			" ك معاملات مفتاحية: '%U'",
			_qualname, errorNames);
		KAF_DECREF(errorNames);
		goto fail;
	}

	KAF_DECREF(posOnlyNames);
	return 0;

fail:
	KAF_DECREF(posOnlyNames);
	return 1;

}


static inline unsigned char*
scanBack_toEntryStart(unsigned char* _p) { // 1370
	for (; (_p[0] & 128) == 0; _p--);
	return _p;
}

static inline unsigned char*
skipTo_nextEntry(unsigned char* _p, unsigned char* _end) {
	while (_p < _end and ((_p[0] & 128) == 0)) {
		_p++;
	}
	return _p;
}

#define MAX_LINEAR_SEARCH 40

static KafIntT get_exceptionHandler(KafCodeObject* code, KafIntT index,
	KafIntT* level, KafIntT* handler, KafIntT* lasti) { // 1387
	unsigned char* start = (unsigned char*)KAFBYTES_AS_STRING(code->exceptiontable);
	unsigned char* end = start + KAFBYTES_GET_SIZE(code->exceptiontable);
	if (end - start > MAX_LINEAR_SEARCH) {
		KafIntT offset;
		parse_varint(start, &offset);
		if (offset > index) {
			return 0;
		}
		do {
			unsigned char* mid = start + ((end - start) >> 1);
			mid = scanBack_toEntryStart(mid);
			parse_varint(mid, &offset);
			if (offset > index) {
				end = mid;
			}
			else {
				start = mid;
			}

		}
		while (end - start > MAX_LINEAR_SEARCH);
	}
	unsigned char* scan = start;
	while (scan < end) {
		KafIntT start_offset, size;
		scan = parse_varint(scan, &start_offset);
		if (start_offset > index) {
			break;
		}
		scan = parse_varint(scan, &size);
		if (start_offset + size > index) {
			scan = parse_varint(scan, handler);
			KafIntT depthAndLasti{};
			parse_varint(scan, &depthAndLasti);
			*level = depthAndLasti >> 1;
			*lasti = depthAndLasti & 1;
			return 1;
		}
		scan = skipTo_nextEntry(scan, end);
	}
	return 0;
}


static KafIntT initialize_locals(KafThread* _thread, KafFunctionObject* _func,
	KafStackRef* _localsPlus, KafStackRef const* _args,
	KafSizeT _argCount, KafObject* _kwNames) { // 1399
	KafCodeObject* co = (KafCodeObject*)_func->code;
	const KafSizeT totalArgs = co->argCount + co->kwOnlyArgCount;

	KafObject* kwdict{};
	KafSizeT i{};
	KafSizeT j{}, n{};
	if (co->flags & CO_VARKEYWORDS) {
		kwdict = kafDict_new();
		if (kwdict == nullptr) {
			goto failPrePositional;
		}
		i = totalArgs;
		if (co->flags & CO_VARARGS) {
			i++;
		}
		_localsPlus[i] = KAFSTACKREF_FROMKAFOBJECTSTEAL(kwdict);
	}
	else {
		kwdict = nullptr;
	}

	if (_argCount > co->argCount) {
		n = co->argCount;
	}
	else {
		n = _argCount;
	}
	for (j = 0; j < n; j++) {
		_localsPlus[j] = _args[j];
	}

	if (co->flags & CO_VARARGS) {
		KafObject* u = nullptr;
		if (_argCount == n) {
			u = (KafObject*)&KAF_SINGLETON(tupleEmpty);
		}
		else {
			u = _kafTuple_fromStackRefSteal(_args + n, _argCount - n);
		}
		if (u == nullptr) {
			goto fail_post_positional;
		}
		_localsPlus[totalArgs] = KAFSTACKREF_FROMKAFOBJECTSTEAL(u);
	}
	else if (_argCount > n) {
		/* Too many positional args. Error is reported later */
		for (j = n; j < _argCount; j++) {
			KAFSTACKREF_CLOSE(_args[j]);
		}
	}

	/* Handle keyword arguments */
	if (_kwNames != nullptr) {
		KafSizeT kwcount = KAFTUPLE_GET_SIZE(_kwNames);
		for (i = 0; i < kwcount; i++) {
			KafObject** varNames{};
			KafObject* keyword = KAFTUPLE_GET_ITEM(_kwNames, i);
			KafStackRef valueStackRef = _args[i + _argCount];
			KafSizeT j{};

			if (keyword == nullptr or !KAFUSTR_CHECK(keyword)) {
				_kafErr_format(_thread, _kafExcTypeError_,
					"%U() الكلمات المفتاحية يجب أن تكون من نوع نص",
					_func->qualname);
				goto kw_fail;
			}

			varNames = ((KafTupleObject*)(co->localsPlusNames))->item;
			for (j = co->posOnlyArgCount; j < totalArgs; j++) {
				KafObject* varname = varNames[j];
				if (varname == keyword) {
					goto kw_found;
				}
			}

			/* Slow fallback, just in case */
			for (j = co->posOnlyArgCount; j < totalArgs; j++) {
				KafObject* varname = varNames[j];
				KafIntT cmp = kafObject_richCompareBool(keyword, varname, KAF_EQ);
				if (cmp > 0) {
					goto kw_found;
				}
				else if (cmp < 0) {
					goto kw_fail;
				}
			}

			if (kwdict == nullptr) {

				if (co->posOnlyArgCount
					and positionalOnly_passedAsKeyword(_thread, co,
						kwcount, _kwNames,
						_func->qualname)) {
					goto kw_fail;
				}

				KafObject* suggestionKeyword = nullptr;
				if (totalArgs > co->posOnlyArgCount) {
					KafObject* possibleKeywords = kafList_new(totalArgs - co->posOnlyArgCount);

					if (!possibleKeywords) {
						kafErr_clear();
					}
					else {
						for (KafSizeT k = co->posOnlyArgCount; k < totalArgs; k++) {
							KAFLIST_SET_ITEM(possibleKeywords, k - co->posOnlyArgCount, varNames[k]);
						}

						suggestionKeyword = _kaf_calculateSuggestions(possibleKeywords, keyword);
						KAF_DECREF(possibleKeywords);
					}
				}

				if (suggestionKeyword) {
					_kafErr_format(_thread, _kafExcTypeError_,
						"%U() تم تمرير معامل مفتاحي غير صحيح '%S'. هل تقصد '%S'?",
						_func->qualname, keyword, suggestionKeyword);
					KAF_DECREF(suggestionKeyword);
				}
				else {
					_kafErr_format(_thread, _kafExcTypeError_,
						"%U() تم تمرير معامل مفتاحي غير صحيح '%S'",
						_func->qualname, keyword);
				}

				goto kw_fail;
			}

			if (kafDict_setItem(kwdict, keyword, kafStackRef_asKafObjectBorrow(valueStackRef)) == -1) {
				goto kw_fail;
			}
			KAFSTACKREF_CLOSE(valueStackRef);
			continue;

kw_fail:
			for (; i < kwcount; i++) {
				KAFSTACKREF_CLOSE(_args[i + _argCount]);
			}
			goto fail_post_args;

kw_found:
			if (kafStackRef_asKafObjectBorrow(_localsPlus[j]) != nullptr) {
				_kafErr_format(_thread, _kafExcTypeError_,
					"%U() تم تمرير قيم متعددة للمعامل '%S'",
					_func->qualname, keyword);
				goto kw_fail;
			}
			_localsPlus[j] = valueStackRef;
		}
	}

	/* Check the number of positional arguments */
	if ((_argCount > co->argCount) and !(co->flags & CO_VARARGS)) {
		tooMany_positional(_thread, co, _argCount, _func->defaults, _localsPlus,
			_func->qualname);
		goto fail_post_args;
	}

	/* Add missing positional arguments (copy default values from defs) */
	if (_argCount < co->argCount) {
		KafSizeT defcount = _func->defaults == nullptr ? 0 : KAFTUPLE_GET_SIZE(_func->defaults);
		KafSizeT m = co->argCount - defcount;
		KafSizeT missing = 0;
		for (i = _argCount; i < m; i++) {
			if (KAFSTACKREF_ISNULL(_localsPlus[i])) {
				missing++;
			}
		}
		if (missing) {
			missing_arguments(_thread, co, missing, defcount, _localsPlus,
				_func->qualname);
			goto fail_post_args;
		}
		if (n > m)
			i = n - m;
		else
			i = 0;
		if (defcount) {
			KafObject** defs = &KAFTUPLE_GET_ITEM(_func->defaults, 0);
			for (; i < defcount; i++) {
				if (kafStackRef_asKafObjectBorrow(_localsPlus[m + i]) == nullptr) {
					KafObject* def = defs[i];
					_localsPlus[m + i] = KAFSTACKREF_FROMKAFOBJECTNEW(def);
				}
			}
		}
	}

	/* Add missing keyword arguments (copy default values from kwdefs) */
	if (co->kwOnlyArgCount > 0) {
		KafSizeT missing = 0;
		for (i = co->argCount; i < totalArgs; i++) {
			if (kafStackRef_asKafObjectBorrow(_localsPlus[i]) != nullptr)
				continue;
			KafObject* varname = KAFTUPLE_GET_ITEM(co->localsPlusNames, i);
			if (_func->kwDefaults != nullptr) {
				KafObject* def{};
				if (kafDict_getItemRef(_func->kwDefaults, varname, &def) < 0) {
					goto fail_post_args;
				}
				if (def) {
					_localsPlus[i] = KAFSTACKREF_FROMKAFOBJECTSTEAL(def);
					continue;
				}
			}
			missing++;
		}
		if (missing) {
			missing_arguments(_thread, co, missing, -1, _localsPlus,
				_func->qualname);
			goto fail_post_args;
		}
	}
	return 0;

failPrePositional:
	for (j = 0; j < _argCount; j++) {
		KAFSTACKREF_CLOSE(_args[j]);
	}
	/* fall through */
fail_post_positional:
	if (_kwNames) {
		KafSizeT kwcount = KAFTUPLE_GET_SIZE(_kwNames);
		for (j = _argCount; j < _argCount + kwcount; j++) {
			KAFSTACKREF_CLOSE(_args[j]);
		}
	}
	/* fall through */
fail_post_args:
	return -1;
}



static void clear_threadFrame(KafThread* _thread, KafInterpreterFrame* _frame) { // 1644
	_thread->cppRecursionRemaining--;
	_kafFrame_clearExceptCode(_frame);
	KAFSTACKREF_CLEAR(_frame->executable);
	_thread->cppRecursionRemaining++;
	_kafThreadState_popFrame(_thread, _frame);
}

static void clear_genFrame(KafThread* _thread,
	KafInterpreterFrame* _frame) { // 1741
	KafGenObject* gen = _kafGen_getGeneratorFromFrame(_frame);
	gen->giFrameState = KafFrameState_::Frame_Cleared;
	_thread->excInfo = gen->giExcState.previousItem;
	gen->giExcState.previousItem = nullptr;
	_thread->cppRecursionRemaining--;
	_kafFrame_clearExceptCode(_frame);
	_kafErr_clearExcState(&gen->giExcState);
	_thread->cppRecursionRemaining++;
	_frame->previous = nullptr;
}

void _kafEval_frameClearAndPop(KafThread* _thread, KafInterpreterFrame* _frame) { // 1677
	if (_frame->owner == FrameOwner::FRAME_OWNED_BY_THREAD) {
		clear_threadFrame(_thread, _frame);
	}
	else {
		clear_genFrame(_thread, _frame);
	}
}

KafInterpreterFrame* _kafEval_framePushAndInit(KafThread* _thread,
	KafStackRef _func, KafObject* _locals, KafStackRef const* _args,
	KafUSizeT _argCount, KafObject* _kwNames, KafInterpreterFrame* _previous) { // 1689
	KafFunctionObject* funcObj = (KafFunctionObject*)kafStackRef_asKafObjectBorrow(_func);
	KafCodeObject* code = (KafCodeObject*)funcObj->code;
	KafInterpreterFrame* frame = _kafThreadState_pushFrame(_thread, code->frameSize);
	if (frame == nullptr) {
		goto fail;
	}
	_kafFrame_initialize(_thread, frame, _func, _locals, code, 0, _previous);
	if (initialize_locals(_thread, funcObj, frame->localsPlus, _args, _argCount, _kwNames)) {
		clear_threadFrame(_thread, frame);
		return nullptr;
	}
	return frame;
fail:
	/* Consume the references */
	KAFSTACKREF_CLOSE(_func);
	KAF_XDECREF(_locals);
	for (size_t i = 0; i < _argCount; i++) {
		KAFSTACKREF_CLOSE(_args[i]);
	}
	if (_kwNames) {
		KafSizeT kwcount = KAFTUPLE_GET_SIZE(_kwNames);
		for (KafSizeT i = 0; i < kwcount; i++) {
			KAFSTACKREF_CLOSE(_args[i + _argCount]);
		}
	}
	//kafErr_noMemory();
	return nullptr;
}





static KafInterpreterFrame* _kafEvalFramePushAndInit_unTagged(KafThread* _thread,
	KafStackRef _func, KafObject* _locals, KafObject* const* _args,
	KafUSizeT _argCount, KafObject* _kwNames, KafInterpreterFrame* _previous) { // 1724
	KafUSizeT kwCount = _kwNames == nullptr ? 0 : KAFTUPLE_GET_SIZE(_kwNames);
	KafUSizeT totalArgCount = _argCount + kwCount;
	totalArgCount ? totalArgCount : totalArgCount = 1; //* kaf
	KafStackRef* taggedArgsBuffer = (KafStackRef*)kafMem_dataAlloc(sizeof(KafStackRef) * totalArgCount);
	if (taggedArgsBuffer == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	for (KafUSizeT i = 0; i < _argCount; i++) {
		taggedArgsBuffer[i] = KAFSTACKREF_FROMKAFOBJECTSTEAL(_args[i]);
	}
	for (KafUSizeT i = 0; i < kwCount; i++) {
		taggedArgsBuffer[_argCount + i] = KAFSTACKREF_FROMKAFOBJECTSTEAL(_args[_argCount + i]);
	}
	KafInterpreterFrame* res = _kafEval_framePushAndInit(_thread, _func, _locals, (KafStackRef const*)taggedArgsBuffer, _argCount, _kwNames, _previous);
	kafMem_dataFree(taggedArgsBuffer);
	return res;
}


KafObject* _kafEval_vector(KafThread* _tstate, KafFunctionObject* _func,
	KafObject* _locals, KafObject* const* _args, KafUSizeT _argCount,
	KafObject* _kwNames) { // 1876
	KAF_XINCREF(_locals);
	for (KafUSizeT i = 0; i < _argCount; i++) {
		KAF_INCREF(_args[i]);
	}
	if (_kwNames) {
		KafSizeT kwcount = KAFTUPLE_GET_SIZE(_kwNames);
		for (KafSizeT i = 0; i < kwcount; i++) {
			KAF_INCREF(_args[i + _argCount]);
		}
	}
	KafInterpreterFrame* frame = _kafEvalFramePushAndInit_unTagged(
		_tstate, KAFSTACKREF_FROMKAFOBJECTNEW(_func), _locals, _args, _argCount, _kwNames, nullptr);
	if (frame == nullptr) {
		return nullptr;
	}
	return kafEval_evalFrame(_tstate, frame, 0);
}


static KafInterpreterFrame* _kafEval_framePushAndInitEx(KafThread* _thread,
	KafStackRef _func, KafObject* _locals, KafSizeT _nargs,
	KafObject* _callargs, KafObject* _kwargs, KafInterpreterFrame* _previous) { // 1815
	bool hasDict = (_kwargs != nullptr and KAFDICT_GET_SIZE(_kwargs) > 0);
	KafObject* kwnames = nullptr;
	KafObject* const* newargs;
	if (hasDict) {
		newargs = _kafStack_unpackDict(_thread, KAFTUPLE_ITEMS(_callargs), _nargs, _kwargs, &kwnames);
		if (newargs == nullptr) {
			KAFSTACKREF_CLOSE(_func);
			goto error;
		}
	}
	else {
		newargs = &KAFTUPLE_GET_ITEM(_callargs, 0);
		/* We need to incref all our args since the new frame steals the references. */
		for (KafSizeT i = 0; i < _nargs; ++i) {
			KAF_INCREF(KAFTUPLE_GET_ITEM(_callargs, i));
		}
	}
	KafInterpreterFrame* newFrame; newFrame = _kafEvalFramePushAndInit_unTagged(
		_thread, _func, _locals,
		newargs, _nargs, kwnames, _previous
	);
	if (hasDict) {
		_kafStack_unpackDictFreeNoDecRef(newargs, kwnames);
	}
	/* No need to decref func here because the reference has been stolen by
	   _kafEval_framePushAndInit.
	*/
	KAF_DECREF(_callargs);
	KAF_XDECREF(_kwargs);
	return newFrame;
error:
	KAF_DECREF(_callargs);
	KAF_XDECREF(_kwargs);
	return nullptr;
}

KafObject* kafEval_evalCodeEx(KafObject* _co, KafObject* _globals, KafObject* _locals,
	KafObject* const* _args, KafIntT _argCount,
	KafObject* const* _kws, KafIntT _kwCount,
	KafObject* const* _defs, KafIntT _defCount,
	KafObject* _kwDefs, KafObject* _closure) {
	KafThread* tstate = _kafThread_get();
	KafObject* res = nullptr;
	KafObject* defaults = _kafTuple_fromArray(_defs, _defCount);
	if (defaults == nullptr) {
		return nullptr;
	}
	KafObject* builtins = _kafDict_loadBuiltinsFromGlobals(_globals);
	if (builtins == nullptr) {
		KAF_DECREF(defaults);
		return nullptr;
	}
	if (_locals == nullptr) {
		_locals = _globals;
	}
	KafFrameConstructor constr{};
	KafObject* kwnames = nullptr;
	KafObject* const* allargs;
	KafObject** newargs = nullptr;
	KafFunctionObject* func = nullptr;
	if (_kwCount == 0) {
		allargs = _args;
	}
	else {
		kwnames = kafTuple_new(_kwCount);
		if (kwnames == nullptr) {
			goto fail;
		}
		newargs = (KafObject**)kafMem_dataAlloc(sizeof(KafObject*) * (_kwCount + _argCount));
		if (newargs == nullptr) {
			goto fail;
		}
		for (KafIntT i = 0; i < _argCount; i++) {
			newargs[i] = _args[i];
		}
		for (KafIntT i = 0; i < _kwCount; i++) {
			KAFTUPLE_SET_ITEM(kwnames, i, KAF_NEWREF(_kws[2 * i]));
			newargs[_argCount + i] = _kws[2 * i + 1];
		}
		allargs = newargs;
	}
	constr = {
		.globals = _globals,
		.builtins = builtins,
		.name = ((KafCodeObject*)_co)->name,
		.qualname = ((KafCodeObject*)_co)->name,
		.code = _co,
		.defaults = defaults,
		.kwDefaults = _kwDefs,
		.closure = _closure
	};
	func = _kafFunction_fromConstructor(&constr);
	if (func == nullptr) {
		goto fail;
	}
	//EVAL_CALL_STAT_INC(EVAL_CALL_LEGACY);
	res = _kafEval_vector(tstate, func, _locals,
		allargs, _argCount,
		kwnames);
fail:
	KAF_XDECREF(func);
	KAF_XDECREF(kwnames);
	kafMem_dataFree(newargs);
	_kaf_decrefBuiltins(builtins);
	KAF_DECREF(defaults);
	return res;
}

/* Logic for the raise statement (too complicated for inlining).
This *consumes* a reference count to each of its arguments. */
static KafIntT do_raise(KafThread* _thread,
	KafObject* _exc, KafObject* _cause) { // 1981
	KafObject* type = nullptr, * value = nullptr;

	if (_exc == nullptr) {
		/* Reraise */
		KafErrStackItem* excInfo = _kafErr_getTopMostException(_thread);
		_exc = excInfo->excValue;
		if (KAF_ISNONE(_exc) or _exc == nullptr) {
			_kafErr_setString(_thread, _kafExcRuntimeError_,
				"لا يوجد خلل مفعل ليتم من خلاله إعادة إطلاق الخطأ");
			return 0;
		}
		KAF_INCREF(_exc);
		_kafErr_setRaisedException(_thread, _exc);
		return 1;
	}

	/* We support the following forms of raise:
	raise
	raise <instance>
	raise <type> */

	if (KAFEXCEPTIONCLASS_CHECK(_exc)) {
		type = _exc;
		value = _kafObject_callNoArgs(_exc);
		if (value == nullptr)
			goto raise_error;
		if (!KAFEXCEPTIONINSTANCE_CHECK(value)) {
			_kafErr_format(_thread, _kafExcTypeError_,
				"استدعاء %R يجب أن يرجع نسخة من "
				"خطأ_اساس, وليس %R",
				type, KAF_TYPE(value));
			goto raise_error;
		}
	}
	else if (KAFEXCEPTIONINSTANCE_CHECK(_exc)) {
		value = _exc;
		type = KAFEXCEPTIONINSTANCE_CLASS(_exc);
		KAF_INCREF(type);
	}
	else {
		/* Not something you can raise.  You get an exception
		anyway, just not what you specified :-) */
		KAF_DECREF(_exc);
		_kafErr_setString(_thread, _kafExcTypeError_,
			"الأخطاء يجب أن تستخرج من خطأ_اساس");
		goto raise_error;
	}

	if (_cause) {
		KafObject* fixedCause{};
		if (KAFEXCEPTIONCLASS_CHECK(_cause)) {
			fixedCause = _kafObject_callNoArgs(_cause);
			if (fixedCause == nullptr)
				goto raise_error;
			if (!KAFEXCEPTIONINSTANCE_CHECK(fixedCause)) {
				_kafErr_format(_thread, _kafExcTypeError_,
					"استدعاء %R يجب أن يرجع نسخة من "
					"خطأ_اساس, وليس %R",
					_cause, KAF_TYPE(fixedCause));
				goto raise_error;
			}
			KAF_DECREF(_cause);
		}
		else if (KAFEXCEPTIONINSTANCE_CHECK(_cause)) {
			fixedCause = _cause;
		}
		else if (KAF_ISNONE(_cause)) {
			KAF_DECREF(_cause);
			fixedCause = nullptr;
		}
		else {
			_kafErr_setString(_thread, _kafExcTypeError_,
				"مسببات الخطأ يجب أن تستخرج من "
				"خطأ_اساس");
			goto raise_error;
		}
		kafException_setCause(value, fixedCause);
	}

	_kafErr_setObject(_thread, type, value);
	/* _kafErr_setObject incref's its arguments */
	KAF_DECREF(value);
	KAF_DECREF(type);
	return 0;

raise_error:
	KAF_XDECREF(value);
	KAF_XDECREF(type);
	KAF_XDECREF(_cause);
	return 0;
}


KafIntT _kafEval_exceptionGroupMatch(KafObject* _excValue, KafObject* _matchType,
	KafObject** _match, KafObject** _rest) { // 2040
	if (KAF_ISNONE(_excValue)) {
		*_match = KAF_NEWREF(KAF_NONE);
		*_rest = KAF_NEWREF(KAF_NONE);
		return 0;
	}

	if (kafErr_givenExceptionMatches(_excValue, _matchType)) {
		/* Full match of exc itself */
		bool is_eg = KAFBASEEXCEPTIONGROUP_CHECK(_excValue);
		if (is_eg) {
			*_match = KAF_NEWREF(_excValue);
		}
		else {
			/* naked exception - wrap it */
			KafObject* excs = kafTuple_pack(1, _excValue);
			if (excs == nullptr) {
				return -1;
			}
			KafObject* wrapped = _kafExc_createExceptionGroup("", excs);
			KAF_DECREF(excs);
			if (wrapped == nullptr) {
				return -1;
			}
			*_match = wrapped;
		}
		*_rest = KAF_NEWREF(KAF_NONE);
		return 0;
	}

	/* exc_value does not match match_type.
	 * Check for partial match if it's an exception group.
	 */
	if (KAFBASEEXCEPTIONGROUP_CHECK(_excValue)) {
		KafObject* pair = kafObject_callMethod(_excValue, "split", "(O)",
			_matchType);
		if (pair == nullptr) {
			return -1;
		}
		*_match = KAF_NEWREF(KAFTUPLE_GET_ITEM(pair, 0));
		*_rest = KAF_NEWREF(KAFTUPLE_GET_ITEM(pair, 1));
		KAF_DECREF(pair);
		return 0;
	}
	/* no match */
	*_match = KAF_NEWREF(KAF_NONE);
	*_rest = KAF_NEWREF(_excValue);
	return 0;
}



KafIntT _kafEval_unpackIterableStackRef(KafThread* _thread, KafStackRef _vStackRef,
	KafIntT _argCnt, KafIntT _argCntAfter, KafStackRef* _sp) { // 2064
	KafIntT i = 0, j = 0;
	KafSizeT ll = 0;
	KafObject* it{};  /* iter(v) */
	KafObject* w{};
	KafObject* l = nullptr; /* variable list */

	KafObject* v = kafStackRef_asKafObjectBorrow(_vStackRef);

	it = kafObject_getIter(v);
	if (it == nullptr) {
		if (_kafErr_exceptionMatches(_thread, _kafExcTypeError_) and
			KAF_TYPE(v)->iter == nullptr and !kafSequence_check(v))
		{
			_kafErr_format(_thread, _kafExcTypeError_,
				"لا يمكن فك تغليف كائن غير قابل للتكرار %.200s",
				KAF_TYPE(v)->name);
		}
		return 0;
	}

	for (; i < _argCnt; i++) {
		w = kafIter_next(it);
		if (w == nullptr) {
			/* Iterator done, via error or exhaustion. */
			if (!_kafErr_occurred(_thread)) {
				if (_argCntAfter == -1) {
					_kafErr_format(_thread, _kafExcValueError_,
						"لا يوجد قيم كافية لفك تغليفها "
						"(من المتوقع %d, ولكن يوجد %d)",
						_argCnt, i);
				}
				else {
					_kafErr_format(_thread, _kafExcValueError_,
						"لا يوجد قيم كافية لفك تغليفها "
						"(من المتوقع على الأقل %d, ولكن يوجد %d)",
						_argCnt + _argCntAfter, i);
				}
			}
			goto Error;
		}
		*--_sp = KAFSTACKREF_FROMKAFOBJECTSTEAL(w);
	}

	if (_argCntAfter == -1) {
		/* We better have exhausted the iterator now. */
		w = kafIter_next(it);
		if (w == nullptr) {
			if (_kafErr_occurred(_thread))
				goto Error;
			KAF_DECREF(it);
			return 1;
		}
		KAF_DECREF(w);

		if (KAFLIST_CHECKEXACT(v) or KAFTUPLE_CHECKEXACT(v)
			or KAFDICT_CHECKEXACT(v)) {
			ll = KAFDICT_CHECKEXACT(v) ? kafDict_size(v) : KAF_SIZE(v);
			if (ll > _argCnt) {
				_kafErr_format(_thread, _kafExcValueError_,
					"يوجد الكثير من القيم ولا يمكن فك تغليفها (من المتوقع %d, ولكن يوجد %zd)",
					_argCnt, ll);
				goto Error;
			}
		}
		_kafErr_format(_thread, _kafExcValueError_,
			"يوجد الكثير من القيم ولا يمكن فك تغليفها (من المتوقع %d)",
			_argCnt);
		goto Error;
	}

	l = kafSequence_list(it);
	if (l == nullptr)
		goto Error;
	*--_sp = KAFSTACKREF_FROMKAFOBJECTSTEAL(l);
	i++;

	ll = KAFLIST_GET_SIZE(l);
	if (ll < _argCntAfter) {
		_kafErr_format(_thread, _kafExcValueError_,
			"لا يوجد قيم كافية لفك تغليفها (من المتوقع على الأقل %d, ولكن يوجد %zd)",
			_argCnt + _argCntAfter, _argCnt + ll);
		goto Error;
	}

	/* Pop the "after-variable" args off the list. */
	for (j = _argCntAfter; j > 0; j--, i++) {
		*--_sp = KAFSTACKREF_FROMKAFOBJECTSTEAL(KAFLIST_GET_ITEM(l, ll - j));
	}
	/* Resize the list. */
	KAF_SET_SIZE(l, ll - _argCntAfter);
	KAF_DECREF(it);
	return 1;

Error:
	for (; i > 0; i--, _sp++) {
		KAFSTACKREF_CLOSE(*_sp);
	}
	KAF_XDECREF(it);
	return 0;
}










KafObject* _kafEval_getBuiltins(KafThread* _thread) { // 2444
	KafInterpreterFrame* frame = _kafThreadState_getFrame(_thread);
	if (frame != nullptr) {
		return frame->builtins;
	}
	return _thread->interpreter->builtins;
}


KafObject* kafEval_getBuiltins() { // 2455
	KafThread* thread = _kafThread_get();
	return _kafEval_getBuiltins(thread);
}


KafObject* _kafEval_getFrameLocals(void) { // 2617
	KafThread* tstate = _kafThread_get();
	KafInterpreterFrame* current_frame = _kafThreadState_getFrame(tstate);
	if (current_frame == nullptr) {
		_kafErr_setString(tstate, _kafExcSystemError_, "لا يوجد إطار");
		return nullptr;
	}

	KafObject* locals = _kafFrame_getLocals(current_frame);
	if (locals == nullptr) {
		return nullptr;
	}

	if (KAFFRAMELOCALSPROXY_CHECK(locals)) {
		KafObject* ret = kafDict_new();
		if (ret == nullptr) {
			KAF_DECREF(locals);
			return nullptr;
		}
		if (kafDict_update(ret, locals) < 0) {
			KAF_DECREF(ret);
			KAF_DECREF(locals);
			return nullptr;
		}
		KAF_DECREF(locals);
		return ret;
	}

	return locals;
}


KafObject* kafEval_getGlobals() { // 2651
	KafThread* thread = _kafThread_get();
	KafInterpreterFrame* current_frame = _kafThreadState_getFrame(thread);
	if (current_frame == nullptr) {
		return nullptr;
	}
	return current_frame->globals;
}


KafIntT kafEval_mergeCompilerFlags(KafCompilerFlags* _cf) { // 2684
	KafThread* thread = _kafThread_get();
	KafInterpreterFrame* currentFrame = thread->currentFrame;
	KafIntT result = _cf->flags != 0;

	if (currentFrame != nullptr) {
		const KafIntT codeflags = _kafFrame_getCode(currentFrame)->flags;
		const KafIntT compilerflags = codeflags & KAFCF_MASK;
		if (compilerflags) {
			result = 1;
			_cf->flags |= compilerflags;
		}
	}
	return result;
}


KafIntT _kafEval_sliceIndex(KafObject* _v, KafSizeT* _pi) { // 2720
	KafThread* thread = _kafThread_get();
	if (!KAF_ISNONE(_v)) {
		KafSizeT x{};
		if (_kafIndex_check(_v)) {
			x = kafNumber_asSizeT(_v, nullptr);
			if (x == -1 and _kafErr_occurred(thread))
				return 0;
		}
		else {
			_kafErr_setString(thread, _kafExcTypeError_,
				"مؤشرات القطع يجب أن تكون اعداد صحيحة أو "
				"عدم أو تملك دالة __مؤشر__");
			return 0;
		}
		*_pi = x;
	}
	return 1;
}


KafObject* _kafEval_importName(KafThread* _thread, KafInterpreterFrame* _frame,
	KafObject* _name, KafObject* _fromList, KafObject* _level) { // 2683
	KafObject* importFunc{};
	if (kafMapping_getOptionalItem(_frame->builtins, &KAF_STR(__import__), &importFunc) < 0) {
		return nullptr;
	}
	if (importFunc == nullptr) {
		_kafErr_setString(_thread, _kafExcImportError_, "لم يتم العثور على __استورد__");
		return nullptr;
	}

	KafObject* locals = _frame->locals;
	if (locals == nullptr) {
		locals = KAF_NONE;
	}

	/* Fast path for not overloaded __import__. */
	if (_kafImport_isDefaultImportFunc(_thread->interpreter, importFunc)) {
		KAF_DECREF(importFunc);
		KafIntT ilevel = kafLong_asInt(_level);
		if (ilevel == -1 and _kafErr_occurred(_thread)) {
			return nullptr;
		}
		return kafImport_importModuleLevelObject(_name,
			_frame->globals, locals, _fromList, ilevel);
	}

	KafObject* args[5] = { _name, _frame->globals, locals, _fromList, _level };
	KafObject* res = kafObject_vectorCall(importFunc, args, 5, nullptr);
	KAF_DECREF(importFunc);
	return res;
}

KafObject* _kafEval_importFrom(KafThread* _thread,
	KafObject* _v, KafObject* _name) { // 2722
	KafObject* x{};
	KafObject* fullmodname{}, * modName{}, * origin{}, * modNameOrUnknown{}, * errmsg{}, * spec{};

	if (kafObject_getOptionalAttr(_v, _name, &x) != 0) {
		return x;
	}

	if (kafObject_getOptionalAttr(_v, &KAF_STR(__name__), &modName) < 0) {
		return nullptr;
	}
	if (modName == nullptr or !KAFUSTR_CHECK(modName)) {
		KAF_CLEAR(modName);
		goto error;
	}
	fullmodname = kafUStr_fromFormat("%U.%U", modName, _name);
	if (fullmodname == nullptr) {
		KAF_DECREF(modName);
		return nullptr;
	}
	x = kafImport_getModule(fullmodname);
	KAF_DECREF(fullmodname);
	if (x == nullptr and !_kafErr_occurred(_thread)) {
		goto error;
	}
	KAF_DECREF(modName);
	return x;
error:
	if (modName == nullptr) {
		modNameOrUnknown = kafUStr_fromString("<unknown module name>");
		if (modNameOrUnknown == nullptr) {
			return nullptr;
		}
	}
	else {
		modNameOrUnknown = modName;
	}

	origin = nullptr;
	if (kafObject_getOptionalAttr(_v, &KAF_STR(__spec__), &spec) < 0) {
		KAF_DECREF(modNameOrUnknown);
		return nullptr;
	}
	if (spec == nullptr) {
		errmsg = kafUStr_fromFormat(
			"cannot import name %R from %R (unknown location)",
			_name, modNameOrUnknown
		);
		goto done_with_errmsg;
	}
	if (_kafModuleSpec_getFileOrigin(spec, &origin) < 0) {
		goto done;
	}

	KafIntT isPossiblyShadowing; isPossiblyShadowing = _kafModule_isPossiblyShadowing(origin);
	if (isPossiblyShadowing < 0) {
		goto done;
	}
	KafIntT isPossiblyShadowingStdlib; isPossiblyShadowingStdlib = 0;
	if (isPossiblyShadowing) {
		KafObject* stdlibModules = kafSys_getObject("stdlib_module_names");
		if (stdlibModules and KAFANYSET_CHECK(stdlibModules)) {
			isPossiblyShadowingStdlib = kafSet_contains(stdlibModules, modNameOrUnknown);
			if (isPossiblyShadowingStdlib < 0) {
				goto done;
			}
		}
	}

	if (isPossiblyShadowingStdlib) {
		errmsg = kafUStr_fromFormat(
			"cannot import name %R from %R "
			"(consider renaming %R since it has the same "
			"name as the standard library module named %R "
			"and prevents importing that standard library module)",
			_name, modNameOrUnknown, origin, modNameOrUnknown
		);
	}
	else {
		KafIntT rc = _kafModuleSpec_isInitializing(spec);
		if (rc < 0) {
			goto done;
		}
		else if (rc > 0) {
			if (isPossiblyShadowing) {
				// For non-stdlib modules, only mention the possibility of
				// shadowing if the module is being initialized.
				errmsg = kafUStr_fromFormat(
					"cannot import name %R from %R "
					"(consider renaming %R if it has the same name "
					"as a library you intended to import)",
					_name, modNameOrUnknown, origin
				);
			}
			else if (origin) {
				errmsg = kafUStr_fromFormat(
					"cannot import name %R from partially initialized module %R "
					"(most likely due to a circular import) (%S)",
					_name, modNameOrUnknown, origin
				);
			}
			else {
				errmsg = kafUStr_fromFormat(
					"cannot import name %R from partially initialized module %R "
					"(most likely due to a circular import)",
					_name, modNameOrUnknown
				);
			}
		}
		else {
			if (origin) {
				errmsg = kafUStr_fromFormat(
					"cannot import name %R from %R (%S)",
					_name, modNameOrUnknown, origin
				);
			}
			else {
				errmsg = kafUStr_fromFormat(
					"cannot import name %R from %R (unknown location)",
					_name, modNameOrUnknown
				);
			}
		}
	}

done_with_errmsg:
	//_kafErr_setImportErrorWithNameFrom(errmsg, modName, origin, _name);
	KAF_DECREF(errmsg);

done:
	KAF_XDECREF(origin);
	KAF_XDECREF(spec);
	KAF_DECREF(modNameOrUnknown);
	return nullptr;
}

// 2861 
#define CANNOT_CATCH_MSG "catching classes that do not inherit from "\
                         "BaseException is not allowed"

#define CANNOT_EXCEPT_STAR_EG "catching ExceptionGroup with except* "\
                              "is not allowed. Use except instead."

KafIntT _kafEval_checkExceptTypeValid(KafThread* _thread, KafObject* _right) { // 2867
	if (KAFTUPLE_CHECK(_right)) {
		KafSizeT i{}, length{};
		length = KAFTUPLE_GET_SIZE(_right);
		for (i = 0; i < length; i++) {
			KafObject* exc = KAFTUPLE_GET_ITEM(_right, i);
			if (!KAFEXCEPTIONCLASS_CHECK(exc)) {
				_kafErr_setString(_thread, _kafExcTypeError_,
					CANNOT_CATCH_MSG);
				return -1;
			}
		}
	}
	else {
		if (!KAFEXCEPTIONCLASS_CHECK(_right)) {
			_kafErr_setString(_thread, _kafExcTypeError_,
				CANNOT_CATCH_MSG);
			return -1;
		}
	}
	return 0;
}

KafIntT _kafEval_checkExceptStarTypeValid(KafThread* _thread, KafObject* _right) { // 2892
	if (_kafEval_checkExceptTypeValid(_thread, _right) < 0) {
		return -1;
	}

	/* reject except *ExceptionGroup */

	KafIntT isSubclass = 0;
	if (KAFTUPLE_CHECK(_right)) {
		KafSizeT length = KAFTUPLE_GET_SIZE(_right);
		for (KafSizeT i = 0; i < length; i++) {
			KafObject* exc = KAFTUPLE_GET_ITEM(_right, i);
			isSubclass = kafObject_isSubclass(exc, _kafExcBaseExceptionGroup_);
			if (isSubclass < 0) {
				return -1;
			}
			if (isSubclass) {
				break;
			}
		}
	}
	else {
		isSubclass = kafObject_isSubclass(_right, _kafExcBaseExceptionGroup_);
		if (isSubclass < 0) {
			return -1;
		}
	}
	if (isSubclass) {
		_kafErr_setString(_thread, _kafExcTypeError_,
			CANNOT_EXCEPT_STAR_EG);
		return -1;
	}
	return 0;
}


KafIntT _kafCheck_argsIterable(KafThread* _thread, KafObject* _func, KafObject* _args) { // 2951
	if (KAF_TYPE(_args)->iter == nullptr and !kafSequence_check(_args)) {
		_kafErr_clear(_thread);
		KafObject* funcstr = _kafObject_functionStr(_func);
		if (funcstr != nullptr) {
			_kafErr_format(_thread, _kafExcTypeError_,
				"%U المعامل بعد * يجب أن يكون قابل للتكرار, وليس %.200s",
				funcstr, KAF_TYPE(_args)->name);
			KAF_DECREF(funcstr);
		}
		return -1;
	}
	return 0;
}


void _kafEval_loadGlobalStackRef(KafObject* _globals, KafObject* _builtins,
	KafObject* _name, KafStackRef* _writeto) { // 3225
	KafObject* res{};
	if (KAFDICT_CHECKEXACT(_globals) and KAFDICT_CHECKEXACT(_builtins)) {
		_kafDict_loadGlobalStackRef((KafDictObject*)_globals,
			(KafDictObject*)_builtins, _name, _writeto);
		if (KAFSTACKREF_ISNULL(*_writeto) and !kafErr_occurred()) {
			_kafEval_formatExcCheckArg(KAFTHREADSTATE_GET(), _kafExcNameError_,
				NAME_ERROR_MSG, _name);
		}
	}
	else {
		KafObject* res{};
		if (kafMapping_getOptionalItem(_globals, _name, &res) < 0) {
			*_writeto = _kafStackRefNull_;
			return;
		}
		if (res == nullptr) {
			/* namespace 2: builtins */
			if (kafMapping_getOptionalItem(_builtins, _name, &res) < 0) {
				*_writeto = _kafStackRefNull_;
				return;
			}
			if (res == nullptr) {
				_kafEval_formatExcCheckArg(
					KAFTHREADSTATE_GET(), _kafExcNameError_,
					NAME_ERROR_MSG, _name);
			}
		}
		*_writeto = KAFSTACKREF_FROMKAFOBJECTSTEAL(res);
	}
}


void _kafEval_formatExcCheckArg(KafThread* _thread, KafObject* _exc,
	const char* _formatStr, KafObject* _obj) { // 3093
	const char* objStr{};

	if (!_obj)
		return;

	objStr = kafUStr_asUTF8(_obj);
	if (!objStr)
		return;

	_kafErr_format(_thread, _exc, _formatStr, objStr);

	if (_exc == _kafExcNameError_) {
		KafObject* _exc = kafErr_getRaisedException();
		if (kafErr_givenExceptionMatches(_exc, _kafExcNameError_)) {
			if (((KafNameErrorObject*)_exc)->name == nullptr) {
				(void)kafObject_setAttr(_exc, &KAF_STR(Name), _obj);
			}
		}
		kafErr_setRaisedException(_exc);
	}
}


KafObject* _kafEval_loadName(KafThread* _thread,
	KafInterpreterFrame* _frame, KafObject* _name) { // 3133

	KafObject* value{};
	if (_frame->locals == nullptr) {
		_kafErr_setString(_thread, _kafExcSystemError_,
			"اسماء_محلية فارغة");
		return nullptr;
	}
	if (kafMapping_getOptionalItem(_frame->locals, _name, &value) < 0) {
		return nullptr;
	}
	if (value != nullptr) {
		return value;
	}
	if (kafDict_getItemRef(_frame->globals, _name, &value) < 0) {
		return nullptr;
	}
	if (value != nullptr) {
		return value;
	}
	if (kafMapping_getOptionalItem(_frame->builtins, _name, &value) < 0) {
		return nullptr;
	}
	if (value == nullptr) {
		_kafEval_formatExcCheckArg(
			_thread, _kafExcNameError_,
			NAME_ERROR_MSG, _name);
	}
	return value;
}
