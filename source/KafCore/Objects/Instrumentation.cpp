#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_Eval.h"
#include "KafCore_CriticalSection.h"
#include "KafCore_Frame.h"
#include "KafCore_Interpreter.h"

#include "KafCore_OpcodeMetaData.h"



// 41
#define LOCK_CODE(_code)                                             \
    KAF_BEGIN_CRITICAL_SECTION(_code)

#define UNLOCK_CODE()   KAF_END_CRITICAL_SECTION()

#define MODIFY_BYTECODE(code, func, ...)                       \
    do {                                                       \
        KafCodeObject* co = (code);                             \
        for (KafSizeT i = 0; i < code->coTlbc->size; i++) { \
            char *bc = co->coTlbc->entries[i];                \
            if (bc == nullptr) {                                  \
                continue;                                      \
            }                                                  \
            (func)((KafCodeUnit*)bc, __VA_ARGS__);           \
        }                                                      \
    } while (0)


KafObject _kafInstrumentationDisable_ = KAFOBJECT_HEAD_INIT(&_kafBaseObjectType_); // 54

KafObject _kafInstrumentationMissing_ = KAFOBJECT_HEAD_INIT(&_kafBaseObjectType_); // 56





static const uint8_t _deInstrument_[256] = { // 94
	0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	CALL_KW, // INSTRUMENTED_CALL_KW // 241
	CALL_FUNCTION_EX, // INSTRUMENTED_CALL_FUNCTION_EX // 242
	0,0,0,0,0,0,0,0,0,
	CALL, // INSTRUMENTED_CALL // 252
};



KafIntT _kafInstruction_getLength(KafCodeObject* code,
	KafIntT offset) { // 321
	//ASSERT_WORLD_STOPPED_OR_LOCKED(code);

	KafIntT opcode = kafAtomic_loadUint8Relaxed(&KAFCODE_CODE(code)[offset].op.code);
	if (opcode == INSTRUMENTED_LINE) {
		opcode = code->monitoring->lines[offset].originalOpcode;
	}
	if (opcode == INSTRUMENTED_INSTRUCTION) {
		opcode = code->monitoring->perInstructionOpcodes[offset];
	}
	int deinstrumented = _deInstrument_[opcode];
	if (deinstrumented) {
		opcode = deinstrumented;
	}
	else {
		opcode = _kafOpcodeDeopt_[opcode];
	}
	if (opcode == ENTER_EXECUTOR) {
		KafIntT exec_index = KAFCODE_CODE(code)[offset].op.arg;
		KafExecutorObject* exec = code->executors->executors[exec_index];
		opcode = _kafOpcodeDeopt_[exec->data.opcode];
	}
	return 1 + _kafOpcodeCaches_[opcode];
}



KafCodeUnit _kaf_getBaseCodeUnit(KafCodeObject* _code, KafIntT _i) { // 583
	KafCodeUnit* src_instr = KAFCODE_CODE(_code) + _i;
	KafCodeUnit inst = {
		.cache = kafAtomic_loadUint16Relaxed(&(*(uint16_t*)src_instr))};
	KafIntT opcode = inst.op.code;
	if (opcode < MIN_INSTRUMENTED_OPCODE) {
		inst.op.code = _kafOpcodeDeopt_[opcode];
		return inst;
	}
	if (opcode == ENTER_EXECUTOR) {
		KafExecutorObject* exec = _code->executors->executors[inst.op.arg];
		opcode = _kafOpcodeDeopt_[exec->data.opcode];
		inst.op.code = opcode;
		inst.op.arg = exec->data.oparg;
		return inst;
	}
	if (opcode == INSTRUMENTED_LINE) {
		opcode = _code->monitoring->lines[_i].originalOpcode;
	}
	if (opcode == INSTRUMENTED_INSTRUCTION) {
		opcode = _code->monitoring->perInstructionOpcodes[_i];
	}

	KafIntT deinstrumented = _deInstrument_[opcode];
	if (deinstrumented) {
		inst.op.code = deinstrumented;
	}
	else {
		inst.op.code = _kafOpcodeDeopt_[opcode];
	}
	return inst;
}


//KafIntT _kaf_callInstrumentation2args( KafThread* _thread, KafIntT _event, KafInterpreterFrame* _frame,
//	KafCodeUnit* _instr, KafObject* _arg0, KafObject* _arg1) { // 1164
//	KafObject* args[5] = { nullptr, nullptr, nullptr, _arg0, _arg1 };
//	return call_instrumentationVector(_thread, _event, _frame, _instr, 4, args);
//}


static KafIntT instrument_lockHeld(KafCodeObject* _code, KafInterpreter* _interp) { // 1852
	//if (isVersion_upToDate(_code, _interp)) {
	//	return 0;
	//}

	//return forceInstrument_lockHeld(_code, _interp);
	return 1; //* kaf
}

KafIntT _kaf_instrument(KafCodeObject* _code, KafInterpreter* _interp) { // 1868
	KafIntT res{};
	LOCK_CODE(_code);
	res = instrument_lockHeld(_code, _interp);
	UNLOCK_CODE();
	return res;
}
