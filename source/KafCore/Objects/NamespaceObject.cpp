#include "kaf.h"





class KafNamespaceObject { // 10
public:
	KAFOBJECT_HEAD{};
	KafObject* dict{};
};



static KafObject* namespace_new(KafTypeObject* type,
	KafObject* args, KafObject* kwds) { // 24
	KafObject* self{};

	self = type->alloc(type, 0);
	if (self != nullptr) {
		KafNamespaceObject* ns = (KafNamespaceObject*)self;
		ns->dict = kafDict_new();
		if (ns->dict == nullptr) {
			KAF_DECREF(ns);
			return nullptr;
		}
	}
	return self;
}







static void namespace_dealloc(KafNamespaceObject* _ns) { // 78
	kafObject_gcUnTrack(_ns);
	KAF_CLEAR(_ns->dict);
	KAF_TYPE(_ns)->free((KafObject*)_ns);
}










KafTypeObject _kafNamespaceType_ = { // 252
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "أنواع.نطاق_اسماء",
	.basicSize = sizeof(KafNamespaceObject),
	.dealloc = (Destructor)namespace_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.setAttro = kafObject_genericSetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
		KAF_TPFLAGS_BASETYPE,
	//.methods = namespace_methods,
	.dictOffset = offsetof(KafNamespaceObject, dict),
	//.init = (InitProc)namespace_init,
	.alloc = kafType_genericAlloc,
	.new_ = (NewFunc)namespace_new,
	.free = kafObject_gcDel,
};










KafObject* kafNamespace_new(KafObject* kwds) { // 296
	KafObject* ns = namespace_new(&_kafNamespaceType_, nullptr, nullptr);
	if (ns == nullptr)
		return nullptr;

	if (kwds == nullptr)
		return ns;
	if (kafDict_update(((KafNamespaceObject*)ns)->dict, kwds) != 0) {
		KAF_DECREF(ns);
		return nullptr;
	}

	return (KafObject*)ns;
}

