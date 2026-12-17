#include "kaf.h"

#include "KafCore_Eval.h"
#include "KafCore_Mimalloc.h"
#include "KafCore_ObjectAlloc.h"
#include "KafCore_Object.h"
#include "KafCore_Dict.h"

typedef class GCRuntimeState GCState; // 20

#define LOCAL_ALLOC_COUNT_THRESHOLD 512 // 31




void kafGC_initState(GCState* _gcState) { // 810
	_gcState->young.threshold = 2000;
}









static bool gc_shouldCollect(GCRuntimeState* gcstate) { // 1124
	int count = kafAtomic_loadIntRelaxed(&gcstate->young.count);
	int threshold = gcstate->young.threshold;
	if (count <= threshold or threshold == 0 or !gcstate->enabled) {
		return false;
	}
	return (count > gcstate->longLivedTotal / 4 or
		gcstate->old[0].threshold == 0);
}

static void record_allocation(KafThread* tstate) { // 1140
	GCThreadState* gc = &((KafThreadImpl*)tstate)->gc;
	gc->allocCount++;
	if (gc->allocCount >= LOCAL_ALLOC_COUNT_THRESHOLD) {
		GCState* gcstate = &tstate->interpreter->gc;
		kafAtomic_addInt(&gcstate->young.count, (KafIntT)gc->allocCount);
		gc->allocCount = 0;

		if (gc_shouldCollect(gcstate) &&
			!kafAtomic_loadIntRelaxed(&gcstate->collecting)) {
			kaf_scheduleGC(tstate);
		}
	}
}


static void record_deallocation(KafThread* _threadState) { // 1161
	class GCThreadState* gc_ = &((KafThreadImpl*)_threadState)->gc;

	gc_->allocCount--;
	if (gc_->allocCount <= -LOCAL_ALLOC_COUNT_THRESHOLD) {
		GCState* gcState = &_threadState->interpreter->gc;
		kafAtomic_addInt(&gcState->young.count, (KafIntT)gc_->allocCount);
		gc_->allocCount = 0;
	}
}




void kafObject_gcTrack(void* _opRaw) { // 1717
	KafObject* op_ = KAFOBJECT_CAST(_opRaw);
	if (KAFOBJECT_GC_IS_TRACKED(op_)) {
		//KAFOBJEC_ASSERT_FAILED_MSG(op_,
		//	"object already tracked "
		//	"by the garbage collector");
	}
	KAFOBJECT_GC_TRACK(op_);
}

void kafObject_gcUnTrack(void* _opRaw) { // 1736
	KafObject* op = KAFOBJECT_CAST(_opRaw);
	if (KAFOBJECT_GC_IS_TRACKED(op)) {
		KAFOBJECT_GC_UNTRACK(op);
	}
}

KafIntT kafObject_isGC(KafObject* _obj) { // 1748
	return _kafObject_isGC(_obj);
}


void kaf_scheduleGC(KafThread* _thread) { // 1754
	if (!kafEval_breakerBitIsSet(_thread, KAF_GC_SCHEDULED_BIT)) {
		kafSet_evalBreakerBit(_thread, KAF_GC_SCHEDULED_BIT);
	}
}


void kafObject_gcLink(KafObject* _op) { // 1763
	record_allocation(_kafThread_get());
}

static KafObject* gc_alloc(KafTypeObject* _tp,
	KafUSizeT _basicSize, KafUSizeT _preSize) { // 1779
	KafThread* thread = _kafThread_get();
	if (_basicSize > KAF_SIZET_MAX - _preSize) {
		return nullptr;
		//return kafErr_noMemory(thread);
	}
	KafUSizeT size = _preSize + _basicSize;
	char* mem_ = (char*)kafObject_mallocWithType(_tp, size);
	if (mem_ == nullptr) {
		return nullptr;
		//return kafErr_noMemory(thread);
	}
	if (_preSize) {
		((KafObject**)mem_)[0] = nullptr;
		((KafObject**)mem_)[1] = nullptr;
	}
	KafObject* op_ = (KafObject*)(mem_ + _preSize);
	record_allocation(thread);
	return op_;
}


KafObject* kafObject_gcNew(KafTypeObject* tp) { // 1800
	KafUSizeT preSize = kafType_preHeaderSize(tp);
	KafUSizeT size = _kafObject_size(tp);
	if (kafType_hasFeature(tp, KAF_TPFLAGS_INLINE_VALUES)) {
		size += kafInline_valuesSize(tp);
	}
	KafObject* op_ = gc_alloc(tp, size, preSize);
	if (op_ == nullptr) {
		return nullptr;
	}
	kafObject_init(op_, tp);
	if (tp->flags & KAF_TPFLAGS_INLINE_VALUES) {
		kafObject_initInlineValues(op_, tp);
	}
	return op_;
}

KafVarObject* kafObject_gcNewVar(KafTypeObject* _tp, KafSizeT _nItems) { // 1820
	KafVarObject* op_{};

	if (_nItems < 0) {
		//kafErr_badInternalCall();
		return nullptr;
	}
	KafUSizeT preSize = kafType_preHeaderSize(_tp);
	KafUSizeT size = kafObject_varSize(_tp, _nItems);
	op_ = (KafVarObject*)gc_alloc(_tp, size, preSize);
	if (op_ == nullptr) {
		return nullptr;
	}
	kafObject_initVar(op_, _tp, _nItems);
	return op_;
}

KafVarObject* _kafObject_gcResize(KafVarObject* _op, KafSizeT _nItems) { // 1852 
	const KafUSizeT basicSize = kafObject_varSize(KAF_TYPE(_op), _nItems);
	const KafUSizeT preSize = kafType_preHeaderSize(((KafObject*)_op)->type);
	if (basicSize > (KafUSizeT)KAF_SIZET_MAX - preSize) {
		return nullptr;
		//return (KafVarObject*)kafErr_noMemory();
	}
	char* mem_ = (char*)_op - preSize;
	mem_ = (char*)kafObject_reallocWithType(KAF_TYPE(_op), mem_, preSize + basicSize);
	if (mem_ == nullptr) {
		return nullptr;
		//return (KafVarObject*)kafErr_noMemory();
	}
	_op = (KafVarObject*)(mem_ + preSize);
	KAF_SET_SIZE(_op, _nItems);
	return _op;
}


void kafObject_gcDel(void* _op) { // 1871
	KafUSizeT preSize = kafType_preHeaderSize(((KafObject*)_op)->type);
	if (KAFOBJECT_GC_IS_TRACKED(_op)) {
		KAFOBJECT_GC_UNTRACK(_op);
	}

	record_deallocation(_kafThread_get());
	KafObject* self = (KafObject*)_op;
	if (KAFOBJECT_GC_IS_SHARED_INLINE(self)) {
		kafObject_freeDelayed(((char*)_op) - preSize);
	}
	else {
		kafMem_dataFree(((char*)_op) - preSize);
	}
}



//void _kafGC_visitObjectsWorldStopped(KafInterpreter* interp,
//	GCVisitObjectsT callback, void *arg) { // 1955
//	CustomVisitorArgs wrapper = {
//		.callback = callback,
//		.arg = arg,
//	};
//	gc_visitHeaps(interp, &custom_visitor_wrapper, &wrapper.base);
//}

//void kafUnstable_gcVisitObjects(GCVisitObjectsT callback,
//	void *arg) { // 1966
//	KafInterpreter* interp = _kafInterpreter_get();
//	_kafEval_stopTheWorld(interp);
//	_kafGC_visitObjectsWorldStopped(interp, callback, arg);
//	_kafEval_startTheWorld(interp);
//}
