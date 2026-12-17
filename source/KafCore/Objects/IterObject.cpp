#include "kaf.h"

#include "KafCore_Eval.h"
#include "KafCore_Object.h"






class SeqIterObject {
public:
	KAFOBJECT_HEAD;
	KafSizeT index{};
	KafObject* seq{}; /* Set to nullptr when iterator is exhausted */
};


KafObject* kafSeqIter_new(KafObject* _seq) { // 15
	SeqIterObject* it{};

	if (!kafSequence_check(_seq)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	it = KAFOBJECT_GC_NEW(SeqIterObject, &_kafSeqIterType_);
	if (it == nullptr) return nullptr;
	it->index = 0;
	it->seq = KAF_NEWREF(_seq);
	KAFOBJECT_GC_TRACK(it);
	return (KafObject*)it;
}



static void iter_dealloc(SeqIterObject* _it) {
	KAFOBJECT_GC_UNTRACK(_it);
	KAF_XDECREF(_it->seq);
	kafObject_gcDel(_it);
}



static KafObject* iter_iterNext(KafObject* iterator) { // 48
	SeqIterObject* it{};
	KafObject* seq{};
	KafObject* result{};

	it = (SeqIterObject*)iterator;
	seq = it->seq;
	if (seq == nullptr)
		return nullptr;
	if (it->index == KAF_SIZET_MAX) {
		kafErr_setString(_kafExcOverflowError_,
			"مؤشر التكرار كبير جداً");
		return nullptr;
	}

	result = kafSequence_getItem(seq, it->index);
	if (result != nullptr) {
		it->index++;
		return result;
	}
	if (kafErr_exceptionMatches(_kafExcIndexError_) or
		kafErr_exceptionMatches(_kafExcStopIteration_))
	{
		kafErr_clear();
		it->seq = nullptr;
		KAF_DECREF(seq);
	}
	return nullptr;
}









KafTypeObject _kafSeqIterType_ = { // 144
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مكرر",
	.basicSize = sizeof(SeqIterObject),

	.dealloc = (Destructor)iter_dealloc,
	.getAttro = kafObject_genericGetAttr,               
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,

	.iter = kafObject_selfIter,
	.iterNext = iter_iterNext,
};
