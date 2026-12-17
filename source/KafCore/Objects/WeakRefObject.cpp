#include "kaf.h"

#include "KafCore_CriticalSection.h"
#include "KafCore_Lock.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"
#include "KafCore_State.h"
#include "KafCore_WeakRef.h"




 // 37
#define GET_WEAKREFS_LISTPTR(_o) \
        ((KafWeakReference **) _kafObject_getWeakRefsListPtr(_o))




KafSizeT _kafWeakref_getWeakrefCount(KafObject* _obj) { // 41
	if (!_kafType_supportsWeakRefs(KAF_TYPE(_obj))) {
		return 0;
	}

	LOCK_WEAKREFS(_obj);
	KafSizeT count = 0;
	KafWeakReference* head = *GET_WEAKREFS_LISTPTR(_obj);
	while (head != nullptr) {
		++count;
		head = head->next;
	}
	UNLOCK_WEAKREFS(_obj);
	return count;
}

static KafObject* weakRef_vectorCall(KafObject*, KafObject* const*, KafUSizeT, KafObject*); // 59

static void init_weakRef(KafWeakReference* self, KafObject* ob, KafObject* callback) { // 61
	self->hash = -1;
	self->object = ob;
	self->prev = nullptr;
	self->next = nullptr;
	self->callback = KAF_XNEWREF(callback);
	self->vectorCall = weakRef_vectorCall;
	self->weakRefsLock = &WEAKREF_LIST_LOCK(ob);
	_kafObject_setMaybeWeakRef(ob);
	_kafObject_setMaybeWeakRef((KafObject*)self);
}


static void clearWeakRef_lockHeld(KafWeakReference* _self, KafObject** _callback) { // 78
	if (_self->object != KAF_NONE) {
		KafWeakReference** list = GET_WEAKREFS_LISTPTR(_self->object);
		if (*list == _self) {
			kafAtomic_storePtr(&*list, _self->next);
		}
		kafAtomic_storePtr(&_self->object, KAF_NONE);
		if (_self->prev != nullptr) {
			_self->prev->next = _self->next;
		}
		if (_self->next != nullptr) {
			_self->next->prev = _self->prev;
		}
		_self->prev = nullptr;
		_self->next = nullptr;
	}
	if (_callback != nullptr) {
		*_callback = _self->callback;
		_self->callback = nullptr;
	}
}


static KafObject* weakRef_vectorCall(KafObject* self, KafObject* const* args,
	KafUSizeT nargsf, KafObject* kwnames) { // 171
	if (!_KAFARG_NOKWNAMES("weakref", kwnames)) {
		return nullptr;
	}
	KafSizeT nargs = KAFVECTORCALL_NARGS(nargsf);
	if (!_KAFARG_CHECKPOSITIONAL("weakref", nargs, 0, 0)) {
		return nullptr;
	}
	KafObject* obj = _kafWeakRef_getRef(self);
	if (obj == nullptr) {
		return KAF_NONE;
	}
	return obj;
}



static void get_basicRefs(KafWeakReference* head,
	KafWeakReference** refp, KafWeakReference** proxyp) { // 276
	*refp = nullptr;
	*proxyp = nullptr;

	if (head != nullptr and head->callback == nullptr) {
		if (KAFWEAKREF_CHECKREFEXACT(head)) {
			*refp = head;
			head = head->next;
		}
		if (head != nullptr
			and head->callback == nullptr
			and KAFWEAKREF_CHECKPROXY(head)) {
			*proxyp = head;
			/* head = head->wr_next; */
		}
	}
}


static void insert_after(KafWeakReference* newref,
	KafWeakReference* prev) { // 301
	newref->prev = prev;
	newref->next = prev->next;
	if (prev->next != nullptr)
		prev->next->prev = newref;
	prev->next = newref;
}

static void insert_head(KafWeakReference* newref,
	KafWeakReference** list) { // 314
	KafWeakReference* next = *list;

	newref->prev = nullptr;
	newref->next = next;
	if (next != nullptr)
		next->prev = newref;
	*list = newref;
}


static KafWeakReference* tryReuse_basicRef(KafWeakReference* list,
	KafTypeObject* type, KafObject* callback) { // 329
	if (callback != nullptr) {
		return nullptr;
	}

	KafWeakReference* ref{}, * proxy{};
	get_basicRefs(list, &ref, &proxy);

	KafWeakReference* cand = nullptr;
	if (type == &_kafWeakrefRefType_) {
		cand = ref;
	}
	if ((type == &_kafWeakrefProxyType_) or
		(type == &_kafWeakrefCallableProxyType_)) {
		cand = proxy;
	}

	if (cand != nullptr and kaf_tryIncRef((KafObject*)cand)) {
		return cand;
	}
	return nullptr;
}


static KafIntT is_basicRef(KafWeakReference* _ref) { // 350
	return (_ref->callback == nullptr) and KAFWEAKREF_CHECKREFEXACT(_ref);
}

static KafIntT is_basicProxy(KafWeakReference* _proxy) { // 356
	return (_proxy->callback == nullptr) and KAFWEAKREF_CHECKPROXY(_proxy);
}

static KafIntT isBasicRef_orProxy(KafWeakReference* _wr) { // 362
	return is_basicRef(_wr) or is_basicProxy(_wr);
}

static void insert_weakRef(KafWeakReference* newref, KafWeakReference** list) { // 374
	KafWeakReference* ref{}, * proxy{};
	get_basicRefs(*list, &ref, &proxy);

	KafWeakReference* prev{};
	if (is_basicRef(newref)) {
		prev = nullptr;
	}
	else if (is_basicProxy(newref)) {
		prev = ref;
	}
	else {
		prev = (proxy == nullptr) ? ref : proxy;
	}

	if (prev == nullptr) {
		insert_head(newref, list);
	}
	else {
		insert_after(newref, prev);
	}
}

static KafWeakReference* allocate_weakRef(KafTypeObject* type, KafObject* obj, KafObject* callback) { // 399
	KafWeakReference* newref = (KafWeakReference*)type->alloc(type, 0);
	if (newref == nullptr) {
		return nullptr;
	}
	init_weakRef(newref, obj, callback);
	return newref;
}

static KafWeakReference* getOrCreate_weakRef(KafTypeObject* type,
	KafObject* obj, KafObject* callback) { // 410
	if (!_kafType_supportsWeakRefs(KAF_TYPE(obj))) {
		//kafErr_format(_kafExcTypeError_,
		//	"cannot create weak reference to '%s' object",
		//	KAF_TYPE(obj)->name);
		return nullptr;
	}
	if (callback == KAF_NONE)
		callback = nullptr;

	KafWeakReference** list = GET_WEAKREFS_LISTPTR(obj);
	if ((type == &_kafWeakrefRefType_) or
		(type == &_kafWeakrefProxyType_) or
		(type == &_kafWeakrefCallableProxyType_))
	{
		LOCK_WEAKREFS(obj);
		KafWeakReference* basic_ref = tryReuse_basicRef(*list, type, callback);
		if (basic_ref != nullptr) {
			UNLOCK_WEAKREFS(obj);
			return basic_ref;
		}
		KafWeakReference* newref = allocate_weakRef(type, obj, callback);
		if (newref == nullptr) {
			UNLOCK_WEAKREFS(obj);
			return nullptr;
		}
		insert_weakRef(newref, list);
		UNLOCK_WEAKREFS(obj);
		return newref;
	}
	else {
		KafWeakReference* newref = allocate_weakRef(type, obj, callback);
		if (newref == nullptr) {
			return nullptr;
		}
		LOCK_WEAKREFS(obj);
		insert_weakRef(newref, list);
		UNLOCK_WEAKREFS(obj);
		return newref;
	}
}


static KafIntT parseWeakRef_initArgs(const char* funcname,
	KafObject* args, KafObject* kwargs,
	KafObject** obp, KafObject** callbackp) { // 450
	return kafArg_unpackTuple(args, funcname, 1, 2, obp, callbackp);
}



static KafIntT weakref___init__(KafObject* _self,
	KafObject* _args, KafObject* _kwargs) { // 467
	KafObject* tmp{};

	if (!_KAFARG_NOKEYWORDS("ref", _kwargs))
		return -1;

	if (parseWeakRef_initArgs("__init__", _args, _kwargs, &tmp, &tmp))
		return 0;
	else
		return -1;
}

KafTypeObject _kafWeakrefRefType_ = { // 493
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مرجع_ضعيف.نوع_مرجعي",
	.basicSize = sizeof(KafWeakReference),
	//.dealloc = weakref_dealloc,
	.vectorCallOffset = offsetof(KafWeakReference, vectorCall),
	.call = kafVectorCall_call,
	//.repr = weakref_repr,
	//.hash = weakref_hash,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
				KAF_TPFLAGS_HAVE_VECTORCALL | KAF_TPFLAGS_BASETYPE,
	//.traverse = gc_traverse,
	//.clear = gc_clear,
	//.richCompare = weakref_richcompare,
	//.methods = weakref_methods,
	//.members = weakref_members,
	.init = weakref___init__,
	.alloc = kafType_genericAlloc,
	//.new_ = weakref___new__,
	.free = kafObject_gcDel,
};















KafTypeObject _kafWeakrefProxyType_ = { // 846
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مرجع_ضعيف.نوع_وكيل",
	.basicSize = sizeof(KafWeakReference),
	.itemSize = 0,
	/* methods */
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
};


KafTypeObject _kafWeakrefCallableProxyType_ = { // 881
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مرجع_ضعيف.نوع_وكيل_قابل_للاستدعاء",
	.basicSize = sizeof(KafWeakReference),
	.itemSize = 0,
	/* methods */
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
};



KafObject* kafWeakRef_newRef(KafObject* _ob, KafObject* _callback) { // 918
	return (KafObject*)getOrCreate_weakRef(&_kafWeakrefRefType_, _ob,
		_callback);
}



static void handle_callback(KafWeakReference* ref, KafObject* callback) { // 967
	KafObject* cbResult = kafObject_callOneArg(callback, (KafObject*)ref);

	if (cbResult == nullptr) {
		//kafErr_writeUnraisable(callback);
	}
	else KAF_DECREF(cbResult);
}




void kafObject_clearWeakRefs(KafObject* _object) { // 984
	KafWeakReference** list{};

	if (_object == nullptr
		or !_kafType_supportsWeakRefs(KAF_TYPE(_object))
		or KAF_REFCNT(_object) != 0)
	{
		//KAFERR_BADINTERNALCALL();
		return;
	}

	list = GET_WEAKREFS_LISTPTR(_object);
	if (kafAtomic_loadPtr(&*list) == nullptr) {
		return;
	}

	for (int done = 0; !done;) {
		LOCK_WEAKREFS(_object);
		if (*list != nullptr and isBasicRef_orProxy(*list)) {
			KafObject* callback;
			clearWeakRef_lockHeld(*list, &callback);
		}
		done = (*list == nullptr) or !isBasicRef_orProxy(*list);
		UNLOCK_WEAKREFS(_object);
	}

	KafSizeT numWeakrefs = _kafWeakref_getWeakrefCount(_object);
	if (numWeakrefs == 0) {
		return;
	}

	KafObject* exc = kafErr_getRaisedException();
	KafObject* tuple = kafTuple_new(numWeakrefs * 2);
	if (tuple == nullptr) {
		//_kafWeakref_clearWeakRefsNoCallbacks(_object);
		//kafErr_writeUnraisable(nullptr);
		kafErr_setRaisedException(exc);
		return;
	}

	KafSizeT num_items = 0;
	for (KafIntT done = 0; !done;) {
		KafObject* callback = nullptr;
		LOCK_WEAKREFS(_object);
		KafWeakReference* cur = *list;
		if (cur != nullptr) {
			clearWeakRef_lockHeld(cur, &callback);
			if (kaf_tryIncRef((KafObject*)cur)) {
				KAFTUPLE_SET_ITEM(tuple, num_items, (KafObject*)cur);
				KAFTUPLE_SET_ITEM(tuple, num_items + 1, callback);
				num_items += 2;
				callback = nullptr;
			}
		}
		done = (*list == nullptr);
		UNLOCK_WEAKREFS(_object);

		KAF_XDECREF(callback);
	}

	for (KafSizeT i = 0; i < num_items; i += 2) {
		KafObject* callback = KAFTUPLE_GET_ITEM(tuple, i + 1);
		if (callback != nullptr) {
			KafObject* weakref = KAFTUPLE_GET_ITEM(tuple, i);
			handle_callback((KafWeakReference*)weakref, callback);
		}
	}

	KAF_DECREF(tuple);

	kafErr_setRaisedException(exc);
}
