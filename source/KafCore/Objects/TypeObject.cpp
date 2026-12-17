#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Call.h"
#include "KafCore_Dict.h"
#include "KafCore_Lock.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"
#include "KafCore_ObjectAlloc.h"
#include "KafCore_State.h"
#include "KafCore_SymTable.h"
#include "KafCore_TypeObject.h"
#include "KafCore_UStrObject.h"
#include "KafCore_WeakRef.h"
#include "KafCore_CriticalSection.h" // ربما يمكن حذفه بعد الإنتهاء من تطوير اللغة


#include "clinic/TypeObject.cpp.h"


// 40
#define MCACHE_MAX_ATTR_SIZE    100
#define MCACHE_HASH(_version, _nameHash)                                 \
        (((KafUIntT)(_version) ^ (KafUIntT)(_nameHash))          \
         & ((1 << MCACHE_SIZE_EXP) - 1))
#define MCACHE_HASH_METHOD(_type, _name)                                  \
    MCACHE_HASH(kafAtomic_loadUint32Relaxed(&(_type)->versionTag),   \
                ((KafSizeT)(_name)) >> 3)
#define MCACHE_CACHEABLE_NAME(_name)                             \
        KAFUSTR_CHECKEXACT(_name) and                           \
        (KAFUSTR_GET_LENGTH(_name) <= MCACHE_MAX_ATTR_SIZE)

#define NEXT_GLOBAL_VERSION_TAG _kafRuntime_.types.nextVersionTag
#define NEXT_VERSION_TAG(_interp) (_interp)->types.nextVersionTag



// 64
#define TYPE_LOCK &kafInterpreter_get()->types.mutex
#define BEGIN_TYPE_LOCK() KAF_BEGIN_CRITICAL_SECTION_MUT(TYPE_LOCK)
#define END_TYPE_LOCK() KAF_END_CRITICAL_SECTION()

#define BEGIN_TYPE_DICT_LOCK(d) \
    KAF_BEGIN_CRITICAL_SECTION2_MUT(TYPE_LOCK, &KAFOBJECT_CAST(d)->mutex)

#define END_TYPE_DICT_LOCK() KAF_END_CRITICAL_SECTION2()


class KafSlotOffset { // 87
public:
	short subSlotOffset{};
	short slotOffset{};
};


static KafObject* slot_tpNew(KafTypeObject*, KafObject*, KafObject*); // 99


static KafObject* lookup_maybeMethod(KafObject*, KafObject*, KafIntT*); // 102




static inline KafTypeObject* type_fromRef(KafObject* ref) { // 108
	KafObject* obj = _kafWeakRef_getRef(ref);
	if (obj == nullptr) {
		return nullptr;
	}
	return KAFTYPE_CAST(obj);
}



static inline KafUSizeT managedStatic_typeIndexGet(KafTypeObject* _self) { // 130
	return (KafUSizeT)_self->subclasses - 1;
}

static inline void managedStatic_typeIndexSet(KafTypeObject* _self,
	KafUSizeT _index) { // 137
	_self->subclasses = (KafObject*)(_index + 1);
}

static ManagedStaticTypeState* managedStatic_typeStateGet(KafInterpreter* _interp,
	KafTypeObject* _self) { // 176
	KafUSizeT index = managedStatic_typeIndexGet(_self);
	ManagedStaticTypeState* state =
		&(_interp->types.builtins.initialized[index]);
	if (state->type == _self) {
		return state;
	}
	if (index > KAFMAX_MANAGED_STATIC_EXT_TYPES) {
		return state;
	}
	return &(_interp->types.forExtensions.initialized[index]);
}



ManagedStaticTypeState* _kafStaticType_getState(KafInterpreter* _interp,
	KafTypeObject* _self) { // 193
	return managedStatic_typeStateGet(_interp, _self);
}


static void managedStatic_typeStateInit(KafInterpreter* _interp,
	KafTypeObject* _self, KafIntT _isBuiltin, KafIntT _initial) { // 200

	KafUSizeT index{};
	if (_initial) {
		if (_isBuiltin) {
			index = _interp->types.builtins.numInitialized;
		}
		else {
			KAFMUTEX_LOCK(&_interp->types.mutex);
			index = _interp->types.forExtensions.nextIndex;
			_interp->types.forExtensions.nextIndex++;
			KAFMUTEX_UNLOCK(&_interp->types.mutex);
		}
		managedStatic_typeIndexSet(_self, index);
	}
	else {
		index = managedStatic_typeIndexGet(_self);
	}
	KafUSizeT full_index = _isBuiltin
		? index
		: index + KAFMAX_MANAGED_STATIC_BUILTIN_TYPES;

	(void)kafAtomic_addInt64(
		&_kafRuntime_.types.managedStatic.types[full_index].interpCount, 1);

	if (_initial) {
		_kafRuntime_.types.managedStatic.types[full_index].type = _self;
	}

	ManagedStaticTypeState* state = _isBuiltin
		? &(_interp->types.builtins.initialized[index])
		: &(_interp->types.forExtensions.initialized[index]);

	state->type = _self;
	state->isBuiltin = _isBuiltin;

	if (_isBuiltin) {
		_interp->types.builtins.numInitialized++;
	}
	else {
		_interp->types.forExtensions.numInitialized++;
	}
}




static inline void start_readying(KafTypeObject* _type) { // 356
	if (_type->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		KafInterpreter* interp = _kafInterpreter_get();
		ManagedStaticTypeState* state = managedStatic_typeStateGet(interp, _type);
		state->readying = 1;
		return;
	}
	_type->flags |= KAF_TPFLAGS_READYING;
}

static inline void stop_readying(KafTypeObject* _type) { // 371 
	if (_type->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		KafInterpreter* interp = _kafInterpreter_get();
		ManagedStaticTypeState* state = managedStatic_typeStateGet(interp, _type);
		state->readying = 0;
		return;
	}
	_type->flags &= ~KAF_TPFLAGS_READYING;
}

static inline KafIntT is_readying(KafTypeObject* _type) { // 385
	if (_type->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		KafInterpreter* interp = _kafInterpreter_get();
		ManagedStaticTypeState* state = managedStatic_typeStateGet(interp, _type);
		return state->readying;
	}
	return (_type->flags & KAF_TPFLAGS_READYING) != 0;
}

static inline KafObject* lookup_tpDict(KafTypeObject* _self) { // 401
	if (_self->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		KafInterpreter* interp = _kafInterpreter_get();
		ManagedStaticTypeState* state = _kafStaticType_getState(interp, _self);
		return state->dict;
	}
	return _self->dict;
}

KafObject* _kafType_getDict(KafTypeObject* _self) { // 413
	return lookup_tpDict(_self);
}

static inline void set_tpDict(KafTypeObject* _self, KafObject* _dict) { // 427
	if (_self->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		KafInterpreter* interp = _kafInterpreter_get();
		ManagedStaticTypeState* state = _kafStaticType_getState(interp, _self);
		state->dict = _dict;
		return;
	}
	_self->dict = _dict;
}

static inline KafObject* lookup_tpBases(KafTypeObject* _self) { // 454
	return _self->bases;
}

KafObject* kafType_getBases(KafTypeObject* _self) { // 460
	KafObject* res_{};
	BEGIN_TYPE_LOCK();
	res_ = lookup_tpBases(_self);
	KAF_INCREF(res_);
	END_TYPE_LOCK();
	return res_;
}

static inline void set_tpBases(KafTypeObject* _self, KafObject* _bases, KafIntT _initial) { // 473
	if (_self->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		_kaf_setImmortal(_bases);
	}
	_self->bases = _bases;
}

static inline KafObject* lookup_tpMro(KafTypeObject* _self) { // 517 
	return _self->mro;
}


static inline void set_tpMro(KafTypeObject* _self,
	KafObject* _mro, KafIntT _initial) { // 545
	if (_self->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		_kaf_setImmortal(_mro);
	}
	_self->mro = _mro;
}

static KafObject* init_tpSubClasses(KafTypeObject* _self) { // 572
	KafObject* subclasses = kafDict_new();
	if (subclasses == nullptr) {
		return nullptr;
	}
	if (_self->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		KafInterpreter* interp = _kafInterpreter_get();
		ManagedStaticTypeState* state = _kafStaticType_getState(interp, _self);
		state->subclasses = subclasses;
		return subclasses;
	}
	_self->subclasses = (void*)subclasses;
	return subclasses;
}


static inline KafObject* lookup_tpSubClasses(KafTypeObject* self) { // 613
	if (self->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		KafInterpreter* interp = _kafInterpreter_get();
		ManagedStaticTypeState* state = _kafStaticType_getState(interp, self);
		return state->subclasses;
	}
	return (KafObject*)self->subclasses;
}


KafObject* _kafType_getSubClasses(KafTypeObject* self) { // 641
	KafObject* list = kafList_new(0);
	if (list == nullptr) {
		return nullptr;
	}

	KafObject* subclasses = lookup_tpSubClasses(self);  // borrowed ref
	if (subclasses == nullptr) {
		return list;
	}

	KafSizeT i = 0;
	KafObject* ref{};  // borrowed ref
	while (kafDict_next(subclasses, &i, nullptr, &ref)) {
		KafTypeObject* subclass = type_fromRef(ref);
		if (subclass == nullptr) {
			continue;
		}

		if (kafList_append(list, KAFOBJECT_CAST(subclass)) < 0) {
			KAF_DECREF(list);
			KAF_DECREF(subclass);
			return nullptr;
		}
		KAF_DECREF(subclass);
	}
	return list;
}


static TypeCache* get_typeCache(void) { // 838
	KafInterpreter* interp = _kafInterpreter_get();
	return &interp->types.typeCache;
}



static void setVersion_unlocked(KafTypeObject* tp, KafUIntT version) { // 999
	if (version) {
		kafAtomic_addUint16(&tp->versionsUsed, 1);
	}
	kafAtomic_storeUint32Relaxed(&tp->versionTag, version);
}



static void typeModified_unlocked(KafTypeObject* _type) { // 1031
	if (_type->versionTag == 0) {
		return;
	}

	KafObject* subClasses = lookup_tpSubClasses(_type);
	if (subClasses != nullptr) {
		KafSizeT i = 0;
		KafObject* ref{};
		while (kafDict_next(subClasses, &i, nullptr, &ref)) {
			KafTypeObject* subClass = type_fromRef(ref);
			if (subClass == nullptr) {
				continue;
			}
			typeModified_unlocked(subClass);
			KAF_DECREF(subClass);
		}
	}

	//if (_type->watched) {
	//	KafInterpreter* interp = _kafInterpreter_get();
	//	KafIntT bits = _type->watched;
	//	KafIntT i_ = 0;
	//	while (bits) {
	//		if (bits & 1) {
	//			KafTypeWatchCallback cb = interp->typeWatchers[i_];
	//			if (cb and (cb(_type) < 0)) {
	//				//kafErr_formatUnraisable(
	//				//	"Exception ignored in type watcher callback #%d for %R",
	//				//	i_, type);
	//			}
	//		}
	//		i_++;
	//		bits >>= 1;
	//	}
	//}

	//setVersion_unlocked(_type, 0); /* 0 is not a valid version tag */
	//if (kafType_hasFeature(_type, KAF_TPFLAGS_HEAPTYPE)) {
	//	((KafHeapTypeObject*)_type)->specCache.getItem = nullptr;
	//}
}



void kafType_modified(KafTypeObject* _type) { // 1099
	if (_type->versionTag == 0) {
		return;
	}

	BEGIN_TYPE_LOCK();
	typeModified_unlocked(_type);
	END_TYPE_LOCK();
}



static KafIntT isSubType_withMro(KafObject*, KafTypeObject*, KafTypeObject*); // 1112

static void type_mroModified(KafTypeObject* _type, KafObject* _bases) { // 1115
	KafSizeT i_{}, n_{};
	KafIntT custom = !KAF_IS_TYPE(_type, &_kafTypeType_);
	KafIntT unbound{};

	if (custom) {
		KafObject* mroMeth{}, * typeMroMeth{};
		mroMeth = lookup_maybeMethod((KafObject*)_type, &KAF_ID(Mro), &unbound);
		if (mroMeth == nullptr) {
			goto clear;
		}
		typeMroMeth = lookup_maybeMethod(
			(KafObject*)&_kafTypeType_, &KAF_ID(Mro), &unbound);
		if (typeMroMeth == nullptr) {
			KAF_DECREF(mroMeth);
			goto clear;
		}
		KafIntT customMro = (mroMeth != typeMroMeth);
		KAF_DECREF(mroMeth);
		KAF_DECREF(typeMroMeth);
		if (customMro) {
			goto clear;
		}
	}
	n_ = KAFTUPLE_GET_SIZE(_bases);
	for (i_ = 0; i_ < n_; i_++) {
		KafObject* b = KAFTUPLE_GET_ITEM(_bases, i_);
		KafTypeObject* cls = KAFTYPE_CAST(b);

		if (!isSubType_withMro(lookup_tpMro(_type), _type, cls)) {
			goto clear;
		}
	}
	return;

clear:
	setVersion_unlocked(_type, 0); /* 0 is not a valid version tag */
	if (kafType_hasFeature(_type, KAF_TPFLAGS_HEAPTYPE)) {
		((KafHeapTypeObject*)_type)->specCache.getItem = nullptr;
	}
}



void _kafType_setVersion(KafTypeObject* _tp, KafUIntT _version) { // 1184
	BEGIN_TYPE_LOCK();
	setVersion_unlocked(_tp, _version);
	END_TYPE_LOCK();
}




#define MAX_VERSIONS_PER_CLASS 1000 // 1218

static KafIntT assign_versionTag(KafInterpreter* interp,
	KafTypeObject* type) { // 1220
	if (type->versionTag != 0) {
		return 1;
	}
	if (!kafType_hasFeature(type, KAF_TPFLAGS_READY)) {
		return 0;
	}
	if (type->versionsUsed >= MAX_VERSIONS_PER_CLASS) {
		return 0;
	}

	KafObject* bases = lookup_tpBases(type);
	KafSizeT n = KAFTUPLE_GET_SIZE(bases);
	for (KafSizeT i = 0; i < n; i++) {
		KafObject* b = KAFTUPLE_GET_ITEM(bases, i);
		if (!assign_versionTag(interp, KAFTYPE_CAST(b))) {
			return 0;
		}
	}
	if (type->flags & KAF_TPFLAGS_IMMUTABLETYPE) {
		/* static types */
		if (NEXT_GLOBAL_VERSION_TAG > KAF_MAX_GLOBAL_TYPE_VERSION_TAG) {
			/* We have run out of version numbers */
			return 0;
		}
		setVersion_unlocked(type, NEXT_GLOBAL_VERSION_TAG++);
	}
	else {
		/* heap types */
		if (NEXT_VERSION_TAG(interp) == 0) {
			/* We have run out of version numbers */
			return 0;
		}
		setVersion_unlocked(type, NEXT_VERSION_TAG(interp)++);
	}
	return 1;
}


static KafIntT check_setSpecialTypeAttr(KafTypeObject *type,
	KafObject *value, const char *name) { // 1284
	if (_kafType_hasFeature(type, KAF_TPFLAGS_IMMUTABLETYPE)) {
		kafErr_format(_kafExcTypeError_,
			"لا يمكن ضبط '%s' عنصر لنوع غير متغير '%s'",
			name, type->name);
		return 0;
	}
	if (!value) {
		kafErr_format(_kafExcTypeError_,
			"لا يمكن حذف '%s' عنصر لنوع غير متغير '%s'",
			name, type->name);
		return 0;
	}

	//if (kafSys_audit("object.__setattr__", "OsO",
	//	type, name, value) < 0) {
	//	return 0;
	//}

	return 1;
}


const char* _kafType_name(KafTypeObject* _type) { // 1308
	const char* s = strrchr(_type->name, '.');
	if (s == nullptr) {
		s = _type->name;
	}
	else {
		s++;
	}
	return s;
}

static KafObject* type_name(KafTypeObject* type, void* context) { // 1322
	if (type->flags & KAF_TPFLAGS_HEAPTYPE) {
		KafHeapTypeObject* et = (KafHeapTypeObject*)type;

		return KAF_NEWREF(et->name);
	}
	else {
		return kafUStr_fromString(_kafType_name(type));
	}
}

static KafObject* type_qualname(KafTypeObject* type, void* context) { // 1335
	if (type->flags & KAF_TPFLAGS_HEAPTYPE) {
		KafHeapTypeObject* et = (KafHeapTypeObject*)type;
		return KAF_NEWREF(et->qualname);
	}
	else {
		return kafUStr_fromString(_kafType_name(type));
	}
}

static KafIntT type_setName(KafTypeObject* type,
	KafObject* value, void* context) {
	const char* tp_name{};
	KafSizeT name_size{};

	if (!check_setSpecialTypeAttr(type, value, "__اسم__"))
		return -1;
	if (!KAFUSTR_CHECK(value)) {
		kafErr_format(_kafExcTypeError_,
			"يمكن إسناد نص فقط لـ %s.__اسم__, وليس '%s'",
			type->name, KAF_TYPE(value)->name);
		return -1;
	}

	tp_name = kafUStr_asUTF8AndSize(value, &name_size);
	if (tp_name == nullptr)
		return -1;
	if (strlen(tp_name) != (size_t)name_size) {
		kafErr_setString(_kafExcValueError_,
			"الاسم يجب أن لا يحتوي على أحرف فارغة");
		return -1;
	}

	type->name = tp_name;
	KAF_SETREF(((KafHeapTypeObject*)type)->name, KAF_NEWREF(value));

	return 0;
}

static KafIntT type_setQualname(KafTypeObject* type,
	KafObject* value, void* context) {
	KafHeapTypeObject* et;

	if (!check_setSpecialTypeAttr(type, value, "__اسم_مميز__"))
		return -1;
	if (!KAFUSTR_CHECK(value)) {
		kafErr_format(_kafExcTypeError_,
			"يمكن إسناد نص فقط لـ %s.__اسم_مميز__, وليس '%s'",
			type->name, KAF_TYPE(value)->name);
		return -1;
	}

	et = (KafHeapTypeObject*)type;
	KAF_SETREF(et->qualname, KAF_NEWREF(value));
	return 0;
}

static KafObject* type_module(KafTypeObject *_type) { // 1396
	KafObject* mod{};
	if (_type->flags & KAF_TPFLAGS_HEAPTYPE) {
		KafObject *dict = lookup_tpDict(_type);
		if (kafDict_getItemRef(dict, &KAF_STR(__module__), &mod) == 0) {
			kafErr_format(_kafExcAttributeError_, "__وحدة__");
		}
	}
	else {
		const char *s = strrchr(_type->name, '.');
		if (s != nullptr) {
			mod = kafUStr_fromStringAndSize(
				_type->name, (KafSizeT)(s - _type->name));
			if (mod != nullptr) {
				KafInterpreter* interp = _kafInterpreter_get();
				_kafUStr_internMortal(interp, &mod);
			}
		}
		else {
			mod = &KAF_STR(Builtins);
		}
	}
	return mod;
}

static KafObject* type_getModule(KafTypeObject* _type, void* _context) { // 1423
	return type_module(_type);
}

static KafIntT type_setModule(KafTypeObject* type, KafObject* value,
	void* context) { // 1429
	if (!check_setSpecialTypeAttr(type, value, "__وحدة__"))
		return -1;

	kafType_modified(type);

	KafObject *dict = lookup_tpDict(type);
	if (kafDict_pop(dict, &KAF_ID(__firstLineno__), nullptr) < 0) {
		return -1;
	}
	return kafDict_setItem(dict, &KAF_STR(__module__), value);
}

static KafObject* type_abstractMethods(KafTypeObject* type,
	void* context) { // 1491
	KafObject* mod = nullptr;
	if (type == &_kafTypeType_) {
		kafErr_setObject(_kafExcAttributeError_, &KAF_ID(__abstractMethods__));
	}
	else {
		KafObject* dict = lookup_tpDict(type);
		if (kafDict_getItemRef(dict, &KAF_ID(__abstractMethods__), &mod) == 0) {
			kafErr_setObject(_kafExcAttributeError_, &KAF_ID(__abstractMethods__));
		}
	}
	return mod;
}



static KafIntT add_subClass(KafTypeObject*, KafTypeObject*); // 1569



static KafGetSetDef _typeGetSets_[] = { // 2076
	{"__اسم__", (Getter)type_name, (Setter)type_setName, nullptr},
	{"__اسم_مميز__", (Getter)type_qualname, (Setter)type_setQualname, nullptr},
	//{"__bases__", (Getter)type_getBases, (Setter)type_setBases, nullptr},
	//{"__mro__", (Getter)type_getMro, nullptr, nullptr},
	{"__وحدة__", (Getter)type_getModule, (Setter)type_setModule, nullptr},
	//{"__abstractmethods__", (Getter)type_abstractMethods,
	//(Setter)type_setAbstractMethods, nullptr},
	//{"__فهرس__",  (Getter)type_dict,  nullptr, nullptr},
	{0}
};

static KafObject* type_repr(KafObject* _self) { // 2093
	KafTypeObject* type = (KafTypeObject*)_self;
	if (type->name == nullptr) {
		return kafUStr_fromFormat("<صنف في %p>", type);
	}

	KafObject* mod = type_module(type);
	if (mod == nullptr) {
		kafErr_clear();
	}
	else if (!KAFUSTR_CHECK(mod)) {
		KAF_CLEAR(mod);
	}

	KafObject* name = type_qualname(type, nullptr);
	if (name == nullptr) {
		KAF_XDECREF(mod);
		return nullptr;
	}

	KafObject* result{};
	if (mod != nullptr and !_kafUStr_equal(mod, &KAF_STR(Builtins))) {
		result = kafUStr_fromFormat("<صنف '%U.%U'>", mod, name);
	}
	else {
		result = kafUStr_fromFormat("<صنف '%s'>", type->name);
	}
	KAF_XDECREF(mod);
	KAF_DECREF(name);

	return result;
}


static KafObject* type_call(KafObject* _self, KafObject* _args,
	KafObject* _kwds) { // 2136
	KafTypeObject* type = (KafTypeObject*)_self;
	KafObject* obj{};
	KafThread* thread = _kafThread_get();

	if (type == &_kafTypeType_) {
		KafSizeT nargs = KAFTUPLE_GET_SIZE(_args);

		if (nargs == 1 and (_kwds == nullptr or !KAFDICT_GET_SIZE(_kwds))) {
			obj = (KafObject*)KAF_TYPE(KAFTUPLE_GET_ITEM(_args, 0));
			return KAF_NEWREF(obj);
		}
		if (nargs != 3) {
			//kafErr_setString(_kafExcTypeError_,
			//	"type() takes 1 or 3 arguments");
			return nullptr;
		}
	}

	if (type->new_ == nullptr) {
		//_kafErr_format(thread, _kafExcTypeError_,
		//	"cannot create '%s' instances", type->name);
		return nullptr;
	}

	obj = type->new_(type, _args, _kwds);
	obj = _kaf_checkFunctionResult(thread, (KafObject*)type, obj, nullptr);
	if (obj == nullptr)
		return nullptr;

	if (!KAFOBJECT_TYPECHECK(obj, type))
		return obj;

	type = KAF_TYPE(obj);
	if (type->init != nullptr) {
		KafIntT res = type->init(obj, _args, _kwds);
		if (res < 0) {
			KAF_SETREF(obj, nullptr);
		}
		else {
		}
	}
	return obj;
}


KafObject* kafType_allocNoTrack(KafTypeObject* _type, KafSizeT _nitems) { // 2217
	KafObject* obj_{};
	KafUSizeT size = kafObject_varSize(_type, _nitems + 1);

	const KafUSizeT preSize = kafType_preHeaderSize(_type);
	if (_type->flags & KAF_TPFLAGS_INLINE_VALUES) {
		size += kafInline_valuesSize(_type);
	}
	char* alloc = (char*)kafObject_mallocWithType(_type, size + preSize);
	if (alloc == nullptr) {
		//return kafErr_noMemory();
		return nullptr;
	}
	obj_ = (KafObject*)(alloc + preSize);
	if (preSize) {
		((KafObject**)alloc)[0] = nullptr;
		((KafObject**)alloc)[1] = nullptr;
	}
	if (KAFTYPE_IS_GC(_type)) {
		kafObject_gcLink(obj_);
	}
	memset(obj_, '\0', size);

	if (_type->itemSize == 0) {
		kafObject_init(obj_, _type);
	}
	else {
		kafObject_initVar((KafVarObject*)obj_, _type, _nitems);
	}
	if (_type->flags & KAF_TPFLAGS_INLINE_VALUES) {
		kafObject_initInlineValues(obj_, _type);
	}
	return obj_;
}



KafObject* kafType_genericAlloc(KafTypeObject* _type, KafSizeT _nitems) { // 2260
	KafObject* obj = kafType_allocNoTrack(_type, _nitems);
	if (obj == nullptr) {
		return nullptr;
	}

	if (KAFTYPE_IS_GC(_type)) {
		KAFOBJECT_GC_TRACK(obj);
	}
	return obj;
}

KafObject* kafType_genericNew(KafTypeObject* _type,
	KafObject* _args, KafObject* _kwds) { // 2268
	return _type->alloc(_type, 0);
}

static inline KafMemberDef* _kafHeapType_getMembers(KafHeapTypeObject* _type) { // 2282
	return (KafMemberDef*)kafObject_getItemData((KafObject*)_type);
}

static void clear_slots(KafTypeObject* _type, KafObject* _self) { // 2363
	KafSizeT i{}, n{};
	KafMemberDef* mp{};

	n = KAF_SIZE(_type);
	mp = _kafHeapType_getMembers((KafHeapTypeObject*)_type);
	for (i = 0; i < n; i++, mp++) {
		if (mp->type == KAF_T_OBJECT_EX and !(mp->flags & KAF_READONLY)) {
			char* addr = (char*)_self + mp->offset;
			KafObject* obj = *(KafObject**)addr;
			if (obj != nullptr) {
				*(KafObject**)addr = nullptr;
				KAF_DECREF(obj);
			}
		}
	}
}

static void subtype_dealloc(KafObject* self) { // 2442
	KafTypeObject* type{}, * base{};
	Destructor basedealloc{};
	KafIntT has_finalizer{};

	KafIntT typeNeedsDecref{};

	type = KAF_TYPE(self);

	if (!KAFTYPE_IS_GC(type)) {
		if (type->finalize) {
			if (kafObject_callFinalizerFromDealloc(self) < 0)
				return;
		}
		if (type->del) {
			type->del(self);
			if (KAF_REFCNT(self) > 0) {
				return;
			}
		}

		base = type;
		while ((basedealloc = base->dealloc) == subtype_dealloc) {
			base = base->base;
		}

		type = KAF_TYPE(self);

		KafIntT type_needs_decref = (type->flags & KAF_TPFLAGS_HEAPTYPE
			and !(base->flags & KAF_TPFLAGS_HEAPTYPE));


		basedealloc(self);

		if (type_needs_decref) {
			_kaf_decRefType(type);
		}

		/* Done */
		return;
	}

	kafObject_gcUnTrack(self);
	KAF_TRASHCAN_BEGIN(self, subtype_dealloc);

	base = type;
	while ((/*basedealloc =*/ base->dealloc) == subtype_dealloc) {
		base = base->base;
	}

	has_finalizer = type->finalize or type->del;

	if (type->finalize) {
		KAFOBJECT_GC_TRACK(self);
		if (kafObject_callFinalizerFromDealloc(self) < 0) {
			/* Resurrected */
			goto endlabel;
		}
		KAFOBJECT_GC_UNTRACK(self);
	}

	if (type->weakListOffset and !base->weakListOffset) {
		kafObject_clearWeakRefs(self);
	}

	if (type->del) {
		KAFOBJECT_GC_TRACK(self);
		type->del(self);
		if (KAF_REFCNT(self) > 0) {
			/* Resurrected */
			goto endlabel;
		}
		KAFOBJECT_GC_UNTRACK(self);
	}
	if (has_finalizer) {
		if (type->weakListOffset and !base->weakListOffset) {
			//_kafWeakRef_clearWeakRefsNoCallbacks(self);
		}
	}

	base = type;
	while ((basedealloc = base->dealloc) == subtype_dealloc) {
		if (KAF_SIZE(base))
			clear_slots(base, self);
		base = base->base;
	}

	if (type->flags & KAF_TPFLAGS_MANAGED_DICT) {
		//kafObject_clearManagedDict(self);
	}
	else if (type->dictOffset and !base->dictOffset) {
		KafObject** dictptr = _kafObject_computedDictPointer(self);
		if (dictptr != nullptr) {
			KafObject* dict = *dictptr;
			if (dict != nullptr) {
				KAF_DECREF(dict);
				*dictptr = nullptr;
			}
		}
	}

	type = KAF_TYPE(self);

	if (KAFTYPE_IS_GC(base)) {
		KAFOBJECT_GC_TRACK(self);
	}

	typeNeedsDecref = (type->flags & KAF_TPFLAGS_HEAPTYPE
		and !(base->flags & KAF_TPFLAGS_HEAPTYPE));

	basedealloc(self);

	if (typeNeedsDecref) {
		_kaf_decRefType(type);
	}

endlabel:
	KAF_TRASHCAN_END
}

static KafTypeObject* solid_base(KafTypeObject*); // 2632


static KafIntT typeIsSubType_baseChain(KafTypeObject* _a, KafTypeObject* _b) { // 2636
	do {
		if (_a == _b)
			return 1;
		_a = _a->base;
	}
	while (_a != nullptr);

	return (_b == &_kafBaseObjectType_);
}


static KafIntT isSubType_withMro(KafObject* _methResOrder,
	KafTypeObject* _a, KafTypeObject* _b) { // 2648
	KafIntT res{};
	if (_methResOrder != nullptr) {
		KafSizeT i{}, n{};
		n = KAFTUPLE_GET_SIZE(_methResOrder);
		res = 0;
		for (i = 0; i < n; i++) {
			if (KAFTUPLE_GET_ITEM(_methResOrder, i) == (KafObject*)_b) {
				res = 1;
				break;
			}
		}
	}
	else {
		/* a is not completely initialized yet; follow base */
		res = typeIsSubType_baseChain(_a, _b);
	}
	return res;
}

KafIntT kafType_isSubType(KafTypeObject* a, KafTypeObject* b) { // 2673
	return isSubType_withMro(a->mro, a, b);
}


KafObject* _kafObject_lookupSpecial(KafObject* _self, KafObject* _attr) { // 2694
	KafObject* res{};

	res = _kafType_lookupRef(KAF_TYPE(_self), _attr);
	if (res != nullptr) {
		DescrGetFunc f{};
		if ((f = KAF_TYPE(res)->descrGet) != nullptr) {
			KAF_SETREF(res, f(res, _self, (KafObject*)(KAF_TYPE(_self))));
		}
	}
	return res;
}


KafObject* _kafObject_lookupSpecialMethod(KafObject* _self,
	KafObject* _attr, KafObject** _selfOrNull) { // 2704
	KafObject* res{};

	res = _kafType_lookupRef(KAF_TYPE(_self), _attr);
	if (res == nullptr) {
		KAF_DECREF(_self);
		*_selfOrNull = nullptr;
		return nullptr;
	}

	if (_kafType_hasFeature(KAF_TYPE(res), KAF_TPFLAGS_METHOD_DESCRIPTOR)) {
		/* Avoid temporary KafMethodObject */
		*_selfOrNull = _self;
	}
	else {
		DescrGetFunc f = KAF_TYPE(res)->descrGet;
		if (f != nullptr) {
			KAF_SETREF(res, f(res, _self, (KafObject*)(KAF_TYPE(_self))));
		}
		*_selfOrNull = nullptr;
		KAF_DECREF(_self);
	}
	return res;
}


static KafObject* lookup_maybeMethod(KafObject* _self, KafObject* _attr, KafIntT* _unbound) { // 2738
	KafObject* res = _kafType_lookupRef(KAF_TYPE(_self), _attr);
	if (res == nullptr) {
		return nullptr;
	}

	if (kafType_hasFeature(KAF_TYPE(res), KAF_TPFLAGS_METHOD_DESCRIPTOR)) {
		*_unbound = 1;
	}
	else {
		*_unbound = 0;
		DescrGetFunc f_ = KAF_TYPE(res)->descrGet;
		if (f_ != nullptr) {
			KAF_SETREF(res, f_(res, _self, (KafObject*)(KAF_TYPE(_self))));
		}
	}
	return res;
}

static KafObject* lookup_method(KafObject* _self, KafObject* _attr,
	KafIntT* _unbound) { // 2760
	KafObject* res_ = lookup_maybeMethod(_self, _attr, _unbound);
	if (res_ == nullptr
		and !kafErr_occurred()
		) {
		kafErr_setObject(_kafExcAttributeError_, _attr);
	}
	return res_;
}


static inline KafObject* vectorcall_unbound(KafThread* _thread, KafIntT _unbound,
	KafObject* _func, KafObject* const* _args, KafSizeT _nargs) { // 2764
	size_t nargsf = _nargs;
	if (!_unbound) {
		_args++;
		nargsf = nargsf - 1 + KAF_VECTORCALL_ARGUMENTS_OFFSET;
	}
	//EVAL_CALL_STAT_INC_IF_FUNCTION(EVAL_CALL_SLOT, _func);
	return _kafObject_vectorCallThread(_thread, _func, _args, nargsf, nullptr);
}


static KafObject* call_unboundNoArg(KafIntT _unbound,
	KafObject* _func, KafObject* _self) { // 2786
	if (_unbound) {
		return kafObject_callOneArg(_func, _self);
	}
	else {
		return _kafObject_callNoArgs(_func);
	}
}

static KafObject* vectorcall_method(KafObject *_name,
	KafObject *const *_args, KafSizeT _nargs) { // 2795
	KafThread* thread = _kafThread_get();
	KafIntT unbound{};
	KafObject *self = _args[0];
	KafObject *func = lookup_method(self, _name, &unbound);
	if (func == nullptr) {
		return nullptr;
	}
	KafObject *retval = vectorcall_unbound(thread, unbound, func, _args, _nargs);
	KAF_DECREF(func);
	return retval;
}

static KafObject* vectorcall_maybe(KafThread* _thread, KafObject* _name,
	KafObject* const* _args, KafSizeT _nargs) { // 2814
	KafIntT unbound{};
	KafObject* self = _args[0];
	KafObject* func = lookup_maybeMethod(self, _name, &unbound);
	if (func == nullptr) {
		if (!kafErr_occurred())
			return KAF_NOTIMPLEMENTED;
		return nullptr;
	}
	KafObject* retval = vectorcall_unbound(_thread, unbound, func, _args, _nargs);
	KAF_DECREF(func);
	return retval;
}

static KafIntT tail_contains(KafObject* _tuple, KafIntT _whence, KafObject* _o) { // 2867
	KafSizeT j_{}, size{};
	size = KAFTUPLE_GET_SIZE(_tuple);

	for (j_ = _whence + 1; j_ < size; j_++) {
		if (KAFTUPLE_GET_ITEM(_tuple, j_) == _o)
			return 1;
	}
	return 0;
}

static KafObject* class_name(KafObject* _cls) { // 2881
	KafObject* name{};
	if (kafObject_getOptionalAttr(_cls, &KAF_STR(__name__), &name) == 0) {
		name = kafObject_repr(_cls);
	}
	return name;
}

static KafIntT check_duplicates(KafObject* _tuple) { // 2890
	KafSizeT i_{}, j_{}, n_{};
	n_ = KAFTUPLE_GET_SIZE(_tuple);
	for (i_ = 0; i_ < n_; i_++) {
		KafObject* o_ = KAFTUPLE_GET_ITEM(_tuple, i_);
		for (j_ = i_ + 1; j_ < n_; j_++) {
			if (KAFTUPLE_GET_ITEM(_tuple, j_) == o_) {
				o_ = class_name(o_);
				if (o_ != nullptr) {
					if (KAFUSTR_CHECK(o_)) {
						//kafErr_format(_kafExcTypeError_,
							//"duplicate base class %U", o);
					}
					else {
						//kafErr_format(_kafExcTypeError_,
							//"duplicate base class);
					}
					KAF_DECREF(o_);
				}
				return -1;
			}
		}
	}
	return 0;
}



static KafIntT p_merge(KafObject* _acc,
	KafObject** _toMerge, KafSizeT _toMergeSize) { // 2981
	KafIntT res = 0;
	KafSizeT i_{}, j_{}, emptyCnt{};
	KafIntT* remain{};

	remain = (KafIntT*)kafMem_dataAlloc(_toMergeSize * sizeof(KafIntT)); // KAFMEM_NEW(int, _toMergeSize)
	if (remain == nullptr) {
		//kafErr_noMemory();
		return -1;
	}
	for (i_ = 0; i_ < _toMergeSize; i_++)
		remain[i_] = 0;

again:
	emptyCnt = 0;
	for (i_ = 0; i_ < _toMergeSize; i_++) {
		KafObject* candidate{};

		KafObject* cur_tuple = _toMerge[i_];

		if (remain[i_] >= KAFTUPLE_GET_SIZE(cur_tuple)) {
			emptyCnt++;
			continue;
		}

		candidate = KAFTUPLE_GET_ITEM(cur_tuple, remain[i_]);
		for (j_ = 0; j_ < _toMergeSize; j_++) {
			KafObject* j_lst = _toMerge[j_];
			if (tail_contains(j_lst, remain[j_], candidate))
				goto skip; /* continue outer loop */
		}
		res = kafList_append(_acc, candidate);
		if (res < 0)
			goto out;

		for (j_ = 0; j_ < _toMergeSize; j_++) {
			KafObject* j_lst = _toMerge[j_];
			if (remain[j_] < KAFTUPLE_GET_SIZE(j_lst) and
				KAFTUPLE_GET_ITEM(j_lst, remain[j_]) == candidate) {
				remain[j_]++;
			}
		}
		goto again;
skip:;
	}

	if (emptyCnt != _toMergeSize) {
		//setMro_error(_toMerge, _toMergeSize, remain);
		res = -1;
	}

out:
	kafMem_dataFree(remain);

	return res;
}



static KafObject* mro_implementationUnlocked(KafTypeObject* _type) { // 3052 
	if (!kafType_isReady(_type)) {
		if (kafType_ready(_type) < 0)
			return nullptr;
	}

	KafObject* bases = lookup_tpBases(_type);
	KafSizeT n = KAFTUPLE_GET_SIZE(bases);
	for (KafSizeT i = 0; i < n; i++) {
		KafTypeObject* base = KAFTYPE_CAST(KAFTUPLE_GET_ITEM(bases, i));
		if (lookup_tpMro(base) == nullptr) {
			//kafErr_format(_kafExcTypeError_,
				//"Cannot extend an incomplete type '%.100s'",
				//base->name);
			return nullptr;
		}
	}

	if (n == 1) {
		KafTypeObject* base = KAFTYPE_CAST(KAFTUPLE_GET_ITEM(bases, 0));
		KafObject* baseMro = lookup_tpMro(base);
		KafSizeT k = KAFTUPLE_GET_SIZE(baseMro);
		KafObject* result = kafTuple_new(k + 1);
		if (result == nullptr) {
			return nullptr;
		}

		KAFTUPLE_SET_ITEM(result, 0, KAF_NEWREF(_type));
		for (KafSizeT i = 0; i < k; i++) {
			KafObject* cls = KAFTUPLE_GET_ITEM(baseMro, i);
			KAFTUPLE_SET_ITEM(result, i + 1, KAF_NEWREF(cls));
		}
		return result;
	}

	if (check_duplicates(bases) < 0) {
		return nullptr;
	}

	KafObject** toMerge = (KafUSizeT)(n + 1) > KAF_SIZET_MAX / sizeof(KafObject*) ? nullptr : \
		(KafObject**)kafMem_dataAlloc((n + 1) * sizeof(KafObject*));
	if (toMerge == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}

	for (KafSizeT i = 0; i < n; i++) {
		KafTypeObject* base = KAFTYPE_CAST(KAFTUPLE_GET_ITEM(bases, i));
		toMerge[i] = lookup_tpMro(base);
	}
	toMerge[n] = bases;

	KafObject* result = kafList_new(1);
	if (result == nullptr) {
		kafMem_dataFree(toMerge);
		return nullptr;
	}

	KAFLIST_SET_ITEM(result, 0, KAF_NEWREF(_type));
	if (p_merge(result, toMerge, n + 1) < 0) {
		KAF_CLEAR(result);
	}
	kafMem_dataFree(toMerge);

	return result;
}


static KafIntT mro_check(KafTypeObject* _type, KafObject* _mro) { // 3163
	KafTypeObject* solid{};
	KafSizeT i_{}, n_{};

	solid = solid_base(_type);

	n_ = KAFTUPLE_GET_SIZE(_mro);
	for (i_ = 0; i_ < n_; i_++) {
		KafObject* obj = KAFTUPLE_GET_ITEM(_mro, i_);
		if (!KAFTYPE_CHECK(obj)) {
			//kafErr_format(
			//	_kafExcTypeError_,
			//	"mro() returned a non-class ('%.500s')",
			//	KAF_TYPE(obj)->name);
			return -1;
		}
		KafTypeObject* base = (KafTypeObject*)obj;

		if (!isSubType_withMro(lookup_tpMro(solid), solid, solid_base(base))) {
			//kafErr_format(
			//	_kafExcTypeError_,
			//	"mro() returned base with unsuitable layout ('%.500s')",
			//	base->name);
			return -1;
		}
	}

	return 0;
}


static KafObject* mro_invoke(KafTypeObject* _type) { // 3210
	KafObject* mroResult{};
	KafObject* newMro{};

	const KafIntT custom = !KAF_IS_TYPE(_type, &_kafTypeType_);

	if (custom) {
		KafIntT unbound{};
		KafObject* mroMeth = lookup_method(
			(KafObject*)_type, &KAF_ID(Mro), &unbound);
		if (mroMeth == nullptr)
			return nullptr;
		mroResult = call_unboundNoArg(unbound, mroMeth, (KafObject*)_type);
		KAF_DECREF(mroMeth);
	}
	else {
		mroResult = mro_implementationUnlocked(_type);
	}
	if (mroResult == nullptr)
		return nullptr;

	newMro = kafSequence_tuple(mroResult);
	KAF_DECREF(mroResult);
	if (newMro == nullptr) {
		return nullptr;
	}

	if (KAFTUPLE_GET_SIZE(newMro) == 0) {
		KAF_DECREF(newMro);
		//kafErr_format(_kafExcTypeError_, "type MRO must not be empty");
		return nullptr;
	}

	if (custom and mro_check(_type, newMro) < 0) {
		KAF_DECREF(newMro);
		return nullptr;
	}
	return newMro;
}


static KafIntT mro_internalUnlocked(KafTypeObject* _type,
	KafIntT _initial, KafObject** _pOldMro) { // 3276

	KafObject* newMro{}, * oldMro{};
	KafIntT reent{};

	oldMro = KAF_XNEWREF(lookup_tpMro(_type));
	newMro = mro_invoke(_type);
	reent = (lookup_tpMro(_type) != oldMro);
	KAF_XDECREF(oldMro);
	if (newMro == nullptr) {
		return -1;
	}

	if (reent) {
		KAF_DECREF(newMro);
		return 0;
	}

	set_tpMro(_type, newMro, _initial);

	type_mroModified(_type, newMro);
	type_mroModified(_type, lookup_tpBases(_type));

	if (!(_type->flags & KAF_TPFLAGS_STATIC_BUILTIN)) {
		kafType_modified(_type);
	}
	else {
	}

	if (_pOldMro != nullptr)
		*_pOldMro = oldMro;
	else
		KAF_XDECREF(oldMro);

	return 1;
}



static KafTypeObject* best_base(KafObject* bases) { // 3337
	KafSizeT i{}, n{};
	KafTypeObject* base{}, * winner{}, * candidate{};

	n = KAFTUPLE_GET_SIZE(bases);
	base = nullptr;
	winner = nullptr;
	for (i = 0; i < n; i++) {
		KafObject* base_proto = KAFTUPLE_GET_ITEM(bases, i);
		if (!KAFTYPE_CHECK(base_proto)) {
			//kafErr_setString(
			//	_kafExcTypeError_,
			//	"bases must be types");
			return nullptr;
		}
		KafTypeObject* base_i = (KafTypeObject*)base_proto;

		if (!kafType_isReady(base_i)) {
			if (kafType_ready(base_i) < 0)
				return nullptr;
		}
		if (!_kafType_hasFeature(base_i, KAF_TPFLAGS_BASETYPE)) {
			//kafErr_format(_kafExcTypeError_,
			//	"type '%.100s' is not an acceptable base type",
			//	base_i->name);
			return nullptr;
		}
		candidate = solid_base(base_i);
		if (winner == nullptr) {
			winner = candidate;
			base = base_i;
		}
		else if (kafType_isSubType(winner, candidate))
			;
		else if (kafType_isSubType(candidate, winner)) {
			winner = candidate;
			base = base_i;
		}
		else {
			//kafErr_setString(
			//	_kafExcTypeError_,
			//	"multiple bases have "
			//	"instance lay-out conflict");
			return nullptr;
		}
	}

	return base;
}



static KafIntT shape_differs(KafTypeObject* _t1, KafTypeObject* _t2) { // 3392
	return (_t1->basicSize != _t2->basicSize
		or _t1->itemSize != _t2->itemSize);
}

static KafTypeObject* solid_base(KafTypeObject* _type) { // 3401
	KafTypeObject* base{};

	if (_type->base) {
		base = solid_base(_type->base);
	}
	else {
		base = &_kafBaseObjectType_;
	}
	if (shape_differs(_type, base)) {
		return _type;
	}
	else {
		return base;
	}
}



static void fixup_slotDispatchers(KafTypeObject*); // 3424
static KafIntT typeNew_setNames(KafTypeObject*); // 3425
static KafIntT typeNew_initSubclass(KafTypeObject*, KafObject*); // 3426



static KafGetSetDef _subtypeGetSetsFull_[] = { // 3561
	{"__فهرس__", nullptr/*subtype_dict*/, nullptr/*subtype_setDict*/,
	 nullptr},
	{"__weakRef__", nullptr/*subtype_getWeakRef*/, nullptr,
	 nullptr},
	{0}
};

static KafGetSetDef _subtypeGetSetsDictOnly_[] = { // 3569
	{"__فهرس__", nullptr/*subtype_dict*/, nullptr/*subtype_setDict*/,
	 nullptr},
	{0}
};

static KafGetSetDef _subtypeGetSetsWeakRefOnly_[] = { // 3575
	{"__weakRef__", nullptr/*subtype_getWeakRef*/, nullptr,
	 nullptr},
	{0}
};


static KafIntT valid_identifier(KafObject* s) { // 3581
	if (!KAFUSTR_CHECK(s)) {
		//kafErr_format(_kafExcTypeError_,
		//	"__slots__ items must be strings, not '%.200s'",
		//	KAF_TYPE(s)->name);
		return 0;
	}
	if (!kafUStr_isIdentifier(s)) {
		//kafErr_setString(_kafExcTypeError_,
		//	"__slots__ must be identifiers");
		return 0;
	}
	return 1;
}


static KafIntT type_init(KafObject* _cls, KafObject* _args, KafObject* _kwds) { // 3598
	if (_kwds != nullptr and KAFTUPLE_GET_SIZE(_args) == 1 and
		KAFDICT_GET_SIZE(_kwds) != 0) {
		//kafErr_setString(_kafExcTypeError_,
		//	"type.__init__() takes no keyword arguments");
		return -1;
	}

	if ((KAFTUPLE_GET_SIZE(_args) != 1 and KAFTUPLE_GET_SIZE(_args) != 3)) {
		//kafErr_setString(_kafExcTypeError_,
		//	"type.__init__() takes 1 or 3 arguments");
		return -1;
	}

	return 0;
}


/* Determine the most derived metatype. */
KafTypeObject* _kafType_calculateMetaclass(KafTypeObject* _metatype,
	KafObject* _bases) { // 3635
	KafSizeT i{}, nbases{};
	KafTypeObject* winner{};
	KafObject* tmp{};
	KafTypeObject* tmptype{};

	nbases = KAFTUPLE_GET_SIZE(_bases);
	winner = _metatype;
	for (i = 0; i < nbases; i++) {
		tmp = KAFTUPLE_GET_ITEM(_bases, i);
		tmptype = KAF_TYPE(tmp);
		if (kafType_isSubType(winner, tmptype))
			continue;
		if (kafType_isSubType(tmptype, winner)) {
			winner = tmptype;
			continue;
		}
		/* else: */
		//kafErr_setString(_kafExcTypeError_,
		//	"metaclass conflict: "
		//	"the metaclass of a derived class "
		//	"must be a (non-strict) subclass "
		//	"of the metaclasses of all its bases");
		return nullptr;
	}
	return winner;
}



// Forward declaration
static KafObject* type_new(KafTypeObject*, KafObject*, KafObject*); // 3673

class TypeNewCtx { // 3676
public:
	KafTypeObject* metatype{};
	KafObject* args{};
	KafObject* kwds{};
	KafObject* origDict{};
	KafObject* name{};
	KafObject* bases{};
	KafTypeObject* base{};
	KafObject* slots{};
	KafSizeT nslot{};
	KafIntT addDict{};
	KafIntT addWeak{};
	KafIntT mayAddDict{};
	KafIntT mayAddWeak{};
};


static KafIntT typeNew_visitSlots(TypeNewCtx* _ctx) { // 3694
	KafObject* slots = _ctx->slots;
	KafSizeT nslot = _ctx->nslot;
	for (KafSizeT i = 0; i < nslot; i++) {
		KafObject* name = KAFTUPLE_GET_ITEM(slots, i);
		if (!valid_identifier(name)) {
			return -1;
		}
		if (_kafUStr_equal(name, &KAF_STR(__dict__))) {
			if (!_ctx->mayAddDict or _ctx->addDict != 0) {
				//kafErr_setString(_kafExcTypeError_,
				//	"__فهرس__ slot disallowed: "
				//	"we already got one");
				return -1;
			}
			_ctx->addDict++;
		}
		if (_kafUStr_equal(name, &KAF_ID(__weakRef__))) {
			if (!_ctx->mayAddWeak or _ctx->addWeak != 0) {
				//kafErr_setString(_alfiExcTypeError_,
				//	"__weakref__ slot disallowed: "
				//	"we already got one");
				return -1;
			}
			_ctx->addWeak++;
		}
	}
	return 0;
}

static KafObject* typeNew_copySlots(TypeNewCtx* ctx, KafObject* dict) { // 3732
	KafObject* slots = ctx->slots;
	KafSizeT nslot = ctx->nslot;

	KafObject* tuple{}; //* kaf

	KafSizeT new_nslot = nslot - ctx->addDict - ctx->addWeak;
	KafObject* new_slots = kafList_new(new_nslot);
	if (new_slots == nullptr) {
		return nullptr;
	}

	KafSizeT j = 0;
	for (KafSizeT i = 0; i < nslot; i++) {
		KafObject* slot = KAFTUPLE_GET_ITEM(slots, i);
		if ((ctx->addDict and _kafUStr_equal(slot, &KAF_STR(__dict__))) ||
			(ctx->addWeak and _kafUStr_equal(slot, &KAF_ID(__weakRef__)))) {
			continue;
		}

		slot = kaf_mangle(ctx->name, slot);
		if (!slot) {
			goto error;
		}
		KAFLIST_SET_ITEM(new_slots, j, slot);

		KafIntT r = kafDict_contains(dict, slot);
		if (r < 0) {
			goto error;
		}
		if (r > 0) {
			if (!_kafUStr_equal(slot, &KAF_STR(__qualname__)) and
				!_kafUStr_equal(slot, &KAF_ID(__classCell__)) and
				!_kafUStr_equal(slot, &KAF_ID(__classDictCell__))) {
				//kafErr_format(_kafExcValueError_,
				//	"%R in __slots__ conflicts with class variable",
				//	slot);
				goto error;
			}
		}

		j++;
	}

	if (kafList_sort(new_slots) == -1) {
		goto error;
	}

	tuple = kafList_asTuple(new_slots);
	KAF_DECREF(new_slots);
	if (tuple == nullptr) {
		return nullptr;
	}

	return tuple;

error:
	KAF_DECREF(new_slots);
	return nullptr;
}


static void typeNew_slotsBases(TypeNewCtx* _ctx) { // 3801
	KafSizeT nbases = KAFTUPLE_GET_SIZE(_ctx->bases);
	if (nbases > 1 and
		((_ctx->mayAddDict and _ctx->addDict == 0) or
			(_ctx->mayAddWeak and _ctx->addWeak == 0))) {
		for (KafSizeT i = 0; i < nbases; i++) {
			KafObject* obj = KAFTUPLE_GET_ITEM(_ctx->bases, i);
			if (obj == (KafObject*)_ctx->base) {
				/* Skip primary base */
				continue;
			}
			KafTypeObject* base = KAFTYPE_CAST(obj);

			if (_ctx->mayAddDict and _ctx->addDict == 0 and
				base->dictOffset != 0) {
				_ctx->addDict++;
			}
			if (_ctx->mayAddWeak and _ctx->addWeak == 0 and
				base->weakListOffset != 0) {
				_ctx->addWeak++;
			}
			if (_ctx->mayAddDict and _ctx->addDict == 0) {
				continue;
			}
			if (_ctx->mayAddWeak and _ctx->addWeak == 0) {
				continue;
			}
			/* Nothing more to check */
			break;
		}
	}
}


static KafIntT typeNew_slotsImpl(TypeNewCtx* _ctx, KafObject* _dict) { // 3840
	/* Are slots allowed? */
	if (_ctx->nslot > 0 and _ctx->base->itemSize != 0) {
		//kafErr_format(_kafExcTypeError_,
		//	"nonempty __slots__ not supported for subtype of '%s'",
		//	_ctx->base->name);
		return -1;
	}

	if (typeNew_visitSlots(_ctx) < 0) {
		return -1;
	}

	KafObject* new_slots = typeNew_copySlots(_ctx, _dict);
	if (new_slots == nullptr) {
		return -1;
	}

	KAF_XSETREF(_ctx->slots, new_slots);
	_ctx->nslot = KAFTUPLE_GET_SIZE(new_slots);

	/* Secondary bases may provide weakrefs or dict */
	typeNew_slotsBases(_ctx);
	return 0;
}

static KafSizeT typeNew_slots(TypeNewCtx* _ctx, KafObject* _dict) { // 3870
	_ctx->addDict = 0;
	_ctx->addWeak = 0;
	_ctx->mayAddDict = (_ctx->base->dictOffset == 0);
	_ctx->mayAddWeak = (_ctx->base->weakListOffset == 0
		&& _ctx->base->itemSize == 0);

	if (_ctx->slots == nullptr) {
		if (_ctx->mayAddDict) {
			_ctx->addDict++;
		}
		if (_ctx->mayAddWeak) {
			_ctx->addWeak++;
		}
	}
	else {
		/* Have slots */
		if (typeNew_slotsImpl(_ctx, _dict) < 0) {
			return -1;
		}
	}
	return 0;
}



static KafTypeObject* typeNew_alloc(TypeNewCtx* _ctx) { // 3898
	KafTypeObject* metatype = _ctx->metatype;
	KafTypeObject* type{};

	// Allocate the type object
	type = (KafTypeObject*)metatype->alloc(metatype, _ctx->nslot);
	if (type == nullptr) {
		return nullptr;
	}
	KafHeapTypeObject* et = (KafHeapTypeObject*)type;


	type->flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HEAPTYPE |
		KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC);

	// Initialize essential fields
	//type->asAsync = &et->async;
	type->asNumber = &et->number;
	type->asSequence = &et->sequence;
	type->asMapping = &et->mapping;
	type->asBuffer = &et->buffer;

	set_tpBases(type, KAF_NEWREF(_ctx->bases), 1);
	type->base = (KafTypeObject*)KAF_NEWREF(_ctx->base);

	type->dealloc = subtype_dealloc;
	/* Always override allocation strategy to use regular heap */
	type->alloc = kafType_genericAlloc;
	type->free = kafObject_gcDel;

	//type->traverse = subtype_traverse;
	//type->clear = subtype_clear;

	et->name = KAF_NEWREF(_ctx->name);
	et->module_ = nullptr;
	//et->tpName = nullptr;

	et->uniqueID = _kafObject_assignUniqueId((KafObject*)et);

	return type;
}


static KafIntT typeNew_setName(const TypeNewCtx* ctx, KafTypeObject* type) { // 3947
	KafSizeT nameSize{};
	type->name = kafUStr_asUTF8AndSize(ctx->name, &nameSize);
	if (!type->name) {
		return -1;
	}
	if (strlen(type->name) != (KafUSizeT)nameSize) {
		//kafErr_setString(_kafExcValueError_,
		//	"type name must not contain null characters");
		return -1;
	}
	return 0;
}


static KafIntT typeNew_setModule(KafTypeObject* _type) { // 3965
	KafObject* dict = lookup_tpDict(_type);
	KafIntT r = kafDict_contains(dict, &KAF_STR(__module__));
	if (r < 0) {
		return -1;
	}
	if (r > 0) {
		return 0;
	}

	KafObject* globals = kafEval_getGlobals();
	if (globals == nullptr) {
		return 0;
	}

	KafObject* module{};
	r = kafDict_getItemRef(globals, &KAF_STR(__name__), &module);
	if (module) {
		r = kafDict_setItem(dict, &KAF_STR(__module__), module);
		KAF_DECREF(module);
	}
	return r;
}


static KafIntT typeNew_setHtName(KafTypeObject* _type) { // 3994
	KafHeapTypeObject* et = (KafHeapTypeObject*)_type;
	KafObject* dict = lookup_tpDict(_type);
	KafObject* qualname;
	if (kafDict_getItemRef(dict, &KAF_STR(__qualname__), &qualname) < 0) {
		return -1;
	}
	if (qualname != nullptr) {
		if (!KAFUSTR_CHECK(qualname)) {
			kafErr_format(_kafExcTypeError_,
				"النوع __اسم_مميز__ يجب أن يكون نص, وليس %s",
				KAF_TYPE(qualname)->name);
			KAF_DECREF(qualname);
			return -1;
		}
		et->qualname = qualname;
		if (kafDict_delItem(dict, &KAF_STR(__qualname__)) < 0) {
			return -1;
		}
	}
	else {
		et->qualname = KAF_NEWREF(et->name);
	}
	return 0;
}




static KafIntT typeNew_staticMethod(KafTypeObject* _type, KafObject* _attr) { // 4062
	KafObject* dict = lookup_tpDict(_type);
	KafObject* func = kafDict_getItemWithError(dict, _attr);
	if (func == nullptr) {
		if (kafErr_occurred()) {
			return -1;
		}
		return 0;
	}
	if (!KAFFUNCTION_CHECK(func)) {
		return 0;
	}

	KafObject* staticFunc = kafStaticMethod_new(func);
	if (staticFunc == nullptr) {
		return -1;
	}
	if (kafDict_setItem(dict, _attr, staticFunc) < 0) {
		KAF_DECREF(staticFunc);
		return -1;
	}
	KAF_DECREF(staticFunc);
	return 0;
}


static KafIntT typeNew_classMethod(KafTypeObject* _type, KafObject* _attr) { // 4090
	KafObject* dict = lookup_tpDict(_type);
	KafObject* func = kafDict_getItemWithError(dict, _attr);
	if (func == nullptr) {
		if (kafErr_occurred()) {
			return -1;
		}
		return 0;
	}
	if (!KAFFUNCTION_CHECK(func)) {
		return 0;
	}

	KafObject* method = kafClassMethod_new(func);
	if (method == nullptr) {
		return -1;
	}

	if (kafDict_setItem(dict, _attr, method) < 0) {
		KAF_DECREF(method);
		return -1;
	}
	KAF_DECREF(method);
	return 0;
}



static KafIntT typeNew_descriptors(const TypeNewCtx* _ctx, KafTypeObject* _type) { // 4120
	KafHeapTypeObject* et = (KafHeapTypeObject*)_type;
	KafSizeT slotoffset = _ctx->base->basicSize;
	if (et->slots != nullptr) {
		KafMemberDef* mp = _kafHeapType_getMembers(et);
		KafSizeT nslot = KAFTUPLE_GET_SIZE(et->slots);
		for (KafSizeT i = 0; i < nslot; i++, mp++) {
			mp->name = kafUStr_asUTF8(
				KAFTUPLE_GET_ITEM(et->slots, i));
			if (mp->name == nullptr) {
				return -1;
			}
			mp->type = KAF_T_OBJECT_EX;
			mp->offset = slotoffset;

			slotoffset += sizeof(KafObject*);
		}
	}

	if (_ctx->addWeak) {
		_type->flags |= KAF_TPFLAGS_MANAGED_WEAKREF;
		_type->weakListOffset = MANAGED_WEAKREF_OFFSET;
	}
	if (_ctx->addDict) {
		_type->flags |= KAF_TPFLAGS_MANAGED_DICT;
		_type->dictOffset = -1;
	}

	_type->basicSize = slotoffset;
	_type->itemSize = _ctx->base->itemSize;
	_type->members = _kafHeapType_getMembers(et);
	return 0;
}



static void typeNew_setSlots(const TypeNewCtx* ctx, KafTypeObject* type) { // 4163
	if (type->weakListOffset and type->dictOffset) {
		type->getSet = _subtypeGetSetsFull_;
	}
	else if (type->weakListOffset and !type->dictOffset) {
		type->getSet = _subtypeGetSetsWeakRefOnly_;
	}
	else if (!type->weakListOffset and type->dictOffset) {
		type->getSet = _subtypeGetSetsDictOnly_;
	}
	else {
		type->getSet = nullptr;
	}

	/* Special case some slots */
	if (type->dictOffset != 0 or ctx->nslot > 0) {
		KafTypeObject* base = ctx->base;
		if (base->getAttr == nullptr and base->getAttro == nullptr) {
			type->getAttro = kafObject_genericGetAttr;
		}
		if (base->setAttr == nullptr and base->setAttro == nullptr) {
			type->setAttro = kafObject_genericSetAttr;
		}
	}
}


static KafIntT typeNew_setClassCell(KafTypeObject* _type) { // 4193
	KafObject* dict = lookup_tpDict(_type);
	KafObject* cell = kafDict_getItemWithError(dict, &KAF_ID(__classCell__));
	if (cell == nullptr) {
		if (kafErr_occurred()) {
			return -1;
		}
		return 0;
	}

	/* At least one method requires a reference to its defining class */
	if (!KAFCELL_CHECK(cell)) {
		//kafErr_format(_kafExcTypeError_,
		//	"__classCell__ must be a nonlocal cell, not %.200R",
		//	KAF_TYPE(cell));
		return -1;
	}

	(void)kafCell_set(cell, (KafObject*)_type);
	if (kafDict_delItem(dict, &KAF_ID(__classCell__)) < 0) {
		return -1;
	}
	return 0;
}


static KafIntT typeNew_setClassDictCell(KafTypeObject* _type) { // 4220
	KafObject* dict = lookup_tpDict(_type);
	KafObject* cell = kafDict_getItemWithError(dict, &KAF_ID(__classDictCell__));
	if (cell == nullptr) {
		if (kafErr_occurred()) {
			return -1;
		}
		return 0;
	}

	/* At least one method requires a reference to the dict of its defining class */
	if (!KAFCELL_CHECK(cell)) {
		kafErr_format(_kafExcTypeError_,
			"__خلية_فهرس_صنف__ يجب أن تكون خلية نطاق, وليس %.200R",
			KAF_TYPE(cell));
		return -1;
	}

	(void)kafCell_set(cell, (KafObject*)dict);
	if (kafDict_delItem(dict, &KAF_ID(__classDictCell__)) < 0) {
		return -1;
	}
	return 0;
}


static KafIntT typeNew_setAttrs(const TypeNewCtx* _ctx, KafTypeObject* _type) { // 4247
	if (typeNew_setName(_ctx, _type) < 0) {
		return -1;
	}

	if (typeNew_setModule(_type) < 0) {
		return -1;
	}

	if (typeNew_setHtName(_type) < 0) {
		return -1;
	}

	//if (typeNew_setDoc(_type) < 0) {
	//	return -1;
	//}

	/* Special-case __new__: if it's a plain function,
	   make it a static function */
	if (typeNew_staticMethod(_type, &KAF_STR(__new__)) < 0) {
		return -1;
	}

	/* Special-case __init_subclass__ and __class_getitem__:
	   if they are plain functions, make them classmethods */
	if (typeNew_classMethod(_type, &KAF_ID(__initSubclass__)) < 0) {
		return -1;
	}
	if (typeNew_classMethod(_type, &KAF_ID(__classGetItem__)) < 0) {
		return -1;
	}

	if (typeNew_descriptors(_ctx, _type) < 0) {
		return -1;
	}

	typeNew_setSlots(_ctx, _type);

	if (typeNew_setClassCell(_type) < 0) {
		return -1;
	}
	if (typeNew_setClassDictCell(_type) < 0) {
		return -1;
	}
	return 0;
}


static KafIntT typeNew_getSlots(TypeNewCtx* _ctx, KafObject* _dict) { // 4297
	KafObject* slots = kafDict_getItemWithError(_dict, &KAF_ID(__slots__));
	if (slots == nullptr) {
		if (kafErr_occurred()) {
			return -1;
		}
		_ctx->slots = nullptr;
		_ctx->nslot = 0;
		return 0;
	}

	// Make it into a tuple
	KafObject* new_slots{};
	if (KAFUSTR_CHECK(slots)) {
		new_slots = kafTuple_pack(1, slots);
	}
	else {
		new_slots = kafSequence_tuple(slots);
	}
	if (new_slots == nullptr) {
		return -1;
	}
	_ctx->slots = new_slots;
	_ctx->nslot = KAFTUPLE_GET_SIZE(new_slots);
	return 0;
}


static KafTypeObject* typeNew_init(TypeNewCtx* _ctx) { // 4328

	KafTypeObject* type{};
	KafHeapTypeObject* et{};

	KafObject* dict = kafDict_copy(_ctx->origDict);
	if (dict == nullptr) {
		goto error;
	}

	if (typeNew_getSlots(_ctx, dict) < 0) {
		goto error;
	}

	if (typeNew_slots(_ctx, dict) < 0) {
		goto error;
	}

	type = typeNew_alloc(_ctx);
	if (type == nullptr) {
		goto error;
	}

	set_tpDict(type, dict);

	et = (KafHeapTypeObject*)type;
	et->slots = _ctx->slots;
	_ctx->slots = nullptr;

	return type;

error:
	KAF_CLEAR(_ctx->slots);
	KAF_XDECREF(dict);
	return nullptr;
}


static KafObject* type_newImpl(TypeNewCtx* _ctx) { // 4365
	KafTypeObject* type = typeNew_init(_ctx);
	if (type == nullptr) {
		return nullptr;
	}

	if (typeNew_setAttrs(_ctx, type) < 0) {
		goto error;
	}

	/* Initialize the rest */
	if (kafType_ready(type) < 0) {
		goto error;
	}

	// Put the proper slots in place
	fixup_slotDispatchers(type);

	if (!_kafDict_hasOnlyStringKeys(type->dict)) {
		//if (kafErr_WarnFormat(
		//	_kafExcRuntimeWarning_,
		//	1,
		//	"non-string key in the __فهرس__ of class %.200s",
		//	type->name) == -1)
		//{
		//	goto error;
		//}
	}

	if (typeNew_setNames(type) < 0) {
		goto error;
	}

	if (typeNew_initSubclass(type, _ctx->kwds) < 0) {
		goto error;
	}


	return (KafObject*)type;

error:
	KAF_DECREF(type);
	return nullptr;
}


static KafIntT typeNew_getBases(TypeNewCtx* _ctx, KafObject** _type) { // 4414
	KafSizeT nbases = KAFTUPLE_GET_SIZE(_ctx->bases);
	if (nbases == 0) {
		// Adjust for empty tuple bases
		_ctx->base = &_kafBaseObjectType_;
		KafObject* new_bases = kafTuple_pack(1, _ctx->base);
		if (new_bases == nullptr) {
			return -1;
		}
		_ctx->bases = new_bases;
		return 0;
	}

	for (KafSizeT i = 0; i < nbases; i++) {
		KafObject* base = KAFTUPLE_GET_ITEM(_ctx->bases, i);
		if (KAFTYPE_CHECK(base)) {
			continue;
		}
		KafIntT rc = kafObject_hasAttrWithError(base, &KAF_ID(__mroEntries__));
		if (rc < 0) {
			return -1;
		}
		if (rc) {
			//kafErr_setString(_kafExcTypeError_,
			//	"type() doesn't support MRO entry resolution; "
			//	"use types.new_class()");
			return -1;
		}
	}

	// Search the bases for the proper metatype to deal with this
	KafTypeObject* winner{};
	winner = _kafType_calculateMetaclass(_ctx->metatype, _ctx->bases);
	if (winner == nullptr) {
		return -1;
	}

	if (winner != _ctx->metatype) {
		if (winner->new_ != type_new) {
			/* Pass it to the winner */
			*_type = winner->new_(winner, _ctx->args, _ctx->kwds);
			if (*_type == nullptr) {
				return -1;
			}
			return 1;
		}

		_ctx->metatype = winner;
	}

	/* Calculate best base, and check that all bases are type objects */
	KafTypeObject* base = best_base(_ctx->bases);
	if (base == nullptr) {
		return -1;
	}

	_ctx->base = base;
	_ctx->bases = KAF_NEWREF(_ctx->bases);
	return 0;
}


static KafObject* type_new(KafTypeObject* _metatype,
	KafObject* _args, KafObject* _kwds) { // 4478
	KafObject* name{}, * bases{}, * orig_dict{};
	if (!kafArg_parseTuple(_args, "UO!O!:نوع.__جديد__",
		&name,
		&_kafTupleType_, &bases,
		&_kafDictType_, &orig_dict)) {
		return nullptr;
	}

	TypeNewCtx ctx = {
		.metatype = _metatype,
		.args = _args,
		.kwds = _kwds,
		.origDict = orig_dict,
		.name = name,
		.bases = bases,
		.base = nullptr,
		.slots = nullptr,
		.nslot = 0,
		.addDict = 0,
		.addWeak = 0,
		.mayAddDict = 0,
		.mayAddWeak = 0 };
	KafObject* type = nullptr;
	KafIntT res = typeNew_getBases(&ctx, &type);
	if (res < 0) {
		return nullptr;
	}
	if (res == 1) {
		return type;
	}

	type = type_newImpl(&ctx);
	KAF_DECREF(ctx.bases);
	return type;
}


static KafObject* type_vectorCall(KafObject* metatype, KafObject* const* args,
	KafUSizeT nargsf, KafObject* kwnames) { // 4527
	KafSizeT nargs = KAFVECTORCALL_NARGS(nargsf);
	if (nargs == 1 and metatype == (KafObject*)&_kafTypeType_) {
		if (!_KAFARG_NOKWNAMES("نوع", kwnames)) {
			return nullptr;
		}
		return KAF_NEWREF(KAF_TYPE(args[0]));
	}
	KafThread* tstate = _kafThread_get();
	return kafObject_makeTpCall(tstate, metatype, args, nargs, kwnames);
}


static const KafSlotOffset _kafSlotOffsets_[] = { // 4549
	{0, 0},
	//#include "typeslots.inc" //* kaf //* review
		{offsetof(KafBufferProcs, getBuffer), offsetof(KafTypeObject, asBuffer)},
		{offsetof(KafBufferProcs, releaseBuffer), offsetof(KafTypeObject, asBuffer)},
		{offsetof(KafMappingMethods, assSubscript), offsetof(KafTypeObject, asMapping)},
		{offsetof(KafMappingMethods, length), offsetof(KafTypeObject, asMapping)},
		{offsetof(KafMappingMethods, subscript), offsetof(KafTypeObject, asMapping)},
		{offsetof(KafNumberMethods, absolute), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, add_), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, and_), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, bool_), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, divmod), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, float_), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, floorDivide), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, index), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplaceAdd), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplaceAnd), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplaceFloorDivide), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplaceLshift), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplaceMultiply), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplaceOr), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplacePower), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplaceRemainder), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplaceRshift), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplaceSubtract), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplaceTrueDivide), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, inplaceXor), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, int_), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, invert), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, lshift), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, multiply), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, negative), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, or_), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, positive), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, power), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, remainder), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, rshift), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, subtract), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, trueDivide), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafNumberMethods, xor_), offsetof(KafTypeObject, asNumber)},
		{offsetof(KafSequenceMethods, assItem), offsetof(KafTypeObject, asSequence)},
		{offsetof(KafSequenceMethods, concat), offsetof(KafTypeObject, asSequence)},
		{offsetof(KafSequenceMethods, contains), offsetof(KafTypeObject, asSequence)},
		{offsetof(KafSequenceMethods, inplaceConcat), offsetof(KafTypeObject, asSequence)},
		{offsetof(KafSequenceMethods, inplaceRepeat), offsetof(KafTypeObject, asSequence)},
		{offsetof(KafSequenceMethods, item), offsetof(KafTypeObject, asSequence)},
		{offsetof(KafSequenceMethods, length), offsetof(KafTypeObject, asSequence)},
		{offsetof(KafSequenceMethods, repeat), offsetof(KafTypeObject, asSequence)},
		{-1, offsetof(KafTypeObject, alloc)},
		{-1, offsetof(KafTypeObject, base)},
		{-1, offsetof(KafTypeObject, bases)},
		{-1, offsetof(KafTypeObject, call)},
		{-1, offsetof(KafTypeObject, clear)},
		{-1, offsetof(KafTypeObject, dealloc)},
		{-1, offsetof(KafTypeObject, del)},
		{-1, offsetof(KafTypeObject, descrGet)},
		{-1, offsetof(KafTypeObject, descrSet)},
		{-1, offsetof(KafTypeObject, doc)},
		{-1, offsetof(KafTypeObject, getAttr)},
		{-1, offsetof(KafTypeObject, getAttro)},
		{-1, offsetof(KafTypeObject, hash)},
		{-1, offsetof(KafTypeObject, init)},
		{-1, offsetof(KafTypeObject, isGC)},
		{-1, offsetof(KafTypeObject, iter)},
		{-1, offsetof(KafTypeObject, iterNext)},
		{-1, offsetof(KafTypeObject, methods)},
		{-1, offsetof(KafTypeObject, new_)},
		{-1, offsetof(KafTypeObject, repr)},
		{-1, offsetof(KafTypeObject, richCompare)},
		{-1, offsetof(KafTypeObject, setAttr)},
		{-1, offsetof(KafTypeObject, setAttro)},
		{-1, offsetof(KafTypeObject, str)},
		{-1, offsetof(KafTypeObject, traverse)},
		{-1, offsetof(KafTypeObject, members)},
		{-1, offsetof(KafTypeObject, getSet)},
		{-1, offsetof(KafTypeObject, free)},
};

static KafSizeT _align_up(KafSizeT size) { // 4557
	return (size + ALIGNOF_MAX_ALIGN_T - 1) & ~(ALIGNOF_MAX_ALIGN_T - 1);
}


inline static KafObject* get_basesTuple(KafObject* bases_in, KafTypeSpec* spec) { // 4566
	if (!bases_in) {
		KafTypeObject* base = &_kafBaseObjectType_;  // borrowed ref
		KafObject* bases = nullptr;  // borrowed ref
		const KafTypeSlot* slot{};
		for (slot = spec->slots; slot->slot; slot++) {
			switch (slot->slot) {
			case KAF_TP_BASE:
				base = (KafTypeObject*)slot->pfunc;
				break;
			case KAF_TP_BASES:
				bases = (KafObject*)slot->pfunc;
				break;
			}
		}
		if (!bases) {
			return kafTuple_pack(1, base);
		}
		if (KAFTUPLE_CHECK(bases)) {
			return KAF_NEWREF(bases);
		}
		kafErr_setString(_kafExcSystemError_, "KAF_TP_BASES ليس مترابطة");
		return nullptr;
	}
	if (KAFTUPLE_CHECK(bases_in)) {
		return KAF_NEWREF(bases_in);
	}
	return kafTuple_pack(1, bases_in);
}


static KafIntT check_immutableBases(const char* _typeName,
	KafObject* _bases, KafIntT _skipFirst) { // 4640
	KafSizeT i = 0;
	if (_skipFirst) {
		// When testing the MRO, skip the type itself
		i = 1;
	}
	for (; i < KAFTUPLE_GET_SIZE(_bases); i++) {
		KafTypeObject* b = (KafTypeObject*)KAFTUPLE_GET_ITEM(_bases, i);
		if (!b) {
			return -1;
		}
		if (!_kafType_hasFeature(b, KAF_TPFLAGS_IMMUTABLETYPE)) {
			kafErr_format(
				_kafExcTypeError_,
				"إنشاء نوع ثابت %s من أصل غير ثابت %N",
				_typeName, b
			);
			return -1;
		}
	}
	return 0;
}

static inline KafIntT specialOffset_fromMember(
	const KafMemberDef* _memb /* may be nullptr */,
	KafSizeT _typeDataOffset,
	KafSizeT* _dest /* not nullptr */) { // 4643
	if (_memb == nullptr) {
		*_dest = 0;
		return 0;
	}
	if (_memb->type != KAF_T_KAFSIZET) {
		kafErr_format(
			_kafExcSystemError_,
			"نوع %s يجب أ نيكون KAF_T_KAFSIZET",
			_memb->name);
		return -1;
	}
	if (_memb->flags == KAF_READONLY) {
		*_dest = _memb->offset;
		return 0;
	}
	else if (_memb->flags == (KAF_READONLY | KAF_RELATIVE_OFFSET)) {
		*_dest = _memb->offset + _typeDataOffset;
		return 0;
	}
	kafErr_format(
		_kafExcSystemError_,
		"أعلام %s يجب أن تكون KAF_READONLY او (KAF_READONLY | KAF_RELATIVE_OFFSET)",
		_memb->name);
	return -1;
}


KafObject* kafType_fromMetaclass(KafTypeObject* metaclass, KafObject* module,
	KafTypeSpec* spec, KafObject* bases_in) { // 4675
	KafHeapTypeObject* res = nullptr;
	KafTypeObject* type{};
	KafObject* bases = nullptr;
	char* tp_doc = nullptr;
	KafObject* ht_name = nullptr;
	char* _ht_tpname = nullptr;

	KafIntT r{};

	const KafTypeSlot* slot{};
	KafSizeT nmembers = 0;
	const KafMemberDef* weaklistoffset_member = nullptr;
	const KafMemberDef* dictoffset_member = nullptr;
	const KafMemberDef* vectorcalloffset_member = nullptr;
	char* res_start{};

	for (slot = spec->slots; slot->slot; slot++) {
		if (slot->slot < 0
			or (KafUSizeT)slot->slot >= KAF_ARRAY_LENGTH(_kafSlotOffsets_)) {
			kafErr_setString(_kafExcRuntimeError_, "إزاحة الخانة غير صالحة");
			goto finally;
		}
		switch (slot->slot) {
		case KAF_TP_MEMBERS:
			if (nmembers != 0) {
				kafErr_setString(
					_kafExcSystemError_,
					"خانات KAF_TP_MEMBERS غير مدعومة.");
				goto finally;
			}
			for (const KafMemberDef* memb = (KafMemberDef*)slot->pfunc; memb->name != nullptr; memb++) {
				nmembers++;
				if (memb->flags & KAF_RELATIVE_OFFSET) {
					if (spec->basicsize > 0) {
						kafErr_setString(
							_kafExcSystemError_,
							"مع KAF_RELATIVE_OFFSET, basicsize يجب أن يكون قيمة سالبة.");
						goto finally;
					}
					if (memb->offset < 0 or memb->offset >= -spec->basicsize) {
						kafErr_setString(
							_kafExcSystemError_,
							"العضو offset خارج النطاق (0..-basicsize)");
						goto finally;
					}
				}
				if (strcmp(memb->name, "__weakListOffset__") == 0) {
					weaklistoffset_member = memb;
				}
				else if(strcmp(memb->name, "__dictOffset__") == 0) {
					dictoffset_member = memb;
				}
				else if (strcmp(memb->name, "__vectorCallOffset__") == 0) {
					vectorcalloffset_member = memb;
				}
			}
			break;
		case KAF_TP_DOC:
			if (tp_doc != nullptr) {
				kafErr_setString(
					_kafExcSystemError_,
					"خانات KAF_TP_DOC غير مدعومة.");
				goto finally;
			}
			if (slot->pfunc == nullptr) {
				kafMem_dataFree(tp_doc);
				tp_doc = nullptr;
			}
			else {
				KafUSizeT len = strlen((const char*)slot->pfunc) + 1;
				tp_doc = (char*)kafMem_dataAlloc(len);
				if (tp_doc == nullptr) {
					//kafErr_noMemory();
					goto finally;
				}
				memcpy(tp_doc, slot->pfunc, len);
			}
			break;
		}
	}

	/* Prepare the type name and qualname */

	if (spec->name == nullptr) {
		kafErr_setString(_kafExcSystemError_,
			"نوع spec لا يُعرِف مجال الاسم.");
		goto finally;
	}

	const char* s;
	s = strrchr(spec->name, '.');
	if (s == nullptr) {
		s = spec->name;
	}
	else {
		s++;
	}

	ht_name = kafUStr_fromString(s);
	if (!ht_name) {
		goto finally;
	}

	KafSizeT name_buf_len;
	name_buf_len = strlen(spec->name) + 1;
	_ht_tpname = (char*)kafMem_dataAlloc(name_buf_len);
	if (_ht_tpname == nullptr) {
		goto finally;
	}
	memcpy(_ht_tpname, spec->name, name_buf_len);

	bases = get_basesTuple(bases_in, spec);
	if (!bases) {
		goto finally;
	}

	if (spec->flags & KAF_TPFLAGS_IMMUTABLETYPE) {
		if (check_immutableBases(spec->name, bases, 0) < 0) {
			goto finally;
		}
	}

	/* Calculate the metaclass */

	if (!metaclass) {
		metaclass = &_kafTypeType_;
	}
	metaclass = _kafType_calculateMetaclass(metaclass, bases);
	if (metaclass == nullptr) {
		goto finally;
	}
	if (!KAFTYPE_CHECK(metaclass)) {
		//kafErr_format(_kafExcTypeError_,
		//	"Metaclass '%R' is not a subclass of 'type'.",
		//	metaclass);
		goto finally;
	}
	if (metaclass->new_ and metaclass->new_ != _kafTypeType_.new_) {
		//kafErr_setString(
		//	_kafExcTypeError_,
		//	"Metaclasses with custom new_ are not supported.");
		goto finally;
	}

	KafTypeObject* base;
	base = best_base(bases);  // borrowed ref
	if (base == nullptr) {
		goto finally;
	}

	KafSizeT basicsize;
	basicsize = spec->basicsize;
	KafSizeT type_data_offset;
	type_data_offset = spec->basicsize;
	if (basicsize == 0) {
		/* Inherit */
		basicsize = base->basicSize;
	}
	else if (basicsize < 0) {
		/* Extend */
		type_data_offset = _align_up(base->basicSize);
		basicsize = type_data_offset + _align_up(-spec->basicsize);

		/* Inheriting variable-sized types is limited */
		if (base->itemSize
			and !((base->flags | spec->flags) & KAF_TPFLAGS_ITEMS_AT_END)) {
			kafErr_setString(
				_kafExcSystemError_,
				"لا يمكن زيادة حجم متغير الصنف بدون KAF_TPFLAGS_ITEMS_AT_END.");
			goto finally;
		}
	}

	KafSizeT itemsize;
	itemsize = spec->itemsize;

	KafSizeT weaklistoffset;
	weaklistoffset = 0;
	if (specialOffset_fromMember(weaklistoffset_member, type_data_offset,
		&weaklistoffset) < 0) {
		goto finally;
	}
	KafSizeT dictoffset;
	dictoffset = 0;
	if (specialOffset_fromMember(dictoffset_member, type_data_offset,
		&dictoffset) < 0) {
		goto finally;
	}
	KafSizeT vectorcalloffset;
	vectorcalloffset = 0;
	if (specialOffset_fromMember(vectorcalloffset_member, type_data_offset,
		&vectorcalloffset) < 0) {
		goto finally;
	}

	res = (KafHeapTypeObject*)metaclass->alloc(metaclass, nmembers);
	if (res == nullptr) {
		goto finally;
	}
	res_start = (char*)res;

	type = &res->type;
	type->flags = spec->flags | KAF_TPFLAGS_HEAPTYPE;

	res->module_ = KAF_XNEWREF(module);

	//type->asAsync = &res->async;
	type->asNumber = &res->number;
	type->asSequence = &res->sequence;
	type->asMapping = &res->mapping;
	type->asBuffer = &res->buffer;

	type->base = (KafTypeObject*)KAF_NEWREF(base);
	set_tpBases(type, bases, 1);
	bases = nullptr;  // We give our reference to bases to the type

	//type->doc = tp_doc;
	//tp_doc = nullptr;  // Give ownership of the allocated memory to the type

	res->qualname = KAF_NEWREF(ht_name);
	res->name = ht_name;
	ht_name = nullptr;  // Give our reference to the type

	type->name = _ht_tpname;
	res->tpName_ = _ht_tpname;
	_ht_tpname = nullptr;  // Give ownership to the type

	/* Copy the sizes */

	type->basicSize = basicsize;
	type->itemSize = itemsize;

	for (slot = spec->slots; slot->slot; slot++) {
		switch (slot->slot) {
		case KAF_TP_BASE:
		case KAF_TP_BASES:
		case KAF_TP_DOC:
			/* Processed above */
			break;
		case KAF_TP_MEMBERS:
		{
			/* Move the slots to the heap type itself */
			KafUSizeT len = KAF_TYPE(type)->itemSize * nmembers;
			memcpy(_kafHeapType_getMembers(res), slot->pfunc, len);
			type->members = _kafHeapType_getMembers(res);
			KafMemberDef* memb{};
			KafSizeT i{};
			for (memb = _kafHeapType_getMembers(res), i = nmembers;
				i > 0; ++memb, --i) {
				if (memb->flags & KAF_RELATIVE_OFFSET) {
					memb->flags &= ~KAF_RELATIVE_OFFSET;
					memb->offset += type_data_offset;
				}
			}
		}
		break;
		//case KAF_TP_TOKEN:
		//{
		//	res->token = slot->pfunc == KAF_TP_USE_SPEC ? spec : slot->pfunc;
		//}
		//break;
		default:
		{
			KafSlotOffset slotoffsets = _kafSlotOffsets_[slot->slot];
			short slot_offset = slotoffsets.slotOffset;
			if (slotoffsets.subSlotOffset == -1) {
				*(void**)((char*)res_start + slot_offset) = slot->pfunc;
			}
			else {
				void* procs = *(void**)((char*)res_start + slot_offset);
				short subslot_offset = slotoffsets.subSlotOffset;
				*(void**)((char*)procs + subslot_offset) = slot->pfunc;
			}
		}
		break;
		}
	}
	if (type->dealloc == nullptr) {
		type->dealloc = subtype_dealloc;
	}

	/* Set up offsets */

	type->vectorCallOffset = vectorcalloffset;
	type->weakListOffset = weaklistoffset;
	type->dictOffset = dictoffset;

	res->uniqueID = _kafObject_assignUniqueId((KafObject*)res);

	if (kafType_ready(type) < 0) {
		goto finally;
	}

	//if (!checkBasicSize_includesSizeAndOffsets(type)) {
	//	goto finally;
	//}

	KafObject* dict;
	dict = lookup_tpDict(type); //* kaf
	//if (type->doc) {
	//	KafObject* __doc__ = kafUStr_fromString(_kafType_docWithoutSignature(type->name, type->doc));
	//	if (!__doc__) {
	//		goto finally;
	//	}
	//	r = kafDict_setItem(dict, &KAF_ID(__doc__), __doc__);
	//	KAF_DECREF(__doc__);
	//	if (r < 0) {
	//		goto finally;
	//	}
	//}

	if (weaklistoffset) {
		if (kafDict_delItem(dict, &KAF_ID(__weakListOffset__)) < 0) {
			goto finally;
		}
	}
	if (dictoffset) {
		if (kafDict_delItem(dict, &KAF_ID(__dictOffset__)) < 0) {
			goto finally;
		}
	}

	/* Set type.__وحدة__ */
	r = kafDict_contains(dict, &KAF_STR(__module__));
	if (r < 0) {
		goto finally;
	}
	if (r == 0) {
		s = strrchr(spec->name, '.');
		if (s != nullptr) {
			KafObject* modname = kafUStr_fromStringAndSize(
				spec->name, (KafSizeT)(s - spec->name));
			if (modname == nullptr) {
				goto finally;
			}
			r = kafDict_setItem(dict, &KAF_STR(__module__), modname);
			KAF_DECREF(modname);
			if (r != 0) {
				goto finally;
			}
		}
		else {
			//if (kafErr_warnFormat(_kafExcDeprecationWarning_, 1,
			//	"builtin type %.200s has no __وحدة__ attribute",
			//	spec->name))
			goto finally;
		}
	}

	finally:
	if (kafErr_occurred()) {
		KAF_CLEAR(res);
	}
	KAF_XDECREF(bases);
	kafMem_dataFree(tp_doc);
	KAF_XDECREF(ht_name);
	kafMem_dataFree(_ht_tpname);
	return (KafObject*)res;
}

KafObject* kafType_fromModuleAndSpec(KafObject* _module,
	KafTypeSpec* _spec, KafObject* _bases) { // 5110
	return kafType_fromMetaclass(nullptr, _module, _spec, _bases);
}

KafObject* kafType_fromSpecWithBases(KafTypeSpec* _spec, KafObject* _bases) { // 5116
	return kafType_fromMetaclass(nullptr, nullptr, _spec, _bases);
}

KafObject* kafType_fromSpec(KafTypeSpec* _spec) { // 5122
	return kafType_fromMetaclass(nullptr, nullptr, _spec, nullptr);
}

KafObject* kafType_getQualName(KafTypeObject* type) { // 5134
	return type_qualname(type, nullptr);
}



KafObject* kafType_getModuleByDef(KafTypeObject* type, KafModuleDef* def) { // 5213
	if (!_kafType_hasFeature(type, KAF_TPFLAGS_HEAPTYPE)) {
		return nullptr;
	}
	else {
		KafHeapTypeObject* ht = (KafHeapTypeObject*)type;
		KafObject* module = ht->module_;
		if (module and _kafModule_getDef(module) == def) {
			return module;
		}
	}

	KafObject* res = nullptr;
	BEGIN_TYPE_LOCK();

	KafObject* mro = lookup_tpMro(type);

	KafSizeT n = KAFTUPLE_GET_SIZE(mro);
	for (KafSizeT i = 1; i < n; i++) {
		KafObject* super = KAFTUPLE_GET_ITEM(mro, i);
		if (!_kafType_hasFeature((KafTypeObject*)super, KAF_TPFLAGS_HEAPTYPE)) {
			// Static types in the MRO need to be skipped
			continue;
		}

		KafHeapTypeObject* ht = (KafHeapTypeObject*)super;
		KafObject* module = ht->module_;
		if (module and _kafModule_getDef(module) == def) {
			res = module;
			break;
		}
	}
	END_TYPE_LOCK();

	if (res == nullptr) {
		kafErr_format(
			_kafExcTypeError_,
			"kafType_getModuleByDef: No superclass of '%s' has the given module",
			type->name);
	}
	return res;
}



void* kafObject_getItemData(KafObject* _obj) { // 5276
	if (!kafType_hasFeature(KAF_TYPE(_obj), KAF_TPFLAGS_ITEMS_AT_END)) {
		//kafErr_format(_kafExcTypeError_,
		//	"type '%s' does not have KAF_TPFLAGS_ITEMS_AT_END",
		//	KAF_TYPE(obj)->name);
		return nullptr;
	}
	return (char*)_obj + KAF_TYPE(_obj)->basicSize;
}


static KafObject* findName_inMro(KafTypeObject* _type,
	KafObject* _name, KafIntT* _error) { //  5291
	KafHashT hash = kafObject_hashFast(_name);
	if (hash == -1) {
		*_error = -1;
		return nullptr;
	}

	KafObject* mro = lookup_tpMro(_type);
	if (mro == nullptr) {
		if (!is_readying(_type)) {
			if (kafType_ready(_type) < 0) {
				*_error = -1;
				return nullptr;
			}
			mro = lookup_tpMro(_type);
		}
		if (mro == nullptr) {
			*_error = 1;
			return nullptr;
		}
	}

	KafObject* res = nullptr;
	KAF_INCREF(mro);
	KafSizeT n = KAFTUPLE_GET_SIZE(mro);
	for (KafSizeT i = 0; i < n; i++) {
		KafObject* base = KAFTUPLE_GET_ITEM(mro, i);
		KafObject* dict = lookup_tpDict(KAFTYPE_CAST(base));
		if (kafDict_getItemRefKnownHash((KafDictObject*)dict, _name, hash, &res) < 0) {
			*_error = -1;
			goto done;
		}
		if (res != nullptr) {
			break;
		}
	}
	*_error = 0;
done:
	KAF_DECREF(mro);
	return res;
}





static void updateCache_gilDisabled(TypeCacheEntry* _entry, KafObject* _name,
	KafUIntT _versionTag, KafObject* _value) { // 5375
	//kafSeqLock_lockWrite(&_entry->sequence);

	//if (_entry->name == _name and
	//	_entry->value == _value and
	//	_entry->version == _versionTag) {
	//	kafSeqLock_abandonWrite(&_entry->sequence);
	//	return;
	//}

	//KafObject* oldValue = update_cache(_entry, _name, _versionTag, _value);

	//kafSeqLock_unlockWrite(&_entry->sequence);

	//KAF_DECREF(oldValue);
}


KafObject* _kafType_lookupRef(KafTypeObject* _type, KafObject* _name) { // 5420
	KafObject* res{};
	KafIntT error{};
	KafInterpreter* interp = _kafInterpreter_get();

	KafUIntT h_ = MCACHE_HASH_METHOD(_type, _name);
	TypeCache* cache = get_typeCache();
	TypeCacheEntry* entry = &cache->hashTable[h_];
	while (1) {
		uint32_t sequence = _kafSeqLock_beginRead(&entry->sequence);
		uint32_t entryVersion = kafAtomic_loadUint32Relaxed(&entry->version);
		uint32_t typeVersion = kafAtomic_loadUint32Acquire(&_type->versionTag);
		if (entryVersion == typeVersion and
			kafAtomic_loadPtrRelaxed(&entry->name) == _name) {
			KafObject* value = (KafObject*)kafAtomic_loadPtrRelaxed(&entry->value);
			if (value == nullptr or kaf_tryIncRef(value)) {
				if (_kafSeqLock_endRead(&entry->sequence, sequence)) {
					return value;
				}
				KAF_XDECREF(value);
			}
			else {
				break;
			}
		}
		else {
			break;
		}
	}

	KafIntT hasVersion = 0;
	KafIntT version = 0;
	BEGIN_TYPE_LOCK();
	res = findName_inMro(_type, _name, &error);
	if (MCACHE_CACHEABLE_NAME(_name)) {
		hasVersion = assign_versionTag(interp, _type);
		version = _type->versionTag;
	}
	END_TYPE_LOCK();

	if (error) {

		if (error == -1) {
			kafErr_clear();
		}
		return nullptr;
	}

	if (hasVersion) {
		updateCache_gilDisabled(entry, _name, version, res);
	}
	return res;
}

KafObject* _kafType_getAttroImpl(KafTypeObject* _type,
	KafObject* _name, KafIntT* _suppressMissingAttribute) { // 5580
	KafTypeObject* metatype = KAF_TYPE(_type);
	KafObject* metaAttribute{}, * attribute{};
	DescrGetFunc metaGet{};
	KafObject* res{};

	if (!KAFUSTR_CHECK(_name)) {
		kafErr_format(_kafExcTypeError_,
			"اسم الصفة يجب أن يكون نص, وليس '%.200s'",
			KAF_TYPE(_name)->name);
		return nullptr;
	}

	if (!kafType_isReady(_type)) {
		if (kafType_ready(_type) < 0)
			return nullptr;
	}

	/* No readable descriptor found yet */
	metaGet = nullptr;

	/* Look for the attribute in the metatype */
	metaAttribute = _kafType_lookupRef(metatype, _name);

	if (metaAttribute != nullptr) {
		metaGet = KAF_TYPE(metaAttribute)->descrGet;

		if (metaGet != nullptr and kafDescr_isData(metaAttribute)) {
			res = metaGet(metaAttribute, (KafObject*)_type,
				(KafObject*)metatype);
			KAF_DECREF(metaAttribute);
			return res;
		}
	}

	attribute = _kafType_lookupRef(_type, _name);
	if (attribute != nullptr) {
		DescrGetFunc localGet = KAF_TYPE(attribute)->descrGet;

		KAF_XDECREF(metaAttribute);

		if (localGet != nullptr) {
			res = localGet(attribute, (KafObject*)nullptr,
				(KafObject*)_type);
			KAF_DECREF(attribute);
			return res;
		}

		return attribute;
	}
	if (metaGet != nullptr) {
		KafObject* res{};
		res = metaGet(metaAttribute, (KafObject*)_type,
			(KafObject*)metatype);
		KAF_DECREF(metaAttribute);
		return res;
	}

	if (metaAttribute != nullptr) {
		return metaAttribute;
	}

	if (_suppressMissingAttribute == nullptr) {
		kafErr_format(_kafExcAttributeError_,
			"كائن النوع '%.100s' لا يملك الصفة '%U'",
			_type->name, _name);
	}
	else {
		// signal the caller we have not set an _kafExcAttributeError_ and gave up
		*_suppressMissingAttribute = 1;
	}
	return nullptr;
}


KafObject* _kafType_getAttro(KafObject* _type, KafObject* _name) { // 5672
	return _kafType_getAttroImpl((KafTypeObject*)_type, _name, nullptr);
}

static void type_dealloc(KafObject* self) { // 5911
	KafTypeObject* type = (KafTypeObject*)self;

	KAFOBJECT_GC_UNTRACK(type);
	//type_deallocCommon(type);

	kafObject_clearWeakRefs((KafObject*)type);

	KAF_XDECREF(type->base);
	KAF_XDECREF(type->dict);
	KAF_XDECREF(type->bases);
	KAF_XDECREF(type->mro);
	//KAF_XDECREF(type->cache);
	//clear_tpSubclasses(type);

	KafHeapTypeObject* et = (KafHeapTypeObject*)type;
	KAF_XDECREF(et->name);
	KAF_XDECREF(et->qualname);
	KAF_XDECREF(et->slots);
	if (et->cachedKeys) {
		kafDictKeys_decRef(et->cachedKeys);
	}
	KAF_XDECREF(et->module_);
	kafMem_objFree(et->name);

	KAF_TYPE(type)->free((KafObject*)type);
}

static KafObject* type___subclasses___impl(KafTypeObject* _self) { // 6059
	return _kafType_getSubClasses(_self);
}

static KafObject* type_prepare(KafObject* self, KafObject* const* args,
	KafSizeT nargs, KafObject* kwnames) { // 6066
	return kafDict_new();
}

static KafMethodDef _typeMethods_[] = { // 6182
	//TYPE_MRO_METHODDEF
	TYPE___SUBCLASSES___METHODDEF
	{"__prepare__", KAF_CPPFUNCTION_CAST(type_prepare),
	 METHOD_FASTCALL | METHOD_KEYWORDS | METHOD_CLASS,
	/*KAFDOC_STR("__prepare__($cls, name, bases, /, **kwds)\n"
			  "--\n"
			  "\n"
			  "Create the namespace for the class statement")*/},
			  //TYPE___INSTANCECHECK___METHODDEF
			  //TYPE___SUBCLASSCHECK___METHODDEF
			  //TYPE___DIR___METHODDEF
			  //TYPE___SIZEOF___METHODDEF
			  {0}
};


static KafNumberMethods _typeAsNumber_ = { // 6305
	//.or_ = _kaf_unionTypeOr, // Add __or__ function
};

KafTypeObject _kafTypeType_ = { // 6309
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "نوع",
	.basicSize = sizeof(KafHeapTypeObject),
	.itemSize = sizeof(KafMemberDef),
	.dealloc = type_dealloc,
	.vectorCallOffset = offsetof(KafTypeObject, vectorCall),
	.repr = type_repr,
	.asNumber = &_typeAsNumber_,
	.call = type_call,
	.getAttro = _kafType_getAttro,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_TYPE_SUBCLASS |
	KAF_TPFLAGS_HAVE_VECTORCALL |
	KAF_TPFLAGS_ITEMS_AT_END,

	.weakListOffset = offsetof(KafTypeObject, weakList),

	.methods = _typeMethods_,
	.getSet = _typeGetSets_,
	.dictOffset = offsetof(KafTypeObject, dict),
	.init = type_init,
	.new_ = type_new,
	.free = kafObject_gcDel,
	.vectorCall = type_vectorCall,
};



static KafObject* object_new(KafTypeObject*, KafObject*, KafObject*); // 6286

static KafIntT excess_args(KafObject* _args, KafObject* _kwds) { // 6289
	return KAFTUPLE_GET_SIZE(_args) or
		(_kwds and KAFDICT_CHECK(_kwds) and KAFDICT_GET_SIZE(_kwds));
}

static KafIntT object_init(KafObject* _self, KafObject* _args, KafObject* _kwds) { // 6296
	KafTypeObject* type = KAF_TYPE(_self);
	if (excess_args(_args, _kwds)) {
		if (type->init != object_init) {
			//kafErr_setString(_kafExcTypeError_,
			//	"object.__init__() takes exactly one argument (the instance to initialize)");
			return -1;
		}
		if (type->new_ == object_new) {
			//kafErr_format(_kafExcTypeError_,
			//	"%.200s.__init__() takes exactly one argument (the instance to initialize)",
			//	type->name);
			return -1;
		}
	}
	return 0;
}

static KafObject* object_new(KafTypeObject* type,
	KafObject* args, KafObject* kwds) { // 6316
	if (excess_args(args, kwds)) {
		if (type->new_ != object_new) {
			//kafErr_setString(_kafExcTypeError_,
			//	"object.__new__() takes exactly one argument (the type to instantiate)");
			return nullptr;
		}
		if (type->init == object_init) {
			//kafErr_format(_kafExcTypeError_, "%.200s() takes no arguments",
			//	type->name);
			return nullptr;
		}
	}

	if (type->flags & KAF_TPFLAGS_IS_ABSTRACT) {
		KafObject* abstract_methods{};
		KafObject* sorted_methods{};
		KafObject* joined{};
		KafObject* comma_w_quotes_sep{};
		KafSizeT method_count{};

		abstract_methods = type_abstractMethods(type, nullptr);
		if (abstract_methods == nullptr)
			return nullptr;
		sorted_methods = kafSequence_list(abstract_methods);
		KAF_DECREF(abstract_methods);
		if (sorted_methods == nullptr)
			return nullptr;
		if (kafList_sort(sorted_methods)) {
			KAF_DECREF(sorted_methods);
			return nullptr;
		}
		comma_w_quotes_sep = kafUStr_fromString("', '");
		if (!comma_w_quotes_sep) {
			KAF_DECREF(sorted_methods);
			return nullptr;
		}
		joined = kafUStr_join(comma_w_quotes_sep, sorted_methods);
		KAF_DECREF(comma_w_quotes_sep);
		if (joined == nullptr) {
			KAF_DECREF(sorted_methods);
			return nullptr;
		}
		method_count = kafObject_length(sorted_methods);
		KAF_DECREF(sorted_methods);
		if (method_count == -1) {
			KAF_DECREF(joined);
			return nullptr;
		}

		//kafErr_format(_kafExcTypeError_,
		//	"Can't instantiate abstract class %s "
		//	"without an implementation for abstract method%s '%U'",
		//	type->name,
		//	method_count > 1 ? "s" : "",
		//	joined);
		KAF_DECREF(joined);
		return nullptr;
	}
	KafObject* obj = type->alloc(type, 0);
	if (obj == nullptr) {
		return nullptr;
	}
	return obj;
}


static void object_dealloc(KafObject* _self) { // 6386
	KAF_TYPE(_self)->free(_self);
}


static KafObject* object_initSubclass(KafObject* cls, KafObject* arg) { // 7317
	return KAF_NONE;
}




static KafObject* object___format__Impl(KafObject* _self, KafObject* _formatSpec) { // 7340
	if (KAFUSTR_GET_LENGTH(_formatSpec) > 0) {
		//kafErr_format(_kafExcTypeError_,
		//	"unsupported format string passed to %.200s.__تنسيق__",
		//	KAF_TYPE(self)->name);
		return nullptr;
	}
	return kafObject_str(_self);
}




static KafMethodDef _objectMethods_[] = { // 7433

	{"__initSubclass__", object_initSubclass, METHOD_CLASS | METHOD_NOARGS},
	OBJECT___FORMAT___METHODDEF,
	{0}
};




KafTypeObject _kafBaseObjectType_ = { // 7557
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "كائن",
	.basicSize = sizeof(KafObject),
	.dealloc = object_dealloc,
	.hash = kafObject_genericHash,
	//.str = object_str,
	.getAttro = kafObject_genericGetAttr,
	.setAttro = kafObject_genericSetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE,
	//.richCompare = object_richCompare,
	.methods = _objectMethods_,
	.init = object_init,
	.alloc = kafType_genericAlloc,
	.new_ = object_new,
	.free = kafMem_objFree,
};



static KafIntT type_addMethod(KafTypeObject* type, KafMethodDef* meth) { // 7496
	KafObject* descr{};
	KafIntT isdescr = 1;
	if (meth->flags & METHOD_CLASS) {
		if (meth->flags & METHOD_STATIC) {
			//kafErr_setString(_kafExcValueError_,
			//	"method cannot be both class and static");
			return -1;
		}
		descr = kafDescr_newClassMethod(type, meth);
	}
	else if (meth->flags & METHOD_STATIC) {
		KafObject* cfunc = KAFCPPFUNCTION_NEWEX(meth, (KafObject*)type, nullptr);
		if (cfunc == nullptr) {
			return -1;
		}
		descr = kafStaticMethod_new(cfunc);
		isdescr = 0;
		KAF_DECREF(cfunc);
	}
	else {
		descr = kafDescr_newMethod(type, meth);
	}
	if (descr == nullptr) {
		return -1;
	}

	KafObject* name{};
	if (isdescr) {
		name = KAFDESCR_NAME(descr);
	}
	else {
		name = kafUStr_fromString(meth->name);
		if (name == nullptr) {
			KAF_DECREF(descr);
			return -1;
		}
	}

	KafIntT err{};
	KafObject* dict = lookup_tpDict(type);
	if (!(meth->flags & METHOD_COEXIST)) {
		err = kafDict_setDefaultRef(dict, name, descr, nullptr) < 0;
	}
	else {
		err = kafDict_setItem(dict, name, descr) < 0;
	}
	if (!isdescr) {
		KAF_DECREF(name);
	}
	KAF_DECREF(descr);
	if (err) {
		return -1;
	}
	return 0;
}

static KafIntT type_addMethods(KafTypeObject* _type) { // 7646
	KafMethodDef* meth = _type->methods;
	if (meth == nullptr) {
		return 0;
	}

	for (; meth->name != nullptr; meth++) {
		if (type_addMethod(_type, meth) < 0) {
			return -1;
		}
	}
	return 0;
}


static KafIntT type_addMembers(KafTypeObject* type) { // 7663
	KafMemberDef* memb = type->members;
	if (memb == nullptr) {
		return 0;
	}

	KafObject* dict = lookup_tpDict(type);
	for (; memb->name != nullptr; memb++) {
		KafObject* descr = kafDescr_newMember(type, memb);
		if (descr == nullptr)
			return -1;

		if (kafDict_setDefaultRef(dict, KAFDESCR_NAME(descr), descr, nullptr) < 0) {
			KAF_DECREF(descr);
			return -1;
		}
		KAF_DECREF(descr);
	}
	return 0;
}


static KafIntT type_addGetSet(KafTypeObject* _type) { // 7687
	KafGetSetDef* gsp = _type->getSet;
	if (gsp == nullptr) {
		return 0;
	}

	KafObject* dict = lookup_tpDict(_type);
	for (; gsp->name != nullptr; gsp++) {
		KafObject* descr = kafDescr_newGetSet(_type, gsp);
		if (descr == nullptr) {
			return -1;
		}

		if (kafDict_setDefaultRef(dict, KAFDESCR_NAME(descr), descr, nullptr) < 0) {
			KAF_DECREF(descr);
			return -1;
		}
		KAF_DECREF(descr);
	}
	return 0;
}


static void inherit_special(KafTypeObject* type, KafTypeObject* base) { // 7712
	if (!(type->flags & KAF_TPFLAGS_HAVE_GC) and
		(base->flags & KAF_TPFLAGS_HAVE_GC) and
		(!type->traverse /*and !type->clear*/)) {
		type->flags |= KAF_TPFLAGS_HAVE_GC;
		if (type->traverse == nullptr)
			type->traverse = base->traverse;
		//if (type->clear == nullptr)
		//	type->clear = base->clear;
	}
	type->flags |= (base->flags & KAF_TPFLAGS_PREHEADER);

	if (type->basicSize == 0)
		type->basicSize = base->basicSize;

	/* Copy other non-function slots */

#define COPYVAL(SLOT) \
    if (type->SLOT == 0) { type->SLOT = base->SLOT; }

	COPYVAL(itemSize);
	COPYVAL(weakListOffset);
	COPYVAL(dictOffset);

#undef COPYVAL

	/* Setup fast subclass flags */
	KafObject* mro = lookup_tpMro(base);
	if (isSubType_withMro(mro, base, (KafTypeObject*)_kafExcBaseException_)) {
		type->flags |= KAF_TPFLAGS_BASE_EXC_SUBCLASS;
	}
	else if (isSubType_withMro(mro, base, &_kafTypeType_)) {
		type->flags |= KAF_TPFLAGS_TYPE_SUBCLASS;
	}
	else if (isSubType_withMro(mro, base, &_kafLongType_)) {
		type->flags |= KAF_TPFLAGS_LONG_SUBCLASS;
	}
	else if (isSubType_withMro(mro, base, &_kafBytesType_)) {
		type->flags |= KAF_TPFLAGS_BYTES_SUBCLASS;
	}
	else if (isSubType_withMro(mro, base, &_kafUStrType_)) {
		type->flags |= KAF_TPFLAGS_UNICODE_SUBCLASS;
	}
	else if (isSubType_withMro(mro, base, &_kafTupleType_)) {
		type->flags |= KAF_TPFLAGS_TUPLE_SUBCLASS;
	}
	else if (isSubType_withMro(mro, base, &_kafListType_)) {
		type->flags |= KAF_TPFLAGS_LIST_SUBCLASS;
	}
	else if (isSubType_withMro(mro, base, &_kafDictType_)) {
		type->flags |= KAF_TPFLAGS_DICT_SUBCLASS;
	}

	/* Setup some inheritable flags */
	if (kafType_hasFeature(base, _KAF_TPFLAGS_MATCH_SELF)) {
		type->flags |= _KAF_TPFLAGS_MATCH_SELF;
	}
	if (kafType_hasFeature(base, KAF_TPFLAGS_ITEMS_AT_END)) {
		type->flags |= KAF_TPFLAGS_ITEMS_AT_END;
	}
}


static KafIntT overrides_hash(KafTypeObject* _type) { // 7688
	KafObject* dict = lookup_tpDict(_type);

	KafIntT r = kafDict_contains(dict, &KAF_ID(__eq__));
	if (r == 0) {
		r = kafDict_contains(dict, &KAF_ID(__hash__));
	}
	return r;
}



static KafIntT inherit_slots(KafTypeObject* _type, KafTypeObject* _base) { // 7701
	KafTypeObject* baseBase{};

#undef SLOTDEFINED
#undef COPYSLOT
#undef COPYNUM
#undef COPYSEQ
#undef COPYMAP
#undef COPYBUF

#define SLOTDEFINED(_slot) \
    (_base->_slot != 0 and \
     (baseBase == nullptr or _base->_slot != baseBase->_slot))

#define COPYSLOT(_slot) \
    if (!_type->_slot and SLOTDEFINED(_slot)) _type->_slot = _base->_slot

#define COPYASYNC(_slot) COPYSLOT(asSsync->_slot)
#define COPYNUM(_slot) COPYSLOT(asNumber->_slot)
#define COPYSEQ(_slot) COPYSLOT(asSequence->_slot)
#define COPYMAP(_slot) COPYSLOT(asMapping->_slot)
#define COPYBUF(_slot) COPYSLOT(asBuffer->_slot)

	if (_type->asNumber != nullptr and _base->asNumber != nullptr) {
		baseBase = _base->base;
		if (baseBase->asNumber == nullptr)
			baseBase = nullptr;
		COPYNUM(add_);
		COPYNUM(subtract);
		COPYNUM(multiply);
		COPYNUM(remainder);
		COPYNUM(divmod);
		COPYNUM(power);
		COPYNUM(negative);
		COPYNUM(positive);
		COPYNUM(absolute);
		COPYNUM(bool_);
		COPYNUM(invert);
		COPYNUM(lshift);
		COPYNUM(rshift);
		COPYNUM(and_);
		COPYNUM(xor_);
		COPYNUM(or_);
		COPYNUM(int_);
		COPYNUM(float_);
		COPYNUM(inplaceAdd);
		COPYNUM(inplaceSubtract);
		COPYNUM(inplaceMultiply);
		COPYNUM(inplaceRemainder);
		COPYNUM(inplacePower);
		COPYNUM(inplaceLshift);
		COPYNUM(inplaceRshift);
		COPYNUM(inplaceAnd);
		COPYNUM(inplaceXor);
		COPYNUM(inplaceOr);
		COPYNUM(trueDivide);
		COPYNUM(floorDivide);
		COPYNUM(inplaceTrueDivide);
		COPYNUM(inplaceFloorDivide);
		COPYNUM(index);
		COPYNUM(matrixMultiply);
		//COPYNUM(inplaceMatrixMultiply);
	}

	//if (_type->asAsync != nullptr and _base->asAsync != nullptr) {
	//	baseBase = _base->base;
	//	if (baseBase->asAsync == nullptr)
	//		baseBase = nullptr;
	//	COPYASYNC(am_await);
	//	COPYASYNC(am_aiter);
	//	COPYASYNC(am_anext);
	//}

	if (_type->asSequence != nullptr and _base->asSequence != nullptr) {
		baseBase = _base->base;
		if (baseBase->asSequence == nullptr)
			baseBase = nullptr;
		COPYSEQ(length);
		COPYSEQ(concat);
		COPYSEQ(repeat);
		COPYSEQ(item);
		COPYSEQ(assItem);
		COPYSEQ(contains);
		COPYSEQ(inplaceConcat);
		COPYSEQ(inplaceRepeat);
	}

	if (_type->asMapping != nullptr and _base->asMapping != nullptr) {
		baseBase = _base->base;
		if (baseBase->asMapping == nullptr)
			baseBase = nullptr;
		COPYMAP(length);
		COPYMAP(subscript);
		COPYMAP(assSubscript);
	}

	if (_type->asBuffer != nullptr and _base->asBuffer != nullptr) {
		baseBase = _base->base;
		if (baseBase->asBuffer == nullptr)
			baseBase = nullptr;
		COPYBUF(getBuffer);
		COPYBUF(releaseBuffer);
	}

	baseBase = _base->base;

	COPYSLOT(dealloc);
	if (_type->getAttr == nullptr and _type->getAttro == nullptr) {
		_type->getAttr = _base->getAttr;
		_type->getAttro = _base->getAttro;
	}
	if (_type->setAttr == nullptr and _type->setAttro == nullptr) {
		_type->setAttr = _base->setAttr;
		_type->setAttro = _base->setAttro;
	}
	COPYSLOT(repr);
	{
		COPYSLOT(vectorCallOffset);

		if (!_type->call and
			_kafType_hasFeature(_base, KAF_TPFLAGS_HAVE_VECTORCALL)) {
			_type->flags |= KAF_TPFLAGS_HAVE_VECTORCALL;
		}
		COPYSLOT(call);
	}
	COPYSLOT(str);
	{
		/* Copy comparison-related slots only when
		   not overriding them anywhere */
		if (_type->richCompare == nullptr and
			_type->hash == nullptr) {
			KafIntT r = overrides_hash(_type);
			if (r < 0) {
				return -1;
			}
			if (!r) {
				_type->richCompare = _base->richCompare;
				_type->hash = _base->hash;
			}
		}
	}
	{
		COPYSLOT(iter);
		COPYSLOT(iterNext);
	}
	{
		COPYSLOT(descrGet);
		if (_base->descrGet and
			_type->descrGet == _base->descrGet and
			_kafType_hasFeature(_type, KAF_TPFLAGS_IMMUTABLETYPE) and
			_kafType_hasFeature(_base, KAF_TPFLAGS_METHOD_DESCRIPTOR)) {
			_type->flags |= KAF_TPFLAGS_METHOD_DESCRIPTOR;
		}
		COPYSLOT(descrSet);
		COPYSLOT(dictOffset);
		COPYSLOT(init);
		COPYSLOT(alloc);
		COPYSLOT(isGC);
		//COPYSLOT(finalize);
		if ((_type->flags & KAF_TPFLAGS_HAVE_GC) ==
			(_base->flags & KAF_TPFLAGS_HAVE_GC)) {
			/* They agree about gc. */
			COPYSLOT(free);
		}
		else if ((_type->flags & KAF_TPFLAGS_HAVE_GC) and
			_type->free == nullptr and
			_base->free == kafMem_objFree) {
			_type->free = kafObject_gcDel;
		}
	}
	return 0;
}





static KafIntT add_operators(KafTypeObject*); // 7897
static KafIntT add_tpNewWrapper(KafTypeObject*); // 7898


#define COLLECTION_FLAGS (KAF_TPFLAGS_SEQUENCE | KAF_TPFLAGS_MAPPING) // 7900

static KafIntT typeReady_preChecks(KafTypeObject* _type) { // 7902
	if (_type->name == nullptr) {
		kafErr_format(_kafExcSystemError_,
			"type لا يُعرِف مجال الاسم.");
		return -1;
	}
	return 0;
}

static KafIntT typeReady_setBase(KafTypeObject* _type) { // 7933

	KafTypeObject* base = _type->base;
	if (base == nullptr and _type != &_kafBaseObjectType_) {
		base = &_kafBaseObjectType_;
		if (_type->flags & KAF_TPFLAGS_HEAPTYPE) {
			_type->base = (KafTypeObject*)KAF_NEWREF((KafObject*)base);
		}
		else {
			_type->base = base;
		}
	}

	if (base != nullptr and !kafType_isReady(base)) {
		if (kafType_ready(base) < 0) {
			return -1;
		}
	}

	return 0;
}

static KafIntT typeReady_setType(KafTypeObject* _type) { // 7961
	KafTypeObject* base = _type->base;
	if (KAF_IS_TYPE(_type, nullptr) and base != nullptr) {
		KAF_SET_TYPE(_type, KAF_TYPE(base));
	}

	return 0;
}

static KafIntT typeReady_setBases(KafTypeObject* _type, KafIntT _initial) { // 7980
	if (_type->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		if (!_initial) {
			return 0;
		}
	}

	KafObject* bases = lookup_tpBases(_type);
	if (bases == nullptr) {
		KafTypeObject* base = _type->base;
		if (base == nullptr) {
			bases = kafTuple_new(0);
		}
		else {
			bases = kafTuple_pack(1, base);
		}
		if (bases == nullptr) {
			return -1;
		}
		set_tpBases(_type, bases, 1);
	}
	return 0;
}

static KafIntT typeReady_setDict(KafTypeObject* _type) { // 8009
	if (lookup_tpDict(_type) != nullptr) {
		return 0;
	}

	KafObject* dict = kafDict_new();
	if (dict == nullptr) {
		return -1;
	}
	set_tpDict(_type, dict);
	return 0;
}



static KafIntT typeReady_fillDict(KafTypeObject* type) { // 8061
	if (add_operators(type) < 0) {
		return -1;
	}
	if (type_addMethods(type) < 0) {
		return -1;
	}
	if (type_addMembers(type) < 0) {
		return -1;
	}
	if (type_addGetSet(type) < 0) {
		return -1;
	}
	//if (type_dictSetDoc(type) < 0) {
	//	return -1;
	//}
	return 0;
}

static KafIntT typeReady_preheader(KafTypeObject* _type) { // 8172
	if (_type->flags & KAF_TPFLAGS_MANAGED_DICT) {
		if (_type->dictOffset > 0 or _type->dictOffset < -1) {
			//kafErr_format(_kafExcTypeError_,
			//	"type %s has the KAF_TPFLAGS_MANAGED_DICT flag "
			//	"but tp_dictoffset is set",
			//	_type->name);
			return -1;
		}
		_type->dictOffset = -1;
	}
	if (_type->flags & KAF_TPFLAGS_MANAGED_WEAKREF) {
		if (_type->weakListOffset != 0 and
			_type->weakListOffset != MANAGED_WEAKREF_OFFSET) {
			//kafErr_format(_kafExcTypeError_,
			//	"type %s has the KAF_TPFLAGS_MANAGED_WEAKREF flag "
			//	"but weakListOffset is set",
			//	_type->name);
			return -1;
		}
		_type->weakListOffset = MANAGED_WEAKREF_OFFSET;
	}
	return 0;
}


static KafIntT typeReady_mro(KafTypeObject* _type, KafIntT _initial) { // 8112

	if (_type->flags & KAF_TPFLAGS_STATIC_BUILTIN) {
		if (!_initial) {
			return 0;
		}
	}

	if (mro_internalUnlocked(_type, _initial, nullptr) < 0) {
		return -1;
	}
	KafObject* mro = lookup_tpMro(_type);

	if (!(_type->flags & KAF_TPFLAGS_HEAPTYPE)) {
		KafSizeT n = KAFTUPLE_GET_SIZE(mro);
		for (KafSizeT i = 0; i < n; i++) {
			KafTypeObject* base = KAFTYPE_CAST(KAFTUPLE_GET_ITEM(mro, i));
			if (base->flags & KAF_TPFLAGS_HEAPTYPE) {
				//kafErr_format(_kafExcTypeError_,
					//"type '%.100s' is not dynamically allocated but "
					//"its base type '%.100s' is dynamically allocated",
					//_type->name, base->name);
				return -1;
			}
		}
	}
	return 0;
}



static void typeReady_inheritAsStructs(KafTypeObject* _type, KafTypeObject* _base) { // 8159
	//if (_type->asAsync == nullptr) {
	//	_type->asAsync = _base->asAsync;
	//}
	if (_type->asNumber == nullptr) {
		_type->asNumber = _base->asNumber;
	}
	if (_type->asSequence == nullptr) {
		_type->asSequence = _base->asSequence;
	}
	if (_type->asMapping == nullptr) {
		_type->asMapping = _base->asMapping;
	}
	if (_type->asBuffer == nullptr) {
		_type->asBuffer = _base->asBuffer;
	}
}


static void inherit_patmaFlags(KafTypeObject* _type, KafTypeObject* _base) { // 8179
	if ((_type->flags & COLLECTION_FLAGS) == 0) {
		_type->flags |= _base->flags & COLLECTION_FLAGS;
	}
}


static KafIntT typeReady_inherit(KafTypeObject* _type) { // 8186
	KafTypeObject* base = _type->base;
	if (base != nullptr) {
		inherit_special(_type, base);
	}

	// Inherit slots
	KafObject* mro = lookup_tpMro(_type);
	KafSizeT n = KAFTUPLE_GET_SIZE(mro);
	for (KafSizeT i = 1; i < n; i++) {
		KafObject* b = KAFTUPLE_GET_ITEM(mro, i);
		if (KAFTYPE_CHECK(b)) {
			if (inherit_slots(_type, (KafTypeObject*)b) < 0) {
				return -1;
			}
			inherit_patmaFlags(_type, (KafTypeObject*)b);
		}
	}

	if (base != nullptr) {
		typeReady_inheritAsStructs(_type, base);
	}

	/* Sanity check for free. */
	if (KAFTYPE_IS_GC(_type) and (_type->flags & KAF_TPFLAGS_BASETYPE) and
		(_type->free == nullptr or _type->free == kafMem_objFree)) {
		//kafErr_format(_kafExcTypeError_, "type '%.100s' participates in "
		//	"gc and is a base type but has inappropriate "
		//	"free slot",
		//	_type->name);
		return -1;
	}

	return 0;
}




static KafIntT typeReady_setHash(KafTypeObject* type) { // 8237
	if (type->hash != nullptr) {
		return 0;
	}

	KafObject* dict = lookup_tpDict(type);
	KafIntT r = kafDict_contains(dict, &KAF_ID(__hash__));
	if (r < 0) {
		return -1;
	}
	if (r > 0) {
		return 0;
	}

	if (kafDict_setItem(dict, &KAF_ID(__hash__), KAF_NONE) < 0) {
		return -1;
	}
	type->hash = kafObject_hashNotImplemented;
	return 0;
}

static KafIntT typeReady_addSubClasses(KafTypeObject* _type) { // 8350
	KafObject* bases = lookup_tpBases(_type);
	KafSizeT nbase = KAFTUPLE_GET_SIZE(bases);
	for (KafSizeT i = 0; i < nbase; i++) {
		KafObject* b = KAFTUPLE_GET_ITEM(bases, i);
		if (KAFTYPE_CHECK(b) and add_subClass((KafTypeObject*)b, _type) < 0) {
			return -1;
		}
	}
	return 0;
}


static KafIntT typeReady_setNew(KafTypeObject* _type, KafIntT _initial) { // 8368
	KafTypeObject* base = _type->base;
	if (_type->new_ == nullptr
		and base == &_kafBaseObjectType_
		and !(_type->flags & KAF_TPFLAGS_HEAPTYPE)) {
		_type->flags |= KAF_TPFLAGS_DISALLOW_INSTANTIATION;
	}

	if (!(_type->flags & KAF_TPFLAGS_DISALLOW_INSTANTIATION)) {
		if (_type->new_ != nullptr) {
			if (_initial or base == nullptr or _type->new_ != base->new_) {
				if (add_tpNewWrapper(_type) < 0) {
					return -1;
				}
			}
		}
		else {
			_type->new_ = base->new_;
		}
	}
	else {
		_type->new_ = nullptr;
	}
	return 0;
}

static KafIntT typeReady_managedDict(KafTypeObject* _type) { // 8322
	if (!(_type->flags & KAF_TPFLAGS_MANAGED_DICT)) {
		return 0;
	}
	if (!(_type->flags & KAF_TPFLAGS_HEAPTYPE)) {
		kafErr_format(_kafExcSystemError_,
			"نوع %s يملك علم KAF_TPFLAGS_MANAGED_DICT "
			"وليس علم KAF_TPFLAGS_HEAPTYPE",
			_type->name);
		return -1;
	}
	KafHeapTypeObject* et = (KafHeapTypeObject*)_type;
	if (et->cachedKeys == nullptr) {
		et->cachedKeys = _kafDict_newKeysForClass(et);
		if (et->cachedKeys == nullptr) {
			//kafErr_noMemory();
			return -1;
		}
	}
	if (_type->itemSize == 0) {
		_type->flags |= KAF_TPFLAGS_INLINE_VALUES;
	}
	return 0;
}

static KafIntT typeReady_postChecks(KafTypeObject* type) { // 8349
	if (type->flags & KAF_TPFLAGS_HAVE_GC
		and type->traverse == nullptr) {
		kafErr_format(_kafExcSystemError_,
			"نوع %s يملك علم KAF_TPFLAGS_HAVE_GC "
			"ولكن لا يملك دالة عبور", type->name);
		return -1;
	}
	if (type->flags & KAF_TPFLAGS_MANAGED_DICT) {
		if (type->dictOffset != -1) {
			kafErr_format(_kafExcSystemError_,
				"نوع %s يملك علم KAF_TPFLAGS_MANAGED_DICT "
				"ولكن dictOffset مضبوط ك قيمة غير متوافقة",
				type->name);
			return -1;
		}
	}
	else if (type->dictOffset < (KafSizeT)sizeof(KafObject)) {
		if (type->dictOffset + type->basicSize <= 0) {
			kafErr_format(_kafExcSystemError_,
				"نوع %s يملك dictOffset ذو قيمة صغيرة جدا",
				type->name);
		}
	}
	return 0;
}

static KafIntT type_ready(KafTypeObject* _type, KafIntT _initial) { // 8383

	start_readying(_type);

	if (typeReady_preChecks(_type) < 0) {
		goto error;
	}

	if (typeReady_setDict(_type) < 0) {
		goto error;
	}
	if (typeReady_setBase(_type) < 0) {
		goto error;
	}
	if (typeReady_setType(_type) < 0) {
		goto error;
	}
	if (typeReady_setBases(_type, _initial) < 0) {
		goto error;
	}
	if (typeReady_mro(_type, _initial) < 0) {
		goto error;
	}
	if (typeReady_setNew(_type, _initial) < 0) {
		goto error;
	}
	if (typeReady_fillDict(_type) < 0) {
		goto error;
	}
	if (_initial) {
		if (typeReady_inherit(_type) < 0) {
			goto error;
		}
		if (typeReady_preheader(_type) < 0) {
			goto error;
		}
	}
	if (typeReady_setHash(_type) < 0) {
		goto error;
	}
	if (typeReady_addSubClasses(_type) < 0) {
		goto error;
	}
	if (_initial) {
		if (typeReady_managedDict(_type) < 0) {
			goto error;
		}
		//if (typeReady_postChecks(_type) < 0) {
		//	goto error;
		//}
	}

	_type->flags |= KAF_TPFLAGS_READY;
	stop_readying(_type);

	return 0;

error:
	stop_readying(_type);
	return -1;
}

KafIntT kafType_ready(KafTypeObject* _type) { // 8462
	if (_type->flags & KAF_TPFLAGS_READY) {
		return 0;
	}

	if (!(_type->flags & KAF_TPFLAGS_HEAPTYPE)) {
		_type->flags |= KAF_TPFLAGS_IMMUTABLETYPE;
		_kaf_setImmortalUntracked((KafObject*)_type);
	}

	KafIntT res{};
	BEGIN_TYPE_LOCK();
	if (!(_type->flags & KAF_TPFLAGS_READY)) {
		res = type_ready(_type, 1);
	}
	else {
		res = 0;
	}
	END_TYPE_LOCK();
	return res;
}


static KafIntT init_staticType(KafInterpreter* _interp, KafTypeObject* _self,
	KafIntT _isBuiltin, KafIntT _initial) { // 8490

	if ((_self->flags & KAF_TPFLAGS_READY) == 0) {
		_self->flags |= KAF_TPFLAGS_STATIC_BUILTIN;
		_self->flags |= KAF_TPFLAGS_IMMUTABLETYPE;

		if (_self->versionTag == 0) {
			_kafType_setVersion(_self, NEXT_GLOBAL_VERSION_TAG++);
		}
	}

	managedStatic_typeStateInit(_interp, _self, _isBuiltin, _initial);

	KafIntT res{};
	BEGIN_TYPE_LOCK();
	res = type_ready(_self, _initial);
	END_TYPE_LOCK();
	if (res < 0) {
		//kafStaticType_clearWeakRefs(_interp, _self);
		//managedStatic_typeStateClear(_interp, _self, _isBuiltin, _initial);
	}

	return res;
}


KafIntT kafStaticType_initBuiltin(KafInterpreter* _interp,
	KafTypeObject* _self) { // 8622
	return init_staticType(_interp, _self, 1, kaf_isMainInterpreter(_interp));
}


static KafIntT add_subClass(KafTypeObject* _base, KafTypeObject* _type) { // 8629
	KafObject* key = kafLong_fromVoidPtr((void*)_type);
	if (key == nullptr)
		return -1;

	KafObject* ref = kafWeakRef_newRef((KafObject*)_type, nullptr);
	if (ref == nullptr) {
		KAF_DECREF(key);
		return -1;
	}

	KafObject* subclasses = lookup_tpSubClasses(_base);
	if (subclasses == nullptr) {
		subclasses = init_tpSubClasses(_base);
		if (subclasses == nullptr) {
			KAF_DECREF(key);
			KAF_DECREF(ref);
			return -1;
		}
	}

	KafIntT result = kafDict_setItem(subclasses, key, ref);
	KAF_DECREF(ref);
	KAF_DECREF(key);
	return result;
}


static KafIntT check_numArgs(KafObject* _ob, KafIntT _n) { // 8763
	if (!KAFTUPLE_CHECKEXACT(_ob)) {
		kafErr_setString(_kafExcSystemError_,
			"kafArg_unpackTuple() سلسلة المعاملات ليست مترابطة");
		return 0;
	}
	if (_n == KAFTUPLE_GET_SIZE(_ob))
		return 1;
	kafErr_format(
		_kafExcTypeError_,
		"متوقع %d معامل%s, ولكن %zd", _n, _n == 1 ? "" : "ات", KAFTUPLE_GET_SIZE(_ob));
	return 0;
}

static KafSizeT check_powArgs(KafObject* ob) { // 8779
	KafIntT min = 1;
	KafIntT max = 2;
	if (!KAFTUPLE_CHECKEXACT(ob)) {
		kafErr_setString(_kafExcSystemError_,
			"kafArg_unpackTuple() مصفوفة المعاملات ليست من نوع مصفوفة");
		return -1;
	}
	KafSizeT size = KAFTUPLE_GET_SIZE(ob);
	if (size >= min and size <= max) {
		return size;
	}
	kafErr_format(
		_kafExcTypeError_,
		"من المتوقع المعاملات %d او %d, ولكن الممرر %zd", min, max, KAFTUPLE_GET_SIZE(ob));
	return -1;
}

static KafObject* wrap_binaryFuncL(KafObject* _self,
	KafObject* _args, void* _wrapped) { // 8833
	BinaryFunc func = (BinaryFunc)_wrapped;
	KafObject* other{};

	if (!check_numArgs(_args, 1))
		return nullptr;
	other = KAFTUPLE_GET_ITEM(_args, 0);
	return (*func)(_self, other);
}

static KafObject* wrap_binaryFuncR(KafObject* _self,
	KafObject* _args, void* _wrapped) { // 8860
	BinaryFunc func = (BinaryFunc)_wrapped;
	KafObject* other{};

	if (!check_numArgs(_args, 1))
		return nullptr;
	other = KAFTUPLE_GET_ITEM(_args, 0);
	return (*func)(other, _self);
}

static KafObject* wrap_ternaryFunc(KafObject* _self,
	KafObject* _args, void* _wrapped) { // 8872
	TernaryFunc func = (TernaryFunc)_wrapped;
	KafObject* other{};
	KafObject* third = KAF_NONE;

	/* ملاحظة: هذه الدالة تستخدم فقط مع __اس__() */

	KafSizeT size = check_powArgs(_args);
	if (size == -1) {
		return nullptr;
	}
	other = KAFTUPLE_GET_ITEM(_args, 0);
	if (size == 2) {
		third = KAFTUPLE_GET_ITEM(_args, 1);
	}

	return (*func)(_self, other, third);
}

static KafObject* wrap_ternaryFuncR(KafObject* _self,
	KafObject* _args, void* _wrapped) { // 8893
	TernaryFunc func = (TernaryFunc)_wrapped;
	KafObject* other{};
	KafObject* third = KAF_NONE;

	/* ملاحظة: هذه الدالة تستخدم فقط مع __اس_ع__() */

	KafSizeT size = check_powArgs(_args);
	if (size == -1) {
		return nullptr;
	}
	other = KAFTUPLE_GET_ITEM(_args, 0);
	if (size == 2) {
		third = KAFTUPLE_GET_ITEM(_args, 1);
	}

	return (*func)(other, _self, third);
}


static KafObject* wrap_unaryFunc(KafObject* _self,
	KafObject* _args, void* _wrapped) { // 8899
	UnaryFunc func = (UnaryFunc)_wrapped;

	if (!check_numArgs(_args, 0))
		return nullptr;
	return (*func)(_self);
}

static KafObject* wrap_call(KafObject* _self, KafObject* _args,
	void* _wrapped, KafObject* _kwds) { // 9169
	TernaryFunc func = (TernaryFunc)_wrapped;

	return (*func)(_self, _args, _kwds);
}

static KafObject* wrap_init(KafObject* _self, KafObject* _args,
	void* _wrapped, KafObject* _kwds) { // 9220
	InitProc func = (InitProc)_wrapped;

	if (func(_self, _args, _kwds) < 0)
		return nullptr;
	return KAF_NONE;
}


static KafObject* tpNew_wrapper(KafObject* _self,
	KafObject* _args, KafObject* _kwds) { // 9230
	KafTypeObject* staticbase{};
	KafObject* arg0{}, * res{};

	if (_self == nullptr or !KAFTYPE_CHECK(_self)) {
		kafErr_format(_kafExcSystemError_,
			"__جديد__() مستدعى مع ليس-نوع 'هذا'");
		return nullptr;
	}
	KafTypeObject* type = (KafTypeObject*)_self;

	if (!KAFTUPLE_CHECK(_args) or KAFTUPLE_GET_SIZE(_args) < 1) {
		kafErr_format(_kafExcTypeError_,
			"%s.__جديد__(): لم يتم تمرير معاملات كافية",
			type->name);
		return nullptr;
	}
	arg0 = KAFTUPLE_GET_ITEM(_args, 0);
	if (!KAFTYPE_CHECK(arg0)) {
		//kafErr_format(_kafExcTypeError_,
		//	"%s.__new__(X): X is not a type object (%s)",
		//	type->name,
		//	KAF_TYPE(arg0)->name);
		return nullptr;
	}
	KafTypeObject* subtype = (KafTypeObject*)arg0;

	if (!kafType_isSubType(subtype, type)) {
		//kafErr_format(_kafExcTypeError_,
		//	"%s.__new__(%s): %s is not a subtype of %s",
		//	type->name,
		//	subtype->name,
		//	subtype->name,
		//	type->name);
		return nullptr;
	}

	staticbase = subtype;
	while (staticbase and (staticbase->new_ == slot_tpNew))
		staticbase = staticbase->base;
	if (staticbase and staticbase->new_ != type->new_) {
		//kafErr_format(_kafExcTypeError_,
		//	"%s.__new__(%s) is not safe, use %s.__new__()",
		//	type->name, subtype->name, staticbase->name);
		return nullptr;
	}

	_args = kafTuple_getSlice(_args, 1, KAFTUPLE_GET_SIZE(_args));
	if (_args == nullptr)
		return nullptr;
	res = type->new_(subtype, _args, _kwds);
	KAF_DECREF(_args);
	return res;
}



static KafMethodDef _tpNewMethodDef_[] = { // 9294
	{"__جديد__", KAF_CPPFUNCTION_CAST(tpNew_wrapper), METHOD_VARARGS | METHOD_KEYWORDS},
    {0}
};



static KafIntT add_tpNewWrapper(KafTypeObject* _type) { // 9302
	KafObject* dict = lookup_tpDict(_type);
	KafIntT r_ = kafDict_contains(dict, &KAF_STR(__new__));
	if (r_ > 0) {
		return 0;
	}
	if (r_ < 0) {
		return -1;
	}

	KafObject* func = KAFCPPFUNCTION_NEWEX(_tpNewMethodDef_, (KafObject*)_type, nullptr);
	if (func == nullptr) {
		return -1;
	}
	r_ = kafDict_setItem(dict, &KAF_STR(__new__), func);
	KAF_DECREF(func);
	return r_;
}


// 9460
#define SLOT0(_funcName, _dunder) \
static KafObject * \
_funcName(KafObject *self) \
{ \
    KafObject* stack[1] = {self}; \
    return vectorcall_method(&KAF_STR(_dunder), stack, 1); \
}


static KafIntT method_isOverloaded(KafObject* _left,
	KafObject* _right, KafObject* _name) { // 9463
	KafObject* a{}, * b{};
	KafIntT ok{};

	if (kafObject_getOptionalAttr((KafObject*)(KAF_TYPE(_right)), _name, &b) < 0) {
		return -1;
	}
	if (b == nullptr) {
		/* If right doesn't have it, it's not overloaded */
		return 0;
	}

	if (kafObject_getOptionalAttr((KafObject*)(KAF_TYPE(_left)), _name, &a) < 0) {
		KAF_DECREF(b);
		return -1;
	}
	if (a == nullptr) {
		KAF_DECREF(b);
		/* If right has it but left doesn't, it's overloaded */
		return 1;
	}

	ok = kafObject_richCompareBool(a, b, KAF_NE);
	KAF_DECREF(a);
	KAF_DECREF(b);
	return ok;
}

// 9494
#define SLOT1BINFULL(_funcName, _testFunc, _slotName, _dunder, _rdunder) \
static KafObject * \
_funcName(KafObject *self, KafObject *other) \
{ \
    KafObject* stack[2]{}; \
    KafThread *tstate = _kafThread_get(); \
    KafIntT do_other = !KAF_IS_TYPE(self, KAF_TYPE(other)) and \
        KAF_TYPE(other)->asNumber != nullptr and \
        KAF_TYPE(other)->asNumber->_slotName == _testFunc; \
    if (KAF_TYPE(self)->asNumber != nullptr and \
        KAF_TYPE(self)->asNumber->_slotName == _testFunc) { \
        KafObject *r{}; \
        if (do_other and kafType_isSubType(KAF_TYPE(other), KAF_TYPE(self))) { \
            KafIntT ok = method_isOverloaded(self, other, &KAF_STR(_rdunder)); \
            if (ok < 0) { \
                return nullptr; \
            } \
            if (ok) { \
                stack[0] = other; \
                stack[1] = self; \
                r = vectorcall_maybe(tstate, &KAF_STR(_rdunder), stack, 2); \
                if (r != KAF_NOTIMPLEMENTED) \
                    return r; \
                KAF_DECREF(r); \
                do_other = 0; \
            } \
        } \
        stack[0] = self; \
        stack[1] = other; \
        r = vectorcall_maybe(tstate, &KAF_STR(_dunder), stack, 2); \
        if (r != KAF_NOTIMPLEMENTED or \
            KAF_IS_TYPE(other, KAF_TYPE(self))) \
            return r; \
        KAF_DECREF(r); \
    } \
    if (do_other) { \
        stack[0] = other; \
        stack[1] = self; \
        return vectorcall_maybe(tstate, &KAF_STR(_rdunder), stack, 2); \
    } \
    return KAF_NOTIMPLEMENTED; \
}

// 9537
#define SLOT1BIN(_funcName, _slotName, _dunder, _rdunder) \
    SLOT1BINFULL(_funcName, _funcName, _slotName, _dunder, _rdunder)



SLOT1BIN(slot_nbAdd, add_, __add__, __radd__) // 9684
SLOT1BIN(slot_nbSubtract, subtract, __sub__, __rsub__)
SLOT1BIN(slot_nbMultiply, multiply, __mul__, __rmul__)


static KafObject* slot_nbPower(KafObject*, KafObject*, KafObject*); // 9691

SLOT1BINFULL(slot_nbPowerBinary, slot_nbPower, power, __pow__, __rpow__)

static KafObject* slot_nbPower(KafObject* _self,
	KafObject* _other, KafObject* _modulus) { // 9695
	if (_modulus == KAF_NONE)
		return slot_nbPowerBinary(_self, _other);
	if (KAF_TYPE(_self)->asNumber != nullptr and
		KAF_TYPE(_self)->asNumber->power == slot_nbPower) {
		KafObject* stack[3] = {_self, _other, _modulus};
		return vectorcall_method(&KAF_STR(__pow__), stack, 3);
	}
	KAF_RETURN_NOTIMPLEMENTED;
}


SLOT0(slot_nbNegative, __neg__) // 9711
SLOT0(slot_nbAbsolute, __abs__) // 9713




static KafObject* slot_tpRepr(KafObject* self) { // 9808
	KafObject* func{}, * res{};
	KafIntT unbound{};

	func = lookup_maybeMethod(self, &KAF_STR(__repr__), &unbound);
	if (func != nullptr) {
		res = call_unboundNoArg(unbound, func, self);
		KAF_DECREF(func);
		return res;
	}
	kafErr_clear();
	return kafUStr_fromFormat("<كائن %s في %p>",
		KAF_TYPE(self)->name, self);
}


static KafObject* slot_tpCall(KafObject* self, KafObject* args,
	KafObject* kwds) { // 9740
	KafThread* thread = _kafThread_get();
	KafIntT unbound{};

	KafObject* meth = lookup_method(self, &KAF_STR(__call__), &unbound);
	if (meth == nullptr) {
		return nullptr;
	}

	KafObject* res{};
	if (unbound) {
		res = _kafObject_callPrepend(thread, meth, self, args, kwds);
	}
	else {
		res = _kafObject_call(thread, meth, args, kwds);
	}

	KAF_DECREF(meth);
	return res;
}



static KafIntT slot_tpInit(KafObject* _self,
	KafObject* _args, KafObject* _kwds) { // 9986
	KafThread* tstate = _kafThread_get();

	KafIntT unbound{};
	KafObject* meth = lookup_method(_self, &KAF_STR(__init__), &unbound);
	if (meth == nullptr) {
		return -1;
	}

	KafObject* res{};
	if (unbound) {
		res = _kafObject_callPrepend(tstate, meth, _self, _args, _kwds);
	}
	else {
		res = _kafObject_call(tstate, meth, _args, _kwds);
	}
	KAF_DECREF(meth);
	if (res == nullptr)
		return -1;
	if (res != KAF_NONE) {
		kafErr_format(_kafExcTypeError_,
			"__تهيئة__() يجب أن يرجع عدم, وليس '%.200s'",
			KAF_TYPE(res)->name);
		KAF_DECREF(res);
		return -1;
	}
	KAF_DECREF(res);
	return 0;
}


static KafObject* slot_tpNew(KafTypeObject* _type,
	KafObject* _args, KafObject* _kwds) { // 10018
	KafThread* thread = _kafThread_get();
	KafObject* func{}, * result{};

	func = kafObject_getAttr((KafObject*)_type, &KAF_STR(__new__));
	if (func == nullptr) {
		return nullptr;
	}

	result = _kafObject_callPrepend(thread, func, (KafObject*)_type, _args, _kwds);
	KAF_DECREF(func);
	return result;
}


#undef TPSLOT
#undef FLSLOT
#undef BUFSLOT
#undef AMSLOT
#undef ETSLOT
#undef SQSLOT
#undef MPSLOT
#undef NBSLOT
#undef UNSLOT
#undef IBSLOT
#undef BINSLOT
#undef RBINSLOT

// 10512
#define TPSLOT(_name, _slot, _function, _wrapper, _doc) \
    {.name = #_name, .offset = offsetof(KafTypeObject, _slot), .function = (void *)(_function), .wrapper = _wrapper, \
     .doc = KAFDOC_STR(_doc), .nameStrObj = &KAF_STR(_name)}
#define FLSLOT(_name, _slot, _function, _wrapper, _doc, _flags) \
    {.name = #_name, .offset = offsetof(KafTypeObject, _slot), .function = (void *)(_function), .wrapper = _wrapper, \
     .doc = nullptr, .flags = _flags, .nameStrObj = &KAF_STR(_name) }
#define ETSLOT(_name, _slot, _function, _wrapper, _doc) \
    {.name = #_name, .offset = offsetof(KafHeapTypeObject, _slot), .function = (void *)(_function), .wrapper = _wrapper, \
     .doc = KAFDOC_STR(_doc), .nameStrObj = &KAF_STR(_name) }
#define NBSLOT(_name, _slot, _function, _wrapper, _doc) \
    ETSLOT(_name, number._slot, _function, _wrapper, _doc)
#define UNSLOT(_name, _slot, _function, _wrapper, _doc) \
    ETSLOT(_name, number._slot, _function, _wrapper, \
           #_name "(هذا, /)\n--\n\n" _doc)
#define BINSLOT(_name, _slot, _function, _doc) \
    ETSLOT(_name, number._slot, _function, wrap_binaryFuncL, \
           nullptr)
#define RBINSLOT(_name, _slot, _function, _doc) \
    ETSLOT(_name, number._slot, _function, wrap_binaryFuncR, \
           nullptr)

static KafTypeSlotDef _slotDefs_[] = { // 10550
	TPSLOT(__repr__, repr, slot_tpRepr, wrap_unaryFunc, nullptr),
	FLSLOT(__call__, call, slot_tpCall, (WrapperFunc)(void(*)(void))wrap_call,
		nullptr, KAFWRAPPERFLAG_KEYWORDS),
	FLSLOT(__init__, init, slot_tpInit, (WrapperFunc)(void(*)(void))wrap_init,
		   nullptr, KAFWRAPPERFLAG_KEYWORDS),
	TPSLOT(__new__, new_, slot_tpNew, nullptr,
		"__جديد__(نوع, /, *وسيطات, **وسيطات_مفتاحية)\n--\n\n"
		"إنشاء وإرجاع طائن جديد."),


	BINSLOT(__add__, add_, slot_nbAdd, "+"),
	RBINSLOT(__radd__, add_, slot_nbAdd, "+"),
	BINSLOT(__sub__, subtract, slot_nbSubtract, "-"),
	RBINSLOT(__rsub__, subtract, slot_nbSubtract, "-"),
	BINSLOT(__mul__, multiply, slot_nbMultiply, "*"),
	RBINSLOT(__rmul__, multiply, slot_nbMultiply, "*"),
	NBSLOT(__pow__, power, slot_nbPower, wrap_ternaryFunc,
		"__اس__"),
	NBSLOT(__rpow__, power, slot_nbPower, wrap_ternaryFuncR,
		"__اس_ع__"),
	UNSLOT(__neg__, negative, slot_nbNegative, wrap_unaryFunc, "-هذا"),
	UNSLOT(__abs__, absolute, slot_nbAbsolute, wrap_unaryFunc,
		"مطلق(هذا)"),
	{nullptr}
};



static void** slot_ptr(KafTypeObject* type, KafIntT ioffset) { // 10618
	char* ptr{};
	long offset = ioffset;

	if ((KafUSizeT)offset >= offsetof(KafHeapTypeObject, buffer)) {
		ptr = (char*)type->asBuffer;
		offset -= offsetof(KafHeapTypeObject, buffer);
	}
	else if ((KafUSizeT)offset >= offsetof(KafHeapTypeObject, sequence)) {
		ptr = (char*)type->asSequence;
		offset -= offsetof(KafHeapTypeObject, sequence);
	}
	else if ((KafUSizeT)offset >= offsetof(KafHeapTypeObject, mapping)) {
		ptr = (char*)type->asMapping;
		offset -= offsetof(KafHeapTypeObject, mapping);
	}
	else if ((KafUSizeT)offset >= offsetof(KafHeapTypeObject, number)) {
		ptr = (char*)type->asNumber;
		offset -= offsetof(KafHeapTypeObject, number);
	}
	//else if ((KafUSizeT)offset >= offsetof(KafHeapTypeObject, async)) {
	//	ptr = (char*)type->asAsync;
	//	offset -= offsetof(KafHeapTypeObject, async);
	//}
	else {
		ptr = (char*)type;
	}
	if (ptr != nullptr)
		ptr += offset;
	return (void**)ptr;
}

static void** resolve_slotDups(KafTypeObject* type, KafObject* name) { // 10657
	KafInterpreter* interp = _kafInterpreter_get();
#define pname KAF_INTERP_CACHED_OBJECT(interp, typeSlotsPname)
#define ptrs KAF_INTERP_CACHED_OBJECT(interp, typeSlotsPtrs)
	KafTypeSlotDef* p{}, ** pp{};
	void** res{}, ** ptr{};

	if (pname != name) {
		/* Collect all slotdefs that match name into ptrs. */
		pname = name;
		pp = ptrs;
		for (p = _slotDefs_; p->nameStrObj; p++) {
			if (p->nameStrObj == name)
				*pp++ = p;
		}
		*pp = nullptr;
	}

	res = nullptr;
	for (pp = ptrs; *pp; pp++) {
		ptr = slot_ptr(type, (*pp)->offset);
		if (ptr == nullptr or *ptr == nullptr)
			continue;
		if (res != nullptr)
			return nullptr;
		res = ptr;
	}
	return res;
#undef pname
#undef ptrs
}

static KafTypeSlotDef* update_oneSlot(KafTypeObject* type, KafTypeSlotDef* p) { // 10752
	KafObject* descr{};
	KafWrapperDescrObject* d{};

	void* specific = nullptr;

	void* generic = nullptr;

	int use_generic = 0;

	int offset = p->offset;
	KafIntT error{};
	void** ptr = slot_ptr(type, offset);

	if (ptr == nullptr) {
		do {
			++p;
		}
		while (p->offset == offset);
		return p;
	}
	do {
		descr = findName_inMro(type, p->nameStrObj, &error);
		if (descr == nullptr) {
			if (error == -1) {
				kafErr_clear();
			}
			if (ptr == (void**)&type->iterNext) {
				specific = (void*)_kafObject_nextNotImplemented;
			}
			continue;
		}
		if (KAF_IS_TYPE(descr, &_kafWrapperDescrType_) and
			((KafWrapperDescrObject*)descr)->base->nameStrObj == p->nameStrObj) {
			void** tptr = resolve_slotDups(type, p->nameStrObj);
			if (tptr == nullptr or tptr == ptr)
				generic = p->function;
			d = (KafWrapperDescrObject*)descr;
			if ((specific == nullptr or specific == d->wrapped) and
				d->base->wrapper == p->wrapper and
				isSubType_withMro(lookup_tpMro(type), type, KAFDESCR_TYPE(d))) {
				specific = d->wrapped;
			}
			else {
				use_generic = 1;
			}
		}
		else if (KAF_IS_TYPE(descr, &_kafCPPFunctionType_) and
			KAFCPPFUNCTION_GET_FUNCTION(descr) ==
			KAF_CPPFUNCTION_CAST(tpNew_wrapper) and
			ptr == (void**)&type->new_) {
			specific = (void*)type->new_;
		}
		else if (descr == KAF_NONE and
			ptr == (void**)&type->hash) {
			specific = (void*)kafObject_hashNotImplemented;
		}
		else {
			use_generic = 1;
			generic = p->function;
			if (p->function == slot_tpCall) {
				type->flags &= ~KAF_TPFLAGS_HAVE_VECTORCALL;
			}
		}
		KAF_DECREF(descr);
	}
	while ((++p)->offset == offset);
	if (specific && !use_generic)
		*ptr = specific;
	else
		*ptr = generic;
	return p;
}


static void fixup_slotDispatchers(KafTypeObject* _type) { // 10920
	BEGIN_TYPE_LOCK();

	for (KafTypeSlotDef* p = _slotDefs_; p->name; ) {
		p = update_oneSlot(_type, p);
	}

	END_TYPE_LOCK();
}


static KafIntT typeNew_setNames(KafTypeObject* _type) { // 10973
	KafObject* dict = lookup_tpDict(_type);
	KafObject* names_to_set = kafDict_copy(dict);
	if (names_to_set == nullptr) {
		return -1;
	}

	KafSizeT i = 0;
	KafObject* key{}, * value{};
	while (kafDict_next(names_to_set, &i, &key, &value)) {
		KafObject* set_name = _kafObject_lookupSpecial(value,
			&KAF_ID(__setName__));
		if (set_name == nullptr) {
			if (kafErr_occurred()) {
				goto error;
			}
			continue;
		}

		KafObject* res = kafObject_callFunctionObjArgs(set_name, _type, key, nullptr);
		KAF_DECREF(set_name);

		if (res == nullptr) {
			//_kafErr_formatNote(
			//	"Error calling __set_name__ on '%.100s' instance %R "
			//	"in '%.100s'",
			//	KAF_TYPE(value)->name, key, type->name);
			goto error;
		}
		else {
			KAF_DECREF(res);
		}
	}

	KAF_DECREF(names_to_set);
	return 0;

error:
	KAF_DECREF(names_to_set);
	return -1;
}



static KafIntT typeNew_initSubclass(KafTypeObject* _type, KafObject* _kwds) { // 11019
	KafObject* args[2] = { (KafObject*)_type, (KafObject*)_type };
	KafObject* super = kafObject_vectorCall((KafObject*)&_kafSuperType_,
		args, 2, nullptr);
	if (super == nullptr) {
		return -1;
	}

	KafObject* func = kafObject_getAttr(super, &KAF_ID(__initSubclass__));
	KAF_DECREF(super);
	if (func == nullptr) {
		return -1;
	}

	KafObject* result = kafObject_vectorCallDict(func, nullptr, 0, _kwds);
	KAF_DECREF(func);
	if (result == nullptr) {
		return -1;
	}

	KAF_DECREF(result);
	return 0;
}



static KafIntT slot_inherited(KafTypeObject* _type,
	KafTypeSlotDef* _slotdef, void** _slot) { // 11171
	void** slotBase = slot_ptr(_type->base, _slotdef->offset);
	if (slotBase == nullptr or *_slot != *slotBase) {
		return 0;
	}

	/* Some slots are inherited in pairs. */
	if (_slot == (void*)&_type->hash) {
		return (_type->richCompare == _type->base->richCompare);
	}
	else if (_slot == (void*)&_type->richCompare) {
		return (_type->hash == _type->base->hash);
	}

	return 1;
}


static KafIntT add_operators(KafTypeObject* _type) { // 11134
	KafObject* dict = lookup_tpDict(_type);
	KafTypeSlotDef* p{};
	KafObject* descr{};
	void** ptr{};


	for (p = _slotDefs_; p->name; p++) {
		if (p->wrapper == nullptr)
			continue;
		ptr = slot_ptr(_type, p->offset);
		if (!ptr or !*ptr)
			continue;
		if (_type->flags & KAF_TPFLAGS_STATIC_BUILTIN
			and _type->base != nullptr
			and slot_inherited(_type, p, ptr)) {
			continue;
		}
		KafIntT r = kafDict_contains(dict, p->nameStrObj);
		if (r > 0)
			continue;
		if (r < 0) {
			return -1;
		}
		if (*ptr == (void*)kafObject_hashNotImplemented) {
			if (kafDict_setItem(dict, p->nameStrObj, KAF_NONE) < 0)
				return -1;
		}
		else {
			descr = kafDescr_newWrapper(_type, p, *ptr);
			if (descr == nullptr)
				return -1;
			if (kafDict_setItem(dict, p->nameStrObj, descr) < 0) {
				KAF_DECREF(descr);
				return -1;
			}
			KAF_DECREF(descr);
		}
	}
	return 0;
}


class SuperObject { // 11183
public:
	KAFOBJECT_HEAD{};
	KafTypeObject* type{};
	KafObject* obj{};
	KafTypeObject* objType{};
};



static void super_dealloc(KafObject* self) { // 11200
	SuperObject* su = (SuperObject*)self;

	KAFOBJECT_GC_UNTRACK(self);
	KAF_XDECREF(su->obj);
	KAF_XDECREF(su->type);
	KAF_XDECREF(su->objType);
	KAF_TYPE(self)->free(self);
}

static KafObject* _super_lookupDescr(KafTypeObject* _suType,
	KafTypeObject* _suObjType, KafObject* _name) { // 11232
	KafObject* mro{}, * res{};
	KafSizeT i{}, n{};

	BEGIN_TYPE_LOCK();
	mro = lookup_tpMro(_suObjType);
	KAF_XINCREF(mro);
	END_TYPE_LOCK();

	if (mro == nullptr)
		return nullptr;

	n = KAFTUPLE_GET_SIZE(mro);

	for (i = 0; i + 1 < n; i++) {
		if ((KafObject*)(_suType) == KAFTUPLE_GET_ITEM(mro, i))
			break;
	}
	i++;  /* skip su->type (if any)  */
	if (i >= n) {
		KAF_DECREF(mro);
		return nullptr;
	}

	do {
		KafObject* obj = KAFTUPLE_GET_ITEM(mro, i);
		KafObject* dict = lookup_tpDict(KAFTYPE_CAST(obj));

		if (kafDict_getItemRef(dict, _name, &res) != 0) {
			KAF_DECREF(mro);
			return res;
		}

		i++;
	}
	while (i < n);
	KAF_DECREF(mro);
	return nullptr;
}


static KafObject* do_superLookup(SuperObject* _su, KafTypeObject* _suType,
	KafObject* _suObj, KafTypeObject* _suObjType,
	KafObject* _name, KafIntT* _method) { // 11283
	KafObject* res{};
	KafIntT temp_su = 0;

	if (_suObjType == nullptr) {
		goto skip;
	}

	res = _super_lookupDescr(_suType, _suObjType, _name);
	if (res != nullptr) {
		if (_method and _kafType_hasFeature(KAF_TYPE(res), KAF_TPFLAGS_METHOD_DESCRIPTOR)) {
			*_method = 1;
		}
		else {
			DescrGetFunc f = KAF_TYPE(res)->descrGet;
			if (f != nullptr) {
				KafObject* res2{};
				res2 = f(res,
					(_suObj == (KafObject*)_suObjType) ? nullptr : _suObj,
					(KafObject*)_suObjType);
				KAF_SETREF(res, res2);
			}
		}

		return res;
	}
	else if (kafErr_occurred()) {
		return nullptr;
	}

skip:
	if (_su == nullptr) {
		KafObject* args[] = { (KafObject*)_suType, _suObj };
		_su = (SuperObject*)kafObject_vectorCall((KafObject*)&_kafSuperType_, args, 2, nullptr);
		if (_su == nullptr) {
			return nullptr;
		}
		temp_su = 1;
	}
	res = kafObject_genericGetAttr((KafObject*)_su, _name);
	if (temp_su) {
		KAF_DECREF(_su);
	}
	return res;
}


static KafObject* super_getAttro(KafObject* self, KafObject* name) { // 11334
	SuperObject* su = (SuperObject*)self;
	if (KAFUSTR_CHECK(name) and
		KAFUSTR_GET_LENGTH(name) == 9 and
		_kafUStr_equal(name, &KAF_ID(__class__)))
		return kafObject_genericGetAttr(self, name);

	return do_superLookup(su, su->type, su->obj, su->objType, name, nullptr);
}


static KafTypeObject* super_check(KafTypeObject* type, KafObject* obj) { // 11349
	if (KAFTYPE_CHECK(obj) and kafType_isSubType((KafTypeObject*)obj, type)) {
		return (KafTypeObject*)KAF_NEWREF(obj);
	}

	/* Normal case */
	if (kafType_isSubType(KAF_TYPE(obj), type)) {
		return (KafTypeObject*)KAF_NEWREF(KAF_TYPE(obj));
	}
	else {
		/* Try the slow way */
		KafObject* class_attr{};

		if (kafObject_getOptionalAttr(obj, &KAF_ID(__class__), &class_attr) < 0) {
			return nullptr;
		}
		if (class_attr != nullptr and
			KAFTYPE_CHECK(class_attr) and
			(KafTypeObject*)class_attr != KAF_TYPE(obj)) {
			KafIntT ok = kafType_isSubType(
				(KafTypeObject*)class_attr, type);
			if (ok) {
				return (KafTypeObject*)class_attr;
			}
		}
		KAF_XDECREF(class_attr);
	}

	const char* type_or_instance{}, * obj_str{};

	if (KAFTYPE_CHECK(obj)) {
		type_or_instance = "نوع"; //* kaf
		obj_str = ((KafTypeObject*)obj)->name;
	}
	else {
		type_or_instance = "نسخة_من"; //* kaf
		obj_str = KAF_TYPE(obj)->name;
	}

	//kafErr_format(_kafExcTypeError_,
	//	"super(type, obj): obj (%s %.200s) is not "
	//	"an instance or subtype of type (%.200s).",
	//	type_or_instance, obj_str, type->name);

	return nullptr;
}


static KafIntT super_initWithoutArgs(KafInterpreterFrame* _cframe,
	KafTypeObject** _typeP, KafObject** _objP) { // 11460

	KafCodeObject* co = _kafFrame_getCode(_cframe);
	if (co->argCount == 0) {
		kafErr_setString(_kafExcRuntimeError_,
			"اصل(): بدون تمرير معاملات");
		return -1;
	}

	KafObject* firstarg = kafStackRef_asKafObjectBorrow(_kafFrame_getLocalsArray(_cframe)[0]);
	// The first argument might be a cell.
	if (firstarg != nullptr and (_kafLocals_getKind(co->localsPlusKinds, 0) & CO_FAST_CELL)) {
		if (KAFINTERPRETERFRAME_LASTI(_cframe) >= 0) {
			firstarg = KAFCELL_GET(firstarg);
		}
	}
	if (firstarg == nullptr) {
		kafErr_setString(_kafExcRuntimeError_,
			"اصل(): المعامل[0] محذوف");
		return -1;
	}

	// Look for __class__ in the free vars.
	KafTypeObject* type = nullptr;
	KafIntT i = kafUnstableCode_getFirstFree(co);
	for (; i < co->nLocalsPlus; i++) {
		KafObject* name = KAFTUPLE_GET_ITEM(co->localsPlusNames, i);
		if (_kafUStr_equal(name, &KAF_ID(__class__))) {
			KafObject* cell = kafStackRef_asKafObjectBorrow(_kafFrame_getLocalsArray(_cframe)[i]);
			if (cell == nullptr or !KAFCELL_CHECK(cell)) {
				kafErr_setString(_kafExcRuntimeError_,
					"اصل(): خلية __صنف__ غير فعالة");
				return -1;
			}
			type = (KafTypeObject*)KAFCELL_GET(cell);
			if (type == nullptr) {
				kafErr_setString(_kafExcRuntimeError_,
					"اصل(): خلية __صنف__ فارغة");
				return -1;
			}
			if (!KAFTYPE_CHECK(type)) {
				kafErr_format(_kafExcRuntimeError_,
					"اصل(): __صنف__ ليس نوع (%s)",
					KAF_TYPE(type)->name);
				return -1;
			}
			break;
		}
	}
	if (type == nullptr) {
		kafErr_setString(_kafExcRuntimeError_,
			"اصل(): خلية __صنف__ غير موجودة");
		return -1;
	}

	*_typeP = type;
	*_objP = firstarg;
	return 0;
}


static KafIntT super_initImpl(KafObject* self, KafTypeObject* type, KafObject* obj); // 11672

static KafIntT super_init(KafObject* self,
	KafObject* args, KafObject* kwds) { // 11674
	KafTypeObject* type = nullptr;
	KafObject* obj = nullptr;

	if (!_KAFARG_NOKEYWORDS("اصل", kwds))
		return -1;
	if (!kafArg_parseTuple(args, "|O!O:اصل", &_kafTypeType_, &type, &obj))
		return -1;
	if (super_initImpl(self, type, obj) < 0) {
		return -1;
	}
	return 0;
}

static inline KafIntT super_initImpl(KafObject* self,
	KafTypeObject* type, KafObject* obj) { // 11690
	SuperObject* su = (SuperObject*)self;
	KafTypeObject* obj_type = nullptr;
	if (type == nullptr) {
		/* Call super(), without args -- fill in from __class__
		   and first local variable on the stack. */
		KafThread* tstate = _kafThread_get();
		KafInterpreterFrame* frame = _kafThreadState_getFrame(tstate);
		if (frame == nullptr) {
			kafErr_setString(_kafExcRuntimeError_,
				"اصل(): الإطار الحالي مفقود");
			return -1;
		}
		KafIntT res = super_initWithoutArgs(frame, &type, &obj);

		if (res < 0) {
			return -1;
		}
	}

	if (obj == KAF_NONE)
		obj = nullptr;
	if (obj != nullptr) {
		obj_type = super_check(type, obj);
		if (obj_type == nullptr)
			return -1;
		KAF_INCREF(obj);
	}
	KAF_XSETREF(su->type, (KafTypeObject*)KAF_NEWREF(type));
	KAF_XSETREF(su->obj, obj);
	KAF_XSETREF(su->objType, obj_type);
	return 0;
}



static KafObject* super_vectorCall(KafObject* self, KafObject* const* args,
	KafUSizeT nargsf, KafObject* kwnames) { // 11611
	if (!_KAFARG_NOKWNAMES("اصل", kwnames)) {
		return nullptr;
	}
	KafSizeT nargs = KAFVECTORCALL_NARGS(nargsf);
	if (!_KAFARG_CHECKPOSITIONAL("اصل()", nargs, 0, 2)) {
		return nullptr;
	}
	KafTypeObject* type = nullptr;
	KafObject* obj = nullptr;
	KafTypeObject* self_type = (KafTypeObject*)self;
	KafObject* su = self_type->alloc(self_type, 0);
	if (su == nullptr) {
		return nullptr;
	}
	// 1 or 2 argument form super().
	if (nargs != 0) {
		KafObject* arg0 = args[0];
		if (!KAFTYPE_CHECK(arg0)) {
			//kafErr_format(_kafExcTypeError_,
			//	"super() argument 1 must be a type, not %.200s", KAF_TYPE(arg0)->name);
			goto fail;
		}
		type = (KafTypeObject*)arg0;
	}
	if (nargs == 2) {
		obj = args[1];
	}
	if (super_initImpl(su, type, obj) < 0) {
		goto fail;
	}
	return su;
fail:
	KAF_DECREF(su);
	return nullptr;
}



KafTypeObject _kafSuperType_ = { // 11652
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "اصل",
	.basicSize = sizeof(SuperObject),
	/* methods */
	.dealloc = super_dealloc,
	//.repr = super_repr,
	.getAttro = super_getAttro,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
		KAF_TPFLAGS_BASETYPE,
	.init = super_init,
	.alloc = kafType_genericAlloc,
	//.new_ = kafType_genericNew,
	.free = kafObject_gcDel,
	.vectorCall = (VectorCallFunc)super_vectorCall,
};
