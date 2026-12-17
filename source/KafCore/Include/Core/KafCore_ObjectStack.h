#pragma once

















#define KAFOBJECT_STACK_CHUNK_SIZE 254 // 16

class KafObjectStackChunk { // 18
public:
	KafObjectStackChunk* prev{};
	KafSizeT n_{};
	KafObject* objs[KAFOBJECT_STACK_CHUNK_SIZE];
};

class KafObjectStack { // 24
public:
	KafObjectStackChunk* head{};
};


extern KafObjectStackChunk* _kafObjectStackChunk_new();
extern void _kafObjectStackChunk_free(KafObjectStackChunk*); // 32


static inline KafIntT _kafObjectStack_push(KafObjectStack* _stack,
	KafObject* _obj) { // 36
	KafObjectStackChunk* buf = _stack->head;
	if (buf == nullptr or buf->n_ == KAFOBJECT_STACK_CHUNK_SIZE) {
		buf = _kafObjectStackChunk_new();
		if (buf == nullptr) {
			return -1;
		}
		buf->prev = _stack->head;
		buf->n_ = 0;
		_stack->head = buf;
	}

	buf->objs[buf->n_] = _obj;
	buf->n_++;
	return 0;
}




static inline KafObject* _kafObjectStack_pop(KafObjectStack* _stack) { // 57
	KafObjectStackChunk* buf = _stack->head;
	if (buf == nullptr) {
		return nullptr;
	}
	buf->n_--;
	KafObject* obj = buf->objs[buf->n_];
	if (buf->n_ == 0) {
		_stack->head = buf->prev;
		_kafObjectStackChunk_free(buf);
	}
	return obj;
}




extern void _kafObjectStack_clear(KafObjectStack*); // 89
