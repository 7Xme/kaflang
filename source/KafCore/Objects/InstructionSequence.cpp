#include "kaf.h"

#include "KafCore_Compile.h"
#include "KafCore_OpcodeUtils.h"
#include "KafCore_OpcodeMetaData.h"


 // 16
typedef KafInstruction Instruction;
typedef KafInstructionSequence InstrSequence;
typedef KafSourceLocation Location;

 // 20
#define INITIAL_INSTR_SEQUENCE_SIZE 100
#define INITIAL_INSTR_SEQUENCE_LABELS_MAP_SIZE 10


 // 25
#undef SUCCESS
#undef ERROR
#define SUCCESS 0
#define ERROR -1

#define RETURN_IF_ERROR(_x)  \
    if ((_x) == -1) {        \
        return ERROR;       \
    }



static KafIntT instrSequence_nextInst(InstrSequence * _seq) { // 35
	RETURN_IF_ERROR(
		_kafCompiler_ensureArrayLargeEnough(_seq->used + 1,
			(void**)&_seq->instrs, &_seq->allocated,
			INITIAL_INSTR_SEQUENCE_SIZE, sizeof(Instruction)));
	return _seq->used++;
}


KafJumpTargetLabel _kafInstructionSequence_newLabel(InstrSequence* _seq) { // 50
	KafJumpTargetLabel lbl = { ++_seq->nextFreeLabel };
	return lbl;
}


KafIntT _kafInstructionSequence_useLabel(InstrSequence* _seq, KafIntT _lbl) { // 57
	KafIntT oldSize = _seq->labelMapSize;
	RETURN_IF_ERROR(
		_kafCompiler_ensureArrayLargeEnough(_lbl,
			(void**)&_seq->labelMap,
			&_seq->labelMapSize,
			INITIAL_INSTR_SEQUENCE_LABELS_MAP_SIZE,
			sizeof(KafIntT)));

	for (KafIntT i = oldSize; i < _seq->labelMapSize; i++) {
		_seq->labelMap[i] = -111;  /* something weird, for debugging */
	}
	_seq->labelMap[_lbl] = _seq->used; /* label refers to the next instruction */
	return SUCCESS;
}

KafIntT _kafInstructionSequence_applyLabelMap(InstrSequence* _instrs) { // 75
	if (_instrs->labelMap == nullptr) {
		return SUCCESS;
	}
	for (KafIntT i = 0; i < _instrs->used; i++) {
		Instruction* instr = &_instrs->instrs[i];
		if (HAS_TARGET(instr->opcode)) {
			instr->oparg = _instrs->labelMap[instr->oparg];
		}
		KafExceptHandlerInfo* hi = &instr->exceptHandlerInfo;
		if (hi->label >= 0) {
			hi->label = _instrs->labelMap[hi->label];
		}
	}
	kafMem_dataFree(_instrs->labelMap);
	_instrs->labelMap = nullptr;
	_instrs->labelMapSize = 0;
	return SUCCESS;
}

 // 102
#define MAX_OPCODE 511

KafIntT _kafInstructionSequence_addOp(InstrSequence * _seq,
	KafIntT _opcode, KafIntT _oparg, Location _loc) { // 104

	KafIntT idx = instrSequence_nextInst(_seq);
	RETURN_IF_ERROR(idx);
	Instruction* ci = &_seq->instrs[idx];
	ci->opcode = _opcode;
	ci->oparg = _oparg;
	ci->loc = _loc;
	return SUCCESS;
}

KafIntT _kafInstructionSequence_insertInstruction(InstrSequence* _seq, KafIntT _pos,
	KafIntT _opcode, KafIntT _oparg, Location _loc) { // 122
	KafIntT lastIdx = instrSequence_nextInst(_seq);
	RETURN_IF_ERROR(lastIdx);
	for (KafIntT i = lastIdx - 1; i >= _pos; i--) {
		_seq->instrs[i + 1] = _seq->instrs[i];
	}
	Instruction* ci = &_seq->instrs[_pos];
	ci->opcode = _opcode;
	ci->oparg = _oparg;
	ci->loc = _loc;

	/* fix the labels map */
	for (KafIntT lbl = 0; lbl < _seq->labelMapSize; lbl++) {
		if (_seq->labelMap[lbl] >= _pos) {
			_seq->labelMap[lbl]++;
		}
	}
	return SUCCESS;
}


KafIntT _kafInstructionSequence_addNested(InstrSequence* _seq,
	InstrSequence* _nested) { // 146
	if (_seq->nested == nullptr) {
		_seq->nested = kafList_new(0);
		if (_seq->nested == nullptr) {
			return ERROR;
		}
	}
	if (kafList_append(_seq->nested, (KafObject*)_nested) < 0) {
		return ERROR;
	}
	return SUCCESS;
}



void kafInstructionSequence_fini(InstrSequence* _seq) { // 161
	KAF_XDECREF(_seq->nested);

	kafMem_dataFree(_seq->labelMap);
	_seq->labelMap = nullptr;

	kafMem_dataFree(_seq->instrs);
	_seq->instrs = nullptr;
}



static KafInstructionSequence* instSeq_create(void) { // 178
	KafInstructionSequence* seq_{};
	seq_ = KAFOBJECT_GC_NEW(KafInstructionSequence, &_kafInstructionSequenceType_);
	if (seq_ == nullptr) {
		return nullptr;
	}
	seq_->instrs = nullptr;
	seq_->allocated = 0;
	seq_->used = 0;
	seq_->nextFreeLabel = 0;
	seq_->labelMap = nullptr;
	seq_->labelMapSize = 0;
	seq_->nested = nullptr;

	kafObject_gcTrack(seq_);
	return seq_;
}



KafObject* _kafInstructionSequence_new() { // 197
	KafInstructionSequence* seq = instSeq_create();
	if (seq == nullptr) {
		return nullptr;
	}
	return (KafObject*)seq;
}




static void instSeq_dealloc(KafInstructionSequence* _seq) { // 390
	kafObject_gcUnTrack(_seq);
	KAF_TRASHCAN_BEGIN(_seq, instSeq_dealloc)
	kafInstructionSequence_fini(_seq);
	kafObject_gcDel(_seq);
	KAF_TRASHCAN_END
}


KafTypeObject _kafInstructionSequenceType_ = { // 414
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "تعليمات_تتالي",
	.basicSize = sizeof(KafInstructionSequence),
	.dealloc = (Destructor)instSeq_dealloc,
	.getAttro = kafObject_genericGetAttr,

	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
};
