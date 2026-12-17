#include "kaf.h"



#include "KafCore_Object.h"



class KafCapsule { // 10
public:
	KAFOBJECT_HEAD;
	void* pointer{};
	const char* name{};
	void* context{};
	KafCapsuleDestructor destructor{};
	TraverseProc traverseFunc{};
	Inquiry clearFunc{};
};


static KafIntT _is_legalCapsule(KafObject* _op,
	const char* _invalidCapsule) { // 22

	KafCapsule* capsule{};
	if (!_op or !KAFCAPSULE_CHECKEXACT(_op)) {
		goto error;
	}
	capsule = (KafCapsule*)_op;

	if (capsule->pointer == nullptr) {
		goto error;
	}
	return 1;

error:
	kafErr_setString(_kafExcValueError_, _invalidCapsule);
	return 0;
}

 // 40
#define IS_LEGAL_CAPSULE(_capsule, _name) \
    (_is_legalCapsule(_capsule, _name " called with invalid KafCapsule object"))


static KafIntT name_matches(const char* _name1, const char* _name2) { // 45
	if (!_name1 or !_name2) {
		return _name1 == _name2;
	}
	return !strcmp(_name1, _name2);
}


KafObject* kafCapsule_new(void* pointer, const char* name,
	KafCapsuleDestructor destructor) { // 57

	KafCapsule* capsule{};

	if (!pointer) {
		kafErr_setString(_kafExcValueError_, "kafCapsule_new تم إستدعائها مع متغير pointer فارغ");
		return nullptr;
	}

	capsule = KAFOBJECT_GC_NEW(KafCapsule, &_kafCapsuleType_);
	if (capsule == nullptr) {
		return nullptr;
	}

	capsule->pointer = pointer;
	capsule->name = name;
	capsule->context = nullptr;
	capsule->destructor = destructor;
	capsule->traverseFunc = nullptr;
	capsule->clearFunc = nullptr;

	return (KafObject*)capsule;
}



void* kafCapsule_getPointer(KafObject* _op, const char* _name) { // 96
	if (!IS_LEGAL_CAPSULE(_op, "kafCapsule_getPointer")) {
		return nullptr;
	}
	KafCapsule* capsule = (KafCapsule*)_op;

	if (!name_matches(_name, capsule->name)) {
		kafErr_setString(_kafExcValueError_, "kafCapsule_getPointer تم إستدعائها مع متغير name غير صحيح");
		return nullptr;
	}

	return capsule->pointer;
}



static void capsule_dealloc(KafObject* _op) { // 284
	KafCapsule* capsule = (KafCapsule*)_op;
	kafObject_gcUnTrack(_op);
	if (capsule->destructor) {
		capsule->destructor(_op);
	}
	kafObject_gcDel(_op);
}



KafTypeObject _kafCapsuleType_ = { // 349
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "كبسولة",
	.basicSize = sizeof(KafCapsule),
	.dealloc = capsule_dealloc,
	//.repr = capsule_repr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = (TraverseProc)capsule_traverse,
	//.clear = (Inquiry)capsule_clear,
};
