#include "kaf.h"

#include "KafCore_InitConfig.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"
#include "KafCore_Tuple.h"



static const char _visibleLengthKey_[] = "NSequenceFields";
static const char _realLengthKey_[] = "NFields";
static const char _unnamedFieldsKey_[] = "NUnnamedFields";
static const char _matchArgsKey_[] = "__matchArgs__";


const char* const _kafStructSequenceUnnamedField_ = "unnamed field"; // 24


static KafSizeT getTypeAttr_asSize(KafTypeObject* _tp, KafObject* _name) { // 26
	KafObject* v = kafDict_getItemWithError(_kafType_getDict(_tp), _name);
	if (v == nullptr and !kafErr_occurred()) {
		//kafErr_format(_kafExcTypeError_,
		//	"Missed attribute '%U' of type %s",
		//	_name, _tp->name);
		return -1;
	}
	return kafLong_asSizeT(v);
}


 // 40
#define VISIBLE_SIZE_TP(tp) \
    getTypeAttr_asSize(tp, &KAF_ID(NSequenceFields))
#define REAL_SIZE_TP(tp) \
    getTypeAttr_asSize(tp, &KAF_ID(NFields))
#define REAL_SIZE(_op) get_realSize((KafObject*)_op)

static KafSizeT get_realSize(KafObject* _op) {
	KafSizeT hidden = KAF_TYPE(_op)->basicSize - offsetof(KafStructSequence, item);
	return KAF_SIZE(_op) + hidden / sizeof(KafObject*);
}

KafObject* kafStructSequence_new(KafTypeObject* _type) { // 59
	KafStructSequence* obj{};
	KafSizeT size = REAL_SIZE_TP(_type), i;
	if (size < 0) {
		return nullptr;
	}
	KafSizeT vsize = VISIBLE_SIZE_TP(_type);
	if (vsize < 0) {
		return nullptr;
	}

	obj = KAFOBJECT_GC_NEWVAR(KafStructSequence, _type, size);
	if (obj == nullptr)
		return nullptr;
	KAF_SET_SIZE(obj, vsize);
	for (i = 0; i < size; i++)
		obj->item[i] = nullptr;

	return (KafObject*)obj;
}



void kafStructSequence_setItem(KafObject* _op,
	KafSizeT _index, KafObject* _value) { // 84
	KafTupleObject* tuple = KAFTUPLE_CAST(_op);
	tuple->item[_index] = _value;
}

KafObject* kafStructSequence_getItem(KafObject* _op, KafSizeT _index) { // 97
	return KAFTUPLE_GET_ITEM(_op, _index);
}

static KafIntT structSeq_traverse(KafStructSequence* obj,
	VisitProc visit, void* arg) { // 110
	if (KAF_TYPE(obj)->flags & KAF_TPFLAGS_HEAPTYPE) {
		KAF_VISIT(KAF_TYPE(obj));
	}
	KafSizeT i{}, size{};
	size = REAL_SIZE(obj);
	for (i = 0; i < size; ++i) {
		KAF_VISIT(obj->item[i]);
	}
	return 0;
}


static KafSizeT count_members(KafStructSequenceDesc* desc,
	KafSizeT* n_unnamed_members) { // 473
	KafSizeT i{};

	*n_unnamed_members = 0;
	for (i = 0; desc->fields[i].name != nullptr; ++i) {
		if (desc->fields[i].name == _kafStructSequenceUnnamedField_) {
			(*n_unnamed_members)++;
		}
	}
	return i;
}

static KafIntT initialize_structSeqDict(KafStructSequenceDesc* _desc, KafObject* _dict,
	KafSizeT _nMembers, KafSizeT _nUnnamedMembers) { // 486
	KafObject* v{};

#define SET_DICT_FROM_SIZE(key, value)                                         \
    do {                                                                       \
        v = kafLong_fromSizeT(value);                                         \
        if (v == nullptr) {                                                       \
            return -1;                                                         \
        }                                                                      \
        if (kafDict_setItemString(_dict, key, v) < 0) {                          \
            KAF_DECREF(v);                                                      \
            return -1;                                                         \
        }                                                                      \
        KAF_DECREF(v);                                                          \
    } while (0)

	SET_DICT_FROM_SIZE(_visibleLengthKey_, _desc->nInSequence);
	SET_DICT_FROM_SIZE(_realLengthKey_, _nMembers);
	SET_DICT_FROM_SIZE(_unnamedFieldsKey_, _nUnnamedMembers);

	// Prepare and set __matchArgs__
	KafSizeT i{}, k{};
	KafObject* keys = kafTuple_new(_desc->nInSequence);
	if (keys == nullptr) {
		return -1;
	}

	for (i = k = 0; i < _desc->nInSequence; ++i) {
		if (_desc->fields[i].name == _kafStructSequenceUnnamedField_) {
			continue;
		}
		KafObject* new_member = kafUStr_fromString(_desc->fields[i].name);
		if (new_member == nullptr) {
			goto error;
		}
		KAFTUPLE_SET_ITEM(keys, k, new_member);
		k++;
	}

	if (_kafTuple_resize(&keys, k) == -1) {
		goto error;
	}

	if (kafDict_setItemString(_dict, _matchArgsKey_, keys) < 0) {
		goto error;
	}

	KAF_DECREF(keys);
	return 0;

error:
	KAF_DECREF(keys);
	return -1;
}


static KafMemberDef* initialize_members(KafStructSequenceDesc* desc,
	KafSizeT n_members, KafSizeT n_unnamed_members) { // 543
	KafMemberDef* members{};

	members = (((KafUSizeT)(n_members - n_unnamed_members + 1) > KAF_SIZET_MAX / sizeof(KafMemberDef)) ? nullptr : \
		((KafMemberDef*)kafMem_dataAlloc((n_members - n_unnamed_members + 1) * sizeof(KafMemberDef))));
	if (members == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}

	KafSizeT i{}, k{};
	for (i = k = 0; i < n_members; ++i) {
		if (desc->fields[i].name == _kafStructSequenceUnnamedField_) {
			continue;
		}

		/* The names and docstrings in these MemberDefs are statically */
		/* allocated so it is expected that they'll outlive the MemberDef */
		members[k].name = desc->fields[i].name;
		members[k].type = KAF_T_OBJECT;
		members[k].offset = offsetof(KafStructSequence, item)
			+ i * sizeof(KafObject*);
		members[k].flags = KAF_READONLY;
		//members[k].doc = desc->fields[i].doc;
		k++;
	}
	members[k].name = nullptr;

	return members;
}




static void initialize_staticFields(KafTypeObject* _type, KafStructSequenceDesc* _desc,
	KafMemberDef* _tp_members, KafSizeT _n_members, unsigned long _tp_flags) { // 577
	_type->name = _desc->name;

	KafSizeT n_hidden = _n_members - _desc->nInSequence;
	_type->basicSize = sizeof(KafStructSequence) + (n_hidden - 1) * sizeof(KafObject*);
	_type->itemSize = sizeof(KafObject*);
	//type->dealloc = (Destructor)structSeq_dealloc;
	//type->repr = (ReprFunc)structSeq_repr;
	//type->doc = desc->doc;
	_type->base = &_kafTupleType_;
	//type->methods = structSeq_methods;
	//type->new_ = structSeq_new;
	_type->flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC | _tp_flags;
	_type->traverse = (TraverseProc)structSeq_traverse;
	_type->members = _tp_members;
}




KafIntT _kafStructSequence_initBuiltinWithFlags(KafInterpreter* _interp,
	KafTypeObject* _type, KafStructSequenceDesc* _desc, unsigned long _tpFlags) { // 617
	if (KAF_TYPE(_type) == nullptr) {
		KAF_SET_TYPE(_type, &_kafTypeType_);
	}
	KafSizeT nUnnamedMembers{};
	KafSizeT nMembers = count_members(_desc, &nUnnamedMembers);
	KafMemberDef* members = nullptr;

	if ((_type->flags & KAF_TPFLAGS_READY) == 0) {

		members = initialize_members(_desc, nMembers, nUnnamedMembers);
		if (members == nullptr) {
			goto error;
		}
		initialize_staticFields(_type, _desc, members, nMembers, _tpFlags);

		_kaf_setImmortal((KafObject*)_type);
	}

	if (kafStaticType_initBuiltin(_interp, _type) < 0) {
		kafErr_format(_kafExcRuntimeError_,
			"لا يمكن تهيئة النوع الضمني %s",
			_desc->name);
		goto error;
	}

	if (initialize_structSeqDict(
		_desc, _kafType_getDict(_type), nMembers, nUnnamedMembers) < 0) {
		goto error;
	}

	return 0;

error:
	if (members != nullptr) {
		kafMem_dataFree(members);
	}
	return -1;
}


KafTypeObject* _kafStructSequence_newType(KafStructSequenceDesc* desc, unsigned long tp_flags) { // 748
	KafMemberDef* members{};
	KafTypeObject* type{};
	KafTypeSlot slots[8]{};
	KafTypeSpec spec{};
	KafSizeT n_members{}, n_unnamed_members{};

	/* Initialize MemberDefs */
	n_members = count_members(desc, &n_unnamed_members);
	members = initialize_members(desc, n_members, n_unnamed_members);
	if (members == nullptr) {
		return nullptr;
	}

	/* Initialize Slots */
	slots[0] = { KAF_TP_DEALLOC, 0}; // { KAF_TP_DEALLOC, (destructor)structseq_dealloc };
	slots[1] = { KAF_TP_REPR, 0}; // { KAF_TP_REPR, (reprfunc)structseq_repr };
	slots[2] = { KAF_TP_DOC, 0}; // { KAF_TP_DOC, (void*)desc->doc };
	slots[3] = { KAF_TP_METHODS, 0}; // { KAF_TP_METHODS, structseq_methods };
	slots[4] = { KAF_TP_NEW, 0}; // { KAF_TP_NEW, structseq_new };
	slots[5] = { KAF_TP_MEMBERS, members };
	slots[6] = { KAF_TP_TRAVERSE, (void*)(TraverseProc)structSeq_traverse };
	slots[7] = { 0, 0 };

	/* Initialize Spec */
	spec.name = desc->name;
	KafSizeT hidden = n_members - desc->nInSequence;
	spec.basicsize = (KafIntT)(sizeof(KafStructSequence) + (hidden - 1) * sizeof(KafObject*));
	spec.itemsize = sizeof(KafObject*);
	spec.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC | tp_flags;
	spec.slots = slots;

	type = (KafTypeObject*)kafType_fromSpecWithBases(&spec, (KafObject*)&_kafTupleType_);
	kafMem_dataFree(members);
	if (type == nullptr) {
		return nullptr;
	}

	if (initialize_structSeqDict(
		desc, _kafType_getDict(type), n_members, n_unnamed_members) < 0) {
		KAF_DECREF(type);
		return nullptr;
	}

	return type;
}

KafTypeObject* kafStructSequence_newType(KafStructSequenceDesc* desc) { // 800
	return _kafStructSequence_newType(desc, 0);
}
