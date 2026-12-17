#pragma once


#include "KafCore_Compile.h"
#include "KafCore_InstructionSequence.h"
#include "KafCore_OpcodeUtils.h"




class KafCFGBuilder;


void kafCFGBuilder_free(KafCFGBuilder*); // 21


KafIntT kafCFG_optimizeCodeUnit(KafCFGBuilder*, KafObject*,
	KafObject*, KafIntT, KafIntT, KafIntT); // 24


KafCFGBuilder* kafCFG_fromInstructionSequence(KafInstructionSequence*); // 28

KafIntT kafCFG_optimizedCFGToInstructionSequence(KafCFGBuilder*, KafCompileCodeUnitMetadata*,
	KafIntT, KafIntT*, KafIntT*, KafInstructionSequence*); // 29






KafCodeObject* kafAssemble_makeCodeObject(KafCompileCodeUnitMetadata*, KafObject*,
	KafObject*, KafIntT, KafInstructionSequence*, KafIntT, KafIntT, KafObject*); // 34
