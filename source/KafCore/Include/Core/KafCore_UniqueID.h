#pragma once








union KafUniqueIDEntry { // 29
	KafUniqueIDEntry* next;
	KafObject* obj;
};

class KafUniqueIDPool { // 37
public:
	KafMutex mutex{};
	KafUniqueIDEntry* table{};
	KafUniqueIDEntry* freelist{};
	KafSizeT size{};
};


extern KafSizeT _kafObject_assignUniqueId(KafObject*); // 49

extern void _kafObject_releaseUniqueId(KafSizeT); // 52

extern void _kafObject_disablePerThreadRefcounting(KafObject*); // 55





KAFAPI_FUNC(void) _kafObject_threadIncrefSlow(KafObject*, KafSizeT); // 68
