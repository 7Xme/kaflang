#include "kaf.h"
#include "KafCore_Call.h"
#include "KafCore_Long.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"




class EnumObject { // 17
public:
	KAFOBJECT_HEAD;
	KafSizeT enIndex{};
	KafObject* enSit{};   
	KafObject* enResult{};      
	KafObject* enLongIndex{};  
	KafObject* one{};            
};


static KafObject* enum_newImpl(KafTypeObject* type,
	KafObject* iterable, KafObject* start) { // 44
	EnumObject* en{};

	en = (EnumObject*)type->alloc(type, 0);
	if (en == nullptr)
		return nullptr;
	if (start != nullptr) {
		start = kafNumber_index(start);
		if (start == nullptr) {
			KAF_DECREF(en);
			return nullptr;
		}
		en->enIndex = kafLong_asSizeT(start);
		if (en->enIndex == -1 and kafErr_occurred()) {
			kafErr_clear();
			en->enIndex = KAF_SIZET_MAX;
			en->enLongIndex = start;
		}
		else {
			en->enLongIndex = nullptr;
			KAF_DECREF(start);
		}
	}
	else {
		en->enIndex = 0;
		en->enLongIndex = nullptr;
	}
	en->enSit = kafObject_getIter(iterable);
	if (en->enSit == nullptr) {
		KAF_DECREF(en);
		return nullptr;
	}
	en->enResult = kafTuple_pack(2, KAF_NONE, KAF_NONE);
	if (en->enResult == nullptr) {
		KAF_DECREF(en);
		return nullptr;
	}
	en->one = _kafLong_getOne();    /* borrowed reference */
	return (KafObject*)en;
}

static KafIntT check_keyword(KafObject* kwnames,
	KafIntT index, const char* name) { // 87
	KafObject* kw = KAFTUPLE_GET_ITEM(kwnames, index);
	//if (!_kafUStr_equalToASCIIString(kw, name)) {
	if (!kafUStr_equalToUTF8(kw, name)) {
		kafErr_format(_kafExcTypeError_,
			"'%S' معامل غير صحيح لـ تعداد()", kw);
		return 0;
	}
	return 1;
}


static KafObject* enumerate_vectorCall(KafObject* type,
	KafObject* const* args, KafUSizeT nargsf, KafObject* kwnames) { // 100
	KafTypeObject* tp = KAFTYPE_CAST(type);
	KafSizeT nargs = KAFVECTORCALL_NARGS(nargsf);
	KafSizeT nkwargs = 0;
	if (kwnames != nullptr) {
		nkwargs = KAFTUPLE_GET_SIZE(kwnames);
	}

	// Manually implement enumerate(iterable, start=...)
	if (nargs + nkwargs == 2) {
		if (nkwargs == 1) {
			if (!check_keyword(kwnames, 0, "البداية")) {
				return nullptr;
			}
		}
		else if (nkwargs == 2) {
			KafObject* kw0 = KAFTUPLE_GET_ITEM(kwnames, 0);
			if (_kafUStr_equalToASCIIString(kw0, "البداية")) {
				if (!check_keyword(kwnames, 1, "التكرار")) {
					return nullptr;
				}
				return enum_newImpl(tp, args[1], args[0]);
			}
			if (!check_keyword(kwnames, 0, "التكرار") or
				!check_keyword(kwnames, 1, "البداية")) {
				return nullptr;
			}

		}
		return enum_newImpl(tp, args[0], args[1]);
	}

	if (nargs + nkwargs == 1) {
		if (nkwargs == 1 and !check_keyword(kwnames, 0, "التكرار")) {
			return nullptr;
		}
		return enum_newImpl(tp, args[0], nullptr);
	}

	if (nargs == 0) {
		kafErr_setString(_kafExcTypeError_,
			"تعداد() معامل ضروري مفقود 'التكرار'");
		return nullptr;
	}

	kafErr_format(_kafExcTypeError_,
		"تعداد() يحتاج معاملين على الأكثر (المعطى %d)", nargs + nkwargs);
	return nullptr;
}



static void enum_dealloc(EnumObject* _en) { // 152
	kafObject_gcUnTrack(_en);
	KAF_XDECREF(_en->enSit);
	KAF_XDECREF(_en->enResult);
	KAF_XDECREF(_en->enLongIndex);
	KAF_TYPE(_en)->free(_en);
}


static KafObject* enum_nextLong(EnumObject* _en,
	KafObject* _nextItem) { // 171
	KafObject* result = _en->enResult;
	KafObject* next_index{};
	KafObject* stepped_up{};
	KafObject* old_index{};
	KafObject* old_item{};

	if (_en->enLongIndex == nullptr) {
		_en->enLongIndex = kafLong_fromSizeT(KAF_SIZET_MAX);
		if (_en->enLongIndex == nullptr) {
			KAF_DECREF(_nextItem);
			return nullptr;
		}
	}
	next_index = _en->enLongIndex;
	stepped_up = kafNumber_add(next_index, _en->one);
	if (stepped_up == nullptr) {
		KAF_DECREF(_nextItem);
		return nullptr;
	}
	_en->enLongIndex = stepped_up;

	if (KAF_REFCNT(result) == 1) {
		KAF_INCREF(result);
		old_index = KAFTUPLE_GET_ITEM(result, 0);
		old_item = KAFTUPLE_GET_ITEM(result, 1);
		KAFTUPLE_SET_ITEM(result, 0, next_index);
		KAFTUPLE_SET_ITEM(result, 1, _nextItem);
		KAF_DECREF(old_index);
		KAF_DECREF(old_item);
		if (!KAFOBJECT_GC_IS_TRACKED(result)) {
			KAFOBJECT_GC_TRACK(result);
		}
		return result;
	}
	result = kafTuple_new(2);
	if (result == nullptr) {
		KAF_DECREF(next_index);
		KAF_DECREF(_nextItem);
		return nullptr;
	}
	KAFTUPLE_SET_ITEM(result, 0, next_index);
	KAFTUPLE_SET_ITEM(result, 1, _nextItem);
	return result;
}

static KafObject* enum_next(EnumObject* _en) { // 222
	KafObject* next_index{};
	KafObject* next_item{};
	KafObject* result = _en->enResult;
	KafObject* it = _en->enSit;
	KafObject* old_index{};
	KafObject* old_item{};

	next_item = (*KAF_TYPE(it)->iterNext)(it);
	if (next_item == nullptr)
		return nullptr;

	if (_en->enIndex == KAF_SIZET_MAX)
		return enum_nextLong(_en, next_item);

	next_index = kafLong_fromSizeT(_en->enIndex);
	if (next_index == nullptr) {
		KAF_DECREF(next_item);
		return nullptr;
	}
	_en->enIndex++;

	if (KAF_REFCNT(result) == 1) {
		KAF_INCREF(result);
		old_index = KAFTUPLE_GET_ITEM(result, 0);
		old_item = KAFTUPLE_GET_ITEM(result, 1);
		KAFTUPLE_SET_ITEM(result, 0, next_index);
		KAFTUPLE_SET_ITEM(result, 1, next_item);
		KAF_DECREF(old_index);
		KAF_DECREF(old_item);
		if (!KAFOBJECT_GC_IS_TRACKED(result)) {
			KAFOBJECT_GC_TRACK(result);
		}
		return result;
	}
	result = kafTuple_new(2);
	if (result == nullptr) {
		KAF_DECREF(next_index);
		KAF_DECREF(next_item);
		return nullptr;
	}
	KAFTUPLE_SET_ITEM(result, 0, next_index);
	KAFTUPLE_SET_ITEM(result, 1, next_item);
	return result;
}



KafTypeObject _kafEnumType_ = { // 290
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "تعداد",
	.basicSize = sizeof(EnumObject),
	/* methods */
	.dealloc = (Destructor)enum_dealloc,  
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	KAF_TPFLAGS_BASETYPE,
	//.traverse = (TraverseProc)enum_traverse,
	.iter = kafObject_selfIter,
	.iterNext = (IterNextFunc)enum_next,
	//.methods = _enumMethods_,
	.alloc = kafType_genericAlloc,
	//.new_ = enum_new,
	.free = kafObject_gcDel,
	.vectorCall = (VectorCallFunc)enumerate_vectorCall
};


/* ------------------ Reversed Object ------------------ */


class ReversedObject {
public:
	KAFOBJECT_HEAD{};
	KafSizeT index{};
	KafObject* seq{};
};


static KafObject* reversed_newImpl(KafTypeObject* _type, KafObject* _seq) {
	KafSizeT n{};
	KafObject* reversedMeth{};
	ReversedObject* ro{};

	reversedMeth = _kafObject_lookupSpecial(_seq, &KAF_STR(__reversed__));
	if (reversedMeth == KAF_NONE) {
		KAF_DECREF(reversedMeth);
		kafErr_format(_kafExcTypeError_,
			"'%.200s' الكائن غير قابل للعكس",
			KAF_TYPE(_seq)->name);
		return nullptr;
	}
	if (reversedMeth != nullptr) {
		KafObject *res = _kafObject_callNoArgs(reversedMeth);
		KAF_DECREF(reversedMeth);
		return res;
	}
	else if (kafErr_occurred())
		return nullptr;

	if (!kafSequence_check(_seq)) {
		kafErr_format(_kafExcTypeError_,
			"'%.200s' الكائن غير قابل للعكس",
			KAF_TYPE(_seq)->name);
		return nullptr;
	}

	n = kafSequence_size(_seq);
	if (n == -1)
		return nullptr;

	ro = (ReversedObject*)_type->alloc(_type, 0);
	if (ro == nullptr)
		return nullptr;

	ro->index = n-1;
	ro->seq = KAF_NEWREF(_seq);
	return (KafObject*)ro;
}


static KafObject* reversed_vectorCall(KafObject* _type, KafObject* const* _args,
	KafUSizeT _nargsf, KafObject* _kwNames) {
	if (!_KAFARG_NOKWNAMES("معكوس", _kwNames)) {
		return nullptr;
	}

	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (!_KAFARG_CHECKPOSITIONAL("معكوس", nargs, 1, 1)) {
		return nullptr;
	}

	return reversed_newImpl(KAFTYPE_CAST(_type), _args[0]);
}






static void reversed_dealloc(ReversedObject* _ro) {
	kafObject_gcUnTrack(_ro);
	KAF_XDECREF(_ro->seq);
	KAF_TYPE(_ro)->free(_ro);
}




static KafObject* reversed_next(ReversedObject* _ro) {
	KafObject* item{};
	KafSizeT index = _ro->index;

	if (index >= 0) {
		item = kafSequence_getItem(_ro->seq, index);
		if (item != nullptr) {
			_ro->index--;
			return item;
		}
		if (kafErr_exceptionMatches(_kafExcIndexError_) or
			kafErr_exceptionMatches(_kafExcStopIteration_))
			kafErr_clear();
	}
	_ro->index = -1;
	KAF_CLEAR(_ro->seq);
	return nullptr;
}






KafTypeObject _kafReversedType_ = {
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "معكوس",
	.basicSize = sizeof(ReversedObject),
	/* methods */
	.dealloc = (Destructor)reversed_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	KAF_TPFLAGS_BASETYPE,
	//.traverse = (TraverseProc)reversed_traverse,
	.iter = kafObject_selfIter,
	.iterNext = (IterNextFunc)reversed_next,
	//.methods = _reversedIterMethods_,
	.alloc = kafType_genericAlloc,
	//.new_ = reversed_new,
	.free = kafObject_gcDel,
	.vectorCall = (VectorCallFunc)reversed_vectorCall,
};
