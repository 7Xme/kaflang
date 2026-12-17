#include "kaf.h"

#include "KafCore_Eval.h"
#include "KafCore_Code.h"
#include "KafCore_Dict.h"
#include "KafCore_Function.h"
#include "KafCore_ModuleObject.h"
#include "KafCore_Object.h"
#include "KafCore_OpcodeMetaData.h"

#include "FrameObject.h"
#include "KafCore_Frame.h"
#include "Opcode.h"



static KafObject* frameLocalsProxy_getVal(KafInterpreterFrame* frame,
	KafCodeObject *co, KafIntT i) { // 23
	KafStackRef *fast = _kafFrame_getLocalsArray(frame);
	KafLocalsKind kind = _kafLocals_getKind(co->localsPlusKinds, i);

	KafObject* value = kafStackRef_asKafObjectBorrow(fast[i]);
	KafObject* cell = nullptr;

	if (value == nullptr) {
		return nullptr;
	}

	if (kind == CO_FAST_FREE or kind & CO_FAST_CELL) {
		cell = value;
	}

	if (cell != nullptr) {
		value = KAFCELL_GET(cell);
	}

	if (value == nullptr) {
		return nullptr;
	}

	return value;
}



static KafIntT frameLocalsProxy_getKeyIndex(KafFrameObject* frame,
	KafObject* key, bool read) { // 54
	/*
	* Returns -2 (!) if an error occurred; exception will be set.
	* Returns the fast locals index of the key on success:
	*   - if read == true, returns the index if the value is not NULL
	*   - if read == false, returns the index if the value is not hidden
	* Otherwise returns -1.
	*/

	KafCodeObject* co = _kafFrame_getCode(frame->frame);

	// Ensure that the key is hashable.
	KafHashT key_hash = kafObject_hash(key);
	if (key_hash == -1) {
		return -2;
	}
	bool found = false;

	// We do 2 loops here because it's highly possible the key is interned
	// and we can do a pointer comparison.
	for (KafIntT i = 0; i < co->nLocalsPlus; i++) {
		KafObject* name = KAFTUPLE_GET_ITEM(co->localsPlusNames, i);
		if (name == key) {
			if (read) {
				if (frameLocalsProxy_getVal(frame->frame, co, i) != nullptr) {
					return i;
				}
			}
			else {
				if (!(_kafLocals_getKind(co->localsPlusKinds, i) & CO_FAST_HIDDEN)) {
					return i;
				}
			}
			found = true;
		}
	}
	if (found) {
		// This is an attempt to read an unset local variable or
		// write to a variable that is hidden from regular write operations
		return -1;
	}
	// This is unlikely, but we need to make sure. This means the key
	// is not interned.
	for (KafIntT i = 0; i < co->nLocalsPlus; i++) {
		KafObject* name = KAFTUPLE_GET_ITEM(co->localsPlusNames, i);
		KafHashT name_hash = kafObject_hash(name);
		if (name_hash != key_hash) {
			continue;
		}
		KafIntT same = kafObject_richCompareBool(name, key, KAF_EQ);
		if (same < 0) {
			return -2;
		}
		if (same) {
			if (read) {
				if (frameLocalsProxy_getVal(frame->frame, co, i) != nullptr) {
					return i;
				}
			}
			else {
				if (!(_kafLocals_getKind(co->localsPlusKinds, i) & CO_FAST_HIDDEN)) {
					return i;
				}
			}
		}
	}

	return -1;
}



static KafObject* frameLocalsProxy_getItem(KafObject* _self, KafObject* _key) { // 125
	KafFrameObject* frame = ((KafFrameLocalsProxyObject*)_self)->frame;
	KafCodeObject* co = _kafFrame_getCode(frame->frame);

	KafIntT i = frameLocalsProxy_getKeyIndex(frame, _key, true);
	if (i == -2) {
		return nullptr;
	}
	if (i >= 0) {
		KafObject* value = frameLocalsProxy_getVal(frame->frame, co, i);
		return KAF_NEWREF(value);
	}

	// Okay not in the fast locals, try extra locals
	KafObject* extra = frame->extraLocals;
	if (extra != nullptr) {
		KafObject* value = kafDict_getItem(extra, _key);
		if (value != nullptr) {
			return KAF_NEWREF(value);
		}
	}

	kafErr_format(_kafExcKeyError_, "متغير محلي '%R' غير معرف", _key);
	return nullptr;
}




static KafObject* frameLocalsProxy_keys(KafObject* self, void* KAF_UNUSED(ignored)) { // 272
	KafFrameObject* frame = ((KafFrameLocalsProxyObject*)self)->frame;
	KafCodeObject* co = _kafFrame_getCode(frame->frame);
	KafObject* names = kafList_new(0);
	if (names == nullptr) {
		return nullptr;
	}

	for (KafIntT i = 0; i < co->nLocalsPlus; i++) {
		KafObject* val = frameLocalsProxy_getVal(frame->frame, co, i);
		if (val) {
			KafObject* name = KAFTUPLE_GET_ITEM(co->localsPlusNames, i);
			if (kafList_append(names, name) < 0) {
				KAF_DECREF(names);
				return nullptr;
			}
		}
	}

	// Iterate through the extra locals
	if (frame->extraLocals) {
		KafSizeT i = 0;
		KafObject* key = nullptr;
		KafObject* value = nullptr;

		while (kafDict_next(frame->extraLocals, &i, &key, &value)) {
			if (kafList_append(names, key) < 0) {
				KAF_DECREF(names);
				return nullptr;
			}
		}
	}

	return names;
}





static KafObject* frameLocalsProxy_new(KafTypeObject* _type,
	KafObject* _args, KafObject* _kwds) { // 320
	if (KAFTUPLE_GET_SIZE(_args) != 1) {
		kafErr_format(_kafExcTypeError_,
			"وثيقة_إطار_القيم_المحلية تتوقع معامل واحد, ولكن تم تمرير %zd",
			KAFTUPLE_GET_SIZE(_args));
		return nullptr;
	}
	KafObject *item = KAFTUPLE_GET_ITEM(_args, 0);

	if (!KAFFRAME_CHECK(item)) {
		kafErr_format(_kafExcTypeError_, "يتوقع تمرير إطار, وليس %T", item);
		return nullptr;
	}
	KafFrameObject* frame = (KafFrameObject*)item;

	if (_kwds != nullptr and kafDict_size(_kwds) != 0) {
		kafErr_setString(_kafExcTypeError_,
			"وثيقة_إطار_القيم_المحلية لا تأخذ معاملات مفتاحية");
		return 0;
	}

	KafFrameLocalsProxyObject* self = (KafFrameLocalsProxyObject*)_type->alloc(_type, 0);
	if (self == nullptr) {
		return nullptr;
	}

	((KafFrameLocalsProxyObject*)self)->frame = (KafFrameObject*)KAF_NEWREF(frame);

	return (KafObject *)self;
}





static KafMappingMethods _frameLocalsProxyAsMapping_ = { // 784
	nullptr, //frameLocalsProxy_length, // length
	frameLocalsProxy_getItem, // mp_subscript
	nullptr, //frameLocalsProxy_setItem, // assSubScript
};


static KafMethodDef _frameLocalsProxyMethods_[] = { // 790
	{"keys", KAF_CPPFUNCTION_CAST(frameLocalsProxy_keys), METHOD_NOARGS},

	{nullptr,            nullptr}   /* sentinel */
};



KafTypeObject _kafFrameLocalsProxyType_ = { // 816
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "وثيقة_إطار_القيم_المحلية",
	.basicSize = sizeof(KafFrameLocalsProxyObject),
	//.dealloc = (Destructor)framelocalsproxy_dealloc,
	//.repr = &frameLocalsProxy_repr,
	//.asNumber = &_frameLocalsProxyAsNumber_,
	//.asSequence = &_frameLocalsProxyAsSequence_,
	.asMapping = &_frameLocalsProxyAsMapping_,
	.getAttro = kafObject_genericGetAttr,
	.setAttro = kafObject_genericSetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC | KAF_TPFLAGS_MAPPING,
	//.traverse = frameLocalsProxy_visit,
	//.clear = frameLocalsProxy_tpClear,
	//.richCompare = frameLocalsProxy_richCompare,
	//.iter = frameLocalsProxy_iter,
	.methods = _frameLocalsProxyMethods_,
	.alloc = kafType_genericAlloc,
	.new_ = frameLocalsProxy_new,
	.free = kafObject_gcDel,
};

KafObject* _kafFrameLocalsProxy_new(KafFrameObject* _frame) { // 838
	KafObject* args = kafTuple_pack(1, _frame);
	if (args == nullptr) {
		return nullptr;
	}

	KafObject* proxy = (KafObject*)frameLocalsProxy_new(&_kafFrameLocalsProxyType_, args, nullptr);
	KAF_DECREF(args);
	return proxy;
}













KafTypeObject _kafFrameType_ = { // 1758
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "إطار",
	.basicSize = offsetof(KafFrameObject, frameData) +
	offsetof(KafInterpreterFrame, localsPlus),
	.itemSize = sizeof(KafObject*),
	//.dealloc = (Destructor)frame_dealloc,
	//(ReprFunc)frame_repr,
	.getAttro = kafObject_genericGetAttr,
	.setAttro = kafObject_genericSetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//(TraverseProc)frame_traverse,
	//(Inquiry)frame_tpClear,
	//frame_memberList,
	//frame_getSetList,
};





KafFrameObject* _kafFrame_newNoTrack(KafCodeObject* _code) { // 1802
	KafIntT slots = _code->nLocalsPlus + _code->stackSize;
	KafFrameObject* f = KAFOBJECT_GC_NEWVAR(KafFrameObject, &_kafFrameType_, slots);
	if (f == nullptr) {
		return nullptr;
	}
	f->back = nullptr;
	f->trace = nullptr;
	f->traceLines = 1;
	f->traceOpcodes = 0;
	f->lineno = 0;
	f->extraLocals = nullptr;
	f->localsCache = nullptr;
	return f;
}



bool _kafFrame_hasHiddenLocals(KafInterpreterFrame* _frame) { // 2009
	KafCodeObject* co = _kafFrame_getCode(_frame);

	for (KafIntT i = 0; i < co->nLocalsPlus; i++) {
		KafLocalsKind kind = _kafLocals_getKind(co->localsPlusKinds, i);

		if (kind & CO_FAST_HIDDEN) {
			KafObject* value = frameLocalsProxy_getVal(_frame, co, i);

			if (value != nullptr) {
				return true;
			}
		}
	}

	return false;
}

KafObject* _kafFrame_getLocals(KafInterpreterFrame* _frame) { // 2034
	KafCodeObject* co = _kafFrame_getCode(_frame);

	if (!(co->flags & CO_OPTIMIZED) and !_kafFrame_hasHiddenLocals(_frame)) {
		if (_frame->locals == nullptr) {
			_frame->locals = kafDict_new();
			if (_frame->locals == nullptr) {
				return nullptr;
			}
		}
		return KAF_NEWREF(_frame->locals);
	}

	KafFrameObject* f = _kafFrame_getFrameObject(_frame);

	return _kafFrameLocalsProxy_new(f);
}


KafCodeObject* kafFrame_getCode(KafFrameObject* _frame) { // 2074
	KafCodeObject* code = _kafFrame_getCode(_frame->frame);
	return (KafCodeObject*)KAF_NEWREF(code);
}



