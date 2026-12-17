#pragma once

#include "KafCore_CondVar.h"









struct GILRuntimeState { // 22
	KafIntT enabled{};

	unsigned long interval{};
	KafThread* lastHolder{};
	KafIntT locked{};
	unsigned long switchNumber{};
	KafCondT cond{};
	KafMutexT mutex{};

	KafCondT switchCond{};
	KafMutexT switchMutex{};
};
