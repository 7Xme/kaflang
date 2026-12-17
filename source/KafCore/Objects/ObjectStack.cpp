#include "kaf.h"

#include "KafCore_FreeList.h"
#include "KafCore_State.h"
#include "KafCore_ObjectStack.h"


extern KafObjectStackChunk* _kafObjectStackChunk_new();
extern void _kafObjectStackChunk_free(KafObjectStackChunk*); 

KafObjectStackChunk* _kafObjectStackChunk_new() { // 11
	KafObjectStackChunk* buf = (KafObjectStackChunk*)KAF_FREELIST_POP_MEM(objectStackChunks);
	if (buf == nullptr) {
		buf = (KafObjectStackChunk*)kafMem_objAlloc(sizeof(KafObjectStackChunk));
		if (buf == nullptr) {
			return nullptr;
		}
	}
	buf->prev = nullptr;
	buf->n_ = 0;
	return buf;
}



void _kafObjectStackChunk_free(KafObjectStackChunk* _buf) { // 29
	KAF_FREELIST_FREE(objectStackChunks, OBJECT_STACK_CHUNKS, _buf, kafMem_dataFree);
}


void _kafObjectStack_clear(KafObjectStack* queue) { // 36
	while (queue->head != nullptr) {
		KafObjectStackChunk* buf = queue->head;
		buf->n_ = 0;
		queue->head = buf->prev;
		_kafObjectStackChunk_free(buf);
	}
}
