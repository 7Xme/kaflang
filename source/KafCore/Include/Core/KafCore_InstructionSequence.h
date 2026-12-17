#pragma once

#include "KafCore_SymTable.h"




class KafExceptHandlerInfo { // 15
public:
	KafIntT label{};
	KafIntT startDepth{};
	KafIntT preserveLastI{};
};

class KafInstruction { // 21
public:
	KafIntT opcode{};
	KafIntT oparg{};
	KafSourceLocation loc{};
	KafExceptHandlerInfo exceptHandlerInfo{};

	/* Temporary fields, used by the assembler and in instr_sequence_to_cfg */
	KafIntT target{};
	KafIntT offset{};
};

class KafInstructionSequence { // 32
public:
	KAFOBJECT_HEAD;
	KafInstruction* instrs{};
	KafIntT allocated{};
	KafIntT used{};

	KafIntT nextFreeLabel{}; /* next free label id */

	/* Map of a label id to instruction offset (index into s_instrs).
	 * If labelmap is nullptr, then each label id is the offset itself.
	 */
	KafIntT* labelMap{};
	KafIntT labelMapSize{};

	/* KafList of instruction sequences of nested functions */
	KafObject* nested{};
};

class KafJumpTargetLabel { // 50
public:
	KafIntT id{};
};

#define NO_LABEL KafJumpTargetLabel({-1})

#define SAME_JUMP_TARGET_LABEL(_l1, _l2) ((_l1).id == (_l2).id)
#define IS_JUMP_TARGET_LABEL(_l) (!SAME_JUMP_TARGET_LABEL(_l, NO_LABEL))

typedef KafInstructionSequence InstrSequence; //* kaf
typedef KafSourceLocation Location; //* kaf

KAFAPI_FUNC(KafObject*) _kafInstructionSequence_new(); // 59
KafIntT _kafInstructionSequence_useLabel(InstrSequence*, KafIntT); // 56
KafIntT _kafInstructionSequence_addOp(InstrSequence*, KafIntT, KafIntT, Location); // 57


KafJumpTargetLabel _kafInstructionSequence_newLabel(InstrSequence*); // 60
KafIntT _kafInstructionSequence_applyLabelMap(InstrSequence* ); // 61
KafIntT _kafInstructionSequence_insertInstruction(InstrSequence*, KafIntT,
	KafIntT, KafIntT, Location); // 62

KafIntT _kafInstructionSequence_addNested(InstrSequence*, InstrSequence*); // 64
void kafInstructionSequence_fini(InstrSequence*); // 65
extern KafTypeObject _kafInstructionSequenceType_; // 67
