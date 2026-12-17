#include "kaf.h"

#include "KafCore_UnionObject.h"






class UnionObject { // 11
public:
	KAFOBJECT_HEAD;
	KafObject* args{};
	KafObject* parameters{};
};














KafObject* _kafUnion_args(KafObject* _self) { // 302
	return ((UnionObject*)_self)->args;
}

KafTypeObject _kafUnionType_ = { // 309
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "نوع.اتحاد",
	.basicSize = sizeof(UnionObject),
	//.dealloc = unionObject_dealloc,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	.alloc = kafType_genericAlloc,
	.free = kafObject_gcDel,
};
