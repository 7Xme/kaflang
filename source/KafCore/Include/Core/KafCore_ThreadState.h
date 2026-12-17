#pragma once

#include "KafCore_BiaseRefCount.h"
#include "KafCore_FreeListState.h"
#include "KafCore_Mimalloc.h"
#include "KafCore_QSBR.h"

class KafThreadImpl { // 20
public:
	KafThread base{};

	QSBRThreadState* qsbr{};

	LListNode memFreeQueue{};

	GCThreadState gc{};
	MimallocThreadState mimalloc{};

	KafFreeLists freeLists{};
	BRCThreadState brc{};

	class {
	public:
		KafSizeT* vals{};
		KafSizeT size{};
		KafIntT isFinalized{};
	}refCounts{};

	int32_t tlbcIndex{}; // thread-local bytecode

	// When >1, code objects do not immortalize their non-string constants.
	KafIntT suppressCoConstImmortalization{};
};
