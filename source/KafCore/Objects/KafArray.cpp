#include "kaf.h"

#include "KafCore_Memory.h"
#include "KafCore_Array.h"







KafPArray::KafPArray() {
	capacity = 4;
	size = 0;
	data = (void**)kafMem_dataAlloc(capacity * sizeof(void**));
}

KafPArray::~KafPArray() {
	kafMem_dataFree(data);
}

bool KafPArray::push_back(void*& value) {
	if (size == capacity) {
		capacity *= 2;
		data = (void**)kafMem_dataRealloc(data, capacity * sizeof(void**));
		if (data == nullptr) return false;
	}
	data[size++] = value;
	return true;
}
