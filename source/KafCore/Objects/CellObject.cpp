#include "kaf.h"

#include "KafCore_Cell.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"


#define KAFCELL_CAST(_op) KAF_CAST(KafCellObject*, _op)

KafObject* kafCell_new(KafObject* _obj) { // 10
	KafCellObject* op{};

	op = (KafCellObject*)KAFOBJECT_GC_NEW(KafCellObject, &_kafCellType_);
	if (op == nullptr)
		return nullptr;
	op->ref = KAF_XNEWREF(_obj);

	KAFOBJECT_GC_TRACK(op);
	return (KafObject*)op;
}


static KafObject* cell_new(KafTypeObject* _type,
	KafObject* _args, KafObject* _kwargs) { // 36
	KafObject* returnValue{};
	KafObject* obj{};

	if (!_KAFARG_NOKEYWORDS("خلية", _kwargs)) {
		goto exit;
	}
	/* min = 0: we allow the cell to be empty */
	if (!kafArg_unpackTuple(_args, "خلية", 0, 1, &obj)) {
		goto exit;
	}
	returnValue = kafCell_new(obj);

exit:
	return returnValue;
}


KafIntT kafCell_set(KafObject* _op, KafObject* _value) { // 63
	if (!KAFCELL_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	kafCell_setTakeRef((KafCellObject*)_op, KAF_XNEWREF(_value));
	return 0;
}




static KafIntT cell_traverse(KafObject* _self,
	VisitProc visit, void* arg) { // 118
	KafCellObject* op = KAFCELL_CAST(_self);
	KAF_VISIT(op->ref);
	return 0;
}




KafTypeObject _kafCellType_ = { // 151
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "خلية",
	.basicSize = sizeof(KafCellObject),
	//.dealloc = (Destructor)cell_dealloc,
	//.repr = (ReprFunc)cell_repr,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	.traverse = cell_traverse,
	.new_ = cell_new
};
