#pragma once

#include "KafCore_LList.h"
#include "KafCore_ObjectStack.h"


#define KAF_BRC_NUM_BUCKETS 257 // 20

class BRCBucket { // 23
public:
	KafMutex mutex{};
	LListNode root{};
};

class BRCState { // 32
public:
	BRCBucket table[KAF_BRC_NUM_BUCKETS]{};
};

class BRCThreadState { // 39
public:
	LListNode bucketNode{};
	uintptr_t threadID{};
	KafObjectStack objectsToMerge{};
	KafObjectStack localObjectsToMerge{};
};



void kafBRC_initThread(KafThread*); // 54


void kafBRC_initState(KafInterpreter*); // 58

void kafBRC_queueObject(KafObject*); // 64
