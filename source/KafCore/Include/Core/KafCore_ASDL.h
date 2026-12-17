#pragma once
/* ASDL: Abstract Syntax Description Language */

#include "KafCore_Memory.h"

// 13
typedef KafObject* Identifier;
typedef KafObject* String;
typedef KafObject* Object;
typedef KafObject* Constant;

#define ASDL_SEQ_HEAD KafSizeT size{}; void** elements{} // 24

class ASDLSeq { // 28
public:
	ASDL_SEQ_HEAD;
};

class ASDLGenericSeq { 
public:
	ASDL_SEQ_HEAD;
	void* typedElements[1]{};
};

class ASDLIdentifierSeq {
public:
	ASDL_SEQ_HEAD;
	KafObject* typedElements[1]{};
};

class ASDLIntSeq {
public:
	ASDL_SEQ_HEAD;
	KafIntT typedElements[1]{};
};

ASDLGenericSeq* kafNew_genericSeq(KafSizeT, KafASTMem*);  // 47
ASDLIdentifierSeq* kafNew_identifierSeq(KafSizeT, KafASTMem*); 
ASDLIntSeq* kafNew_intSeq(KafSizeT, KafASTMem*); 



#define GENERATE_SEQ_CONSTRUCTOR(typeName, name, type) ASDL ## typeName ## Seq* kafNew_ ## name ## Seq(KafSizeT _size, KafASTMem* _astMem) { \
	ASDL ## typeName ## Seq* seq_ = nullptr; \
	KafUSizeT n_{}; \
	if (_size < 0 or (_size and (((KafUSizeT)_size - 1) > (SIZE_MAX / sizeof(void*))))) { \
			/* error */ \
			return nullptr; \
	} \
	n_ = (_size ? (sizeof(type*) * (_size - 1)) : 0); \
	if (n_ > SIZE_MAX - sizeof(ASDL ## typeName ## Seq)) { \
		/* error */ \
		return nullptr; \
	} \
	n_ += sizeof(ASDL ## typeName ## Seq); \
	seq_ = (ASDL ## typeName ## Seq*)kafASTMem_malloc(_astMem, n_); \
	if (!seq_) { \
		/* error */ \
		return nullptr; \
	} \
	memset(seq_, 0, n_); \
	seq_->size = _size; \
	seq_->elements = (void**)seq_->typedElements; \
	return seq_; \
}

 // 81
#define ASDL_SEQ_GETUNTYPED(_s, _i) KAF_RVALUE((_s)->elements[_i]) 
#define ASDL_SEQ_GET(_s, _i) KAF_RVALUE((_s)->typedElements[_i]) 
#define ASDL_SEQ_LEN(_s) KAF_RVALUE((_s) == nullptr ? 0 : (_s)->size) 

#define ASDL_SEQ_SET(_s, _i, _v) KAF_RVALUE((_s)->typedElements[(_i)] = (_v)) 

#define ASDL_SEQ_SETUNTYPED(_s, _i, _v) KAF_RVALUE((_s)->elements[(_i)] = (_v)) 



