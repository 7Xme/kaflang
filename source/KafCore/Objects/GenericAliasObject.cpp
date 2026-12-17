#include "kaf.h"

#include "KafCore_Eval.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"
#include "KafCore_UStrObject.h"


class GenericAliasObject { // 13
public:
	KAFOBJECT_HEAD;
	KafObject* origin{};
	KafObject* args{};
	KafObject* parameters{};
	KafObject* weakRefList{};
	bool starred{};
	VectorCallFunc vectorCall{};
};




static inline KafObject* set_origClass(KafObject* _obj, KafObject* _self) { // 534
	if (_obj != nullptr) {
		if (kafObject_setAttr(_obj, &KAF_ID(__origClass__), _self) < 0) {
			if (!kafErr_exceptionMatches(_kafExcAttributeError_) and
				!kafErr_exceptionMatches(_kafExcTypeError_))
			{
				KAF_DECREF(_obj);
				return nullptr;
			}
			kafErr_clear();
		}
	}
	return _obj;
}

static KafObject* genericAlias_vectorCall(KafObject* _self,
	KafObject* const* _args, KafUSizeT _nargsf, KafObject* _kwnames) { // 559

	GenericAliasObject* alias_ = (GenericAliasObject*)_self;
	KafObject* obj_ = kafVectorCall_function(alias_->origin)(alias_->origin, _args, _nargsf, _kwnames);
	return set_origClass(obj_, _self);
}

static inline KafIntT setup_genericAlias(GenericAliasObject* _alias,
	KafObject* _origin, KafObject* _args) { // 765
	if (!KAFTUPLE_CHECK(_args)) {
		_args = kafTuple_pack(1, _args);
		if (_args == nullptr) return 0;
	}
	else {
		KAF_INCREF(_args);
	}

	_alias->origin = KAF_NEWREF(_origin);
	_alias->args = _args;
	_alias->parameters = nullptr;
	_alias->weakRefList = nullptr;

	if (kafVectorCall_function(_origin) != nullptr) {
		_alias->vectorCall = genericAlias_vectorCall;
	}
	else {
		_alias->vectorCall = nullptr;
	}

	return 1;
}




KafTypeObject _kafGenericAliasType_ = { // 905
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "انواع.اسم_مستعار",
	.basicSize = sizeof(GenericAliasObject),
	//.dealloc = ga_dealloc,
	.vectorCallOffset = offsetof(GenericAliasObject, vectorCall),
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_VECTORCALL,
	.weakListOffset = offsetof(GenericAliasObject, weakRefList),
	.free = kafObject_gcDel,
};





KafObject* kaf_genericAlias(KafObject* _origin, KafObject* _args) { // 931
	GenericAliasObject* _alias = (GenericAliasObject*)kafType_genericAlloc((KafTypeObject*)&_kafGenericAliasType_, 0);
	if (_alias == nullptr) return nullptr;

	if (!setup_genericAlias(_alias, _origin, _args)) {
		KAF_DECREF(_alias);
		return nullptr;
	}
	return (KafObject*)_alias;
}
