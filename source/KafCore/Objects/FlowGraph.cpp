#include "kaf.h"

#include "KafCore_FlowGraph.h"
#include "KafCore_Compile.h"

#include "KafCore_OpcodeUtils.h"
#include "KafCore_OpcodeMetaData.h"


 // 13
#undef SUCCESS
#undef ERROR
#define SUCCESS 0
#define ERROR -1

#define RETURN_IF_ERROR(X)  \
    if ((X) == -1) {        \
        return ERROR;       \
    }
 // 21

#define DEFAULT_BLOCK_SIZE 16 // 23


typedef KafJumpTargetLabel JumpTargetLabel; // 26

class KafCFGInstruction { // 28
public:
	KafIntT opcode{};
	KafIntT oparg{};
	KafSourceLocation loc{};
	class KafCFGBasicBlock* target{}; /* target block (if jump instruction) */
	class KafCFGBasicBlock* except{}; /* target block when exception is raised */
};


typedef KafCFGInstruction CFGInstr; //* kaf


class KafCFGBasicBlock { // 36
public:
	KafCFGBasicBlock* list{};
	KafJumpTargetLabel label{};
	class KafCFGExceptStack* exceptStack{};
	CFGInstr* instr{};
	KafCFGBasicBlock* next{};
	KafIntT iused{};
	KafIntT ialloc{};
	uint64_t unsafeLocalsMask{};
	KafIntT predecessors{};
	KafIntT startDepth{};
	unsigned preserveLastI : 1;
	unsigned visited : 1;
	unsigned exceptHandler : 1;
	unsigned cold : 1;
	unsigned warm : 1;
};


typedef KafCFGBasicBlock BasicBlock; //* kaf



class KafCFGBuilder { // 74
public:
	/* The entryblock, at which control flow begins. All blocks of the
	   CFG are reachable through the b_next links */
	KafCFGBasicBlock* entryBlock{};
	/* Pointer to the most recently allocated block.  By following
	   list links, you can reach all allocated blocks. */
	KafCFGBasicBlock* blockList{};
	/* pointer to the block currently being constructed */
	KafCFGBasicBlock* curBlock{};
	/* label for the next instruction to be placed */
	KafJumpTargetLabel currentLabel{};
};







typedef KafCFGBuilder CFGBuilder; // 87


// 91
#define SAME_LABEL(_l1, _l2) ((_l1).id == (_l2).id)
#define IS_LABEL(_l) (!SAME_LABEL((_l), (NO_LABEL)))

#define LOCATION(_lno, _endLno, _col, _endCol) {_lno, _endLno, _col, _endCol} // 94

static inline KafIntT is_blockPush(CFGInstr* _i) { // 97
	return IS_BLOCK_PUSH_OPCODE(_i->opcode);
}



static inline KafIntT is_jump(CFGInstr* _i) { // 105
	return OPCODE_HAS_JUMP(_i->opcode);
}

 // 110
/* One arg*/
#define INSTR_SET_OP1(_i, _op, _arg) \
    do { \
        CFGInstr *instrPtr = _i; \
        instrPtr->opcode = _op; \
        instrPtr->oparg = _arg; \
    } while (0);


 // 120
/* No args*/
#define INSTR_SET_OP0(_i, _op) \
    do { \
        CFGInstr *instrPtr = _i; \
        instrPtr->opcode = _op; \
        instrPtr->oparg = 0; \
    } while (0);


static KafIntT basicBlock_nextInstr(BasicBlock* _b) { // 135
	RETURN_IF_ERROR(
		_kafCompiler_ensureArrayLargeEnough(
			_b->iused + 1,
			(void**)&_b->instr,
			&_b->ialloc,
			DEFAULT_BLOCK_SIZE,
			sizeof(CFGInstr)));
	return _b->iused++;
}

static CFGInstr* basicBlock_lastInstr(const BasicBlock* _b) { // 149
	if (_b->iused > 0) {
		return &_b->instr[_b->iused - 1];
	}
	return nullptr;
}

static BasicBlock* cfgBuilder_newBlock(CFGBuilder* _g) { // 163
	BasicBlock* b_ = (BasicBlock*)kafMem_dataAlloc(sizeof(BasicBlock));
	if (b_ == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	b_->list = _g->blockList;
	_g->blockList = b_;
	b_->label = NO_LABEL;
	return b_;
}

static KafIntT basicBlock_addOp(BasicBlock* _b, KafIntT _opcode,
	KafIntT _oparg, Location _loc) { // 178
	KafIntT off_ = basicBlock_nextInstr(_b);
	if (off_ < 0) {
		return ERROR;
	}
	CFGInstr* i = &_b->instr[off_];
	i->opcode = _opcode;
	i->oparg = _oparg;
	i->target = nullptr;
	i->loc = _loc;

	return SUCCESS;
}

static KafIntT basicBlock_addJump(BasicBlock* _b, KafIntT _opcode,
	BasicBlock* _target, Location _loc) { // 199
	CFGInstr* last = basicBlock_lastInstr(_b);
	if (last and is_jump(last)) {
		return ERROR;
	}

	RETURN_IF_ERROR(
		basicBlock_addOp(_b, _opcode, _target->label.id, _loc));
	last = basicBlock_lastInstr(_b);
	last->target = _target;
	return SUCCESS;
}


static inline KafIntT basicBlock_appendInstructions(BasicBlock* _to, BasicBlock* _from) { // 215
	for (KafIntT i = 0; i < _from->iused; i++) {
		KafIntT n = basicBlock_nextInstr(_to);
		if (n < 0) {
			return ERROR;
		}
		_to->instr[n] = _from->instr[i];
	}
	return SUCCESS;
}

static inline KafIntT basicBlock_noFallThrough(const BasicBlock* _b) { // 227
	CFGInstr* last = basicBlock_lastInstr(_b);
	return (last and
		(IS_SCOPE_EXIT_OPCODE(last->opcode) or
			IS_UNCONDITIONAL_JUMP_OPCODE(last->opcode)));
}

#define BB_NO_FALLTHROUGH(_b) (basicBlock_noFallThrough(_b))
#define BB_HAS_FALLTHROUGH(_b) (!basicBlock_noFallThrough(_b)) // 236

static BasicBlock* copy_basicBlock(CFGBuilder* _g, BasicBlock* _block) { // 238
	BasicBlock* result = cfgBuilder_newBlock(_g);
	if (result == nullptr) {
		return nullptr;
	}
	if (basicBlock_appendInstructions(result, _block) < 0) {
		return nullptr;
	}
	return result;
}

static KafIntT basicBlock_insertInstruction(BasicBlock* _block,
	KafIntT _pos, CFGInstr* _instr) { // 255
	RETURN_IF_ERROR(basicBlock_nextInstr(_block));
	for (KafIntT i = _block->iused - 1; i > _pos; i--) {
		_block->instr[i] = _block->instr[i - 1];
	}
	_block->instr[_pos] = *_instr;
	return SUCCESS;
}




static BasicBlock* cfgBuilder_useNextBlock(CFGBuilder* _g, BasicBlock* _block) { // 321
	_g->curBlock->next = _block;
	_g->curBlock = _block;
	return _block;
}

static inline KafIntT basicBlock_exitsScope(const BasicBlock* _b) { // 330
	CFGInstr* last = basicBlock_lastInstr(_b);
	return last and IS_SCOPE_EXIT_OPCODE(last->opcode);
}

static inline KafIntT basicBlock_hasEvalBreak(const BasicBlock* _b) { // 335
	for (KafIntT i = 0; i < _b->iused; i++) {
		if (OPCODE_HAS_EVAL_BREAK(_b->instr[i].opcode)) {
			return true;
		}
	}
	return false;
}

static bool cfgBuilder_currentBlockIsTerminated(CFGBuilder* _g) { // 346
	CFGInstr* last = basicBlock_lastInstr(_g->curBlock);
	if (last and IS_TERMINATOR_OPCODE(last->opcode)) {
		return true;
	}
	if (IS_LABEL(_g->currentLabel)) {
		if (last or IS_LABEL(_g->curBlock->label)) {
			return true;
		}
		else {
			_g->curBlock->label = _g->currentLabel;
			_g->currentLabel = NO_LABEL;
		}
	}
	return false;
}

static KafIntT cfgBuilder_maybeStartNewBlock(CFGBuilder* _g) { // 366
	if (cfgBuilder_currentBlockIsTerminated(_g)) {
		BasicBlock* b = cfgBuilder_newBlock(_g);
		if (b == nullptr) {
			return ERROR;
		}
		b->label = _g->currentLabel;
		_g->currentLabel = NO_LABEL;
		cfgBuilder_useNextBlock(_g, b);
	}
	return SUCCESS;
}







static KafIntT init_cfgBuilder(CFGBuilder* _g) { // 402
	_g->blockList = nullptr;
	BasicBlock* block = cfgBuilder_newBlock(_g);
	if (block == nullptr) {
		return ERROR;
	}
	_g->curBlock = _g->entryBlock = block;
	_g->currentLabel = NO_LABEL;
	return SUCCESS;
}

CFGBuilder* _kafCFGBuilder_new(void) { // 415
	CFGBuilder* g_ = (CFGBuilder*)kafMem_dataAlloc(sizeof(CFGBuilder));
	if (g_ == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	memset(g_, 0, sizeof(CFGBuilder));
	if (init_cfgBuilder(g_) < 0) {
		kafMem_dataFree(g_);
		return nullptr;
	}
	return g_;
}








void kafCFGBuilder_free(CFGBuilder* _g) { // 430
	if (_g == nullptr) {
		return;
	}
	BasicBlock* b = _g->blockList;
	while (b != nullptr) {
		if (b->instr) {
			kafMem_dataFree((void*)b->instr);
		}
		BasicBlock* next = b->list;
		kafMem_dataFree((void*)b);
		b = next;
	}
	kafMem_dataFree(_g);
}

KafIntT _kafCFGBuilder_checkSize(CFGBuilder* _g) { // 450
	KafIntT nBlocks = 0;
	for (BasicBlock* b = _g->blockList; b != nullptr; b = b->list) {
		nBlocks++;
	}
	if ((KafUSizeT)nBlocks > SIZE_MAX / sizeof(BasicBlock*)) {
		//kafErr_noMemory();
		return ERROR;
	}
	return SUCCESS;
}


KafIntT _kafCFGBuilder_useLabel(CFGBuilder* _g, JumpTargetLabel _lbl) { // 464
	_g->currentLabel = _lbl;
	return cfgBuilder_maybeStartNewBlock(_g);
}


KafIntT _kafCFGBuilder_addOp(CFGBuilder* _g, KafIntT _opcode,
	KafIntT _oparg, Location _loc) { // 470
	RETURN_IF_ERROR(cfgBuilder_maybeStartNewBlock(_g));
	return basicBlock_addOp(_g->curBlock, _opcode, _oparg, _loc);
}

static BasicBlock* next_nonemptyBlock(BasicBlock* _b) { // 478
	while (_b and _b->iused == 0) {
		_b = _b->next;
	}
	return _b;
}

static KafIntT normalizeJumps_inBlock(CFGBuilder* _g, BasicBlock* _b) { // 540
	CFGInstr* last = basicBlock_lastInstr(_b);
	if (last == nullptr or !is_jump(last) or IS_UNCONDITIONAL_JUMP_OPCODE(last->opcode)) {
		return SUCCESS;
	}

	bool isForward = last->target->visited == 0;
	if (isForward) {
		return SUCCESS;
	}

	KafIntT reversedOpcode = 0;
	switch (last->opcode) {
	case POP_JUMP_IF_NOT_NONE:
		reversedOpcode = POP_JUMP_IF_NONE;
		break;
	case POP_JUMP_IF_NONE:
		reversedOpcode = POP_JUMP_IF_NOT_NONE;
		break;
	case POP_JUMP_IF_FALSE:
		reversedOpcode = POP_JUMP_IF_TRUE;
		break;
	case POP_JUMP_IF_TRUE:
		reversedOpcode = POP_JUMP_IF_FALSE;
		break;
	}

	BasicBlock* target = last->target;
	BasicBlock* backwardsJump = cfgBuilder_newBlock(_g);
	if (backwardsJump == nullptr) {
		return ERROR;
	}
	RETURN_IF_ERROR(
		basicBlock_addJump(backwardsJump, JUMP, target, last->loc));
	last->opcode = reversedOpcode;
	last->target = _b->next;

	backwardsJump->cold = _b->cold;
	backwardsJump->next = _b->next;
	_b->next = backwardsJump;
	return SUCCESS;
}



static KafIntT normalize_jumps(CFGBuilder* _g) { // 590
	BasicBlock* entryBlock = _g->entryBlock;
	for (BasicBlock* b = entryBlock; b != nullptr; b = b->next) {
		b->visited = 0;
	}
	for (BasicBlock* b = entryBlock; b != nullptr; b = b->next) {
		b->visited = 1;
		RETURN_IF_ERROR(normalizeJumps_inBlock(_g, b));
	}
	return SUCCESS;
}


static KafIntT check_cfg(CFGBuilder* _g) { // 605
	for (BasicBlock* b_ = _g->entryBlock; b_ != nullptr; b_ = b_->next) {
		for (KafIntT i = 0; i < b_->iused; i++) {
			KafIntT opcode = b_->instr[i].opcode;
			if (IS_TERMINATOR_OPCODE(opcode)) {
				if (i != b_->iused - 1) {
					kafErr_setString(_kafExcSystemError_, "يوجد عيب في الرسم البياني للتحكم بالتدفق cfg.");
					return ERROR;
				}
			}
		}
	}
	return SUCCESS;
}



static KafIntT get_maxLabel(BasicBlock* _entryBlock) { // 622
	KafIntT lbl = -1;
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		if (b->label.id > lbl) {
			lbl = b->label.id;
		}
	}
	return lbl;
}



static KafIntT translateJump_labelsToTargets(BasicBlock* _entryBlock) { // 635
	KafIntT maxLabel = get_maxLabel(_entryBlock);
	KafUSizeT mapSize = sizeof(BasicBlock*) * (maxLabel + 1);
	BasicBlock** label2block = (BasicBlock**)kafMem_dataAlloc(mapSize ? mapSize : 1); //* kaf
	if (!label2block) {
		//kafErr_noMemory();
		return ERROR;
	}
	memset(label2block, 0, mapSize);
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		if (b->label.id >= 0) {
			label2block[b->label.id] = b;
		}
	}
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		for (KafIntT i = 0; i < b->iused; i++) {
			CFGInstr* instr = &b->instr[i];
			if (HAS_TARGET(instr->opcode)) {
				KafIntT lbl = instr->oparg;
				instr->target = label2block[lbl];
			}
		}
	}
	kafMem_dataFree(label2block);
	return SUCCESS;
}





static KafIntT mark_exceptHandlers(BasicBlock* _entryBlock) { // 668
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		for (KafIntT i = 0; i < b->iused; i++) {
			CFGInstr* instr = &b->instr[i];
			if (is_blockPush(instr)) {
				instr->target->exceptHandler = 1;
			}
		}
	}
	return SUCCESS;
}





class KafCFGExceptStack { // 687
public:
	BasicBlock* handlers[MAXBLOCKS + 2]{};
	KafIntT depth{};
};


static BasicBlock* push_exceptBlock(KafCFGExceptStack* stack, CFGInstr* setup) { // 693
	KafIntT opcode = setup->opcode;
	BasicBlock* target = setup->target;
	if (opcode == SETUP_WITH or opcode == SETUP_CLEANUP) {
		target->preserveLastI = 1;
	}
	stack->handlers[++stack->depth] = target;
	return target;
}

static BasicBlock* pop_exceptBlock(KafCFGExceptStack* _stack) { // 706
	return _stack->handlers[--_stack->depth];
}

static BasicBlock* except_stackTop(KafCFGExceptStack* _stack) { // 712
	return _stack->handlers[_stack->depth];
}

static KafCFGExceptStack* make_exceptStack(void) { // 717
	KafCFGExceptStack* new_ = (KafCFGExceptStack*)kafMem_dataAlloc(sizeof(KafCFGExceptStack));
	if (new_ == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	new_->depth = 0;
	new_->handlers[0] = nullptr;
	return new_;
}

static KafCFGExceptStack* copy_exceptStack(KafCFGExceptStack* _stack) { // 729
	KafCFGExceptStack* copy = (KafCFGExceptStack*)kafMem_dataAlloc(sizeof(KafCFGExceptStack));
	if (copy == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	memcpy(copy, _stack, sizeof(KafCFGExceptStack));
	return copy;
}


static BasicBlock** makeCFG_traversalStack(BasicBlock* _entryBlock) { // 741
	KafIntT nBlocks = 0;
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		b->visited = 0;
		nBlocks++;
	}
	BasicBlock** stack = (BasicBlock**)kafMem_dataAlloc(sizeof(BasicBlock*) * nBlocks);
	if (!stack) {
		//kafErr_noMemory();
	}
	return stack;
}

KAF_LOCAL(KafIntT) stack_effect(KafIntT _opcode, KafIntT _oparg, KafIntT _jump) { // 764
	if (_opcode < 0) {
		return KAF_INVALID_STACK_EFFECT;
	}
	if ((_opcode <= MAX_REAL_OPCODE) and (_kafOpcodeDeopt_[_opcode] != _opcode)) {
		return KAF_INVALID_STACK_EFFECT;
	}
	KafIntT popped = _kafOpcode_numPopped(_opcode, _oparg);
	KafIntT pushed = _kafOpcode_numPushed(_opcode, _oparg);
	if (popped < 0 or pushed < 0) {
		return KAF_INVALID_STACK_EFFECT;
	}
	if (IS_BLOCK_PUSH_OPCODE(_opcode) and !_jump) {
		return 0;
	}
	return pushed - popped;
}

KAF_LOCAL_INLINE(KafIntT) stackDepth_push(BasicBlock*** _sp,
	BasicBlock* _b, KafIntT _depth) { // 785
	if (!(_b->startDepth < 0 or _b->startDepth == _depth)) {
		kafErr_format(_kafExcValueError_, "مخطط التحكم بالتدفق غير صحيح, عمق المكدس غير متسق");
		return ERROR;
	}
	if (_b->startDepth < _depth and _b->startDepth < 100) {
		_b->startDepth = _depth;
		*(*_sp)++ = _b;
	}
	return SUCCESS;
}



static KafIntT calculate_stackDepth(CFGBuilder* _g) { // 803
	BasicBlock* entryBlock = _g->entryBlock;
	for (BasicBlock* b = entryBlock; b != nullptr; b = b->next) {
		b->startDepth = INT_MIN;
	}
	BasicBlock** stack = makeCFG_traversalStack(entryBlock);
	if (!stack) {
		return ERROR;
	}


	KafIntT stackDepth = -1;
	KafIntT maxDepth = 0;
	BasicBlock** sp_ = stack;
	if (stackDepth_push(&sp_, entryBlock, 0) < 0) {
		goto error;
	}
	while (sp_ != stack) {
		BasicBlock* b_ = *--sp_;
		KafIntT depth = b_->startDepth;
		BasicBlock* next = b_->next;
		for (KafIntT i = 0; i < b_->iused; i++) {
			CFGInstr* instr_ = &b_->instr[i];
			KafIntT effect = stack_effect(instr_->opcode, instr_->oparg, 0);
			if (effect == KAF_INVALID_STACK_EFFECT) {
				kafErr_format(_kafExcSystemError_,
					"تأثير المراكم غير مناسب الرمز=%d, المعامل=%i",
					instr_->opcode, instr_->oparg);
				goto error;
			}
			KafIntT newDepth = depth + effect;
			if (newDepth < 0) {
				kafErr_format(_kafExcValueError_,
					"مخطط التحكم بالتدفق غير صحيح , قيمة المكدس منخفضة");
				goto error;
			}
			if (newDepth > maxDepth) {
				maxDepth = newDepth;
			}
			if (HAS_TARGET(instr_->opcode)) {
				effect = stack_effect(instr_->opcode, instr_->oparg, 1);
				if (effect == KAF_INVALID_STACK_EFFECT) {
					kafErr_format(_kafExcSystemError_,
						"تأثير المراكم غير مناسب الرمز=%d, المعامل=%i",
						instr_->opcode, instr_->oparg);
					goto error;
				}
				KafIntT targetDepth = depth + effect;
				if (targetDepth > maxDepth) {
					maxDepth = targetDepth;
				}
				if (stackDepth_push(&sp_, instr_->target, targetDepth) < 0) {
					goto error;
				}
			}
			depth = newDepth;
			if (IS_UNCONDITIONAL_JUMP_OPCODE(instr_->opcode) or
				IS_SCOPE_EXIT_OPCODE(instr_->opcode))
			{
				next = nullptr;
				break;
			}
		}
		if (next != nullptr) {
			if (stackDepth_push(&sp_, next, depth) < 0) {
				goto error;
			}
		}
	}
	stackDepth = maxDepth;
error:
	kafMem_dataFree(stack);
	return stackDepth;
}


static KafIntT label_exceptionTargets(BasicBlock* entryblock) { // 884
	BasicBlock** todo_stack = makeCFG_traversalStack(entryblock);
	if (todo_stack == nullptr) {
		return ERROR;
	}
	KafCFGExceptStack* except_stack = make_exceptStack();
	if (except_stack == nullptr) {
		kafMem_dataFree(todo_stack);
		//kafErr_noMemory();
		return ERROR;
	}
	except_stack->depth = 0;
	todo_stack[0] = entryblock;
	entryblock->visited = 1;
	entryblock->exceptStack = except_stack;
	BasicBlock** todo = &todo_stack[1];
	BasicBlock* handler = nullptr;
	while (todo > todo_stack) {
		todo--;
		BasicBlock* b = todo[0];
		except_stack = b->exceptStack;
		b->exceptStack = nullptr;
		handler = except_stackTop(except_stack);
		KafIntT last_yield_except_depth = -1;
		for (KafIntT i = 0; i < b->iused; i++) {
			CFGInstr* instr = &b->instr[i];
			if (is_blockPush(instr)) {
				if (!instr->target->visited) {
					KafCFGExceptStack* copy = copy_exceptStack(except_stack);
					if (copy == nullptr) {
						goto error;
					}
					instr->target->exceptStack = copy;
					todo[0] = instr->target;
					instr->target->visited = 1;
					todo++;
				}
				handler = push_exceptBlock(except_stack, instr);
			}
			else if (instr->opcode == POP_BLOCK) {
				handler = pop_exceptBlock(except_stack);
				INSTR_SET_OP0(instr, NOP);
			}
			else if (is_jump(instr)) {
				instr->except = handler;
				if (!instr->target->visited) {
					if (BB_HAS_FALLTHROUGH(b)) {
						KafCFGExceptStack* copy = copy_exceptStack(except_stack);
						if (copy == nullptr) {
							goto error;
						}
						instr->target->exceptStack = copy;
					}
					else {
						instr->target->exceptStack = except_stack;
						except_stack = nullptr;
					}
					todo[0] = instr->target;
					instr->target->visited = 1;
					todo++;
				}
			}
			else if (instr->opcode == YIELD_VALUE) {
				instr->except = handler;
				last_yield_except_depth = except_stack->depth;
			}
			else if (instr->opcode == RESUME) {
				instr->except = handler;
				if (instr->oparg != RESUME_AT_FUNC_START) {
					if (last_yield_except_depth == 1) {
						instr->oparg |= RESUME_OPARG_DEPTH1_MASK;
					}
					last_yield_except_depth = -1;
				}
			}
			else {
				instr->except = handler;
			}
		}
		if (BB_HAS_FALLTHROUGH(b) and !b->next->visited) {
			b->next->exceptStack = except_stack;
			todo[0] = b->next;
			b->next->visited = 1;
			todo++;
		}
		else if (except_stack != nullptr) {
			kafMem_dataFree(except_stack);
		}
	}

	kafMem_dataFree(todo_stack);
	return SUCCESS;
error:
	kafMem_dataFree(todo_stack);
	kafMem_dataFree(except_stack);
	return ERROR;
}


static KafIntT remove_unreachable(BasicBlock* _entryBlock) { // 995
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		b->predecessors = 0;
	}
	BasicBlock** stack = makeCFG_traversalStack(_entryBlock);
	if (stack == nullptr) {
		return ERROR;
	}
	BasicBlock** sp_ = stack;
	_entryBlock->predecessors = 1;
	*sp_++ = _entryBlock;
	_entryBlock->visited = 1;
	while (sp_ > stack) {
		BasicBlock* b_ = *(--sp_);
		if (b_->next and BB_HAS_FALLTHROUGH(b_)) {
			if (!b_->next->visited) {
				*sp_++ = b_->next;
				b_->next->visited = 1;
			}
			b_->next->predecessors++;
		}
		for (KafIntT i = 0; i < b_->iused; i++) {
			BasicBlock* target{};
			CFGInstr* instr = &b_->instr[i];
			if (is_jump(instr) or is_blockPush(instr)) {
				target = instr->target;
				if (!target->visited) {
					*sp_++ = target;
					target->visited = 1;
				}
				target->predecessors++;
			}
		}
	}
	kafMem_dataFree(stack);

	/* Delete unreachable instructions */
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		if (b->predecessors == 0) {
			b->iused = 0;
			b->exceptHandler = 0;
		}
	}
	return SUCCESS;
}

static KafIntT basicBlock_removeRedundantNops(BasicBlock* _bb) { // 1042
	KafIntT dest = 0;
	KafIntT prevLineNo = -1;
	for (KafIntT src_ = 0; src_ < _bb->iused; src_++) {
		KafIntT lineno = _bb->instr[src_].loc.lineNo;
		if (_bb->instr[src_].opcode == NOP) {
			if (lineno < 0) {
				continue;
			}
			if (prevLineNo == lineno) {
				continue;
			}
			if (src_ < _bb->iused - 1) {
				KafIntT next_lineno = _bb->instr[src_ + 1].loc.lineNo;
				if (next_lineno == lineno) {
					continue;
				}
				if (next_lineno < 0) {
					_bb->instr[src_ + 1].loc = _bb->instr[src_].loc;
					continue;
				}
			}
			else {
				BasicBlock* next = next_nonemptyBlock(_bb->next);
				if (next) {
					Location nextLoc = _noLocation_;
					for (KafIntT nextI = 0; nextI < next->iused; nextI++) {
						CFGInstr* instr = &next->instr[nextI];
						if (instr->opcode == NOP and instr->loc.lineNo == _noLocation_.lineNo) {
							continue;
						}
						nextLoc = instr->loc;
						break;
					}
					if (lineno == nextLoc.lineNo) {
						continue;
					}
				}
			}

		}
		if (dest != src_) {
			_bb->instr[dest] = _bb->instr[src_];
		}
		dest++;
		prevLineNo = lineno;
	}
	KafIntT numRemoved = _bb->iused - dest;
	_bb->iused = dest;
	return numRemoved;
}

static KafIntT remove_redundantNops(CFGBuilder* _g) { // 1101
	KafIntT changes = 0;
	for (BasicBlock* b = _g->entryBlock; b != nullptr; b = b->next) {
		KafIntT change = basicBlock_removeRedundantNops(b);
		RETURN_IF_ERROR(change);
		changes += change;
	}
	return changes;
}


static KafIntT remove_redundantNopsAndPairs(BasicBlock* _entryBlock) { // 1112
	bool done = false;

	while (!done) {
		done = true;
		CFGInstr* prevInstr = nullptr;
		CFGInstr* instr = nullptr;
		for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
			RETURN_IF_ERROR(basicBlock_removeRedundantNops(b));
			if (IS_LABEL(b->label)) {
				/* this block is a jump target, forget instr */
				instr = nullptr;
			}
			for (KafIntT i = 0; i < b->iused; i++) {
				prevInstr = instr;
				instr = &b->instr[i];
				KafIntT prev_opcode = prevInstr ? prevInstr->opcode : 0;
				KafIntT prev_oparg = prevInstr ? prevInstr->oparg : 0;
				KafIntT opcode = instr->opcode;
				bool is_redundant_pair = false;
				if (opcode == POP_TOP) {
					if (prev_opcode == LOAD_CONST or prev_opcode == LOAD_SMALL_INT) {
						is_redundant_pair = true;
					}
					else if (prev_opcode == COPY and prev_oparg == 1) {
						is_redundant_pair = true;
					}
				}
				if (is_redundant_pair) {
					INSTR_SET_OP0(prevInstr, NOP);
					INSTR_SET_OP0(instr, NOP);
					done = false;
				}
			}
			if ((instr and is_jump(instr)) or !BB_HAS_FALLTHROUGH(b)) {
				instr = nullptr;
			}
		}
	}
	return SUCCESS;
}



static KafIntT remove_redundantJumps(CFGBuilder* _g) { // 1156
	KafIntT changes = 0;
	for (BasicBlock* b = _g->entryBlock; b != nullptr; b = b->next) {
		CFGInstr* last = basicBlock_lastInstr(b);
		if (last == nullptr) {
			continue;
		}
		if (IS_UNCONDITIONAL_JUMP_OPCODE(last->opcode)) {
			BasicBlock* jumpTarget = next_nonemptyBlock(last->target);
			if (jumpTarget == nullptr) {
				kafErr_setString(_kafExcSystemError_, "قفز إلى وجهة ذات قيمة فارغة");
				return ERROR;
			}
			BasicBlock* next = next_nonemptyBlock(b->next);
			if (jumpTarget == next) {
				changes++;
				INSTR_SET_OP0(last, NOP);
			}
		}
	}

	return changes;
}



static inline bool basicBlock_hasNoLineno(BasicBlock* b) { // 1191
	for (KafIntT i = 0; i < b->iused; i++) {
		if (b->instr[i].loc.lineNo >= 0) {
			return false;
		}
	}
	return true;
}


#define MAX_COPY_SIZE 4 // 1201


static KafIntT basicBlock_inlineSmallOrNoLinenoBlocks(BasicBlock* _bb) { // 1209
	CFGInstr* last = basicBlock_lastInstr(_bb);
	if (last == nullptr) {
		return 0;
	}
	if (!IS_UNCONDITIONAL_JUMP_OPCODE(last->opcode)) {
		return 0;
	}
	BasicBlock* target = last->target;
	bool smallExitBlock = (basicBlock_exitsScope(target) and
		target->iused <= MAX_COPY_SIZE);
	bool noLinenoNoFallThrough = (basicBlock_hasNoLineno(target) and
		!BB_HAS_FALLTHROUGH(target));
	if (smallExitBlock or noLinenoNoFallThrough) {
		KafIntT removedJumpOpcode = last->opcode;
		INSTR_SET_OP0(last, NOP);
		RETURN_IF_ERROR(basicBlock_appendInstructions(_bb, target));
		if (noLinenoNoFallThrough) {
			last = basicBlock_lastInstr(_bb);
			if (IS_UNCONDITIONAL_JUMP_OPCODE(last->opcode) and
				removedJumpOpcode == JUMP)
			{
				last->opcode = JUMP;
			}
		}
		target->predecessors--;
		return 1;
	}
	return 0;
}

static KafIntT inline_smallOrNoLinenoBlocks(BasicBlock* _entryBlock) { // 1243
	bool changes{};
	do {
		changes = false;
		for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
			KafIntT res_ = basicBlock_inlineSmallOrNoLinenoBlocks(b);
			RETURN_IF_ERROR(res_);
			if (res_) {
				changes = true;
			}
		}
	} while (changes); /* every change removes a jump, ensuring convergence */
	return changes;
}



static bool jump_thread(BasicBlock* _bb, CFGInstr* _inst,
	CFGInstr* _target, KafIntT _opcode) { // 1261
	if (_inst->target != _target->target) {
		INSTR_SET_OP0(_inst, NOP);

		RETURN_IF_ERROR(
			basicBlock_addJump(_bb, _opcode, _target->target, _target->loc));

		return true;
	}
	return false;
}


static KafIntT loads_const(KafIntT _opcode) { // 1267
	return OPCODE_HAS_CONST(_opcode) or _opcode == LOAD_SMALL_INT;
}

static KafObject* get_constValue(KafIntT _opcode, KafIntT _oparg, KafObject* _coConsts) { // 1285
	KafObject* constant = nullptr;
	if (_opcode == LOAD_CONST) {
		constant = KAFLIST_GET_ITEM(_coConsts, _oparg);
	}
	if (_opcode == LOAD_SMALL_INT) {
		return kafLong_fromLong(_oparg);
	}

	if (constant == nullptr) {
		kafErr_setString(_kafExcSystemError_,
			"خطأ داخلي: فشل في الحصول على قيمة المتغير الثابت");
		return nullptr;
	}
	return KAF_NEWREF(constant);
}

static KafIntT add_const(KafObject* _newConst, KafObject* _consts, KafObject* _constCache) { // 1302
	if (_kafCompiler_constCacheMergeOne(_constCache, &_newConst) < 0) {
		KAF_DECREF(_newConst);
		return -1;
	}

	KafSizeT index{};
	for (index = 0; index < KAFLIST_GET_SIZE(_consts); index++) {
		if (KAFLIST_GET_ITEM(_consts, index) == _newConst) {
			break;
		}
	}
	if (index == KAFLIST_GET_SIZE(_consts)) {
		if ((KafUSizeT)index >= (KafUSizeT)INT_MAX - 1) {
			kafErr_setString(_kafExcOverflowError_, "الكثير من القيم الثابتة");
			KAF_DECREF(_newConst);
			return -1;
		}
		if (kafList_append(_consts, _newConst)) {
			KAF_DECREF(_newConst);
			return -1;
		}
	}
	KAF_DECREF(_newConst);
	return (KafIntT)index;
}

static KafIntT foldTuple_onConstants(KafObject* _constCache,
	CFGInstr* _inst, KafIntT _n, KafObject* _consts) { // 1337
	for (KafIntT i = 0; i < _n; i++) {
		if (!loads_const(_inst[i].opcode)) {
			return SUCCESS;
		}
	}

	/* Buildup new tuple of constants */
	KafObject* newconst = kafTuple_new(_n);
	if (newconst == nullptr) {
		return ERROR;
	}
	for (KafIntT i = 0; i < _n; i++) {
		KafIntT op = _inst[i].opcode;
		KafIntT arg = _inst[i].oparg;
		KafObject* constant = get_constValue(op, arg, _consts);
		if (constant == nullptr) {
			return ERROR;
		}
		KAFTUPLE_SET_ITEM(newconst, i, constant);
	}
	KafIntT index = add_const(newconst, _consts, _constCache);
	if (index < 0) {
		return ERROR;
	}
	for (KafIntT i = 0; i < _n; i++) {
		INSTR_SET_OP0(&_inst[i], NOP);
	}
	INSTR_SET_OP1(&_inst[_n], LOAD_CONST, index);
	return SUCCESS;
}

#define VISITED (-1) // 1379


static KafIntT swaptimize(BasicBlock* _block, KafIntT* _ix) { // 1383
	CFGInstr* instructions = &_block->instr[*_ix];

	KafIntT depth = instructions[0].oparg;
	KafIntT len = 0;
	KafIntT more = false;
	KafIntT limit = _block->iused - *_ix;
	while (++len < limit) {
		KafIntT opcode = instructions[len].opcode;
		if (opcode == SWAP) {
			depth = KAF_MAX(depth, instructions[len].oparg);
			more = true;
		}
		else if (opcode != NOP) {
			break;
		}
	}
	if (!more) {
		return SUCCESS;
	}
	// Create an array with elements {0, 1, 2, ..., depth - 1}:
	KafIntT* stack = (KafIntT*)kafMem_dataAlloc(depth * sizeof(KafIntT));
	if (stack == nullptr) {
		//kafErr_noMemory();
		return ERROR;
	}
	for (KafIntT i = 0; i < depth; i++) {
		stack[i] = i;
	}

	for (KafIntT i = 0; i < len; i++) {
		if (instructions[i].opcode == SWAP) {
			KafIntT oparg = instructions[i].oparg;
			KafIntT top = stack[0];
			// SWAPs are 1-indexed:
			stack[0] = stack[oparg - 1];
			stack[oparg - 1] = top;
		}
	}

	KafIntT current = len - 1;
	for (KafIntT i = 0; i < depth; i++) {
		if (stack[i] == VISITED or stack[i] == i) {
			continue;
		}
		KafIntT j = i;
		while (true) {
			if (j) {
				instructions[current].opcode = SWAP;
				instructions[current--].oparg = j + 1;
			}
			if (stack[j] == VISITED) {
				break;
			}
			KafIntT next_j = stack[j];
			stack[j] = VISITED;
			j = next_j;
		}
	}
	while (0 <= current) {
		INSTR_SET_OP0(&instructions[current--], NOP);
	}
	kafMem_dataFree(stack);
	*_ix += len - 1;
	return SUCCESS;
}





// 1484
#define SWAPPABLE(_opcode) \
    ((_opcode) == STORE_FAST or \
     (_opcode) == STORE_FAST_MAYBE_NULL or \
     (_opcode) == POP_TOP)

// 1489
#define STORES_TO(_instr) \
    (((_instr).opcode == STORE_FAST or \
      (_instr).opcode == STORE_FAST_MAYBE_NULL) \
     ? (_instr).oparg : -1)


static KafIntT next_swappableInstruction(BasicBlock* _block, KafIntT _i, KafIntT _lineNo) { // 1495
	while (++_i < _block->iused) {
		CFGInstr* instruction = &_block->instr[_i];
		if (0 <= _lineNo and instruction->loc.lineNo != _lineNo) {
			return -1;
		}
		if (instruction->opcode == NOP) {
			continue;
		}
		if (SWAPPABLE(instruction->opcode)) {
			return _i;
		}
		return -1;
	}
	return -1;
}

static void apply_staticSwaps(BasicBlock* _block, KafIntT _i) { // 1518
	for (; 0 <= _i; _i--) {
		CFGInstr* swap = &_block->instr[_i];
		if (swap->opcode != SWAP) {
			if (swap->opcode == NOP or SWAPPABLE(swap->opcode)) {
				continue;
			}
			return;
		}
		KafIntT j = next_swappableInstruction(_block, _i, -1);
		if (j < 0) {
			return;
		}
		KafIntT k = j;
		KafIntT lineno = _block->instr[j].loc.lineNo;
		for (KafIntT count = swap->oparg - 1; 0 < count; count--) {
			k = next_swappableInstruction(_block, k, lineno);
			if (k < 0) {
				return;
			}
		}

		KafIntT storeJ = STORES_TO(_block->instr[j]);
		KafIntT storeK = STORES_TO(_block->instr[k]);
		if (storeJ >= 0 or storeK >= 0) {
			if (storeJ == storeK) {
				return;
			}
			for (KafIntT idx = j + 1; idx < k; idx++) {
				KafIntT storeIDx = STORES_TO(_block->instr[idx]);
				if (storeIDx >= 0 and (storeIDx == storeJ or storeIDx == storeK)) {
					return;
				}
			}
		}

		// Success!
		INSTR_SET_OP0(swap, NOP);
		CFGInstr temp = _block->instr[j];
		_block->instr[j] = _block->instr[k];
		_block->instr[k] = temp;
	}
}





static KafIntT basicBlock_optimizeLoadConst(KafObject* const_cache,
	BasicBlock* bb, KafObject* consts) { // 1570
	KafIntT opcode = 0;
	KafIntT oparg = 0;
	for (KafIntT i = 0; i < bb->iused; i++) {
		CFGInstr* inst = &bb->instr[i];
		bool isCopyOfLoadConst = (opcode == LOAD_CONST and
			inst->opcode == COPY and
			inst->oparg == 1);
		if (!isCopyOfLoadConst) {
			opcode = inst->opcode;
			oparg = inst->oparg;
		}
		if (opcode != LOAD_CONST and opcode != LOAD_SMALL_INT) {
			continue;
		}
		KafIntT nextop = i + 1 < bb->iused ? bb->instr[i + 1].opcode : 0;
		switch (nextop) {
		case POP_JUMP_IF_FALSE:
		case POP_JUMP_IF_TRUE:
		case JUMP_IF_FALSE:
		case JUMP_IF_TRUE:
		{
			KafObject* cnt = get_constValue(opcode, oparg, consts);
			if (cnt == nullptr) {
				return ERROR;
			}
			KafIntT isTrue = kafObject_isTrue(cnt);
			KAF_DECREF(cnt);
			if (isTrue == -1) {
				return ERROR;
			}
			if (kafCompile_opcodeStackEffect(nextop, 0) == -1) {
				INSTR_SET_OP0(inst, NOP);
			}
			KafIntT jumpIfTrue = (nextop == POP_JUMP_IF_TRUE or nextop == JUMP_IF_TRUE);
			if (isTrue == jumpIfTrue) {
				bb->instr[i + 1].opcode = JUMP;
			}
			else {
				INSTR_SET_OP0(&bb->instr[i + 1], NOP);
			}
			break;
		}
		case IS_OP:
		{
			KafObject* cnt = get_constValue(opcode, oparg, consts);
			if (cnt == nullptr) {
				return ERROR;
			}
			if (!KAF_ISNONE(cnt)) {
				KAF_DECREF(cnt);
				break;
			}
			if (bb->iused <= i + 2) {
				break;
			}
			CFGInstr* isInstr = &bb->instr[i + 1];
			CFGInstr* jumpInstr = &bb->instr[i + 2];
			if (jumpInstr->opcode == TO_BOOL) {
				INSTR_SET_OP0(jumpInstr, NOP);
				if (bb->iused <= i + 3) {
					break;
				}
				jumpInstr = &bb->instr[i + 3];
			}
			bool invert = isInstr->oparg;
			if (jumpInstr->opcode == POP_JUMP_IF_FALSE) {
				invert = !invert;
			}
			else if (jumpInstr->opcode != POP_JUMP_IF_TRUE) {
				break;
			}
			INSTR_SET_OP0(inst, NOP);
			INSTR_SET_OP0(isInstr, NOP);
			jumpInstr->opcode = invert ? POP_JUMP_IF_NOT_NONE
				: POP_JUMP_IF_NONE;
			break;
		}
		case TO_BOOL:
		{
			KafObject* cnt = get_constValue(opcode, oparg, consts);
			if (cnt == nullptr) {
				return ERROR;
			}
			KafIntT isTrue = kafObject_isTrue(cnt);
			KAF_DECREF(cnt);
			if (isTrue == -1) {
				return ERROR;
			}
			cnt = kafBool_fromLong(isTrue);
			KafIntT index = add_const(cnt, consts, const_cache);
			if (index < 0) {
				return ERROR;
			}
			INSTR_SET_OP0(inst, NOP);
			INSTR_SET_OP1(&bb->instr[i + 1], LOAD_CONST, index);
			break;
		}
		}
	}
	return SUCCESS;
}

static KafIntT optimize_loadConst(KafObject* _constCache,
	CFGBuilder* _g, KafObject* _consts) { // 1692
	for (BasicBlock* b = _g->entryBlock; b != nullptr; b = b->next) {
		RETURN_IF_ERROR(basicBlock_optimizeLoadConst(_constCache, b, _consts));
	}
	return SUCCESS;
}

static KafIntT optimize_basicBlock(KafObject* _constCache,
	BasicBlock* _bb, KafObject* _consts) { // 1700
	CFGInstr nop{};
	INSTR_SET_OP0(&nop, NOP);
	for (KafIntT i = 0; i < _bb->iused; i++) {
		CFGInstr* inst = &_bb->instr[i];
		CFGInstr* target;
		KafIntT opcode = inst->opcode;
		KafIntT oparg = inst->oparg;
		if (HAS_TARGET(opcode)) {
			target = &inst->target->instr[0];
		}
		else {
			target = &nop;
		}
		KafIntT nextop = i + 1 < _bb->iused ? _bb->instr[i + 1].opcode : 0;
		switch (opcode) {
		case BUILD_TUPLE:
			if (nextop == UNPACK_SEQUENCE and oparg == _bb->instr[i + 1].oparg) {
				switch (oparg) {
				case 1:
					INSTR_SET_OP0(inst, NOP);
					INSTR_SET_OP0(&_bb->instr[i + 1], NOP);
					continue;
				case 2:
				case 3:
					INSTR_SET_OP0(inst, NOP);
					_bb->instr[i + 1].opcode = SWAP;
					continue;
				}
			}
			if (i >= oparg) {
				if (foldTuple_onConstants(_constCache, inst - oparg, oparg, _consts)) {
					goto error;
				}
			}
			break;
		case POP_JUMP_IF_NOT_NONE:
		case POP_JUMP_IF_NONE:
			switch (target->opcode) {
			case JUMP:
				i -= jump_thread(_bb, inst, target, inst->opcode);
			}
			break;
		case POP_JUMP_IF_FALSE:
			switch (target->opcode) {
			case JUMP:
				i -= jump_thread(_bb, inst, target, POP_JUMP_IF_FALSE);
			}
			break;
		case POP_JUMP_IF_TRUE:
			switch (target->opcode) {
			case JUMP:
				i -= jump_thread(_bb, inst, target, POP_JUMP_IF_TRUE);
			}
			break;
		case JUMP_IF_FALSE:
			switch (target->opcode) {
			case JUMP:
			case JUMP_IF_FALSE:
				i -= jump_thread(_bb, inst, target, JUMP_IF_FALSE);
				continue;
			case JUMP_IF_TRUE:
				inst->target = inst->target->next;
				i--;
				continue;
			}
			break;
		case JUMP_IF_TRUE:
			switch (target->opcode) {
			case JUMP:
			case JUMP_IF_TRUE:
				i -= jump_thread(_bb, inst, target, JUMP_IF_TRUE);
				continue;
			case JUMP_IF_FALSE:
				inst->target = inst->target->next;
				i--;
				continue;
			}
			break;
		case JUMP:
		case JUMP_NO_INTERRUPT:
			switch (target->opcode) {
			case JUMP:
				i -= jump_thread(_bb, inst, target, JUMP);
				continue;
			case JUMP_NO_INTERRUPT:
				i -= jump_thread(_bb, inst, target, opcode);
				continue;
			}
			break;
		case FOR_ITER:
			if (target->opcode == JUMP) {
				/* This will not work now because the jump (at target) could
				 * be forward or backward and FOR_ITER only jumps forward. We
				 * can re-enable this if ever we implement a backward version
				 * of FOR_ITER.
				 */
				 /*
				 i -= jump_thread(bb, inst, target, FOR_ITER);
				 */
			}
			break;
		case STORE_FAST:
			if (opcode == nextop and
				oparg == _bb->instr[i + 1].oparg and
				_bb->instr[i].loc.lineNo == _bb->instr[i + 1].loc.lineNo) {
				_bb->instr[i].opcode = POP_TOP;
				_bb->instr[i].oparg = 0;
			}
			break;
		case SWAP:
			if (oparg == 1) {
				INSTR_SET_OP0(inst, NOP);
			}
			break;
		case LOAD_GLOBAL:
			if (nextop == PUSH_NULL and (oparg & 1) == 0) {
				INSTR_SET_OP1(inst, LOAD_GLOBAL, oparg | 1);
				INSTR_SET_OP0(&_bb->instr[i + 1], NOP);
			}
			break;
		case COMPARE_OP:
			if (nextop == TO_BOOL) {
				INSTR_SET_OP0(inst, NOP);
				INSTR_SET_OP1(&_bb->instr[i + 1], COMPARE_OP, oparg | 16);
				continue;
			}
			break;
		case CONTAINS_OP:
		case IS_OP:
			if (nextop == TO_BOOL) {
				INSTR_SET_OP0(inst, NOP);
				INSTR_SET_OP1(&_bb->instr[i + 1], opcode, oparg);
				continue;
			}
			break;
		case TO_BOOL:
			if (nextop == TO_BOOL) {
				INSTR_SET_OP0(inst, NOP);
				continue;
			}
			break;
		case UNARY_NOT:
			if (nextop == TO_BOOL) {
				INSTR_SET_OP0(inst, NOP);
				INSTR_SET_OP0(&_bb->instr[i + 1], UNARY_NOT);
				continue;
			}
			if (nextop == UNARY_NOT) {
				INSTR_SET_OP0(inst, NOP);
				INSTR_SET_OP0(&_bb->instr[i + 1], NOP);
				continue;
			}
			break;
		}
	}

	for (KafIntT i = 0; i < _bb->iused; i++) {
		CFGInstr* inst = &_bb->instr[i];
		if (inst->opcode == SWAP) {
			if (swaptimize(_bb, &i) < 0) {
				goto error;
			}
			apply_staticSwaps(_bb, i);
		}
	}
	return SUCCESS;
error:
	return ERROR;
}



static KafIntT resolve_lineNumbers(CFGBuilder*, KafIntT); // 1858


static KafIntT remove_redundantNopsAndJumps(CFGBuilder* _g) { // 1860
	KafIntT removedNops{}, removedJumps{};
	do {
		removedNops = remove_redundantNops(_g);
		RETURN_IF_ERROR(removedNops);
		removedJumps = remove_redundantJumps(_g);
		RETURN_IF_ERROR(removedJumps);
	} while (removedNops + removedJumps > 0);
	return SUCCESS;
}


/* Perform optimizations on a control flow graph.
   The consts object should still be in list form to allow new constants
   to be appended.

   Code trasnformations that reduce code size initially fill the gaps with
   NOPs.  Later those NOPs are removed.
*/
static KafIntT optimize_cfg(CFGBuilder* _g, KafObject* _consts,
	KafObject* _constCache, KafIntT _firstLineno) { // 1884
	RETURN_IF_ERROR(check_cfg(_g));
	RETURN_IF_ERROR(inline_smallOrNoLinenoBlocks(_g->entryBlock));
	RETURN_IF_ERROR(remove_unreachable(_g->entryBlock));
	RETURN_IF_ERROR(resolve_lineNumbers(_g, _firstLineno));
	RETURN_IF_ERROR(optimize_loadConst(_constCache, _g, _consts));
	for (BasicBlock* b = _g->entryBlock; b != nullptr; b = b->next) {
		RETURN_IF_ERROR(optimize_basicBlock(_constCache, b, _consts));
	}
	RETURN_IF_ERROR(remove_redundantNopsAndPairs(_g->entryBlock));
	RETURN_IF_ERROR(remove_unreachable(_g->entryBlock));
	RETURN_IF_ERROR(remove_redundantNopsAndJumps(_g));
	return SUCCESS;
}


static inline void maybe_push(BasicBlock* _b,
	uint64_t _unsafeMask, BasicBlock*** _sp) { // 1951
	// Push b if the unsafe mask is giving us any new information.
	// To avoid overflowing the stack, only allow each block once.
	// Use b->visited=1 to mean that b is currently on the stack.
	uint64_t both = _b->unsafeLocalsMask | _unsafeMask;
	if (_b->unsafeLocalsMask != both) {
		_b->unsafeLocalsMask = both;
		// More work left to do.
		if (!_b->visited) {
			// not on the stack, so push it.
			*(*_sp)++ = _b;
			_b->visited = 1;
		}
	}
}


static void scanBlock_forLocals(BasicBlock* b, BasicBlock*** sp) { // 1969
	uint64_t unsafe_mask = b->unsafeLocalsMask;
	for (KafIntT i = 0; i < b->iused; i++) {
		CFGInstr* instr = &b->instr[i];
		if (instr->except != nullptr) {
			maybe_push(instr->except, unsafe_mask, sp);
		}
		if (instr->oparg >= 64) {
			continue;
		}
		uint64_t bit = (uint64_t)1 << instr->oparg;
		switch (instr->opcode) {
		case DELETE_FAST:
		case LOAD_FAST_AND_CLEAR:
		case STORE_FAST_MAYBE_NULL:
			unsafe_mask |= bit;
			break;
		case STORE_FAST:
			unsafe_mask &= ~bit;
			break;
		case LOAD_FAST_CHECK:
			unsafe_mask &= ~bit;
			break;
		case LOAD_FAST:
			if (unsafe_mask & bit) {
				instr->opcode = LOAD_FAST_CHECK;
			}
			unsafe_mask &= ~bit;
			break;
		}
	}
	if (b->next and BB_HAS_FALLTHROUGH(b)) {
		maybe_push(b->next, unsafe_mask, sp);
	}
	CFGInstr* last = basicBlock_lastInstr(b);
	if (last and is_jump(last)) {
		maybe_push(last->target, unsafe_mask, sp);
	}
}


static KafIntT fastScan_manyLocals(BasicBlock* _entryBlock, KafIntT _nlocals) { // 2016
	KafSizeT* states = (KafSizeT*)kafMem_dataAlloc((_nlocals - 64) * sizeof(KafSizeT));
	if (states == nullptr) {
		//kafErr_noMemory();
		return ERROR;
	}
	KafSizeT blocknum = 0;
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		blocknum++;
		for (KafIntT i = 0; i < b->iused; i++) {
			CFGInstr* instr = &b->instr[i];
			KafIntT arg = instr->oparg;
			if (arg < 64) {
				continue;
			}
			switch (instr->opcode) {
			case DELETE_FAST:
			case LOAD_FAST_AND_CLEAR:
			case STORE_FAST_MAYBE_NULL:
				states[arg - 64] = blocknum - 1;
				break;
			case STORE_FAST:
				states[arg - 64] = blocknum;
				break;
			case LOAD_FAST:
				if (states[arg - 64] != blocknum) {
					instr->opcode = LOAD_FAST_CHECK;
				}
				states[arg - 64] = blocknum;
				break;
				KAF_UNREACHABLE();
			}
		}
	}
	kafMem_dataFree(states);
	return SUCCESS;
}


static KafIntT remove_unusedConsts(BasicBlock* _entryBlock, KafObject* _consts) { // 2063
	KafSizeT nconsts = KAFLIST_GET_SIZE(_consts);
	if (nconsts == 0) {
		return SUCCESS;  /* nothing to do */
	}

	KafSizeT* indexMap = nullptr;
	KafSizeT* reverseIndexMap = nullptr;
	KafIntT err = ERROR;

	KafSizeT nUsedConsts{}; //* kaf

	indexMap = (KafSizeT*)kafMem_dataAlloc(nconsts * sizeof(KafSizeT));
	if (indexMap == nullptr) {
		goto end;
	}
	for (KafSizeT i = 1; i < nconsts; i++) {
		indexMap[i] = -1;
	}
	// The first constant may be docstring; keep it always.
	indexMap[0] = 0;

	/* mark used consts */
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		for (KafIntT i = 0; i < b->iused; i++) {
			KafIntT opcode = b->instr[i].opcode;
			if (OPCODE_HAS_CONST(opcode)) {
				KafIntT index = b->instr[i].oparg;
				indexMap[index] = index;
			}
		}
	}
	/* now index_map[i] == i if consts[i] is used, -1 otherwise */
	/* condense consts */
	nUsedConsts = 0;
	for (KafSizeT i = 0; i < nconsts; i++) {
		if (indexMap[i] != -1) {
			indexMap[nUsedConsts++] = indexMap[i];
		}
	}
	if (nUsedConsts == nconsts) {
		/* nothing to do */
		err = SUCCESS;
		goto end;
	}

	/* move all used consts to the beginning of the consts list */
	for (KafSizeT i = 0; i < nUsedConsts; i++) {
		KafSizeT oldIndex = indexMap[i];
		if (i != oldIndex) {
			KafObject* value = KAFLIST_GET_ITEM(_consts, indexMap[i]);
			kafList_setItem(_consts, i, KAF_NEWREF(value));
		}
	}

	/* truncate the consts list at its new size */
	if (kafList_setSlice(_consts, nUsedConsts, nconsts, nullptr) < 0) {
		goto end;
	}
	/* adjust const indices in the bytecode */
	reverseIndexMap = (KafSizeT*)kafMem_dataAlloc(nconsts * sizeof(KafSizeT));
	if (reverseIndexMap == nullptr) {
		goto end;
	}
	for (KafSizeT i = 0; i < nconsts; i++) {
		reverseIndexMap[i] = -1;
	}
	for (KafSizeT i = 0; i < nUsedConsts; i++) {
		reverseIndexMap[indexMap[i]] = i;
	}

	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		for (KafIntT i = 0; i < b->iused; i++) {
			KafIntT opcode = b->instr[i].opcode;
			if (OPCODE_HAS_CONST(opcode)) {
				KafIntT index = b->instr[i].oparg;
				b->instr[i].oparg = (KafIntT)reverseIndexMap[index];
			}
		}
	}

	err = SUCCESS;
end:
	kafMem_dataFree(indexMap);
	kafMem_dataFree(reverseIndexMap);
	return err;
}



static KafIntT addChecksFor_loadsOfUninitializedVariables(BasicBlock* _entryBlock,
	KafIntT _nlocals, KafIntT _nparams) { // 2160
	if (_nlocals == 0) {
		return SUCCESS;
	}
	if (_nlocals > 64) {
		if (fastScan_manyLocals(_entryBlock, _nlocals) < 0) {
			return ERROR;
		}
		_nlocals = 64;
	}
	BasicBlock** stack = makeCFG_traversalStack(_entryBlock);
	if (stack == nullptr) {
		return ERROR;
	}
	BasicBlock** sp = stack;

	uint64_t startMask = 0;
	for (KafIntT i = _nparams; i < _nlocals; i++) {
		startMask |= (uint64_t)1 << i;
	}
	maybe_push(_entryBlock, startMask, &sp);

	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		scanBlock_forLocals(b, &sp);
	}

	while (sp > stack) {
		BasicBlock* b = *--sp;
		b->visited = 0;
		scanBlock_forLocals(b, &sp);
	}
	kafMem_dataFree(stack);
	return SUCCESS;
}


static KafIntT mark_warm(BasicBlock* _entryBlock) { // 2210
	BasicBlock** stack = makeCFG_traversalStack(_entryBlock);
	if (stack == nullptr) {
		return ERROR;
	}
	BasicBlock** sp = stack;

	*sp++ = _entryBlock;
	_entryBlock->visited = 1;
	while (sp > stack) {
		BasicBlock* b = *(--sp);
		b->warm = 1;
		BasicBlock* next = b->next;
		if (next and BB_HAS_FALLTHROUGH(b) and !next->visited) {
			*sp++ = next;
			next->visited = 1;
		}
		for (KafIntT i = 0; i < b->iused; i++) {
			CFGInstr* instr = &b->instr[i];
			if (is_jump(instr) and !instr->target->visited) {
				*sp++ = instr->target;
				instr->target->visited = 1;
			}
		}
	}
	kafMem_dataFree(stack);
	return SUCCESS;
}

static KafIntT mark_cold(BasicBlock* _entryBlock) { // 2241
	if (mark_warm(_entryBlock) < 0) {
		return ERROR;
	}

	BasicBlock** stack = makeCFG_traversalStack(_entryBlock);
	if (stack == nullptr) {
		return ERROR;
	}

	BasicBlock** sp = stack;
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		if (b->exceptHandler) {
			*sp++ = b;
			b->visited = 1;
		}
	}

	while (sp > stack) {
		BasicBlock* b = *(--sp);
		b->cold = 1;
		BasicBlock* next = b->next;
		if (next && BB_HAS_FALLTHROUGH(b)) {
			if (!next->warm and !next->visited) {
				*sp++ = next;
				next->visited = 1;
			}
		}
		for (KafIntT i = 0; i < b->iused; i++) {
			CFGInstr* instr = &b->instr[i];
			if (is_jump(instr)) {
				BasicBlock* target = b->instr[i].target;
				if (!target->warm and !target->visited) {
					*sp++ = target;
					target->visited = 1;
				}
			}
		}
	}
	kafMem_dataFree(stack);
	return SUCCESS;
}


static KafIntT push_coldBlocksToEnd(CFGBuilder* g) { // 2291
	BasicBlock* entryblock = g->entryBlock;
	if (entryblock->next == nullptr) {
		/* single BasicBlock, no need to reorder */
		return SUCCESS;
	}
	RETURN_IF_ERROR(mark_cold(entryblock));

	KafIntT nextLbl = get_maxLabel(g->entryBlock) + 1;

	for (BasicBlock* b = entryblock; b != nullptr; b = b->next) {
		if (b->cold and BB_HAS_FALLTHROUGH(b) and b->next and b->next->warm) {
			BasicBlock* explicit_jump = cfgBuilder_newBlock(g);
			if (explicit_jump == nullptr) {
				return ERROR;
			}
			if (!IS_LABEL(b->next->label)) {
				b->next->label.id = nextLbl++;
			}
			basicBlock_addOp(explicit_jump, JUMP_NO_INTERRUPT, b->next->label.id,
				_noLocation_);
			explicit_jump->cold = 1;
			explicit_jump->next = b->next;
			explicit_jump->predecessors = 1;
			b->next = explicit_jump;

			/* set target */
			CFGInstr* last = basicBlock_lastInstr(explicit_jump);
			last->target = explicit_jump->next;
		}
	}

	BasicBlock* coldBlocks = nullptr;
	BasicBlock* coldBlocksTail = nullptr;

	BasicBlock* b = entryblock;
	while (b->next) {
		while (b->next and !b->next->cold) {
			b = b->next;
		}
		if (b->next == nullptr) {
			/* no more cold blocks */
			break;
		}

		BasicBlock* b_end = b->next;
		while (b_end->next and b_end->next->cold) {
			b_end = b_end->next;
		}

		if (coldBlocks == nullptr) {
			coldBlocks = b->next;
		}
		else {
			coldBlocksTail->next = b->next;
		}
		coldBlocksTail = b_end;
		b->next = b_end->next;
		b_end->next = nullptr;
	}
	b->next = coldBlocks;

	if (coldBlocks != nullptr) {
		RETURN_IF_ERROR(remove_redundantNopsAndJumps(g));
	}
	return SUCCESS;
}



static KafIntT convert_pseudoConditionalJumps(CFGBuilder* g) { // 2405
	BasicBlock* entryblock = g->entryBlock;
	for (BasicBlock* b = entryblock; b != nullptr; b = b->next) {
		for (KafIntT i = 0; i < b->iused; i++) {
			CFGInstr* instr = &b->instr[i];
			if (instr->opcode == JUMP_IF_FALSE or instr->opcode == JUMP_IF_TRUE) {
				instr->opcode = instr->opcode == JUMP_IF_FALSE ?
					POP_JUMP_IF_FALSE : POP_JUMP_IF_TRUE;
				Location loc = instr->loc;
				CFGInstr copy = {
							.opcode = COPY,
							.oparg = 1,
							.loc = loc,
							.target = nullptr,
				};
				RETURN_IF_ERROR(basicBlock_insertInstruction(b, i++, &copy));
				CFGInstr toBool = {
							.opcode = TO_BOOL,
							.oparg = 0,
							.loc = loc,
							.target = nullptr,
				};
				RETURN_IF_ERROR(basicBlock_insertInstruction(b, i++, &toBool));
			}
		}
	}
	return SUCCESS;
}


static KafIntT convert_pseudoOps(CFGBuilder* _g) { // 2372
	BasicBlock* entryblock = _g->entryBlock;
	for (BasicBlock* b = entryblock; b != nullptr; b = b->next) {
		for (KafIntT i = 0; i < b->iused; i++) {
			CFGInstr* instr = &b->instr[i];
			if (is_blockPush(instr)) {
				INSTR_SET_OP0(instr, NOP);
			}
			else if (instr->opcode == LOAD_CLOSURE) {
				instr->opcode = LOAD_FAST;
			}
			else if (instr->opcode == STORE_FAST_MAYBE_NULL) {
				instr->opcode = STORE_FAST;
			}
		}
	}
	return remove_redundantNopsAndJumps(_g);
}

static inline bool isExit_orEvalCheckWithoutLineno(BasicBlock* b) { // 2395
	if (basicBlock_exitsScope(b) or basicBlock_hasEvalBreak(b)) {
		return basicBlock_hasNoLineno(b);
	}
	else {
		return false;
	}
}

static KafIntT duplicateExits_withoutLineno(CFGBuilder* _g) { // 2415
	KafIntT nextLbl = get_maxLabel(_g->entryBlock) + 1;

	BasicBlock* entryblock = _g->entryBlock;
	for (BasicBlock* b = entryblock; b != nullptr; b = b->next) {
		CFGInstr* last = basicBlock_lastInstr(b);
		if (last == nullptr) {
			continue;
		}
		if (is_jump(last)) {
			BasicBlock* target = next_nonemptyBlock(last->target);
			if (isExit_orEvalCheckWithoutLineno(target) and target->predecessors > 1) {
				BasicBlock* new_target = copy_basicBlock(_g, target);
				if (new_target == nullptr) {
					return ERROR;
				}
				new_target->instr[0].loc = last->loc;
				last->target = new_target;
				target->predecessors--;
				new_target->predecessors = 1;
				new_target->next = target->next;
				new_target->label.id = nextLbl++;
				target->next = new_target;
			}
		}
	}

	for (BasicBlock* b = entryblock; b != nullptr; b = b->next) {
		if (BB_HAS_FALLTHROUGH(b) and b->next and b->iused > 0) {
			if (isExit_orEvalCheckWithoutLineno(b->next)) {
				CFGInstr* last = basicBlock_lastInstr(b);
				b->next->instr[0].loc = last->loc;
			}
		}
	}
	return SUCCESS;
}




static void propagate_lineNumbers(BasicBlock* _entryBlock) { // 2468
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		CFGInstr* last = basicBlock_lastInstr(b);
		if (last == nullptr) {
			continue;
		}

		Location prevLocation = _noLocation_;
		for (KafIntT i = 0; i < b->iused; i++) {
			if (b->instr[i].loc.lineNo < 0) {
				b->instr[i].loc = prevLocation;
			}
			else {
				prevLocation = b->instr[i].loc;
			}
		}
		if (BB_HAS_FALLTHROUGH(b) and b->next->predecessors == 1) {
			if (b->next->iused > 0) {
				if (b->next->instr[0].loc.lineNo < 0) {
					b->next->instr[0].loc = prevLocation;
				}
			}
		}
		if (is_jump(last)) {
			BasicBlock* target = last->target;
			if (target->predecessors == 1) {
				if (target->instr[0].loc.lineNo < 0) {
					target->instr[0].loc = prevLocation;
				}
			}
		}
	}
}


static KafIntT resolve_lineNumbers(CFGBuilder* _g, KafIntT _firstLineno) { // 2503
	RETURN_IF_ERROR(duplicateExits_withoutLineno(_g));
	propagate_lineNumbers(_g->entryBlock);
	return SUCCESS;
}



KafIntT kafCFG_optimizeCodeUnit(CFGBuilder* _g, KafObject* _consts,
	KafObject* _constCache, KafIntT _nlocals,
	KafIntT _nparams, KafIntT _firstLineno) { // 2511
	RETURN_IF_ERROR(translateJump_labelsToTargets(_g->entryBlock));
	RETURN_IF_ERROR(mark_exceptHandlers(_g->entryBlock));
	RETURN_IF_ERROR(label_exceptionTargets(_g->entryBlock));

	/** Optimization **/
	RETURN_IF_ERROR(optimize_cfg(_g, _consts, _constCache, _firstLineno));
	RETURN_IF_ERROR(remove_unusedConsts(_g->entryBlock, _consts));
	RETURN_IF_ERROR(
		addChecksFor_loadsOfUninitializedVariables(
			_g->entryBlock, _nlocals, _nparams));
	//RETURN_IF_ERROR(insert_superInstructions(_g));

	RETURN_IF_ERROR(push_coldBlocksToEnd(_g));
	RETURN_IF_ERROR(resolve_lineNumbers(_g, _firstLineno));
	return SUCCESS;
}


static KafIntT* build_cellFixedOffsets(KafCompileCodeUnitMetadata* _umd) { // 2536
	KafIntT nlocals = (KafIntT)KAFDICT_GET_SIZE(_umd->varnames);
	KafIntT ncellvars = (KafIntT)KAFDICT_GET_SIZE(_umd->cellvars);
	KafIntT nfreevars = (KafIntT)KAFDICT_GET_SIZE(_umd->freevars);

	KafIntT noffsets = ncellvars + nfreevars;
	noffsets ? noffsets : noffsets = 1; //* kaf
	KafIntT* fixed = (KafIntT*)kafMem_dataAlloc(noffsets * sizeof(KafIntT));
	if (fixed == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	for (KafIntT i = 0; i < noffsets; i++) {
		fixed[i] = nlocals + i;
	}

	KafObject* varname{}, * cellindex{};
	KafSizeT pos = 0;
	while (kafDict_next(_umd->cellvars, &pos, &varname, &cellindex)) {
		KafObject* varindex{};
		if (kafDict_getItemRef(_umd->varnames, varname, &varindex) < 0) {
			goto error;
		}
		if (varindex == nullptr) {
			continue;
		}

		KafIntT argoffset = kafLong_asInt(varindex);
		KAF_DECREF(varindex);
		if (argoffset == -1 and kafErr_occurred()) {
			goto error;
		}

		KafIntT oldindex = kafLong_asInt(cellindex);
		if (oldindex == -1 and kafErr_occurred()) {
			goto error;
		}
		fixed[oldindex] = argoffset;
	}
	return fixed;

error:
	kafMem_dataFree(fixed);
	return nullptr;
}



#define IS_GENERATOR(_cf) (_cf & (CO_GENERATOR | CO_COROUTINE | CO_ASYNC_GENERATOR)) // 2583

static KafIntT insert_prefixInstructions(KafCompileCodeUnitMetadata* _umd,
	BasicBlock* _entryBlock, KafIntT* _fixed,
	KafIntT _nFreeVars, KafIntT _codeFlags) { // 2586
	if (IS_GENERATOR(_codeFlags)) {
		Location loc = LOCATION(_umd->firstLineno, _umd->firstLineno, -1, -1);
		CFGInstr make_gen = {
			.opcode = RETURN_GENERATOR,
			.oparg = 0,
			.loc = loc,
			.target = nullptr,
		};
		RETURN_IF_ERROR(basicBlock_insertInstruction(_entryBlock, 0, &make_gen));
		CFGInstr pop_top = {
			.opcode = POP_TOP,
			.oparg = 0,
			.loc = loc,
			.target = nullptr,
		};
		RETURN_IF_ERROR(basicBlock_insertInstruction(_entryBlock, 1, &pop_top));
	}

	const KafIntT ncellvars = (KafIntT)KAFDICT_GET_SIZE(_umd->cellvars);
	if (ncellvars) {
		const KafIntT nvars = ncellvars + (KafIntT)KAFDICT_GET_SIZE(_umd->varnames);
		KafIntT* sorted = (KafIntT*)kafMem_dataAlloc(nvars * sizeof(KafIntT));
		if (sorted == nullptr) {
			//kafErr_noMemory();
			return ERROR;
		}
		for (KafIntT i = 0; i < ncellvars; i++) {
			sorted[_fixed[i]] = i + 1;
		}
		for (KafIntT i = 0, ncellsused = 0; ncellsused < ncellvars; i++) {
			KafIntT oldindex = sorted[i] - 1;
			if (oldindex == -1) {
				continue;
			}
			CFGInstr make_cell = {
				.opcode = MAKE_CELL,
				.oparg = oldindex,
				.loc = _noLocation_,
				.target = nullptr,
			};
			if (basicBlock_insertInstruction(_entryBlock, ncellsused, &make_cell) < 0) {
				kafMem_dataFree(sorted);
				return ERROR;
			}
			ncellsused += 1;
		}
		kafMem_dataFree(sorted);
	}

	if (_nFreeVars) {
		CFGInstr copy_frees = {
			.opcode = COPY_FREE_VARS,
			.oparg = _nFreeVars,
			.loc = _noLocation_,
			.target = nullptr,
		};
		RETURN_IF_ERROR(basicBlock_insertInstruction(_entryBlock, 0, &copy_frees));
	}

	return SUCCESS;
}


static KafIntT fix_cellOffsets(KafCompileCodeUnitMetadata* _umd,
	BasicBlock* _entryBlock, KafIntT* _fixedMap) { // 2665
	KafIntT nlocals = (KafIntT)KAFDICT_GET_SIZE(_umd->varnames);
	KafIntT ncellvars = (KafIntT)KAFDICT_GET_SIZE(_umd->cellvars);
	KafIntT nfreevars = (KafIntT)KAFDICT_GET_SIZE(_umd->freevars);
	KafIntT noffsets = ncellvars + nfreevars;

	// First deal with duplicates (arg cells).
	KafIntT numdropped = 0;
	for (KafIntT i = 0; i < noffsets; i++) {
		if (_fixedMap[i] == i + nlocals) {
			_fixedMap[i] -= numdropped;
		}
		else {
			// It was a duplicate (cell/arg).
			numdropped += 1;
		}
	}

	// Then update offsets, either relative to locals or by cell2arg.
	for (BasicBlock* b = _entryBlock; b != nullptr; b = b->next) {
		for (KafIntT i = 0; i < b->iused; i++) {
			CFGInstr* inst = &b->instr[i];
			// This is called before extended args are generated.
			KafIntT oldoffset = inst->oparg;
			switch (inst->opcode) {
			case MAKE_CELL:
			case LOAD_CLOSURE:
			case LOAD_DEREF:
			case STORE_DEREF:
			case DELETE_DEREF:
			case LOAD_FROM_DICT_OR_DEREF:
				inst->oparg = _fixedMap[oldoffset];
			}
		}
	}

	return numdropped;
}



static KafIntT prepare_localsPlus(KafCompileCodeUnitMetadata* _umd,
	CFGBuilder* _g, KafIntT _codeFlags) { // 2710
	KafIntT nlocals = (KafIntT)KAFDICT_GET_SIZE(_umd->varnames);
	KafIntT ncellvars = (KafIntT)KAFDICT_GET_SIZE(_umd->cellvars);
	KafIntT nfreevars = (KafIntT)KAFDICT_GET_SIZE(_umd->freevars);
	KafIntT nlocalsplus = nlocals + ncellvars + nfreevars;
	KafIntT* cellFixedOffsets = build_cellFixedOffsets(_umd);
	if (cellFixedOffsets == nullptr) {
		return ERROR;
	}

	// This must be called before fix_cellOffsets().
	if (insert_prefixInstructions(_umd, _g->entryBlock, cellFixedOffsets, nfreevars, _codeFlags)) {
		kafMem_dataFree(cellFixedOffsets);
		return ERROR;
	}

	KafIntT numdropped = fix_cellOffsets(_umd, _g->entryBlock, cellFixedOffsets);
	kafMem_dataFree(cellFixedOffsets);  // At this point we're done with it.
	cellFixedOffsets = nullptr;
	if (numdropped < 0) {
		return ERROR;
	}

	nlocalsplus -= numdropped;
	return nlocalsplus;
}





CFGBuilder* kafCFG_fromInstructionSequence(KafInstructionSequence* _seq) { // 2745
	if (_kafInstructionSequence_applyLabelMap(_seq) < 0) {
		return nullptr;
	}
	CFGBuilder* g_ = _kafCFGBuilder_new();
	if (g_ == nullptr) {
		return nullptr;
	}
	for (KafIntT i = 0; i < _seq->used; i++) {
		_seq->instrs[i].target = 0;
	}
	for (KafIntT i = 0; i < _seq->used; i++) {
		KafInstruction* instr = &_seq->instrs[i];
		if (HAS_TARGET(instr->opcode)) {
			_seq->instrs[instr->oparg].target = 1;
		}
	}
	for (KafIntT i = 0; i < _seq->used; i++) {
		KafInstruction* instr = &_seq->instrs[i];
		if (instr->target) {
			JumpTargetLabel lbl_ = { i };
			if (_kafCFGBuilder_useLabel(g_, lbl_) < 0) {
				goto error;
			}
		}
		KafIntT opcode = instr->opcode;
		KafIntT oparg = instr->oparg;
		if (_kafCFGBuilder_addOp(g_, opcode, oparg, instr->loc) < 0) {
			goto error;
		}
	}
	if (_kafCFGBuilder_checkSize(g_) < 0) {
		goto error;
	}
	return g_;
error:
	kafCFGBuilder_free(g_);
	return nullptr;
}


KafIntT kafCFG_toInstructionSequence(CFGBuilder* _g, KafInstructionSequence* _seq) { // 2787
	KafIntT lbl = 0;
	for (BasicBlock* b = _g->entryBlock; b != nullptr; b = b->next) {
		b->label = { lbl };
		lbl += 1;
	}
	for (BasicBlock* b = _g->entryBlock; b != nullptr; b = b->next) {
		RETURN_IF_ERROR(_kafInstructionSequence_useLabel(_seq, b->label.id));
		for (KafIntT i = 0; i < b->iused; i++) {
			CFGInstr* instr = &b->instr[i];
			if (HAS_TARGET(instr->opcode)) {
				instr->oparg = instr->target->label.id;
			}
			RETURN_IF_ERROR(
				_kafInstructionSequence_addOp(_seq, instr->opcode, instr->oparg, instr->loc));

			KafExceptHandlerInfo* hi = &_seq->instrs[_seq->used - 1].exceptHandlerInfo;
			if (instr->except != nullptr) {
				hi->label = instr->except->label.id;
				hi->startDepth = instr->except->startDepth;
				hi->preserveLastI = instr->except->preserveLastI;
			}
			else {
				hi->label = -1;
			}
		}
	}
	if (_kafInstructionSequence_applyLabelMap(_seq) < 0) {
		return ERROR;
	}
	return SUCCESS;
}



KafIntT kafCFG_optimizedCFGToInstructionSequence(CFGBuilder* _g,
	KafCompileCodeUnitMetadata* _umd, KafIntT _codeFlags, KafIntT* _stackDepth,
	KafIntT* _nLocalsPlus, KafInstructionSequence* _seq) { // 2825

	RETURN_IF_ERROR(convert_pseudoConditionalJumps(_g));

	*_stackDepth = calculate_stackDepth(_g);
	if (*_stackDepth < 0) {
		return ERROR;
	}

	*_nLocalsPlus = prepare_localsPlus(_umd, _g, _codeFlags);
	if (*_nLocalsPlus < 0) {
		return ERROR;
	}

	RETURN_IF_ERROR(convert_pseudoOps(_g));

	/* Order of basic blocks must have been determined by now */

	RETURN_IF_ERROR(normalize_jumps(_g));

	/* Can't modify the bytecode after computing jump offsets. */
	if (kafCFG_toInstructionSequence(_g, _seq) < 0) {
		return ERROR;
	}

	return SUCCESS;
}









KafIntT kafCompile_opcodeStackEffect(KafIntT _opcode, KafIntT _oparg) { // 2951
	return stack_effect(_opcode, _oparg, -1);
}
