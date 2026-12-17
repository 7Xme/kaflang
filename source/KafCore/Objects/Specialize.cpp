#include "kaf.h"

#include "Opcode.h"

#include "KafCore_Code.h"
#include "KafCore_Dict.h" 
#include "KafCore_Function.h" 
#include "KafCore_Long.h" 
#include "KafCore_ModuleObject.h"
#include "KafCore_Object.h"
#include "KafCore_OpcodeMetaData.h"
#include "KafCore_OpcodeUtils.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_Runtime.h"

#include <stdlib.h> // rand()







// 435
#ifndef SPECIALIZATION_FAIL
#  define SPECIALIZATION_FAIL(opcode, kind) ((void)0)
#endif


// Initialize warmup counters and optimize instructions. This cannot fail.
void _kafCode_quicken(KafCodeUnit* _instructions, KafSizeT _size,
	KafObject* _consts, KafIntT _enableCounters) { // 459
#if ENABLE_SPECIALIZATION_FT
	KafBackoffCounter jumpCounter{}, adaptiveCounter{};
	if (_enableCounters) {
		jumpCounter = initial_jumpBackoffCounter();
		adaptiveCounter = adaptive_counterWarmup();
	}
	else {
		jumpCounter = initial_unreachableBackoffCounter();
		adaptiveCounter = initial_unreachableBackoffCounter();
	}
	KafIntT opcode = 0;
	KafIntT oparg = 0;
	/* The last code unit cannot have a cache, so we don't need to check it */
	for (KafSizeT i = 0; i < _size-1; i++) {
		opcode = _instructions[i].op.code;
		KafIntT caches = _kafOpcodeCaches_[opcode];
		oparg = (oparg << 8) | _instructions[i].op.arg;
		if (caches) {
			// The initial value depends on the opcode
			switch (opcode) {
			case JUMP_BACKWARD:
				_instructions[i + 1].counter = jumpCounter;
				break;
			case POP_JUMP_IF_FALSE:
			case POP_JUMP_IF_TRUE:
			case POP_JUMP_IF_NONE:
			case POP_JUMP_IF_NOT_NONE:
				_instructions[i + 1].cache = 0x5555;  // Alternating 0, 1 bits
				break;
			default:
				_instructions[i + 1].counter = adaptiveCounter;
				break;
			}
			i += caches;
		}
		else if (opcode == LOAD_CONST) {
			/* We can't do this in the bytecode compiler as
			* marshalling can intern strings and make them immortal. */

			KafObject *obj = KAFTUPLE_GET_ITEM(_consts, oparg);
			if (KAF_ISIMMORTAL(obj)) {
				_instructions[i].op.code = LOAD_CONST_IMMORTAL;
			}
		}
		if (opcode != EXTENDED_ARG) {
			oparg = 0;
		}
	}
#endif /* ENABLE_SPECIALIZATION_FT */
}





// Common // 497
#define SPEC_FAIL_OTHER 0
#define SPEC_FAIL_NO_DICT 1
#define SPEC_FAIL_OVERRIDDEN 2
#define SPEC_FAIL_OUT_OF_VERSIONS 3
#define SPEC_FAIL_OUT_OF_RANGE 4
#define SPEC_FAIL_EXPECTED_ERROR 5
#define SPEC_FAIL_WRONG_NUMBER_ARGUMENTS 6
#define SPEC_FAIL_CODE_COMPLEX_PARAMETERS 7
#define SPEC_FAIL_CODE_NOT_OPTIMIZED 8


// Binary op // 569
#define SPEC_FAIL_BINARY_OP_ADD_DIFFERENT_TYPES          9
#define SPEC_FAIL_BINARY_OP_ADD_OTHER                   10
#define SPEC_FAIL_BINARY_OP_AND_DIFFERENT_TYPES         11
#define SPEC_FAIL_BINARY_OP_AND_INT                     12
#define SPEC_FAIL_BINARY_OP_AND_OTHER                   13
#define SPEC_FAIL_BINARY_OP_FLOOR_DIVIDE                14
#define SPEC_FAIL_BINARY_OP_LSHIFT                      15
#define SPEC_FAIL_BINARY_OP_MATRIX_MULTIPLY             16
#define SPEC_FAIL_BINARY_OP_MULTIPLY_DIFFERENT_TYPES    17
#define SPEC_FAIL_BINARY_OP_MULTIPLY_OTHER              18
#define SPEC_FAIL_BINARY_OP_OR                          19
#define SPEC_FAIL_BINARY_OP_POWER                       20
#define SPEC_FAIL_BINARY_OP_REMAINDER                   21
#define SPEC_FAIL_BINARY_OP_RSHIFT                      22
#define SPEC_FAIL_BINARY_OP_SUBTRACT_DIFFERENT_TYPES    23
#define SPEC_FAIL_BINARY_OP_SUBTRACT_OTHER              24
#define SPEC_FAIL_BINARY_OP_TRUE_DIVIDE_DIFFERENT_TYPES 25
#define SPEC_FAIL_BINARY_OP_TRUE_DIVIDE_FLOAT           26
#define SPEC_FAIL_BINARY_OP_TRUE_DIVIDE_OTHER           27
#define SPEC_FAIL_BINARY_OP_XOR                         28





// CONTAINS_OP // 665
#define SPEC_FAIL_CONTAINS_OP_STR        9
#define SPEC_FAIL_CONTAINS_OP_TUPLE      10
#define SPEC_FAIL_CONTAINS_OP_LIST       11
#define SPEC_FAIL_CONTAINS_OP_USER_CLASS 12





static inline KafIntT set_opcode(KafCodeUnit* instr, uint8_t opcode) { // 671
	uint8_t oldOp = kafAtomic_loadUint8Relaxed(&instr->op.code);
	if (oldOp >= MIN_INSTRUMENTED_OPCODE) {
		/* Lost race with instrumentation */
		return 0;
	}
	if (!kafAtomic_compareExchangeUint8(&instr->op.code, &oldOp, opcode)) {
		/* Lost race with instrumentation */
		return 0;
	}
	return 1;
}


static inline void set_counter(KafBackoffCounter* _counter, KafBackoffCounter _value) { // 692
	kafAtomic_storeUint16Relaxed(&_counter->valueAndBackoff,
		_value.valueAndBackoff);
}

static inline KafBackoffCounter load_counter(KafBackoffCounter* _counter) { // 692
	KafBackoffCounter result = {
		.valueAndBackoff = kafAtomic_loadUint16Relaxed(&_counter->valueAndBackoff)
	};
	return result;
}

static inline void specialize(KafCodeUnit* _instr, uint8_t _specializedOpcode) {
	if (!set_opcode(_instr, _specializedOpcode)) {
		//STAT_INC(_kafOpcodeDeopt_[_specializedOpcode], failure);
		SPECIALIZATION_FAIL(_kafOpcodeDeopt_[_specializedOpcode], SPEC_FAIL_OTHER);
		return;
	}
	set_counter((KafBackoffCounter*)_instr + 1, adaptive_counterCooldown());
}

static inline void unspecialize(KafCodeUnit* _instr) { // 721
	uint8_t opcode = kafAtomic_loadUint8Relaxed(&_instr->op.code);
	uint8_t genericOpcode = _kafOpcodeDeopt_[opcode];
	//STAT_INC(generic_opcode, failure);
	if (!set_opcode(_instr, genericOpcode)) {
		SPECIALIZATION_FAIL(genericOpcode, SPEC_FAIL_OTHER);
		return;
	}
	KafBackoffCounter *counter = (KafBackoffCounter*)_instr + 1;
	KafBackoffCounter cur = load_counter(counter);
	set_counter(counter, adaptive_counterBackoff(cur));
}



#ifdef KAF_STATS
static KafIntT binaryOp_failKind(KafIntT oparg,
	KafObject *lhs, KafObject *rhs) { // 2246
	switch (oparg) {
	case NB_ADD:
	case NB_INPLACE_ADD:
		if (!KAF_IS_TYPE(lhs, KAF_TYPE(rhs))) {
			return SPEC_FAIL_BINARY_OP_ADD_DIFFERENT_TYPES;
		}
		return SPEC_FAIL_BINARY_OP_ADD_OTHER;
	case NB_AND:
	case NB_INPLACE_AND:
		if (!KAF_IS_TYPE(lhs, KAF_TYPE(rhs))) {
			return SPEC_FAIL_BINARY_OP_AND_DIFFERENT_TYPES;
		}
		if (KAFLONG_CHECKEXACT(lhs)) {
			return SPEC_FAIL_BINARY_OP_AND_INT;
		}
		return SPEC_FAIL_BINARY_OP_AND_OTHER;
	case NB_FLOOR_DIVIDE:
	case NB_INPLACE_FLOOR_DIVIDE:
		return SPEC_FAIL_BINARY_OP_FLOOR_DIVIDE;
	case NB_LSHIFT:
	case NB_INPLACE_LSHIFT:
		return SPEC_FAIL_BINARY_OP_LSHIFT;
	case NB_MATRIX_MULTIPLY:
	case NB_INPLACE_MATRIX_MULTIPLY:
		return SPEC_FAIL_BINARY_OP_MATRIX_MULTIPLY;
	case NB_MULTIPLY:
	case NB_INPLACE_MULTIPLY:
		if (!KAF_IS_TYPE(lhs, KAF_TYPE(rhs))) {
			return SPEC_FAIL_BINARY_OP_MULTIPLY_DIFFERENT_TYPES;
		}
		return SPEC_FAIL_BINARY_OP_MULTIPLY_OTHER;
	case NB_OR:
	case NB_INPLACE_OR:
		return SPEC_FAIL_BINARY_OP_OR;
	case NB_POWER:
	case NB_INPLACE_POWER:
		return SPEC_FAIL_BINARY_OP_POWER;
	case NB_REMAINDER:
	case NB_INPLACE_REMAINDER:
		return SPEC_FAIL_BINARY_OP_REMAINDER;
	case NB_RSHIFT:
	case NB_INPLACE_RSHIFT:
		return SPEC_FAIL_BINARY_OP_RSHIFT;
	case NB_SUBTRACT:
	case NB_INPLACE_SUBTRACT:
		if (!KAF_IS_TYPE(lhs, KAF_TYPE(rhs))) {
			return SPEC_FAIL_BINARY_OP_SUBTRACT_DIFFERENT_TYPES;
		}
		return SPEC_FAIL_BINARY_OP_SUBTRACT_OTHER;
	case NB_TRUE_DIVIDE:
	case NB_INPLACE_TRUE_DIVIDE:
		if (!KAF_IS_TYPE(lhs, KAF_TYPE(rhs))) {
			return SPEC_FAIL_BINARY_OP_TRUE_DIVIDE_DIFFERENT_TYPES;
		}
		if (KAFFLOAT_CHECKEXACT(lhs)) {
			return SPEC_FAIL_BINARY_OP_TRUE_DIVIDE_FLOAT;
		}
		return SPEC_FAIL_BINARY_OP_TRUE_DIVIDE_OTHER;
	case NB_XOR:
	case NB_INPLACE_XOR:
		return SPEC_FAIL_BINARY_OP_XOR;
	}
	KAF_UNREACHABLE();
}
#endif

void _kafSpecialize_binaryOp(KafStackRef _lhsSt, KafStackRef _rhsSt,
	KafCodeUnit* _instr, KafIntT _oparg, KafStackRef* _locals) { // 2268
	KafObject *lhs = kafStackRef_asKafObjectBorrow(_lhsSt);
	KafObject *rhs = kafStackRef_asKafObjectBorrow(_rhsSt);
	switch (_oparg) {
	case NB_ADD:
	case NB_INPLACE_ADD:
		if (!KAF_IS_TYPE(lhs, KAF_TYPE(rhs))) {
			break;
		}
		if (KAFUSTR_CHECKEXACT(lhs)) {
			KafCodeUnit next = _instr[INLINE_CACHE_ENTRIES_BINARY_OP + 1];
			bool toStore = (next.op.code == STORE_FAST);
			if (toStore and kafStackRef_asKafObjectBorrow(_locals[next.op.arg]) == lhs) {
				specialize(_instr, BINARY_OP_INPLACE_ADD_UNICODE);
				return;
			}
			specialize(_instr, BINARY_OP_ADD_UNICODE);
			return;
		}
		if (KAFLONG_CHECKEXACT(lhs)) {
			specialize(_instr, BINARY_OP_ADD_INT);
			return;
		}
		if (KAFFLOAT_CHECKEXACT(lhs)) {
			specialize(_instr, BINARY_OP_ADD_FLOAT);
			return;
		}
		break;
	case NB_MULTIPLY:
	case NB_INPLACE_MULTIPLY:
		if (!KAF_IS_TYPE(lhs, KAF_TYPE(rhs))) {
			break;
		}
		if (KAFLONG_CHECKEXACT(lhs)) {
			specialize(_instr, BINARY_OP_MULTIPLY_INT);
			return;
		}
		if (KAFFLOAT_CHECKEXACT(lhs)) {
			specialize(_instr, BINARY_OP_MULTIPLY_FLOAT);
			return;
		}
		break;
	case NB_SUBTRACT:
	case NB_INPLACE_SUBTRACT:
		if (!KAF_IS_TYPE(lhs, KAF_TYPE(rhs))) {
			break;
		}
		if (KAFLONG_CHECKEXACT(lhs)) {
			specialize(_instr, BINARY_OP_SUBTRACT_INT);
			return;
		}
		if (KAFFLOAT_CHECKEXACT(lhs)) {
			specialize(_instr, BINARY_OP_SUBTRACT_FLOAT);
			return;
		}
		break;
	}
	SPECIALIZATION_FAIL(BINARY_OP, binaryOp_failKind(_oparg, lhs, rhs));
	unspecialize(_instr);
}


#ifdef KAF_STATS
static KafIntT containsOp_failKind(KafObject* value) { // 2763
	if (KAFUSTR_CHECKEXACT(value)) {
		return SPEC_FAIL_CONTAINS_OP_STR;
	}
	if (KAFLIST_CHECKEXACT(value)) {
		return SPEC_FAIL_CONTAINS_OP_LIST;
	}
	if (KAFTUPLE_CHECKEXACT(value)) {
		return SPEC_FAIL_CONTAINS_OP_TUPLE;
	}
	if (KAFTYPE_CHECK(value)) {
		return SPEC_FAIL_CONTAINS_OP_USER_CLASS;
	}
	return SPEC_FAIL_OTHER;
}
#endif

void _kafSpecialize_containsOp(KafStackRef _valueSt, KafCodeUnit* _instr) { // 2780
	KafObject* value = kafStackRef_asKafObjectBorrow(_valueSt);

	if (KAFDICT_CHECKEXACT(value)) {
		specialize(_instr, CONTAINS_OP_DICT);
		return;
	}
	if (KAFSET_CHECKEXACT(value) or KAFFROZENSET_CHECKEXACT(value)) {
		specialize(_instr, CONTAINS_OP_SET);
		return;
	}

	SPECIALIZATION_FAIL(CONTAINS_OP, containsOp_failKind(value));
	unspecialize(_instr);
	return;
}
