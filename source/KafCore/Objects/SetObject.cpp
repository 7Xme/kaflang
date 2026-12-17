#include "kaf.h"
#include "KafCore_ObjectAlloc.h"
#include "KafCore_Dict.h"
#include "KafCore_SetObject.h"

#include "StringLib/Equal.h"
#include "clinic/SetObject.cpp.h"

// was static but shows error
extern KafObject _dummyStruct_; // 59 //* kaf

#define DUMMY (&_dummyStruct_) // 61


#define LINEAR_PROBES 9 // 69

#define PERTURB_SHIFT 5 // 73

static SetEntry* set_lookKey(KafSetObject* _so, KafObject* _key, KafHashT _hash) { // 76
	SetEntry* table{};
	SetEntry* entry{};
	KafUSizeT perturb = _hash;
	KafUSizeT mask = _so->mask;
	KafUSizeT i_ = (KafUSizeT)_hash & mask; /* Unsigned for defined overflow behavior */
	KafIntT probes{};
	KafIntT cmp_{};

	while (1) {
		entry = &_so->table[i_];
		probes = (i_ + LINEAR_PROBES <= mask) ? LINEAR_PROBES : 0;
		do {
			if (entry->hash == 0 and entry->key == nullptr)
				return entry;
			if (entry->hash == _hash) {
				KafObject* startKey = entry->key;
				if (startKey == _key)
					return entry;
				if (KAFUSTR_CHECKEXACT(startKey)
					and KAFUSTR_CHECKEXACT(_key)
					and uStr_eq(startKey, _key))
					return entry;
				table = _so->table;
				KAF_INCREF(startKey);
				cmp_ = kafObject_richCompareBool(startKey, _key, KAF_EQ);
				KAF_DECREF(startKey);
				if (cmp_ < 0)
					return nullptr;
				if (table != _so->table or entry->key != startKey)
					return set_lookKey(_so, _key, _hash);
				if (cmp_ > 0)
					return entry;
				mask = _so->mask;
			}
			entry++;
		}
		while (probes--);
		perturb >>= PERTURB_SHIFT;
		i_ = (i_ * 5 + 1 + perturb) & mask;
	}
}

static KafIntT set_tableResize(KafSetObject*, KafSizeT); // 120

static KafIntT set_addEntry(KafSetObject* _so, KafObject* _key, KafHashT _hash) { // 123
	SetEntry* table{};
	SetEntry* freesLot{};
	SetEntry* entry{};
	KafUSizeT perturb{};
	KafUSizeT mask{};
	KafUSizeT i_{};                       /* Unsigned for defined overflow behavior */
	KafIntT probes{};
	KafIntT cmp_{};

	KAF_INCREF(_key);

restart:

	mask = _so->mask;
	i_ = (KafUSizeT)_hash & mask;
	freesLot = nullptr;
	perturb = _hash;

	while (1) {
		entry = &_so->table[i_];
		probes = (i_ + LINEAR_PROBES <= mask) ? LINEAR_PROBES : 0;
		do {
			if (entry->hash == 0 and entry->key == nullptr)
				goto foundUnusedOrDummy;
			if (entry->hash == _hash) {
				KafObject* startKey = entry->key;
				if (startKey == _key)
					goto foundActive;
				if (KAFUSTR_CHECKEXACT(startKey)
					and KAFUSTR_CHECKEXACT(_key) and uStr_eq(startKey, _key))
					goto foundActive;
				table = _so->table;
				KAF_INCREF(startKey);
				cmp_ = kafObject_richCompareBool(startKey, _key, KAF_EQ);
				KAF_DECREF(startKey);
				if (cmp_ > 0)
					goto foundActive;
				if (cmp_ < 0)
					goto comparisonError;
				if (table != _so->table or entry->key != startKey)
					goto restart;
				mask = _so->mask;
			}
			else if (entry->hash == -1) {
				freesLot = entry;
			}
			entry++;
		}
		while (probes--);
		perturb >>= PERTURB_SHIFT;
		i_ = (i_ * 5 + 1 + perturb) & mask;
	}

foundUnusedOrDummy:
	if (freesLot == nullptr)
		goto foundUnused;
	kafAtomic_storeSizeRelaxed(&_so->used, _so->used + 1);
	freesLot->key = _key;
	freesLot->hash = _hash;
	return 0;

foundUnused:
	_so->fill++;
	kafAtomic_storeSizeRelaxed(&_so->used, _so->used + 1);
	entry->key = _key;
	entry->hash = _hash;
	if ((KafUSizeT)_so->fill * 5 < mask * 3)
		return 0;
	return set_tableResize(_so, _so->used > 50000 ? _so->used * 2 : _so->used * 4);

foundActive:
	KAF_DECREF(_key);
	return 0;

comparisonError:
	KAF_DECREF(_key);
	return -1;
}

static void set_insertClean(SetEntry* _table, KafUSizeT _mask,
	KafObject* _key, KafHashT _hash) { // 218
	SetEntry* entry{};
	KafUSizeT perturb = _hash;
	KafUSizeT i_ = (KafUSizeT)_hash & _mask;
	KafUSizeT j_{};

	while (1) {
		entry = &_table[i_];
		if (entry->key == nullptr)
			goto foundNull;
		if (i_ + LINEAR_PROBES <= _mask) {
			for (j_ = 0; j_ < LINEAR_PROBES; j_++) {
				entry++;
				if (entry->key == nullptr)
					goto foundNull;
			}
		}
		perturb >>= PERTURB_SHIFT;
		i_ = (i_ * 5 + 1 + perturb) & _mask;
	}
foundNull:
	entry->key = _key;
	entry->hash = _hash;
}

static KafIntT set_tableResize(KafSetObject* _so, KafSizeT _minUsed) { // 253
	SetEntry* oldTable{}, * newTable{}, * entry{};
	KafSizeT oldMask = _so->mask;
	KafUSizeT newMask{};
	KafIntT isOldTableMalloced{};
	SetEntry smallCopy[KAFSET_MINSIZE];


	/* Find the smallest table size > minused. */
	/* XXX speed-up with intrinsics */
	KafUSizeT newSize = KAFSET_MINSIZE;
	while (newSize <= (KafUSizeT)_minUsed) {
		newSize <<= 1; // The largest possible value is KAF_SIZET_MAX + 1.
	}

	/* Get space for a new table. */
	oldTable = _so->table;
	isOldTableMalloced = oldTable != _so->smallTable;

	if (newSize == KAFSET_MINSIZE) {
		/* A large table is shrinking, or we can't get any smaller. */
		newTable = _so->smallTable;
		if (newTable == oldTable) {
			if (_so->fill == _so->used) {
				return 0;
			}
			memcpy(smallCopy, oldTable, sizeof(smallCopy));
			oldTable = smallCopy;
		}
	}
	else {
		newTable = (SetEntry*)kafMem_dataAlloc(newSize * sizeof(SetEntry));
		if (newTable == nullptr) {
			//kafErr_noMemory();
			return -1;
		}
	}

	/* Make the set empty, using the new table. */
	memset(newTable, 0, sizeof(SetEntry) * newSize);
	_so->mask = newSize - 1;
	_so->table = newTable;

	/* Copy the data over; this is refcount-neutral for active entries;
	   dummy entries aren't copied over, of course */
	newMask = (KafUSizeT)_so->mask;
	if (_so->fill == _so->used) {
		for (entry = oldTable; entry <= oldTable + oldMask; entry++) {
			if (entry->key != nullptr) {
				set_insertClean(newTable, newMask, entry->key, entry->hash);
			}
		}
	}
	else {
		_so->fill = _so->used;
		for (entry = oldTable; entry <= oldTable + oldMask; entry++) {
			if (entry->key != nullptr and entry->key != DUMMY) {
				set_insertClean(newTable, newMask, entry->key, entry->hash);
			}
		}
	}

	if (isOldTableMalloced) kafMem_dataFree(oldTable);
	return 0;
}

static KafIntT set_containsEntry(KafSetObject* _so, KafObject* _key, KafHashT _hash) { // 333
	SetEntry* entry{};

	entry = set_lookKey(_so, _key, _hash);
	if (entry != nullptr)
		return entry->key != nullptr;
	return -1;
}

#define DISCARD_NOTFOUND 0
#define DISCARD_FOUND 1

static KafIntT set_discardEntry(KafSetObject* _so, KafObject* _key, KafHashT _hash) { // 347
	SetEntry* entry{};
	KafObject* oldKey{};

	entry = set_lookKey(_so, _key, _hash);
	if (entry == nullptr)
		return -1;
	if (entry->key == nullptr)
		return DISCARD_NOTFOUND;
	oldKey = entry->key;
	entry->key = DUMMY;
	entry->hash = -1;
	kafAtomic_storeSizeRelaxed(&_so->used, _so->used - 1);
	KAF_DECREF(oldKey);
	return DISCARD_FOUND;
}

static KafIntT set_addKey(KafSetObject* _so, KafObject* _key) { // 366
	KafHashT hash = kafObject_hashFast(_key);
	if (hash == -1) {
		return -1;
	}
	return set_addEntry(_so, _key, hash);
}

static KafIntT set_containsKey(KafSetObject* _so, KafObject* _key) { // 376
	KafHashT hash = kafObject_hashFast(_key);
	if (hash == -1) {
		return -1;
	}
	return set_containsEntry(_so, _key, hash);
}

static KafIntT set_discardKey(KafSetObject* _so, KafObject* _key) { // 386
	KafHashT hash = kafObject_hashFast(_key);
	if (hash == -1) {
		return -1;
	}
	return set_discardEntry(_so, _key, hash);
}



static KafIntT set_next(KafSetObject* so,
	KafSizeT* pos_ptr, SetEntry** entry_ptr) { // 468
	KafSizeT i{};
	KafSizeT mask{};
	SetEntry* entry{};

	i = *pos_ptr;
	mask = so->mask;
	entry = &so->table[i];
	while (i <= mask and (entry->key == nullptr or entry->key == DUMMY)) {
		i++;
		entry++;
	}
	*pos_ptr = i + 1;
	if (i > mask) return 0;
	*entry_ptr = entry;
	return 1;
}

static void set_dealloc(KafObject* _self) { // 492
	KafSetObject* so = KAFSET_CAST(_self);
	SetEntry* entry{};
	KafSizeT used = so->used;

	kafObject_gcUnTrack(so);
	KAF_TRASHCAN_BEGIN(so, set_dealloc);
	if (so->weakRefList != nullptr) kafObject_clearWeakRefs((KafObject*)so);

	for (entry = so->table; used > 0; entry++) {
		if (entry->key and entry->key != DUMMY) {
			used--;
			KAF_DECREF(entry->key);
		}
	}
	if (so->table != so->smallTable) kafMem_dataFree(so->table);
	KAF_TYPE(so)->free(so);
	KAF_TRASHCAN_END;
}


static KafObject * setRepr_lockHeld(KafSetObject *_so) { // 520
	KafObject *result=nullptr, *keys{}, * listrepr{}, * tmp{};
	KafIntT status = kaf_reprEnter((KafObject*)_so);

	if (status != 0) {
		if (status < 0)
			return nullptr;
		return kafUStr_fromFormat("%s(...)", KAF_TYPE(_so)->name);
	}

	/* shortcut for the empty set */
	if (!_so->used) {
		kaf_reprLeave((KafObject*)_so);
		return kafUStr_fromFormat("%s()", KAF_TYPE(_so)->name);
	}

	keys = kafSequence_list((KafObject *)_so);
	if (keys == nullptr)
		goto done;

	/* repr(keys)[1:-1] */
	listrepr = kafObject_repr(keys);
	KAF_DECREF(keys);
	if (listrepr == nullptr)
		goto done;
	tmp = kafUStr_subString(listrepr, 1, KAFUSTR_GET_LENGTH(listrepr)-1);
	KAF_DECREF(listrepr);
	if (tmp == nullptr)
		goto done;
	listrepr = tmp;

	if (!KAFSET_CHECKEXACT(_so))
		result = kafUStr_fromFormat("%s({%U})",
			KAF_TYPE(_so)->name,
			listrepr);
	else
		result = kafUStr_fromFormat("{%U}", listrepr);
	KAF_DECREF(listrepr);
done:
	kaf_reprLeave((KafObject*)_so);
	return result;
}

static KafObject* set_repr(KafObject *_self) { // 565
	KafSetObject *so = KAFSET_CAST(_self);
	KafObject* result{};
	KAF_BEGIN_CRITICAL_SECTION(so);
	result = setRepr_lockHeld(so);
	KAF_END_CRITICAL_SECTION();
	return result;
}

static KafSizeT set_len(KafObject* _self) { // 571
	KafSetObject* so = KAFSET_CAST(_self);
	return kafAtomic_loadSizeRelaxed(&so->used);
}

static KafIntT setMerge_lockHeld(KafSetObject* _so, KafObject* _otherSet) { // 578
	KafSetObject* other{};
	KafObject* key{};
	KafSizeT i_{};
	SetEntry* soEntry{};
	SetEntry* otherEntry{};

	other = KAFSET_CAST(_otherSet);
	if (other == _so or other->used == 0)
		return 0;
	if ((_so->fill + other->used) * 5 >= _so->mask * 3) {
		if (set_tableResize(_so, (_so->used + other->used) * 2) != 0)
			return -1;
	}
	soEntry = _so->table;
	otherEntry = other->table;

	if (_so->fill == 0 and _so->mask == other->mask and other->fill == other->used) {
		for (i_ = 0; i_ <= other->mask; i_++, soEntry++, otherEntry++) {
			key = otherEntry->key;
			if (key != nullptr) {
				soEntry->key = KAF_NEWREF(key);
				soEntry->hash = otherEntry->hash;
			}
		}
		_so->fill = other->fill;
		kafAtomic_storeSizeRelaxed(&_so->used, other->used);
		return 0;
	}

	if (_so->fill == 0) {
		SetEntry* newtable = _so->table;
		KafUSizeT newMask = (KafUSizeT)_so->mask;
		_so->fill = other->used;
		kafAtomic_storeSizeRelaxed(&_so->used, other->used);
		for (i_ = other->mask + 1; i_ > 0; i_--, otherEntry++) {
			key = otherEntry->key;
			if (key != nullptr and key != DUMMY) {
				set_insertClean(newtable, newMask, KAF_NEWREF(key),
					otherEntry->hash);
			}
		}
		return 0;
	}

	for (i_ = 0; i_ <= other->mask; i_++) {
		otherEntry = &other->table[i_];
		key = otherEntry->key;
		if (key != nullptr and key != DUMMY) {
			if (set_addEntry(_so, key, otherEntry->hash))
				return -1;
		}
	}
	return 0;
}



static KafObject* set_popImpl(KafSetObject* so) { // 660
	SetEntry* entry = so->table + (so->finger & so->mask);
	SetEntry* limit = so->table + so->mask;
	KafObject* key{};

	if (so->used == 0) {
		kafErr_setString(_kafExcKeyError_, "محاولة السحب من مميزة فارغة");
		return nullptr;
	}
	while (entry->key == nullptr or entry->key == DUMMY) {
		entry++;
		if (entry > limit)
			entry = so->table;
	}
	key = entry->key;
	entry->key = DUMMY;
	entry->hash = -1;
	kafAtomic_storeSizeRelaxed(&so->used, so->used - 1);
	so->finger = entry - so->table + 1;
	return key;
}



static KafUHashT _shuffle_bits(KafUHashT h) { // 708
	return ((h ^ 89869747UL) ^ (h << 16)) * 3644798167UL;
}

static KafHashT frozenSet_hashImpl(KafObject* _self) { // 724
	KafSetObject* so = KAFSET_CAST(_self);
	KafUHashT hash = 0;
	SetEntry* entry{};

	for (entry = so->table; entry <= &so->table[so->mask]; entry++)
		hash ^= _shuffle_bits(entry->hash);

	/* Remove the effect of an odd number of NULL entries */
	if ((so->mask + 1 - so->fill) & 1)
		hash ^= _shuffle_bits(0);

	/* Remove the effect of an odd number of dummy entries */
	if ((so->fill - so->used) & 1)
		hash ^= _shuffle_bits(-1);

	/* Factor in the number of active entries */
	hash ^= ((KafUHashT)KAFSET_GET_SIZE(_self) + 1) * 1927868237UL;

	/* Disperse patterns arising in nested frozensets */
	hash ^= (hash >> 11) ^ (hash >> 25);
	hash = hash * 69069U + 907133923UL;

	/* -1 is reserved as an error code */
	if (hash == (KafUHashT)-1)
		hash = 590923713UL;

	return (KafHashT)hash;
}




class SetIterObject { // 778
public:
	KAFOBJECT_HEAD;
	KafSetObject* set{};
	KafSizeT used{};
	KafSizeT pos{};
	KafSizeT len{};
};

static void setIter_dealloc(KafObject* _self) { // 786
	SetIterObject* si = (SetIterObject*)_self;
	KAFOBJECT_GC_UNTRACK(si);
	KAF_XDECREF(si->set);
	kafObject_gcDel(si);
}


static KafObject* setIter_iterNext(KafObject* _self) { // 839
	SetIterObject* si = (SetIterObject*)_self;
	KafObject* key = nullptr;
	KafSizeT i{}, mask{};
	SetEntry* entry{};
	KafSetObject* so = si->set;

	if (so == nullptr)
		return nullptr;

	KafSizeT soUsed = kafAtomic_loadSize(&so->used);
	KafSizeT siUsed = kafAtomic_loadSize(&si->used);
	if (siUsed != soUsed) {
		kafErr_setString(_kafExcRuntimeError_,
			"تم تغيير حجم المميزة اثناء التكرار");
		si->used = -1;
		return nullptr;
	}

	KAF_BEGIN_CRITICAL_SECTION(so);
	i = si->pos;
	entry = so->table;
	mask = so->mask;
	while (i <= mask and (entry[i].key == nullptr or entry[i].key == DUMMY)) {
		i++;
	}
	if (i <= mask) {
		key = KAF_NEWREF(entry[i].key);
	}
	KAF_END_CRITICAL_SECTION();
	si->pos = i + 1;
	if (key == nullptr) {
		si->set = nullptr;
		KAF_DECREF(so);
		return nullptr;
	}
	si->len--;
	return key;
}

KafTypeObject _kafSetIterType_ = { // 881
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مميزة_تكرار",
	.basicSize = sizeof(SetIterObject),
	.itemSize = 0,
	/* methods */
	.dealloc = setIter_dealloc,
	.vectorCallOffset = 0,
	.getAttr = 0,
	.setAttr = 0,
	.repr = 0,
	.asNumber = 0,
	.asSequence = 0,
	.asMapping = 0,
	.hash = 0,
	.getAttro = kafObject_genericGetAttr,
	.setAttro = 0,
	.asBuffer = 0,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = setIter_traverse,
	.richCompare = 0,
	.weakListOffset = 0,
	.iter = kafObject_selfIter,
	.iterNext = setIter_iterNext,
};


static KafObject* set_iter(KafObject* _so) { // 914
	KafSizeT size = set_len(_so);
	SetIterObject* si = KAFOBJECT_GC_NEW(SetIterObject, &_kafSetIterType_);
	if (si == nullptr) return nullptr;
	si->set = (KafSetObject*)KAF_NEWREF(_so);
	si->used = size;
	si->pos = 0;
	si->len = size;
	KAFOBJECT_GC_TRACK(si);
	return (KafObject*)si;
}

static KafIntT setUpdateDict_lockHeld(KafSetObject* _so, KafObject* _other) { // 930
	KafSizeT dictSize = KAFDICT_GET_SIZE(_other);
	if ((_so->fill + dictSize) * 5 >= _so->mask * 3) {
		if (set_tableResize(_so, (_so->used + dictSize) * 2) != 0) {
			return -1;
		}
	}

	KafSizeT pos = 0;
	KafObject* key{};
	KafObject* value{};
	KafHashT hash{};
	while (_kafDict_next(_other, &pos, &key, &value, &hash)) {
		if (set_addEntry(_so, key, hash)) {
			return -1;
		}
	}
	return 0;
}

static KafIntT setUpdateIterable_lockHeld(KafSetObject* _so, KafObject* _other) { // 961

	KafObject* it_ = kafObject_getIter(_other);
	if (it_ == nullptr) {
		return -1;
	}

	KafObject* key_{};
	while ((key_ = kafIter_next(it_)) != nullptr) {
		if (set_addKey(_so, key_)) {
			KAF_DECREF(it_);
			KAF_DECREF(key_);
			return -1;
		}
		KAF_DECREF(key_);
	}
	KAF_DECREF(it_);
	//if (kafErr_occurred())
		//return -1;
	return 0;
}

static KafIntT setUpdate_lockHeld(KafSetObject* _so, KafObject* _other) { // 986
	if (KAFANYSET_CHECK(_other)) {
		return setMerge_lockHeld(_so, _other);
	}
	else if (KAFDICT_CHECKEXACT(_other)) {
		return setUpdateDict_lockHeld(_so, _other);
	}
	return setUpdateIterable_lockHeld(_so, _other);
}

// set_update for a `_so` that is only visible to the current thread
static KafIntT set_updateLocal(KafSetObject* _so, KafObject* _other) { // 999
	if (KAFANYSET_CHECK(_other)) {
		KafIntT rv_{};
		KAF_BEGIN_CRITICAL_SECTION(_other);
		rv_ = setMerge_lockHeld(_so, _other);
		KAF_END_CRITICAL_SECTION();
		return rv_;
	}
	else if (KAFDICT_CHECKEXACT(_other)) {
		KafIntT rv_{};
		KAF_BEGIN_CRITICAL_SECTION(_other);
		rv_ = setUpdateDict_lockHeld(_so, _other);
		KAF_END_CRITICAL_SECTION();
		return rv_;
	}
	return setUpdateIterable_lockHeld(_so, _other);
}


static KafIntT set_updateInternal(KafSetObject* _so, KafObject* _other) { // 1019
	if (KAFANYSET_CHECK(_other)) {
		if (KAF_IS((KafObject*)_so, _other)) {
			return 0;
		}
		KafIntT rv{};
		KAF_BEGIN_CRITICAL_SECTION2(_so, _other);
		rv = setMerge_lockHeld(_so, _other);
		KAF_END_CRITICAL_SECTION2();
		return rv;
	}
	else if (KAFDICT_CHECKEXACT(_other)) {
		KafIntT rv{};
		KAF_BEGIN_CRITICAL_SECTION2(_so, _other);
		rv = setUpdateDict_lockHeld(_so, _other);
		KAF_END_CRITICAL_SECTION2();
		return rv;
	}
	else {
		KafIntT rv{};
		KAF_BEGIN_CRITICAL_SECTION(_so);
		rv = setUpdateIterable_lockHeld(_so, _other);
		KAF_END_CRITICAL_SECTION();
		return rv;
	}
}


static KafObject* make_newSet(KafTypeObject* _type, KafObject* _iterable) { // 1077
	KafSetObject* so_{};

	so_ = (KafSetObject*)_type->alloc(_type, 0);
	if (so_ == nullptr)
		return nullptr;

	so_->fill = 0;
	so_->used = 0;
	so_->mask = KAFSET_MINSIZE - 1;
	so_->table = so_->smallTable;
	so_->hash = -1;
	so_->finger = 0;
	so_->weakRefList = nullptr;

	if (_iterable != nullptr) {
		if (set_updateLocal(so_, _iterable)) {
			KAF_DECREF(so_);
			return nullptr;
		}
	}

	return (KafObject*)so_;
}



static KafObject* make_newFrozenSet(KafTypeObject* _type,
	KafObject* _iterable) { // 1122
	if (_type != &_kafFrozenSetType_) {
		return make_newSet(_type, _iterable);
	}

	if (_iterable != nullptr and KAFFROZENSET_CHECKEXACT(_iterable)) {
		return KAF_NEWREF(_iterable);
	}
	return make_newSet(_type, _iterable);
}

static KafObject* frozenSet_new(KafTypeObject* _type,
	KafObject* _args, KafObject* _kwds) { // 1136
	KafObject* iterable{};

	if ((_type == &_kafFrozenSetType_ or
		_type->init == _kafFrozenSetType_.init) and
		!_KAFARG_NOKEYWORDS("مميزة_ساكنة", _kwds)) {
		return nullptr;
	}

	if (!kafArg_unpackTuple(_args, _type->name, 0, 1, &iterable)) {
		return nullptr;
	}

	return make_newFrozenSet(_type, iterable);
}

static KafObject* frozenSet_vectorCall(KafObject* _type, KafObject* const* _args,
	KafUSizeT _nargsf, KafObject* _kwNames) { // 1154
	if (!_KAFARG_NOKWNAMES("مميزة_ساكنة", _kwNames)) {
		return nullptr;
	}

	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);
	if (!_KAFARG_CHECKPOSITIONAL("مميزة_ساكنة", nargs, 0, 1)) {
		return nullptr;
	}

	KafObject* iterable = (nargs ? _args[0] : nullptr);
	return make_newFrozenSet(KAFTYPE_CAST(_type), iterable);
}

static KafObject* set_new(KafTypeObject* _type,
	KafObject* _args, KafObject* _kwds) { // 1166
	return make_newSet(_type, nullptr);
}


static KafObject* set_ior(KafObject* _self, KafObject* _other) { // 1331
	if (!KAFANYSET_CHECK(_other))
		return KAF_NOTIMPLEMENTED;

	KafSetObject* so = KAFSET_CAST(_self);
	if (set_updateInternal(so, _other)) {
		return nullptr;
	}
	return KAF_NEWREF(so);
}






static KafObject* set_addImpl(KafSetObject* _so, KafObject* _key) { // 2154
	if (set_addKey(_so, _key))
		return nullptr;
	return KAF_NONE;
}


static KafIntT set_containsLockHeld(KafSetObject* _so,
	KafObject* _key) { // 2169
	KafIntT rv{};

	rv = set_containsKey(_so, _key);
	if (rv < 0) {
		if (!KAFSET_CHECK(_key) || !kafErr_exceptionMatches(_kafExcTypeError_))
			return -1;
		kafErr_clear();
		KafHashT hash{};
		KAF_BEGIN_CRITICAL_SECTION(_key);
		hash = frozenSet_hashImpl(_key);
		KAF_END_CRITICAL_SECTION();
		rv = set_containsEntry(_so, _key, hash);
	}
	return rv;
}

KafIntT _kafSet_contains(KafSetObject* _so, KafObject* _key) { // 2188
	KafIntT rv{};
	KAF_BEGIN_CRITICAL_SECTION(_so);
	rv = set_containsLockHeld(_so, _key);
	KAF_END_CRITICAL_SECTION();
	return rv;
}




static KafObject* set_vectorCall(KafObject *type, KafObject * const*args,
	KafUSizeT nargsf, KafObject *kwnames) { // 2375
	if (!_KAFARG_NOKWNAMES("مميزة", kwnames)) {
		return nullptr;
	}

	KafSizeT nargs = KAFVECTORCALL_NARGS(nargsf);
	if (!_KAFARG_CHECKPOSITIONAL("مميزة", nargs, 0, 1)) {
		return nullptr;
	}

	if (nargs) {
		return make_newSet(KAFTYPE_CAST(type), args[0]);
	}

	return make_newSet(KAFTYPE_CAST(type), nullptr);
}

static KafMethodDef _setMethods_[] = { // 2410
	SET_ADD_METHODDEF
	SET_POP_METHODDEF
	{nullptr, nullptr}   /* sentinel */
};

static KafSequenceMethods _setAsSequence_ = { // 2397
	.length = set_len,
	//.contains = set_contains,
};

static KafNumberMethods _asNumber_ = { // 2411
	.add_ = 0,
	//.subtract = set_sub,
	//0,                                  /*multiply*/
	//0,                                  /*remainder*/
	//0,                                  /*divmod*/
	//0,                                  /*power*/
	//0,                                  /*negative*/
	//0,                                  /*positive*/
	//0,                                  /*absolute*/
	//0,                                  /*bool*/
	//0,                                  /*invert*/
	//0,                                  /*lshift*/
	//0,                                  /*rshift*/
	//.and_ = set_and,
	//.xor_ = set_xor,
	//.or_ = set_or,
	//0,                                  /*int*/
	//0,                                  /*reserved*/
	//0,                                  /*float*/
	//0,                                  /*inplace_add*/
	//.inplaceSubtract = set_isub,
	//0,                                  /*inplace_multiply*/
	//0,                                  /*inplace_remainder*/
	//0,                                  /*inplace_power*/
	//0,                                  /*inplace_lshift*/
	//0,                                  /*inplace_rshift*/
	//.inplaceAnd = set_iand,
	//.inplaceXor = set_ixor,
	.inplaceOr = set_ior,
};


KafTypeObject _kafSetType_ = { // 2473
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مميزة",
	.basicSize = sizeof(KafSetObject),
	.dealloc = set_dealloc,

	.repr = set_repr,
	.asNumber = &_asNumber_,


	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
		KAF_TPFLAGS_BASETYPE | _KAF_TPFLAGS_MATCH_SELF,

	.weakListOffset = offsetof(KafSetObject, weakRefList),
	.iter = set_iter,
	.methods = _setMethods_,
	.alloc = kafType_genericAlloc,
	.new_ = set_new,
	.free = kafObject_gcDel,
	.versionTag = _KAF_TYPE_VERSION_SET,
	.vectorCall = set_vectorCall,
};



KafTypeObject _kafFrozenSetType_ = { // 2539
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مميزة_ساكنة",
	.basicSize = sizeof(KafSetObject),
	.dealloc = set_dealloc,
	.repr = set_repr,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	KAF_TPFLAGS_BASETYPE | _KAF_TPFLAGS_MATCH_SELF,

	.weakListOffset = offsetof(KafSetObject, weakRefList),
	.iter = set_iter,

	.alloc = kafType_genericAlloc,
	.new_ = frozenSet_new,
	.free = kafObject_gcDel,
	.vectorCall = frozenSet_vectorCall,
};


KafObject* kafSet_new(KafObject* _iterable) { // 2588
	return make_newSet(&_kafSetType_, _iterable);
}

KafObject* kafFrozenSet_new(KafObject* _iterable) { // 2594
	return make_newSet(&_kafFrozenSetType_, _iterable);
}



KafSizeT kafSet_size(KafObject* _anyset) { // 2600
	if (!KAFANYSET_CHECK(_anyset)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	return set_len(_anyset);
}


KafIntT kafSet_contains(KafObject* _anySet, KafObject* _key) { // 2628
	if (!KAFANYSET_CHECK(_anySet)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	KafIntT rv_{};
	KAF_BEGIN_CRITICAL_SECTION(_anySet);
	rv_ = set_containsKey((KafSetObject*)_anySet, _key);
	KAF_END_CRITICAL_SECTION();
	return rv_;
}

KafIntT kafSet_discard(KafObject* _set, KafObject* _key) { // 2643
	if (!KAFSET_CHECK(_set)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	KafIntT rv_{};
	KAF_BEGIN_CRITICAL_SECTION(_set);
	rv_ = set_discardKey((KafSetObject*)_set, _key);
	KAF_END_CRITICAL_SECTION();
	return rv_;
}

KafIntT kafSet_add(KafObject* _anySet, KafObject* _key) { // 2658
	if (!KAFSET_CHECK(_anySet) and
		(!KAFFROZENSET_CHECK(_anySet) or KAF_REFCNT(_anySet) != 1)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	KafIntT rv_{};
	KAF_BEGIN_CRITICAL_SECTION(_anySet);
	rv_ = set_addKey((KafSetObject*)_anySet, _key);
	KAF_END_CRITICAL_SECTION();
	return rv_;
}

KafIntT _kafSet_nextEntry(KafObject* _set,
	KafSizeT* _pos, KafObject** _key, KafHashT* _hash) { // 2674
	SetEntry* entry{};

	if (!KAFANYSET_CHECK(_set)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	if (set_next((KafSetObject*)_set, _pos, &entry) == 0)
		return 0;
	*_key = entry->key;
	*_hash = entry->hash;
	return 1;
}


KafIntT _kafSet_nextEntryRef(KafObject* _set,
	KafSizeT* _pos, KafObject** _key, KafHashT* _hash) { // 2714
	SetEntry* entry{};

	if (!KAFANYSET_CHECK(_set)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	if (set_next((KafSetObject*)_set, _pos, &entry) == 0)
		return 0;
	*_key = KAF_NEWREF(entry->key);
	*_hash = entry->hash;
	return 1;
}


KafObject* kafSet_pop(KafObject* _set) { // 2730
	if (!KAFSET_CHECK(_set)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	return set_pop((KafSetObject*)_set, nullptr);
}

KafIntT _kafSet_update(KafObject* _set, KafObject* _iterable) { // 2740
	if (!KAFSET_CHECK(_set)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	return set_updateInternal((KafSetObject*)_set, _iterable);
}



/* ------------------------- Dummy Struct ------------------------- */

static KafTypeObject _kafSetDummyType_ = { // 2743
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "<مفتاح_وهمي> نوع",
	.basicSize = 0,
	.itemSize = 0,
	.flags = KAF_TPFLAGS_DEFAULT, /*tp_flags */
};

KafObject _dummyStruct_ = KAFOBJECT_HEAD_INIT(&_kafSetDummyType_); // 2766
