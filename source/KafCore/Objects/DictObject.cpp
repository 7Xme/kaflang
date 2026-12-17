
#define KAFDICT_LOG_MINSIZE 3 // 115
#define KAFDICT_MINSIZE 8 // 116

#include "kaf.h"

#include "KafCore_BitUtils.h"
#include "KafCore_FreeList.h"
#include "KafCore_Dict.h"
#include "KafCore_GC.h"
#include "KafCore_Object.h"
#include "KafCore_Errors.h"
#include "StringLib/Equal.h"

#define IS_DICT_SHARED(_mp) KAFOBJECT_GC_IS_SHARED(_mp) // 166
#define SET_DICT_SHARED(_mp) KAFOBJECT_GC_SET_SHARED(_mp) // 167
#define LOAD_INDEX(_keys, _size, _idx) kafAtomic_loadInt##_size##Relaxed(&((const int##_size##_t*)_keys->indices)[_idx]); // 168
#define STORE_INDEX(_keys, _size, _idx, _value) kafAtomic_storeInt##_size##Relaxed(&((int##_size##_t*)_keys->indices)[_idx], (int##_size##_t)_value); // 169


// 173
#define LOCK_KEYS_IF_SPLIT(_keys, _kind) \
        if (_kind == DictKeysKind_::Dict_Keys_Split) { \
            LOCK_KEYS(_keys);           \
        }

// 178
#define UNLOCK_KEYS_IF_SPLIT(_keys, _kind) \
        if (_kind == DictKeysKind_::Dict_Keys_Split) {   \
            UNLOCK_KEYS(_keys);           \
        }


static inline KafSizeT load_keysNentries(KafDictObject* mp) { // 183
	KafDictKeysObject* keys = (KafDictKeysObject*)kafAtomic_loadPtr(&mp->keys);
	return kafAtomic_loadSize(&keys->nentries);
}

static inline void set_keys(KafDictObject* _mp, KafDictKeysObject* _keys) { // 191
	kafAtomic_storePtrRelease(&_mp->keys, _keys);
}

static inline void set_values(KafDictObject* _mp, KafDictValues* _values) { // 198
	kafAtomic_storePtrRelease(&_mp->values, _values);
}

// 204
#define LOCK_KEYS(_keys) kafMutex_lockFlags(&_keys->mutex, KafLockFlags_::Kaf_Lock_Dont_Detach)
#define UNLOCK_KEYS(_keys) KAFMUTEX_UNLOCK(&_keys->mutex)
#define LOAD_SHARED_KEY(_key) kafAtomic_loadPtrAcquire(&_key)

#define STORE_SHARED_KEY(_key, _value) kafAtomic_storePtrRelease(&_key, _value) // 209
#define INCREF_KEYS(_dk)  kafAtomic_addSize(&_dk->refCnt, 1) // 211
#define DECREF_KEYS(_dk)  kafAtomic_addSize(&_dk->refCnt, -1) // 213

#define INCREF_KEYS_FT(_dk) dictKeys_incRef(_dk) // 216
#define DECREF_KEYS_FT(_dk, _shared) dictKeys_decRef(_kafInterpreter_get(), _dk, _shared) // 217


static inline void splitKeys_entryAdded(KafDictKeysObject* _keys) { // 219
	kafAtomic_storeSizeRelaxed(&_keys->nentries, _keys->nentries + 1);
	kafAtomic_storeSizeRelease(&_keys->usable, _keys->usable - 1);
}


#define STORE_KEY(ep_, _key) kafAtomic_storePtrRelease(&ep_->key, _key) // 278
#define STORE_VALUE(ep_, _value) kafAtomic_storePtrRelease(&ep_->value, _value) // 279
#define STORE_SPLIT_VALUE(_mp, _idx, _value) kafAtomic_storePtrRelease(&_mp->values->values[_idx], _value) // 280
#define STORE_HASH(ep_, _hash) kafAtomic_storeSizeRelaxed(&ep_->hash, _hash) // 281
#define STORE_KEYS_USABLE(_keys, _usable) kafAtomic_storeSizeRelaxed(&_keys->usable, _usable) // 282
#define STORE_KEYS_NENTRIES(_keys, _nentries) kafAtomic_storeSizeRelaxed(&_keys->nentries, _nentries) // 283
#define STORE_USED(_mp, _used) kafAtomic_storeSizeRelaxed(&_mp->used, _used) // 284


#define PERTURB_SHIFT 5 // 286

static KafIntT dict_resize(KafInterpreter*, KafDictObject*, uint8_t, KafIntT); // 380

static KafObject* dict_iter(KafObject*); // 383

static KafIntT setItem_lockHeld(KafDictObject*, KafObject*, KafObject*); // 385


#include "clinic/DictObject.cpp.h"


static inline KafUSizeT uStr_getHash(KafObject* _o) { // 399
	return kafAtomic_loadSizeRelaxed(&KAFASCIIOBJECT_CAST(_o)->hash);
}

#define DK_MASK(_dk) (DK_SIZE(_dk)-1) // 417

#define KAF_DICT_IMMORTAL_INITIAL_REFCNT KAF_SIZET_MIN // 419

static void free_keysObject(KafDictKeysObject*, bool); // 421


static inline void dictKeys_incRef(KafDictKeysObject* _dk) { // 430
	if (kafAtomic_loadSizeRelaxed(&_dk->refCnt) < 0) {
		return;
	}

	INCREF_KEYS(_dk);
}

static inline void dictKeys_decRef(KafInterpreter* _interp,
	KafDictKeysObject* _dk, bool _useqsbr) { // 442
	if (kafAtomic_loadSizeRelaxed(&_dk->refCnt) < 0) {
		return;
	}
	if (DECREF_KEYS(_dk) == 1) {
		if (DK_IS_USTR(_dk)) {
			KafDictUStrEntry* entries = dk_uStrEntries(_dk);
			KafSizeT i{}, n{};
			for (i = 0, n = _dk->nentries; i < n; i++) {
				KAF_XDECREF(entries[i].key);
				KAF_XDECREF(entries[i].value);
			}
		}
		else {
			KafDictKeyEntry* entries = dk_entries(_dk);
			KafSizeT i{}, n{};
			for (i = 0, n = _dk->nentries; i < n; i++) {
				KAF_XDECREF(entries[i].key);
				KAF_XDECREF(entries[i].value);
			}
		}
		free_keysObject(_dk, _useqsbr);
	}
}

static inline KafSizeT dictKeys_getIndex(const KafDictKeysObject* _keys, KafSizeT _i) { // 475
	KafIntT log2Size = DK_LOG_SIZE(_keys);
	KafSizeT ix_{};

	if (log2Size < 8) {
		ix_ = LOAD_INDEX(_keys, 8, _i);
	}
	else if (log2Size < 16) {
		ix_ = LOAD_INDEX(_keys, 16, _i);
	}
#if SIZEOF_VOID_P > 4
	else if (log2Size >= 32) {
		ix_ = LOAD_INDEX(_keys, 64, _i);
	}
#endif
	else {
		ix_ = LOAD_INDEX(_keys, 32, _i);
	}
	return ix_;
}

static inline void dictKeys_setIndex(KafDictKeysObject* _keys, KafSizeT _i, KafSizeT _ix) { // 500
	KafIntT log2Size = DK_LOG_SIZE(_keys);

	if (log2Size < 8) {
		STORE_INDEX(_keys, 8, _i, _ix);
	}
	else if (log2Size < 16) {
		STORE_INDEX(_keys, 16, _i, _ix);
	}
#if SIZEOF_VOID_P > 4
	else if (log2Size >= 32) {
		STORE_INDEX(_keys, 64, _i, _ix);
	}
#endif
	else {
		STORE_INDEX(_keys, 32, _i, _ix);
	}
}

#define USABLE_FRACTION(_n) (((_n) << 1)/3) // 538

static inline uint8_t calculate_log2KeySize(KafSizeT _minSize) { // 542
#if SIZEOF_LONG == SIZEOF_SIZE_T
	_minSize = (_minSize | KAFDICT_MINSIZE) - 1;
	return kafBit_length(_minSize | (KAFDICT_MINSIZE - 1));
#elif defined(_MSC_VER)
	// On 64bit Windows, sizeof(long) == 4.
	_minSize = (_minSize | KAFDICT_MINSIZE) - 1;
	unsigned long msb{};
	_BitScanReverse64(&msb, (uint64_t)_minSize);
	return (uint8_t)(msb + 1);
#else
	uint8_t log2Size;
	for (log2Size = KAFDICT_LOG_MINSIZE;
		(((KafSizeT)1) << log2Size) < _minSize;
		log2Size++);
	return log2Size;
#endif
}

static inline uint8_t estimate_log2Keysize(KafSizeT _n) { // 569
	return calculate_log2KeySize((_n * 3 + 1) / 2);
}

#define GROWTH_RATE(_d) ((_d)->used*3) // 585

static KafDictKeysObject _emptyKeysStruct_ = { // 590
		.refCnt = KAF_DICT_IMMORTAL_INITIAL_REFCNT,
		.log2Size = 0,
		.log2IndexBytes = 0,
		.kind = DictKeysKind_::Dict_Keys_UStr,
		.mutex = {.bits = 0 },
		.version = 1,
		.usable = 0,
		.nentries = 0,
		.indices = {DKIX_EMPTY, DKIX_EMPTY, DKIX_EMPTY, DKIX_EMPTY,
		 DKIX_EMPTY, DKIX_EMPTY, DKIX_EMPTY, DKIX_EMPTY},
};
#define KAF_EMPTY_KEYS &_emptyKeysStruct_

static inline KafIntT getIndex_fromOrder(KafDictObject* _mp, KafSizeT _i) { // 617
	uint8_t* array = getInsertion_orderArray(_mp->values);
	return array[_i];
}

static KafDictKeysObject* new_keysObject(KafInterpreter* _interp,
	uint8_t _log2Size, bool _uStr) { // 748
	KafSizeT usable{};
	KafIntT log2Bytes{};
	KafUSizeT entrySize = _uStr ? sizeof(KafDictUStrEntry) : sizeof(KafDictKeyEntry);

	usable = USABLE_FRACTION((KafUSizeT)1 << _log2Size);
	if (_log2Size < 8) {
		log2Bytes = _log2Size;
	}
	else if (_log2Size < 16) {
		log2Bytes = _log2Size + 1;
	}
#if SIZEOF_VOID_P > 4
	else if (_log2Size >= 32) {
		log2Bytes = _log2Size + 3;
	}
#endif
	else {
		log2Bytes = _log2Size + 2;
	}

	KafDictKeysObject* dk = nullptr;
	if (_log2Size == KAFDICT_LOG_MINSIZE and _uStr) {
		dk = (KafDictKeysObject*)KAF_FREELIST_POP_MEM(dictKeys);
	}
	if (dk == nullptr) {
		dk = (KafDictKeysObject*)kafMem_objAlloc(sizeof(KafDictKeysObject)
			+ ((KafUSizeT)1 << log2Bytes)
			+ entrySize * usable);
		if (dk == nullptr) {
			//kafErr_noMemory();
			return nullptr;
		}
	}

	dk->refCnt = 1;
	dk->log2Size = _log2Size;
	dk->log2IndexBytes = log2Bytes;
	dk->kind = _uStr ? DictKeysKind_::Dict_Keys_UStr : DictKeysKind_::Dict_Keys_General;
	dk->mutex = { 0 };
	dk->nentries = 0;
	dk->usable = usable;
	dk->version = 0;
	memset(&dk->indices[0], 0xff, ((KafUSizeT)1 << log2Bytes));
	memset(&dk->indices[(KafUSizeT)1 << log2Bytes], 0, entrySize * usable);
	return dk;
}


static void free_keysObject(KafDictKeysObject* _keys, bool _useqsbr) { // 804
	if (_useqsbr) {
		_kafMem_freeDelayed(_keys);
		return;
	}
	if (DK_LOG_SIZE(_keys) == KAFDICT_LOG_MINSIZE and _keys->kind == DictKeysKind_::Dict_Keys_UStr) {
		KAF_FREELIST_FREE(dictKeys, DICTS, _keys, kafMem_objFree);
	}
	else {
		kafMem_objFree(_keys);
	}
}

static KafUSizeT valuesSize_fromCount(KafUSizeT _count) { // 820
	size_t suffix_size = KAF_SIZE_ROUND_UP(_count, sizeof(KafObject*));
	return (_count + 1) * sizeof(KafObject*) + suffix_size;
}

#define CACHED_KEYS(_tp) (((KafHeapTypeObject*)_tp)->cachedKeys) // 830

static inline KafDictValues* new_values(KafUSizeT _size) { // 832
	KafUSizeT n = valuesSize_fromCount(_size);
	KafDictValues* res = (KafDictValues*)kafMem_dataAlloc(n);
	if (res == nullptr) {
		return nullptr;
	}
	res->embedded = 0;
	res->size = 0;
	res->capacity = (uint8_t)_size;
	return res;
}



static inline void free_values(KafDictValues* _values, bool _useqsbr) { // 848
	if (_useqsbr) {
		_kafMem_freeDelayed(_values);
		return;
	}
	kafMem_objFree(_values);
}

static KafObject* new_dict(KafInterpreter* _interp,
	KafDictKeysObject* _keys, KafDictValues* _values,
	KafSizeT _used, KafIntT _freeValuesOnFailure) { // 860
	KafDictObject* mp = KAF_FREELIST_POP(KafDictObject, dicts);
	if (mp == nullptr) {
		mp = KAFOBJECT_GC_NEW(KafDictObject, &_kafDictType_);
		if (mp == nullptr) {
			dictKeys_decRef(_interp, _keys, false);
			if (_freeValuesOnFailure) {
				free_values(_values, false);
			}
			return nullptr;
		}
	}
	mp->keys = _keys;
	mp->values = _values;
	mp->used = _used;
	mp->watcherTag = 0;
	KAFOBJECT_GC_TRACK(mp);
	return (KafObject*)mp;
}




static KafObject* newDict_withSharedKeys(KafInterpreter* interp, KafDictKeysObject* keys) { // 887
	KafUSizeT size = sharedKeys_usableSize(keys);
	KafDictValues* values = new_values(size);
	if (values == nullptr) {
		//return kafErr_noMemory();
		return nullptr;
	}
	dictKeys_incRef(keys);
	for (KafUSizeT i = 0; i < size; i++) {
		values->values[i] = nullptr;
	}
	return new_dict(interp, keys, values, 0, 1);
}


static KafDictKeysObject* cloneCombined_dictKeys(KafDictObject* orig) { // 903
	KafUSizeT keys_size = _kafDict_keysSize(orig->keys);
	KafDictKeysObject* keys = (KafDictKeysObject*)kafMem_objAlloc(keys_size);
	if (keys == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}

	memcpy(keys, orig->keys, keys_size);

	KafObject** pkey{}, ** pvalue{};
	KafUSizeT offs{};
	if (DK_IS_USTR(orig->keys)) {
		KafDictUStrEntry* ep0 = dk_uStrEntries(keys);
		pkey = &ep0->key;
		pvalue = &ep0->value;
		offs = sizeof(KafDictUStrEntry) / sizeof(KafObject*);
	}
	else {
		KafDictKeyEntry* ep0 = dk_entries(keys);
		pkey = &ep0->key;
		pvalue = &ep0->value;
		offs = sizeof(KafDictKeyEntry) / sizeof(KafObject*);
	}

	KafSizeT n = keys->nentries;
	for (KafSizeT i = 0; i < n; i++) {
		KafObject* value = *pvalue;
		if (value != nullptr) {
			KAF_INCREF(value);
			KAF_INCREF(*pkey);
		}
		pvalue += offs;
		pkey += offs;
	}

	return keys;
}



KafObject* kafDict_new() { // 962
	KafInterpreter* interp = _kafInterpreter_get();
	return new_dict(interp, KAF_EMPTY_KEYS, nullptr, 0, 0);
}

static KafSizeT lookDict_index(KafDictKeysObject* _k, KafHashT _hash, KafSizeT _index) { // 971
	KafUSizeT mask = DK_MASK(_k);
	KafUSizeT perturb = (KafUSizeT)_hash;
	KafUSizeT i_ = (KafUSizeT)_hash & mask;

	for (;;) {
		KafSizeT ix = dictKeys_getIndex(_k, i_);
		if (ix == _index) {
			return i_;
		}
		if (ix == DKIX_EMPTY) {
			return DKIX_EMPTY;
		}
		perturb >>= PERTURB_SHIFT;
		i_ = mask & (i_ * 5 + perturb + 1);
	}
	KAF_UNREACHABLE();
}

static inline KAF_ALWAYS_INLINE KafSizeT do_lookup(KafDictObject* _mp,
	KafDictKeysObject* _dk, KafObject* _key, KafHashT _hash,
	KafIntT(*_checkLookup)(KafDictObject*, KafDictKeysObject*, void*, KafSizeT _ix, KafObject* _key, KafHashT)) { // 992
	void* ep0 = _dk_entries(_dk);
	KafUSizeT mask = DK_MASK(_dk);
	KafUSizeT perturb = _hash;
	KafUSizeT i = (KafUSizeT)_hash & mask;
	KafSizeT ix_{};
	for (;;) {
		ix_ = dictKeys_getIndex(_dk, i);
		if (ix_ >= 0) {
			KafIntT cmp = _checkLookup(_mp, _dk, ep0, ix_, _key, _hash);
			if (cmp < 0) {
				return cmp;
			}
			else if (cmp) {
				return ix_;
			}
		}
		else if (ix_ == DKIX_EMPTY) {
			return DKIX_EMPTY;
		}
		perturb >>= PERTURB_SHIFT;
		i = mask & (i * 5 + perturb + 1);

		// Manual loop unrolling
		ix_ = dictKeys_getIndex(_dk, i);
		if (ix_ >= 0) {
			KafIntT cmp = _checkLookup(_mp, _dk, ep0, ix_, _key, _hash);
			if (cmp < 0) {
				return cmp;
			}
			else if (cmp) {
				return ix_;
			}
		}
		else if (ix_ == DKIX_EMPTY) {
			return DKIX_EMPTY;
		}
		perturb >>= PERTURB_SHIFT;
		i = mask & (i * 5 + perturb + 1);
	}
	KAF_UNREACHABLE();
}

static inline KafIntT compare_uStrGeneric(KafDictObject* _mp, KafDictKeysObject* _dk,
	void* _ep0, KafSizeT _ix, KafObject* _key, KafHashT _hash) { // 1038
	KafDictUStrEntry* ep_ = &((KafDictUStrEntry*)_ep0)[_ix];
	if (uStr_getHash(ep_->key) == _hash) {
		KafObject* startkey = ep_->key;
		KAF_INCREF(startkey);
		KafIntT cmp = kafObject_richCompareBool(startkey, _key, KAF_EQ);
		KAF_DECREF(startkey);
		if (cmp < 0) {
			return DKIX_ERROR;
		}
		if (_dk == _mp->keys and ep_->key == startkey) {
			return cmp;
		}
		else {
			/* The dict was mutated, restart */
			return DKIX_KEY_CHANGED;
		}
	}
	return 0;
}

static KafSizeT uStrKeys_lookupGeneric(KafDictObject* _mp,
	KafDictKeysObject* _dk, KafObject* _key, KafHashT _hash) { // 1066
	return do_lookup(_mp, _dk, _key, _hash, compare_uStrGeneric);
}

static inline KafIntT compare_uStrUStr(KafDictObject* _mp, KafDictKeysObject* dk,
	void* _ep0, KafSizeT _ix, KafObject* _key, KafHashT _hash) { // 1072
	KafDictUStrEntry* ep_ = &((KafDictUStrEntry*)_ep0)[_ix];
	KafObject* epKey = (KafObject*)kafAtomic_loadPtrRelaxed(&ep_->key);
	if (epKey == _key or
		(uStr_getHash(epKey) == _hash and uStr_eq(epKey, _key))) {
		return 1;
	}
	return 0;
}

static KafSizeT KAF_HOT_FUNCTION uStrKeys_lookupUStr(KafDictKeysObject* _dk,
	KafObject* _key, KafHashT _hash) { // 1087
	return do_lookup(nullptr, _dk, _key, _hash, compare_uStrUStr);
}

static inline KafIntT compare_generic(KafDictObject* _mp, KafDictKeysObject* _dk,
	void* _ep0, KafSizeT _ix, KafObject* _key, KafHashT _hash) { // 1093
	KafDictKeyEntry* ep_ = &((KafDictKeyEntry*)_ep0)[_ix];
	if (ep_->key == _key) {
		return 1;
	}
	if (ep_->hash == _hash) {
		KafObject* startkey = ep_->key;
		KAF_INCREF(startkey);
		KafIntT cmp = kafObject_richCompareBool(startkey, _key, KAF_EQ);
		KAF_DECREF(startkey);
		if (cmp < 0) {
			return DKIX_ERROR;
		}
		if (_dk == _mp->keys and ep_->key == startkey) {
			return cmp;
		}
		else {
			return DKIX_KEY_CHANGED;
		}
	}
	return 0;
}

static KafSizeT dictKeys_genericLookup(KafDictObject* _mp, KafDictKeysObject* _dk, KafObject* _key, KafHashT _hash) { // 1121
	return do_lookup(_mp, _dk, _key, _hash, compare_generic);
}

KafSizeT kafDictKeys_stringLookup(KafDictKeysObject* _dk, KafObject* _key) { // 1133
	DictKeysKind_ kind = (DictKeysKind_)_dk->kind;
	if (!KAFUSTR_CHECKEXACT(_key) or kind == Dict_Keys_General) {
		return DKIX_ERROR;
	}
	KafHashT hash = uStr_getHash(_key);
	if (hash == -1) {
		hash = _kafUStrType_.hash(_key);
		if (hash == -1) {
			//alfiErr_clear();
			return DKIX_ERROR;
		}
	}
	return uStrKeys_lookupUStr(_dk, _key, hash);
}

static KafSizeT uStrKeys_lookupUStrThreadSafe(KafDictKeysObject*, KafObject*, KafHashT); // 1153

KafSizeT kafDict_lookup(KafDictObject* _mp, KafObject* _key,
	KafHashT _hash, KafObject** _valueAddr) { // 1173
	KafDictKeysObject* dk_{};
	DictKeysKind_ kind{};
	KafSizeT ix_{};

start:
	dk_ = _mp->keys;
	kind = (DictKeysKind_)dk_->kind;

	if (kind != DictKeysKind_::Dict_Keys_General) {
		if (KAFUSTR_CHECKEXACT(_key)) {
			if (kind == DictKeysKind_::Dict_Keys_Split) {
				ix_ = uStrKeys_lookupUStrThreadSafe(dk_, _key, _hash);
				if (ix_ == DKIX_KEY_CHANGED) {
					LOCK_KEYS(dk_);
					ix_ = uStrKeys_lookupUStr(dk_, _key, _hash);
					UNLOCK_KEYS(dk_);
				}
			}
			else {
				ix_ = uStrKeys_lookupUStr(dk_, _key, _hash);
			}
		}
		else {
			INCREF_KEYS_FT(dk_);
			LOCK_KEYS_IF_SPLIT(dk_, kind);

			ix_ = uStrKeys_lookupGeneric(_mp, dk_, _key, _hash);

			UNLOCK_KEYS_IF_SPLIT(dk_, kind);
			DECREF_KEYS_FT(dk_, IS_DICT_SHARED(_mp));
			if (ix_ == DKIX_KEY_CHANGED) {
				goto start;
			}
		}

		if (ix_ >= 0) {
			if (kind == DictKeysKind_::Dict_Keys_Split) {
				*_valueAddr = _mp->values->values[ix_];
			}
			else {
				*_valueAddr = dk_uStrEntries(dk_)[ix_].value;
			}
		}
		else {
			*_valueAddr = nullptr;
		}
	}
	else {
		ix_ = dictKeys_genericLookup(_mp, dk_, _key, _hash);
		if (ix_ == DKIX_KEY_CHANGED) {
			goto start;
		}
		if (ix_ >= 0) {
			*_valueAddr = dk_entries(dk_)[ix_].value;
		}
		else {
			*_valueAddr = nullptr;
		}
	}

	return ix_;
}


static inline void ensureShared_onRead(KafDictObject* mp) {
	if (!kaf_isOwnedByCurrentThread((KafObject*)mp) and !IS_DICT_SHARED(mp)) {
		KAF_BEGIN_CRITICAL_SECTION(mp);
		if (!IS_DICT_SHARED(mp)) {
			SET_DICT_SHARED(mp);
		}
		KAF_END_CRITICAL_SECTION();
	}
}


static inline void ensureShared_onResize(KafDictObject* _mp) { // 1266

	if (!kaf_isOwnedByCurrentThread((KafObject*)_mp) and !IS_DICT_SHARED(_mp)) {

		SET_DICT_SHARED(_mp);
	}
}


static inline KAF_ALWAYS_INLINE KafIntT compareUstr_genericThreadsafe(KafDictObject* _mp, KafDictKeysObject* _dk,
	void* _ep0, KafSizeT _ix, KafObject* _key, KafHashT _hash) { // 1288
	KafDictUStrEntry* ep = &((KafDictUStrEntry*)_ep0)[_ix];
	KafObject* startkey = (KafObject*)kafAtomic_loadPtrRelaxed(&ep->key);

	if (startkey != nullptr) {
		if (!kaf_tryIncRefCompare(&ep->key, startkey)) {
			return DKIX_KEY_CHANGED;
		}

		if (uStr_getHash(startkey) == _hash) {
			KafIntT cmp = kafObject_richCompareBool(startkey, _key, KAF_EQ);
			KAF_DECREF(startkey);
			if (cmp < 0) {
				return DKIX_ERROR;
			}
			if (_dk == kafAtomic_loadPtrRelaxed(&_mp->keys) and
				startkey == kafAtomic_loadPtrRelaxed(&ep->key)) {
				return cmp;
			}
			else {
				/* The dict was mutated, restart */
				return DKIX_KEY_CHANGED;
			}
		}
		else {
			KAF_DECREF(startkey);
		}
	}
	return 0;
}

// Search non-Unicode key from Unicode table
static KafSizeT uStrKeys_lookupGenericThreadSafe(KafDictObject* _mp, KafDictKeysObject* _dk, KafObject* _key, KafHashT _hash) { // 1325
	return do_lookup(_mp, _dk, _key, _hash, compareUstr_genericThreadsafe);
}

static inline KAF_ALWAYS_INLINE KafIntT compareUStr_uStrThreadSafe(KafDictObject* _mp, KafDictKeysObject* _dk,
	void* _ep0, KafSizeT _ix, KafObject* _key, KafHashT _hash) { // 1330
	KafDictUStrEntry* ep_ = &((KafDictUStrEntry*)_ep0)[_ix];
	KafObject* startkey = (KafObject*)kafAtomic_loadPtrRelaxed(&ep_->key);
	if (startkey == _key) {
		return 1;
	}
	if (startkey != nullptr) {
		if (KAF_ISIMMORTAL(startkey)) {
			return (uStr_getHash(startkey) == _hash and uStr_eq(startkey, _key));
		}
		else {
			if (!kaf_tryIncRefCompare(&ep_->key, startkey)) {
				return DKIX_KEY_CHANGED;
			}
			if (uStr_getHash(startkey) == _hash and uStr_eq(startkey, _key)) {
				KAF_DECREF(startkey);
				return 1;
			}
			KAF_DECREF(startkey);
		}
	}
	return 0;
}

static KafSizeT KAF_HOT_FUNCTION uStrKeys_lookupUStrThreadSafe(KafDictKeysObject* _dk,
	KafObject* _key, KafHashT _hash) { // 1359
	return do_lookup(nullptr, _dk, _key, _hash, compareUStr_uStrThreadSafe);
}

static inline KAF_ALWAYS_INLINE KafIntT compareGeneric_threadSafe(KafDictObject* _mp, KafDictKeysObject* _dk,
	void* _ep0, KafSizeT _ix, KafObject* _key, KafHashT _hash) { // 1365
	KafDictKeyEntry* ep = &((KafDictKeyEntry*)_ep0)[_ix];
	KafObject* startkey = (KafObject*)kafAtomic_loadPtrRelaxed(&ep->key);
	if (startkey == _key) {
		return 1;
	}
	KafSizeT ep_hash = kafAtomic_loadSizeRelaxed(&ep->hash);
	if (ep_hash == _hash) {
		if (startkey == nullptr or !kaf_tryIncRefCompare(&ep->key, startkey)) {
			return DKIX_KEY_CHANGED;
		}
		KafIntT cmp = kafObject_richCompareBool(startkey, _key, KAF_EQ);
		KAF_DECREF(startkey);
		if (cmp < 0) {
			return DKIX_ERROR;
		}
		if (_dk == kafAtomic_loadPtrRelaxed(&_mp->keys) and
			startkey == kafAtomic_loadPtrRelaxed(&ep->key)) {
			return cmp;
		}
		else {
			/* The dict was mutated, restart */
			return DKIX_KEY_CHANGED;
		}
	}
	return 0;
}

static KafSizeT dictKeysGeneric_lookupThreadSafe(KafDictObject* _mp,
	KafDictKeysObject* _dk, KafObject* _key, KafHashT _hash) { // 1396
	return do_lookup(_mp, _dk, _key, _hash, compareGeneric_threadSafe);
}

KafSizeT kafDict_lookupThreadSafe(KafDictObject* _mp,
	KafObject* _key, KafHashT _hash, KafObject** _valueAddr) { // 1402
	KafDictKeysObject* dk_{};
	DictKeysKind_ kind{};
	KafSizeT ix_{};
	KafObject* value{};

	ensureShared_onRead(_mp);

	dk_ = (KafDictKeysObject*)kafAtomic_loadPtr(&_mp->keys);
	kind = (DictKeysKind_)dk_->kind;

	if (kind != DictKeysKind_::Dict_Keys_General) {
		if (KAFUSTR_CHECKEXACT(_key)) {
			ix_ = uStrKeys_lookupUStrThreadSafe(dk_, _key, _hash);
		}
		else {
			ix_ = uStrKeys_lookupGenericThreadSafe(_mp, dk_, _key, _hash);
		}
		if (ix_ == DKIX_KEY_CHANGED) {
			goto read_failed;
		}

		if (ix_ >= 0) {
			if (kind == DictKeysKind_::Dict_Keys_Split) {
				KafDictValues* values = (KafDictValues*)kafAtomic_loadPtr(&_mp->values);
				if (values == nullptr)
					goto read_failed;

				uint8_t capacity = kafAtomic_loadUint8Relaxed(&values->capacity);
				if (ix_ >= (KafSizeT)capacity)
					goto read_failed;

				value = kaf_tryXGetRef(&values->values[ix_]);
				if (value == nullptr)
					goto read_failed;

				if (values != kafAtomic_loadPtr(&_mp->values)) {
					KAF_DECREF(value);
					goto read_failed;
				}
			}
			else {
				value = kaf_tryXGetRef(&dk_uStrEntries(dk_)[ix_].value);
				if (value == nullptr) {
					goto read_failed;
				}

				if (dk_ != kafAtomic_loadPtr(&_mp->keys)) {
					KAF_DECREF(value);
					goto read_failed;
				}
			}
		}
		else {
			value = nullptr;
		}
	}
	else {
		ix_ = dictKeysGeneric_lookupThreadSafe(_mp, dk_, _key, _hash);
		if (ix_ == DKIX_KEY_CHANGED) {
			goto read_failed;
		}
		if (ix_ >= 0) {
			value = kaf_tryXGetRef(&dk_entries(dk_)[ix_].value);
			if (value == nullptr)
				goto read_failed;

			if (dk_ != kafAtomic_loadPtr(&_mp->keys)) {
				KAF_DECREF(value);
				goto read_failed;
			}
		}
		else {
			value = nullptr;
		}
	}

	*_valueAddr = value;
	return ix_;

read_failed:
	KAF_BEGIN_CRITICAL_SECTION(_mp);
	ix_ = kafDict_lookup(_mp, _key, _hash, &value);
	*_valueAddr = value;
	if (value != nullptr) {
		_kaf_newRefWithLock(value);
	}
	KAF_END_CRITICAL_SECTION();
	return ix_;
}


KafSizeT _kafDict_lookupThreadSafeStackRef(KafDictObject* _mp, KafObject* _key,
	KafHashT _hash, KafStackRef* _valueAddr) { // 1499
	KafDictKeysObject* dk = (KafDictKeysObject*)kafAtomic_loadPtr(&_mp->keys);
	if (dk->kind == DictKeysKind_::Dict_Keys_UStr and KAFUSTR_CHECKEXACT(_key)) {
		KafSizeT ix = uStrKeys_lookupUStrThreadSafe(dk, _key, _hash);
		if (ix == DKIX_EMPTY) {
			*_valueAddr = _kafStackRefNull_;
			return ix;
		}
		else if (ix >= 0) {
			KafObject** addr_of_value = &dk_uStrEntries(dk)[ix].value;
			KafObject* value = (KafObject*)kafAtomic_loadPtr(addr_of_value);
			if (value == nullptr) {
				*_valueAddr = _kafStackRefNull_;
				return DKIX_EMPTY;
			}
			if (KAF_ISIMMORTAL(value) or _kafObject_hasDeferredRefCount(value)) {
				*_valueAddr = KafStackRef({ .bits = (uintptr_t)value | KAF_TAG_DEFERRED });
				return ix;
			}
			if (kaf_tryIncRefCompare(addr_of_value, value)) {
				*_valueAddr = KAFSTACKREF_FROMKAFOBJECTSTEAL(value);
				return ix;
			}
		}
	}

	KafObject* obj{};
	KafSizeT ix = kafDict_lookupThreadSafe(_mp, _key, _hash, &obj);
	if (ix >= 0 and obj != nullptr) {
		*_valueAddr = KAFSTACKREF_FROMKAFOBJECTSTEAL(obj);
	}
	else {
		*_valueAddr = _kafStackRefNull_;
	}
	return ix;
}


KafIntT _kafDict_hasOnlyStringKeys(KafObject* _dict) { // 1511
	KafSizeT pos = 0;
	KafObject* key{}, * value{};
	/* Shortcut */
	if (((KafDictObject*)_dict)->keys->kind != DictKeysKind_::Dict_Keys_General)
		return 1;
	while (kafDict_next(_dict, &pos, &key, &value))
		if (!KAFUSTR_CHECK(key))
			return 0;
	return 1;
}



static inline KafIntT is_unusableSlot(KafSizeT _ix) { // 1585
	return _ix >= 0 or _ix == DKIX_DUMMY;
}

static KafSizeT find_emptySlot(KafDictKeysObject* _keys, KafHashT _hash) { // 1598
	const KafUSizeT mask = DK_MASK(_keys);
	KafUSizeT i_ = _hash & mask;
	KafSizeT ix_ = dictKeys_getIndex(_keys, i_);
	for (KafUSizeT perturb = _hash; is_unusableSlot(ix_);) {
		perturb >>= PERTURB_SHIFT;
		i_ = (i_ * 5 + perturb + 1) & mask;
		ix_ = dictKeys_getIndex(_keys, i_);
	}
	return i_;
}

static KafIntT insertion_resize(KafInterpreter* _interp,
	KafDictObject* _mp, KafIntT _uStr) { // 1614
	return dict_resize(_interp, _mp, calculate_log2KeySize(GROWTH_RATE(_mp)), _uStr);
}

static inline KafIntT insert_combinedDict(KafInterpreter* _interp, KafDictObject* _mp,
	KafHashT _hash, KafObject* _key, KafObject* _value) { // 1620
	if (_mp->keys->usable <= 0) {
		if (insertion_resize(_interp, _mp, 1) < 0) {
			return -1;
		}
	}

	_kafDict_notifyEvent(_interp, KafDictWatchEvent_::KafDict_Event_Added, _mp, _key, _value);
	_mp->keys->version = 0;

	KafSizeT hashpos = find_emptySlot(_mp->keys, _hash);
	dictKeys_setIndex(_mp->keys, hashpos, _mp->keys->nentries);

	if (DK_IS_USTR(_mp->keys)) {
		KafDictUStrEntry* ep_;
		ep_ = &dk_uStrEntries(_mp->keys)[_mp->keys->nentries];
		STORE_KEY(ep_, _key);
		STORE_VALUE(ep_, _value);
	}
	else {
		KafDictKeyEntry* ep_;
		ep_ = &dk_entries(_mp->keys)[_mp->keys->nentries];
		STORE_KEY(ep_, _key);
		STORE_VALUE(ep_, _value);
		STORE_HASH(ep_, _hash);
	}

	STORE_KEYS_USABLE(_mp->keys, _mp->keys->usable - 1);
	STORE_KEYS_NENTRIES(_mp->keys, _mp->keys->nentries + 1);
	return 0;
}

void _kafDict_enablePerThreadRefcounting(KafObject* _op) { // 1639
	KafSizeT id = _kafObject_assignUniqueId(_op);
	if ((uint64_t)id >= (uint64_t)DICT_UNIQUE_ID_MAX) {
		_kafObject_releaseUniqueId(id);
		return;
	}

	KafDictObject* mp = (KafDictObject*)_op;
	// Plus 1 so that watcherTag=0 represents an unassigned id
	mp->watcherTag += ((uint64_t)id + 1) << DICT_UNIQUE_ID_SHIFT;
}

static KafSizeT insert_splitKey(KafDictKeysObject* _keys,
	KafObject* _key, KafHashT _hash) { // 1658
	KafSizeT ix_{};

	ix_ = uStrKeys_lookupUStrThreadSafe(_keys, _key, _hash);
	if (ix_ >= 0) {
		return ix_;
	}

	LOCK_KEYS(_keys);
	ix_ = uStrKeys_lookupUStr(_keys, _key, _hash);
	if (ix_ == DKIX_EMPTY and _keys->usable > 0) {
		// Insert into new slot
		_keys->version = 0;
		KafSizeT hashpos = find_emptySlot(_keys, _hash);
		ix_ = _keys->nentries;
		dictKeys_setIndex(_keys, hashpos, ix_);
		KafDictUStrEntry* ep_ = &dk_uStrEntries(_keys)[ix_];
		STORE_SHARED_KEY(ep_->key, KAF_NEWREF(_key));
		splitKeys_entryAdded(_keys);
	}
	UNLOCK_KEYS(_keys);
	return ix_;
}

static void insert_splitValue(KafInterpreter* _interp,
	KafDictObject* _mp, KafObject* _key, KafObject* _value, KafSizeT ix_) { // 1689

	KafObject* oldValue = _mp->values->values[ix_];
	if (oldValue == nullptr) {
		_kafDict_notifyEvent(_interp, KafDictWatchEvent_::KafDict_Event_Added, _mp, _key, _value);
		STORE_SPLIT_VALUE(_mp, ix_, KAF_NEWREF(_value));
		kafDictValues_addToInsertionOrder(_mp->values, ix_);
		STORE_USED(_mp, _mp->used + 1);
	}
	else {
		_kafDict_notifyEvent(_interp, KafDictWatchEvent_::KafDict_Event_Modified, _mp, _key, _value);
		STORE_SPLIT_VALUE(_mp, ix_, KAF_NEWREF(_value));
		KAF_DECREF(oldValue);
	}
}

static KafIntT insert_dict(KafInterpreter* _interp, KafDictObject* _mp,
	KafObject* _key, KafUSizeT _hash, KafObject* _value) { // 1788
	KafObject* oldValue{};
	KafSizeT ix_{};
	if (DK_IS_USTR(_mp->keys) and !KAFUSTR_CHECKEXACT(_key)) {
		if (insertion_resize(_interp, _mp, 0) < 0)
			goto Fail;
	}

	if (KAFDICT_HASSPLITTABLE(_mp)) {
		KafSizeT ix_ = insert_splitKey(_mp->keys, _key, _hash);
		if (ix_ != DKIX_EMPTY) {
			insert_splitValue(_interp, _mp, _key, _value, ix_);
			KAF_DECREF(_key);
			KAF_DECREF(_value);
			return 0;
		}

		if (insertion_resize(_interp, _mp, 1) < 0) {
			goto Fail;
		}
	}

	ix_ = kafDict_lookup(_mp, _key, _hash, &oldValue);
	if (ix_ == DKIX_ERROR)
		goto Fail;

	if (ix_ == DKIX_EMPTY) {
		if (insert_combinedDict(_interp, _mp, _hash, _key, _value) < 0) {
			goto Fail;
		}
		STORE_USED(_mp, _mp->used + 1);
		return 0;
	}

	if (oldValue != _value) {
		_kafDict_notifyEvent(
			_interp, KafDictWatchEvent_::KafDict_Event_Modified, _mp, _key, _value);
		if (DK_IS_USTR(_mp->keys)) {
			KafDictUStrEntry* ep_ = &dk_uStrEntries(_mp->keys)[ix_];
			STORE_VALUE(ep_, _value);
		}
		else {
			KafDictKeyEntry* ep_ = &dk_entries(_mp->keys)[ix_];
			STORE_VALUE(ep_, _value);
		}
	}
	KAF_XDECREF(oldValue); /* which **CAN** re-enter */
	KAF_DECREF(_key);
	return 0;

Fail:
	KAF_DECREF(_value);
	KAF_DECREF(_key);
	return -1;
}

static KafIntT insertTo_emptyDict(KafInterpreter* _interp, KafDictObject* _mp,
	KafObject* _key, KafHashT _hash, KafObject* _value) { // 1795

	KafIntT uStr = KAFUSTR_CHECKEXACT(_key);
	KafDictKeysObject* newKeys = new_keysObject(
		_interp, KAFDICT_LOG_MINSIZE, uStr);
	if (newKeys == nullptr) {
		KAF_DECREF(_key);
		KAF_DECREF(_value);
		return -1;
	}
	_kafDict_notifyEvent(_interp, KafDictWatchEvent_::KafDict_Event_Added, _mp, _key, _value);

	KafUSizeT hasPos = (KafUSizeT)_hash & (KAFDICT_MINSIZE - 1);
	dictKeys_setIndex(newKeys, hasPos, 0);
	if (uStr) {
		KafDictUStrEntry* ep_ = dk_uStrEntries(newKeys);
		ep_->key = _key;
		STORE_VALUE(ep_, _value);
	}
	else {
		KafDictKeyEntry* ep_ = dk_entries(newKeys);
		ep_->key = _key;
		ep_->hash = _hash;
		STORE_VALUE(ep_, _value);
	}
	STORE_USED(_mp, _mp->used + 1);
	newKeys->usable--;
	newKeys->nentries++;
	kafAtomic_storePtrRelease(&_mp->keys, newKeys);
	return 0;
}

static void build_indicesGeneric(KafDictKeysObject* _keys,
	KafDictKeyEntry* ep_, KafSizeT _n) { // 1847
	KafUSizeT mask = DK_MASK(_keys);
	for (KafSizeT ix_ = 0; ix_ != _n; ix_++, ep_++) {
		KafUSizeT hash = ep_->hash;
		KafUSizeT i = hash & mask;
		for (KafUSizeT perturb = hash; dictKeys_getIndex(_keys, i) != DKIX_EMPTY;) {
			perturb >>= PERTURB_SHIFT;
			i = mask & (i * 5 + perturb + 1);
		}
		dictKeys_setIndex(_keys, i, ix_);
	}
}

static void build_indicesUStr(KafDictKeysObject* _keys,
	KafDictUStrEntry* ep_, KafSizeT _n) { // 1862
	KafUSizeT mask = DK_MASK(_keys);
	for (KafSizeT ix_ = 0; ix_ != _n; ix_++, ep_++) {
		KafHashT hash = uStr_getHash(ep_->key);
		KafUSizeT i = hash & mask;
		for (KafUSizeT perturb = hash; dictKeys_getIndex(_keys, i) != DKIX_EMPTY;) {
			perturb >>= PERTURB_SHIFT;
			i = mask & (i * 5 + perturb + 1);
		}
		dictKeys_setIndex(_keys, i, ix_);
	}
}

static KafIntT dict_resize(KafInterpreter* _interp, KafDictObject* _mp,
	uint8_t _log2NewSize, KafIntT _uStr) { // 1892
	KafDictKeysObject* oldkeys{}, * newkeys{};
	KafDictValues* oldValues{};

	if (_log2NewSize >= SIZEOF_SIZE_T * 8) {
		//kafErr_noMemory();
		return -1;
	}

	oldkeys = _mp->keys;
	oldValues = _mp->values;

	if (!DK_IS_USTR(oldkeys)) {
		_uStr = 0;
	}

	ensureShared_onResize(_mp);

	newkeys = new_keysObject(_interp, _log2NewSize, _uStr);
	if (newkeys == nullptr) {
		return -1;
	}

	KafSizeT numentries = _mp->used;

	if (oldValues != nullptr) {
		LOCK_KEYS(oldkeys);
		KafDictUStrEntry* oldentries = dk_uStrEntries(oldkeys);

		if (newkeys->kind == Dict_Keys_General) {
			KafDictKeyEntry* newentries = dk_entries(newkeys);

			for (KafSizeT i = 0; i < numentries; i++) {
				KafIntT index = getIndex_fromOrder(_mp, i);
				KafDictUStrEntry* ep_ = &oldentries[index];
				newentries[i].key = KAF_NEWREF(ep_->key);
				newentries[i].hash = uStr_getHash(ep_->key);
				newentries[i].value = oldValues->values[index];
			}
			build_indicesGeneric(newkeys, newentries, numentries);
		}
		else { // split -> combined uStr
			KafDictUStrEntry* newentries = dk_uStrEntries(newkeys);

			for (KafSizeT i = 0; i < numentries; i++) {
				KafIntT index = getIndex_fromOrder(_mp, i);
				KafDictUStrEntry* ep_ = &oldentries[index];
				newentries[i].key = KAF_NEWREF(ep_->key);
				newentries[i].value = oldValues->values[index];
			}
			build_indicesUStr(newkeys, newentries, numentries);
		}
		UNLOCK_KEYS(oldkeys);
		set_keys(_mp, newkeys);
		dictKeys_decRef(_interp, oldkeys, IS_DICT_SHARED(_mp));
		set_values(_mp, nullptr);
		if (oldValues->embedded) {
			kafAtomic_storeUint8(&oldValues->valid, 0);
		}
		else {
			free_values(oldValues, IS_DICT_SHARED(_mp));
		}
	}
	else {  // oldkeys is combined.
		if (oldkeys->kind == DictKeysKind_::Dict_Keys_General) {
			// generic -> generic
			KafDictKeyEntry* oldentries = dk_entries(oldkeys);
			KafDictKeyEntry* newentries = dk_entries(newkeys);
			if (oldkeys->nentries == numentries) {
				memcpy(newentries, oldentries, numentries * sizeof(KafDictKeyEntry));
			}
			else {
				KafDictKeyEntry* ep_ = oldentries;
				for (KafSizeT i = 0; i < numentries; i++) {
					while (ep_->value == nullptr)
						ep_++;
					newentries[i] = *ep_++;
				}
			}
			build_indicesGeneric(newkeys, newentries, numentries);
		}
		else {  // oldkeys is combined uStr
			KafDictUStrEntry* oldentries = dk_uStrEntries(oldkeys);
			if (_uStr) { // combined uStr -> combined uStr
				KafDictUStrEntry* newentries = dk_uStrEntries(newkeys);
				if (oldkeys->nentries == numentries and _mp->keys->kind == DictKeysKind_::Dict_Keys_UStr) {
					memcpy(newentries, oldentries, numentries * sizeof(KafDictUStrEntry));
				}
				else {
					KafDictUStrEntry* ep_ = oldentries;
					for (KafSizeT i = 0; i < numentries; i++) {
						while (ep_->value == nullptr)
							ep_++;
						newentries[i] = *ep_++;
					}
				}
				build_indicesUStr(newkeys, newentries, numentries);
			}
			else { // combined uStr -> generic
				KafDictKeyEntry* newentries = dk_entries(newkeys);
				KafDictUStrEntry* ep_ = oldentries;
				for (KafSizeT i = 0; i < numentries; i++) {
					while (ep_->value == nullptr)
						ep_++;
					newentries[i].key = ep_->key;
					newentries[i].hash = uStr_getHash(ep_->key);
					newentries[i].value = ep_->value;
					ep_++;
				}
				build_indicesGeneric(newkeys, newentries, numentries);
			}
		}

		set_keys(_mp, newkeys);

		if (oldkeys != KAF_EMPTY_KEYS) {
			free_keysObject(oldkeys, IS_DICT_SHARED(_mp));
		}
	}

	STORE_KEYS_USABLE(_mp->keys, _mp->keys->usable - numentries);
	STORE_KEYS_NENTRIES(_mp->keys, numentries);
	return 0;
}

static KafObject* dictNew_presized(KafInterpreter* _interp, KafSizeT _minused, bool _uStr) { // 2044
	const uint8_t log2MaxPresize = 17;
	const KafSizeT maxPresize = ((KafSizeT)1) << log2MaxPresize;
	uint8_t log2NewSize{};
	KafDictKeysObject* newKeys{};

	if (_minused <= USABLE_FRACTION(KAFDICT_MINSIZE)) {
		return kafDict_new();
	}
	if (_minused > USABLE_FRACTION(maxPresize)) {
		log2NewSize = log2MaxPresize;
	}
	else {
		log2NewSize = estimate_log2Keysize(_minused);
	}

	newKeys = new_keysObject(_interp, log2NewSize, _uStr);
	if (newKeys == nullptr)
		return nullptr;
	return new_dict(_interp, newKeys, nullptr, 0, 0);
}

KafObject* _kafDict_newPresized(KafSizeT _minused) { // 2072
	KafInterpreter* interp = _kafInterpreter_get();
	return dictNew_presized(interp, _minused, false);
}

KafObject* _kafDict_fromItems(KafObject* const* _keys, KafSizeT _keysOffset,
	KafObject* const* _values, KafSizeT _valuesOffset, KafSizeT _length) { // 2079
	bool uStr = true;
	KafObject* const* ks_ = _keys;
	KafInterpreter* interp = _kafInterpreter_get();

	for (KafSizeT i = 0; i < _length; i++) {
		if (!KAFUSTR_CHECKEXACT(*ks_)) {
			uStr = false;
			break;
		}
		ks_ += _keysOffset;
	}

	KafObject* dict = dictNew_presized(interp, _length, uStr);
	if (dict == nullptr) {
		return nullptr;
	}

	ks_ = _keys;
	KafObject* const* vs_ = _values;

	for (KafSizeT i = 0; i < _length; i++) {
		KafObject* key = *ks_;
		KafObject* value = *vs_;
		if (setItem_lockHeld((KafDictObject*)dict, key, value) < 0) {
			KAF_DECREF(dict);
			return nullptr;
		}
		ks_ += _keysOffset;
		vs_ += _valuesOffset;
	}

	return dict;
}


static KafObject* dict_getItem(KafObject* _op,
	KafObject* _key, const char* _warnmsg) { // 2127
	if (!KAFDICT_CHECK(_op)) {
		return nullptr;
	}
	KafDictObject* mp = (KafDictObject*)_op;

	KafHashT hash = kafObject_hashFast(_key);
	if (hash == -1) {
		//kafErr_formatUnraisable(warnmsg);
		return nullptr;
	}

	KafThread* tstate = _kafThread_get();

	/* Preserve the existing exception */
	KafObject* value{};
	KafSizeT ix{}; (void)ix;

	KafObject* exc = _kafErr_getRaisedException(tstate);

	ix = kafDict_lookupThreadSafe(mp, _key, hash, &value);
	KAF_XDECREF(value);


	/* Ignore any exception raised by the lookup */
	KafObject* exc2 = _kafErr_occurred(tstate);
	if (exc2 and !kafErr_givenExceptionMatches(exc2, _kafExcKeyError_)) {
		//kafErr_formatUnraisable(warnmsg);
	}
	_kafErr_setRaisedException(tstate, exc);

	return value;  // borrowed reference
}

KafObject* kafDict_getItem(KafObject* _op, KafObject* _key) { // 2171
	return dict_getItem(_op, _key,
		"Exception ignored in kafDict_getItem(); consider using "
		"kafDict_getItemRef() or kafDict_getItemWithError()");
}


KafObject* _kafDict_getItemKnownHash(KafObject* _op,
	KafObject* _key, KafHashT _hash) { // 2200
	KafSizeT ix{}; (void)ix;
	KafDictObject* mp = (KafDictObject*)_op;
	KafObject* value;

	if (!KAFDICT_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}

	ix = kafDict_lookupThreadSafe(mp, _key, _hash, &value);
	KAF_XDECREF(value);
	return value;  // borrowed reference
}


KafIntT kafDict_getItemRefKnownHash(KafDictObject* _op, KafObject* _key,
	KafHashT _hash, KafObject** _result) { // 2249
	KafObject* value{};
	KafSizeT ix_ = kafDict_lookupThreadSafe(_op, _key, _hash, &value);
	if (ix_ == DKIX_ERROR) {
		*_result = nullptr;
		return -1;
	}
	if (value == nullptr) {
		*_result = nullptr;
		return 0;  // missing key
	}
	*_result = value;
	return 1;  // key is present
}

KafIntT kafDict_getItemRef(KafObject* _op,
	KafObject* _key, KafObject** _result) { // 2275
	if (!KAFDICT_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		*_result = nullptr;
		return -1;
	}

	KafHashT hash = kafObject_hashFast(_key);
	if (hash == -1) {
		*_result = nullptr;
		return -1;
	}

	return kafDict_getItemRefKnownHash((KafDictObject*)_op, _key, hash, _result);
}

KafObject* kafDict_getItemWithError(KafObject* _op, KafObject* _key) { // 2323
	KafSizeT ix{}; (void)ix;
	KafHashT hash{};
	KafDictObject* mp = (KafDictObject*)_op;
	KafObject* value;

	if (!KAFDICT_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	hash = kafObject_hashFast(_key);
	if (hash == -1) {
		return nullptr;
	}

	ix = kafDict_lookupThreadSafe(mp, _key, hash, &value);
	KAF_XDECREF(value);
	return value;  // borrowed reference
}

KafObject* _kafDict_getItemWithError(KafObject* _dp, KafObject* _kv) { // 2350
	KafHashT hash = KAF_TYPE(_kv)->hash(_kv);
	if (hash == -1) {
		return nullptr;
	}
	return _kafDict_getItemKnownHash(_dp, _kv, hash);  // borrowed reference
}

KafObject* _kafDict_loadGlobal(KafDictObject* _globals,
	KafDictObject* _builtins, KafObject* _key) { // 2398
	KafSizeT ix{};
	KafHashT hash{};
	KafObject* value{};

	hash = kafObject_hashFast(_key);
	if (hash == -1) {
		return nullptr;
	}

	/* namespace 1: globals */
	ix = kafDict_lookupThreadSafe(_globals, _key, hash, &value);
	if (ix == DKIX_ERROR)
		return nullptr;
	if (ix != DKIX_EMPTY and value != nullptr)
		return value;

	/* namespace 2: builtins */
	ix = kafDict_lookupThreadSafe(_builtins, _key, hash, &value);
	return value;
}

KafObject* _kafDict_loadBuiltinsFromGlobals(KafObject* _globals) { // 2514
	if (!KAFDICT_CHECK(_globals)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}

	KafDictObject* mp = (KafDictObject*)_globals;
	KafObject* key = &KAF_ID(__builtins__);
	KafHashT hash = uStr_getHash(key);

	KafStackRef ref{};
	KafSizeT ix = _kafDict_lookupThreadSafeStackRef(mp, key, hash, &ref);
	if (ix == DKIX_ERROR) {
		return nullptr;
	}
	if (KAFSTACKREF_ISNULL(ref)) {
		return KAF_NEWREF(kafEval_getBuiltins());
	}
	KafObject* builtins = kafStackRef_asKafObjectBorrow(ref);
	if (KAFMODULE_CHECK(builtins)) {
		builtins = _kafModule_getDict(builtins);
	}
	_kaf_increfBuiltins(builtins);
	KAFSTACKREF_CLOSE(ref);
	return builtins;
}

static KafIntT setItemTake2_lockHeld(KafDictObject* _mp,
	KafObject* _key, KafObject* _value) { // 2424
	KafHashT hash = kafObject_hashFast(_key);
	if (hash == -1) {
		KAF_DECREF(_key);
		KAF_DECREF(_value);
		return -1;
	}

	KafInterpreter* interp = _kafInterpreter_get();

	if (_mp->keys == KAF_EMPTY_KEYS) {
		return insertTo_emptyDict(interp, _mp, _key, hash, _value);
	}
	return insert_dict(interp, _mp, _key, hash, _value);
}

KafIntT kafDict_setItemTake2(KafDictObject* _mp,
	KafObject* _key, KafObject* _value) { // 2449
	KafIntT res_{};
	KAF_BEGIN_CRITICAL_SECTION(_mp);
	res_ = setItemTake2_lockHeld(_mp, _key, _value);
	KAF_END_CRITICAL_SECTION();
	return res_;
}


KafIntT kafDict_setItem(KafObject* _op,
	KafObject* _key, KafObject* _value) { // 2465
	if (!KAFDICT_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	return kafDict_setItemTake2((KafDictObject*)_op,
		KAF_NEWREF(_key), KAF_NEWREF(_value));
}

void _kafDict_loadGlobalStackRef(KafDictObject* _globals, KafDictObject* _builtins,
	KafObject* _key, KafStackRef* _res) { // 2471
	KafSizeT ix{};
	KafHashT hash{};

	hash = kafObject_hashFast(_key);
	if (hash == -1) {
		*_res = _kafStackRefNull_;
		return;
	}

	/* namespace 1: globals */
	ix = _kafDict_lookupThreadSafeStackRef(_globals, _key, hash, _res);
	if (ix == DKIX_ERROR) {
		return;
	}
	if (ix != DKIX_EMPTY and !KAFSTACKREF_ISNULL(*_res)) {
		return;
	}

	/* namespace 2: builtins */
	ix = _kafDict_lookupThreadSafeStackRef(_builtins, _key, hash, _res);
}

static KafIntT setItem_lockHeld(KafDictObject* _mp,
	KafObject* _key, KafObject* _value) { // 2477
	return setItemTake2_lockHeld(_mp, KAF_NEWREF(_key), KAF_NEWREF(_value));
}



static void deleteIndex_fromValues(KafDictValues* _values, KafSizeT _ix) { // 2518
	uint8_t* array = getInsertion_orderArray(_values);
	KafIntT size = _values->size;
	KafIntT i_{};
	//for (i_ = 0; array[i_] != _ix; i_++) {
	//	assert(i_ < size);
	//}
	size--;
	for (; i_ < size; i_++) {
		array[i_] = array[i_ + 1];
	}
	_values->size = size;
}


static void delItem_common(KafDictObject* _mp, KafHashT _hash, KafSizeT _ix,
	KafObject* _old_value) { // 2536
	KafObject* oldKey{};

	KafSizeT hashPos = lookDict_index(_mp->keys, _hash, _ix);

	STORE_USED(_mp, _mp->used - 1);
	if (KAFDICT_HASSPLITTABLE(_mp)) {
		STORE_SPLIT_VALUE(_mp, _ix, nullptr);
		deleteIndex_fromValues(_mp->values, _ix);
	}
	else {
		_mp->keys->version = 0;
		dictKeys_setIndex(_mp->keys, hashPos, DKIX_DUMMY);
		if (DK_IS_USTR(_mp->keys)) {
			KafDictUStrEntry* ep = &dk_uStrEntries(_mp->keys)[_ix];
			oldKey = ep->key;
			STORE_KEY(ep, nullptr);
			STORE_VALUE(ep, nullptr);
		}
		else {
			KafDictKeyEntry* ep = &dk_entries(_mp->keys)[_ix];
			oldKey = ep->key;
			STORE_KEY(ep, nullptr);
			STORE_VALUE(ep, nullptr);
			STORE_HASH(ep, 0);
		}
		KAF_DECREF(oldKey);
	}
	KAF_DECREF(_old_value);
}


KafIntT kafDict_delItem(KafObject* _op, KafObject* _key) { // 2580
	KafHashT hash = kafObject_hashFast(_key);
	if (hash == -1) {
		return -1;
	}

	return kafDict_delItemKnownHash(_op, _key, hash);
}


static KafIntT delItem_knownHashLockHeld(KafObject* _op,
	KafObject* _key, KafHashT _hash) { // 2592
	KafSizeT ix_{};
	KafDictObject* mp_{};
	KafObject* oldValue{};

	if (!KAFDICT_CHECK(_op)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	mp_ = (KafDictObject*)_op;
	ix_ = kafDict_lookup(mp_, _key, _hash, &oldValue);
	if (ix_ == DKIX_ERROR)
		return -1;
	if (ix_ == DKIX_EMPTY or oldValue == nullptr) {
		//kafErr_setKeyError(key);
		return -1;
	}

	KafInterpreter* interp = _kafInterpreter_get();
	_kafDict_notifyEvent(interp, KafDictWatchEvent_::KafDict_Event_Deleted, mp_, _key, nullptr);
	delItem_common(mp_, _hash, ix_, oldValue);
	return 0;
}


KafIntT kafDict_delItemKnownHash(KafObject* _op,
	KafObject* _key, KafHashT _hash) { // 2624
	KafIntT res{};
	KAF_BEGIN_CRITICAL_SECTION(_op);
	res = delItem_knownHashLockHeld(_op, _key, _hash);
	KAF_END_CRITICAL_SECTION();
	return res;
}

KafIntT _kafDict_next(KafObject* _op, KafSizeT* _ppos, KafObject** _pKey,
	KafObject** _pValue, KafHashT* _pHash) { // 2755
	KafSizeT i{};
	KafDictObject* mp{};
	KafObject* key{}, * value{};
	KafHashT hash{};

	if (!KAFDICT_CHECK(_op))
		return 0;

	mp = (KafDictObject*)_op;
	i = *_ppos;
	if (KAFDICT_HASSPLITTABLE(mp)) {
		if (i < 0 or i >= mp->used)
			return 0;
		KafIntT index = getIndex_fromOrder(mp, i);
		value = mp->values->values[index];
		key = (KafObject*)LOAD_SHARED_KEY(dk_uStrEntries(mp->keys)[index].key);
		hash = uStr_getHash(key);
	}
	else {
		KafSizeT n = mp->keys->nentries;
		if (i < 0 or i >= n)
			return 0;
		if (DK_IS_USTR(mp->keys)) {
			KafDictUStrEntry* entryPtr = &dk_uStrEntries(mp->keys)[i];
			while (i < n and entryPtr->value == nullptr) {
				entryPtr++;
				i++;
			}
			if (i >= n)
				return 0;
			key = entryPtr->key;
			hash = uStr_getHash(entryPtr->key);
			value = entryPtr->value;
		}
		else {
			KafDictKeyEntry* entryPtr = &dk_entries(mp->keys)[i];
			while (i < n and entryPtr->value == nullptr) {
				entryPtr++;
				i++;
			}
			if (i >= n)
				return 0;
			key = entryPtr->key;
			hash = entryPtr->hash;
			value = entryPtr->value;
		}
	}
	*_ppos = i + 1;
	if (_pKey)
		*_pKey = key;
	if (_pValue)
		*_pValue = value;
	if (_pHash)
		*_pHash = hash;
	return 1;
}

KafIntT kafDict_next(KafObject* _op, KafSizeT* _pPos, KafObject** _pKey, KafObject** _pValue) { // 2836
	return _kafDict_next(_op, _pPos, _pKey, _pValue, nullptr);
}


KafIntT kafDict_popKnownHash(KafDictObject* _mp, KafObject* _key,
	KafHashT _hash, KafObject** _result) { // 2843

	if (_mp->used == 0) {
		if (_result) {
			*_result = nullptr;
		}
		return 0;
	}

	KafObject* oldValue{};
	KafSizeT ix = kafDict_lookup(_mp, _key, _hash, &oldValue);
	if (ix == DKIX_ERROR) {
		if (_result) {
			*_result = nullptr;
		}
		return -1;
	}

	if (ix == DKIX_EMPTY or oldValue == nullptr) {
		if (_result) {
			*_result = nullptr;
		}
		return 0;
	}

	KafInterpreter* interp = _kafInterpreter_get();
	_kafDict_notifyEvent(interp, KafDictWatchEvent_::KafDict_Event_Deleted, _mp, _key, nullptr);
	delItem_common(_mp, _hash, ix, KAF_NEWREF(oldValue));

	if (_result) {
		*_result = oldValue;
	}
	else {
		KAF_DECREF(oldValue);
	}
	return 1;
}

static KafIntT pop_lockHeld(KafObject* _op,
	KafObject* _key, KafObject** _result) { // 2890
	if (!KAFDICT_CHECK(_op)) {
		if (_result) {
			*_result = nullptr;
		}
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	KafDictObject* dict = (KafDictObject*)_op;

	if (dict->used == 0) {
		if (_result) {
			*_result = nullptr;
		}
		return 0;
	}

	KafHashT hash = kafObject_hashFast(_key);
	if (hash == -1) {
		if (_result) {
			*_result = nullptr;
		}
		return -1;
	}
	return kafDict_popKnownHash(dict, _key, hash, _result);
}



KafIntT kafDict_pop(KafObject* _op,
	KafObject* _key, KafObject** _result) { // 2921
	KafIntT err{};
	KAF_BEGIN_CRITICAL_SECTION(_op);
	err = pop_lockHeld(_op, _key, _result);
	KAF_END_CRITICAL_SECTION();

	return err;
}


KafIntT kafDict_popString(KafObject* _op,
	const char* _key, KafObject** _result) { // 2933
	KafObject* keyObj = kafUStr_fromString(_key);
	if (keyObj == nullptr) {
		if (_result != nullptr) {
			*_result = nullptr;
		}
		return -1;
	}

	KafIntT res = kafDict_pop(_op, keyObj, _result);
	KAF_DECREF(keyObj);
	return res;
}


KafObject* _kafDict_pop(KafObject* _dict,
	KafObject* _key, KafObject* _defaultValue) { // 3069
	KafObject* result{};
	if (kafDict_pop(_dict, _key, &result) == 0) {
		if (_defaultValue != nullptr) {
			return KAF_NEWREF(_defaultValue);
		}
		//_kafErr_setKeyError(_key);
		return nullptr;
	}
	return result;
}


static void dict_dealloc(KafObject* _self) { // 3089
	KafDictObject* mp = (KafDictObject*)_self;
	KafInterpreter* interp = _kafInterpreter_get();
	KAF_SET_REFCNT(mp, 1);
	_kafDict_notifyEvent(interp, KafDictWatchEvent_::KafDict_Event_Deallocated, mp, nullptr, nullptr);
	if (KAF_REFCNT(mp) > 1) {
		KAF_SET_REFCNT(mp, KAF_REFCNT(mp) - 1);
		return;
	}
	KAF_SET_REFCNT(mp, 0);
	KafDictValues* values = mp->values;
	KafDictKeysObject* keys = mp->keys;
	KafSizeT i{}, n{};

	kafObject_gcUnTrack(mp);
	KAF_TRASHCAN_BEGIN(mp, dict_dealloc)
		if (values != nullptr) {
			if (values->embedded == 0) {
				for (i = 0, n = mp->keys->nentries; i < n; i++) {
					KAF_XDECREF(values->values[i]);
				}
				free_values(values, false);
			}
			dictKeys_decRef(interp, keys, false);
		}
		else if (keys != nullptr) {
			dictKeys_decRef(interp, keys, false);
		}
	if (KAF_IS_TYPE(mp, &_kafDictType_)) {
		KAF_FREELIST_FREE(dicts, DICTS, mp, KAF_TYPE(mp)->free);
	}
	else {
		KAF_TYPE(mp)->free((KafObject*)mp);
	}
	KAF_TRASHCAN_END
}


static KafObject* dictRepr_lockHeld(KafObject* _self) { // 3132
	KafDictObject* mp = (KafDictObject*)_self;
	KafObject* key = nullptr, * value = nullptr;

	KafSizeT i = 0; //* kaf
	KafIntT first = 1;

	KafIntT res = kaf_reprEnter((KafObject*)mp);
	if (res != 0) {
		return (res > 0 ? kafUStr_fromString("{...}") : nullptr);
	}

	if (mp->used == 0) {
		kaf_reprLeave((KafObject*)mp);
		return kafUStr_fromString("{}");
	}

	// "{" + "1: 2" + ", 3: 4" * (len - 1) + "}"
	KafSizeT prealloc = 1 + 4 + 6 * (mp->used - 1) + 1;
	KafUStrWriter* writer = kafUStrWriter_create(prealloc);
	if (writer == nullptr) {
		goto error;
	}

	if (kafUStrWriter_writeChar(writer, '{') < 0) {
		goto error;
	}

	/* Do repr() on each key+value pair, and insert ": " between them.
	   Note that repr may mutate the dict. */
	i = 0;
	first = 1;
	while (_kafDict_next((KafObject*)mp, &i, &key, &value, nullptr)) {
		// Prevent repr from deleting key or value during key format.
		KAF_INCREF(key);
		KAF_INCREF(value);

		if (!first) {
			// Write ", "
			if (kafUStrWriter_writeChar(writer, ',') < 0) {
				goto error;
			}
			if (kafUStrWriter_writeChar(writer, ' ') < 0) {
				goto error;
			}
		}
		first = 0;

		// Write repr(key)
		if (kafUStrWriter_writeRepr(writer, key) < 0) {
			goto error;
		}

		// Write ": "
		if (kafUStrWriter_writeChar(writer, ':') < 0) {
			goto error;
		}
		if (kafUStrWriter_writeChar(writer, ' ') < 0) {
			goto error;
		}

		// Write repr(value)
		if (kafUStrWriter_writeRepr(writer, value) < 0) {
			goto error;
		}

		KAF_CLEAR(key);
		KAF_CLEAR(value);
	}

	if (kafUStrWriter_writeChar(writer, '}') < 0) {
		goto error;
	}

	kaf_reprLeave((KafObject*)mp);

	return kafUStrWriter_finish(writer);

error:
	kaf_reprLeave((KafObject*)mp);
	kafUStrWriter_discard(writer);
	KAF_XDECREF(key);
	KAF_XDECREF(value);
	return nullptr;
}

static KafObject* dict_repr(KafObject* _self) { // 3218
	KafObject* res{};
	KAF_BEGIN_CRITICAL_SECTION(_self);
	res = dictRepr_lockHeld(_self);
	KAF_END_CRITICAL_SECTION();
	return res;
}


static KafSizeT dict_length(KafObject* _self) { // 3228
	return kafAtomic_loadSizeRelaxed(&((KafDictObject*)_self)->used);
}

static KafObject* dict_subscript(KafObject* _self, KafObject* _key) { // 3234
	KafDictObject* mp = (KafDictObject*)_self;
	KafSizeT ix{};
	KafHashT hash{};
	KafObject* value{};

	hash = kafObject_hashFast(_key);
	if (hash == -1) {
		return nullptr;
	}
	ix = kafDict_lookupThreadSafe(mp, _key, hash, &value);
	if (ix == DKIX_ERROR)
		return nullptr;
	if (ix == DKIX_EMPTY or value == nullptr) {
		//if (!KAFDICT_CHECKEXACT(mp)) {
		//	KafObject* missing{}, * res{};
		//	missing = _kafObject_lookupSpecial(
		//		(KafObject*)mp, &KAF_ID(__missing__));
		//	if (missing != nullptr) {
		//		res = kafObject_callOneArg(missing, _key);
		//		KAF_DECREF(missing);
		//		return res;
		//	}
		//	else if (kafErr_occurred())
		//		return nullptr;
		//}
		_kafErr_setKeyError(_key);
		return nullptr;
	}
	return value;
}

static KafIntT dict_assSub(KafObject* _mp, KafObject* _v, KafObject* _w) { // 3269
	if (_w == nullptr)
		return kafDict_delItem(_mp, _v);
	else
		return kafDict_setItem(_mp, _v, _w);
}

static KafMappingMethods _dictAsMapping_ = { // 3278
	.length = dict_length,
	.subscript = dict_subscript,
	.assSubscript = dict_assSub,
};


static KafObject* keys_lockHeld(KafObject* _dict) { // 3284
	if (_dict == nullptr or !KAFDICT_CHECK(_dict)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	KafDictObject* mp = (KafDictObject*)_dict;
	KafObject* v{};
	KafSizeT n{};

again:
	n = mp->used;
	v = kafList_new(n);
	if (v == nullptr) return nullptr;
	if (n != mp->used) {
		KAF_DECREF(v);
		goto again;
	}

	KafSizeT j = 0, pos = 0;
	KafObject* key{};
	while (_kafDict_next((KafObject*)mp, &pos, &key, nullptr, nullptr)) {
		KAFLIST_SET_ITEM(v, j, KAF_NEWREF(key));
		j++;
	}
	return v;
}

KafObject* kafDict_keys(KafObject* _dict) { // 3322
	KafObject* res{};
	KAF_BEGIN_CRITICAL_SECTION(_dict);
	res = keys_lockHeld(_dict);
	KAF_END_CRITICAL_SECTION();

	return res;
}


static KafIntT dict_dictMerge(KafInterpreter* interp, KafDictObject* mp, KafDictObject* other, KafIntT override) { // 3619
	if (other == mp or other->used == 0)
		return 0;
	if (mp->used == 0) {
		override = 1;
		KafDictKeysObject* okeys = other->keys;

		if (mp->values == nullptr and
			other->values == nullptr and
			other->used == okeys->nentries and
			(DK_LOG_SIZE(okeys) == KAFDICT_LOG_MINSIZE or
				USABLE_FRACTION(DK_SIZE(okeys) / 2) < other->used)
			) {
			_kafDict_notifyEvent(interp, KafDictWatchEvent_::KafDict_Event_Cloned,
				mp, (KafObject*)other, nullptr);
			KafDictKeysObject* keys = cloneCombined_dictKeys(other);
			if (keys == nullptr)
				return -1;

			ensureShared_onResize(mp);
			dictKeys_decRef(interp, mp->keys, IS_DICT_SHARED(mp));
			mp->keys = keys;
			STORE_USED(mp, other->used);

			if (KAFOBJECT_GC_IS_TRACKED(other)
				and !KAFOBJECT_GC_IS_TRACKED(mp)) {
				/* Maintain tracking. */
				KAFOBJECT_GC_TRACK(mp);
			}

			return 0;
		}
	}

	if (USABLE_FRACTION(DK_SIZE(mp->keys)) < other->used) {
		KafIntT unicode = DK_IS_USTR(other->keys);
		if (dict_resize(interp, mp,
			estimate_log2Keysize(mp->used + other->used),
			unicode)) {
			return -1;
		}
	}

	KafSizeT orig_size = other->keys->nentries;
	KafSizeT pos = 0;
	KafHashT hash{};
	KafObject* key{}, * value{};

	while (_kafDict_next((KafObject*)other, &pos, &key, &value, &hash)) {
		KafIntT err = 0;
		KAF_INCREF(key);
		KAF_INCREF(value);
		if (override == 1) {
			err = insert_dict(interp, mp,
				KAF_NEWREF(key), hash, KAF_NEWREF(value));
		}
		else {
			err = kafDict_containsKnownHash((KafObject*)mp, key, hash);
			if (err == 0) {
				err = insert_dict(interp, mp,
					KAF_NEWREF(key), hash, KAF_NEWREF(value));
			}
			else if (err > 0) {
				if (override != 0) {
					//_kafErr_setKeyError(key);
					KAF_DECREF(value);
					KAF_DECREF(key);
					return -1;
				}
				err = 0;
			}
		}
		KAF_DECREF(value);
		KAF_DECREF(key);
		if (err != 0)
			return -1;

		if (orig_size != other->keys->nentries) {
			kafErr_setString(_kafExcRuntimeError_,
				"إجراء تغيير على الفهرس أثناء تحديثه");
			return -1;
		}
	}
	return 0;
}

static KafIntT dict_merge(KafInterpreter* interp,
	KafObject* a, KafObject* b, KafIntT override) { // 3720
	KafDictObject* mp{}, * other{};

	if (a == nullptr or !KAFDICT_CHECK(a) or b == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	mp = (KafDictObject*)a;
	int res = 0;
	if (KAFDICT_CHECK(b) and (KAF_TYPE(b)->iter == dict_iter)) {
		other = (KafDictObject*)b;
		int res;
		KAF_BEGIN_CRITICAL_SECTION2(a, b);
		res = dict_dictMerge(interp, (KafDictObject*)a, other, override);
		KAF_END_CRITICAL_SECTION2();
		return res;
	}
	else {
		/* Do it the generic, slower way */
		KAF_BEGIN_CRITICAL_SECTION(a);
		KafObject* keys = kafMapping_keys(b);
		KafObject* iter{};
		KafObject* key{}, * value{};
		KafIntT status{};

		if (keys == nullptr) {
			res = -1;
			goto slow_exit;
		}

		iter = kafObject_getIter(keys);
		KAF_DECREF(keys);
		if (iter == nullptr) {
			res = -1;
			goto slow_exit;
		}

		for (key = kafIter_next(iter); key; key = kafIter_next(iter)) {
			if (override != 1) {
				status = kafDict_contains(a, key);
				if (status != 0) {
					if (status > 0) {
						if (override == 0) {
							KAF_DECREF(key);
							continue;
						}
						//_kafErr_setKeyError(key);
					}
					KAF_DECREF(key);
					KAF_DECREF(iter);
					res = -1;
					goto slow_exit;
				}
			}
			value = kafObject_getItem(b, key);
			if (value == nullptr) {
				KAF_DECREF(iter);
				KAF_DECREF(key);
				res = -1;
				goto slow_exit;
			}
			status = setItem_lockHeld(mp, key, value);
			KAF_DECREF(key);
			KAF_DECREF(value);
			if (status < 0) {
				KAF_DECREF(iter);
				res = -1;
				goto slow_exit;
				return -1;
			}
		}
		KAF_DECREF(iter);
		if (kafErr_occurred()) {
			/* Iterator completed, via error */
			res = -1;
			goto slow_exit;
		}

slow_exit:
		KAF_END_CRITICAL_SECTION();
		return res;
	}
}


KafIntT kafDict_update(KafObject* _a, KafObject* _b) { // 3881
	KafInterpreter* interp = _kafInterpreter_get();
	return dict_merge(interp, _a, _b, 1);
}



KafIntT _kafDict_mergeEx(KafObject* _a,
	KafObject* _b, KafIntT _override) { // 3952
	KafInterpreter* interp = _kafInterpreter_get();
	return dict_merge(interp, _a, _b, _override);
}

static KafDictValues* copy_values(KafDictValues* values) { // 3975
	KafDictValues* newvalues = new_values(values->capacity);
	if (newvalues == nullptr) {
		return nullptr;
	}
	newvalues->size = values->size;
	uint8_t* valuesOrder = getInsertion_orderArray(values);
	uint8_t* newValuesOrder = getInsertion_orderArray(newvalues);
	memcpy(newValuesOrder, valuesOrder, values->capacity);
	for (KafIntT i = 0; i < values->capacity; i++) {
		newvalues->values[i] = values->values[i];
	}
	return newvalues;
}

static KafObject* copy_lockHeld(KafObject* o) { // 3993
	KafObject* copy{};
	KafDictObject* mp{};
	KafInterpreter* interp = _kafInterpreter_get();

	mp = (KafDictObject*)o;
	if (mp->used == 0) {
		/* The dict is empty; just return a new dict. */
		return kafDict_new();
	}

	if (KAFDICT_HASSPLITTABLE(mp)) {
		KafDictObject* split_copy{};
		KafDictValues* newvalues = copy_values(mp->values);
		if (newvalues == nullptr) {
			//return kafErr_noMemory();
			return nullptr; // temp
		}
		split_copy = KAFOBJECT_GC_NEW(KafDictObject, &_kafDictType_);
		if (split_copy == nullptr) {
			free_values(newvalues, false);
			return nullptr;
		}
		for (size_t i = 0; i < newvalues->capacity; i++) {
			KAF_XINCREF(newvalues->values[i]);
		}
		split_copy->values = newvalues;
		split_copy->keys = mp->keys;
		split_copy->used = mp->used;
		split_copy->watcherTag = 0;
		dictKeys_incRef(mp->keys);
		KAFOBJECT_GC_TRACK(split_copy);
		return (KafObject*)split_copy;
	}

	if (KAF_TYPE(mp)->iter == dict_iter and
		mp->values == nullptr and
		(mp->used >= (mp->keys->nentries * 2) / 3)) {
		KafDictKeysObject* keys = cloneCombined_dictKeys(mp);
		if (keys == nullptr) {
			return nullptr;
		}
		KafDictObject* new_ = (KafDictObject*)new_dict(interp, keys, nullptr, 0, 0);
		if (new_ == nullptr) {
			return nullptr;
		}

		new_->used = mp->used;

		return (KafObject*)new_;
	}

	copy = kafDict_new();
	if (copy == nullptr)
		return nullptr;
	if (dict_merge(interp, copy, o, 1) == 0)
		return copy;
	KAF_DECREF(copy);
	return nullptr;
}

KafObject* kafDict_copy(KafObject* _o) { // 3963
	if (_o == nullptr or !KAFDICT_CHECK(_o)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}

	KafObject* res{};
	KAF_BEGIN_CRITICAL_SECTION(_o);

	res = copy_lockHeld(_o);

	KAF_END_CRITICAL_SECTION();
	return res;
}

KafSizeT kafDict_size(KafObject* _mp) { // 3980
	if (_mp == nullptr or !KAFDICT_CHECK(_mp)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	return kafAtomic_loadSizeRelaxed(&((KafDictObject*)_mp)->used);
}

static KafIntT dictSetDefault_refLockHeld(KafObject* _d, KafObject* _key, KafObject* _defaultValue,
	KafObject** _result, KafIntT _incRefResult) { // 4145
	KafDictObject* mp_ = (KafDictObject*)_d;
	KafObject* value{};
	KafHashT hash{};
	KafInterpreter* interp = _kafInterpreter_get();
	KafSizeT ix_{};

	if (!KAFDICT_CHECK(_d)) {
		//KAFERR_BADINTERNALCALL();
		if (_result) {
			*_result = nullptr;
		}
		return -1;
	}

	hash = kafObject_hashFast(_key);
	if (hash == -1) {
		if (_result) {
			*_result = nullptr;
		}
		return -1;
	}

	if (mp_->keys == KAF_EMPTY_KEYS) {
		if (insertTo_emptyDict(interp, mp_, KAF_NEWREF(_key), hash,
			KAF_NEWREF(_defaultValue)) < 0) {
			if (_result) {
				*_result = nullptr;
			}
			return -1;
		}
		if (_result) {
			*_result = _incRefResult ? KAF_NEWREF(_defaultValue) : _defaultValue;
		}
		return 0;
	}

	if (!KAFUSTR_CHECKEXACT(_key) and DK_IS_USTR(mp_->keys)) {
		if (insertion_resize(interp, mp_, 0) < 0) {
			if (_result) {
				*_result = nullptr;
			}
			return -1;
		}
	}

	if (KAFDICT_HASSPLITTABLE(mp_)) {
		KafSizeT ix_ = insert_splitKey(mp_->keys, _key, hash);
		if (ix_ != DKIX_EMPTY) {
			KafObject* value = mp_->values->values[ix_];
			KafIntT alreadyPresent = value != nullptr;
			if (!alreadyPresent) {
				insert_splitValue(interp, mp_, _key, _defaultValue, ix_);
				value = _defaultValue;
			}
			if (_result) {
				*_result = _incRefResult ? KAF_NEWREF(value) : value;
			}
			return alreadyPresent;
		}

		if (insertion_resize(interp, mp_, 1) < 0) {
			goto error;
		}
	}


	ix_ = kafDict_lookup(mp_, _key, hash, &value);
	if (ix_ == DKIX_ERROR) {
		if (_result) {
			*_result = nullptr;
		}
		return -1;
	}

	if (ix_ == DKIX_EMPTY) {
		value = _defaultValue;

		if (insert_combinedDict(interp, mp_, hash, KAF_NEWREF(_key), KAF_NEWREF(value)) < 0) {
			KAF_DECREF(_key);
			KAF_DECREF(value);
			if (_result) {
				*_result = nullptr;
			}
		}

		STORE_USED(mp_, mp_->used + 1);
		if (_result) {
			*_result = _incRefResult ? KAF_NEWREF(value) : value;
		}
		return 0;
	}

	if (_result) {
		*_result = _incRefResult ? KAF_NEWREF(value) : value;
	}
	return 1;

error:
	if (_result) {
		*_result = nullptr;
	}
	return -1;
}

static KafObject* dict_getImpl(KafDictObject* _self,
	KafObject* _key, KafObject* _defaultValue) { // 4188
	KafObject* val{};
	KafHashT hash{};
	KafSizeT ix{};

	hash = kafObject_hashFast(_key);
	if (hash == -1) {
		return nullptr;
	}
	ix = kafDict_lookupThreadSafe(_self, _key, hash, &val);
	if (ix == DKIX_ERROR)
		return nullptr;
	if (ix == DKIX_EMPTY or val == nullptr) {
		val = KAF_NEWREF(_defaultValue);
	}
	return val;
}

KafIntT kafDict_setDefaultRef(KafObject* _d, KafObject* _key,
	KafObject* _defaultValue, KafObject** _result) { // 4262
	KafIntT res{};
	KAF_BEGIN_CRITICAL_SECTION(_d);
	res = dictSetDefault_refLockHeld(_d, _key, _defaultValue, _result, 1);
	KAF_END_CRITICAL_SECTION();
	return res;
}



static KafObject* dict_popImpl(KafDictObject* _self,
	KafObject* _key, KafObject* _defaultValue) { // 4450
	return _kafDict_pop((KafObject*)_self, _key, _defaultValue);
}




static KafObject* dictIter_new(KafDictObject*, KafTypeObject*); // 4480



KafUSizeT _kafDict_keysSize(KafDictKeysObject* _keys) { // 4509
	KafUSizeT es = (_keys->kind == DictKeysKind_::Dict_Keys_General
		? sizeof(KafDictKeyEntry) : sizeof(KafDictUStrEntry));
	KafUSizeT size = sizeof(KafDictKeysObject);
	size += (KafUSizeT)1 << _keys->log2IndexBytes;
	size += USABLE_FRACTION((KafUSizeT)DK_SIZE(_keys)) * es;
	return size;
}



//static KafObject* dict_or(KafObject* _self, KafObject* _other) { // 4533
//	if (!KAFDICT_CHECK(_self) or !KAFDICT_CHECK(_other)) {
//		return KAF_NOTIMPLEMENTED;
//	}
//	KafObject* new_ = kafDict_copy(_self);
//	if (new_ == nullptr) {
//		return nullptr;
//	}
//	if (dict_updateArg(new_, _other)) {
//		KAF_DECREF(new_);
//		return nullptr;
//	}
//	return new_;
//}
//
//static KafObject* dict_ior(KafObject* _self, KafObject* _other) { // 4550
//	if (dict_updateArg(_self, _other)) {
//		return nullptr;
//	}
//	return KAF_NEWREF(_self);
//}


static KafMethodDef _dictMethods_[] = { // 4570
	DICT_GET_METHODDEF
	DICT_POP_METHODDEF
	DICT_KEYS_METHODDEF
	DICT_ITEMS_METHODDEF
	DICT_VALUES_METHODDEF
	{nullptr, nullptr}   /* sentinel */
};


KafIntT kafDict_contains(KafObject* _op, KafObject* _key) { // 4593
	KafHashT hash = kafObject_hashFast(_key);

	if (hash == -1) {
		return -1;
	}

	return kafDict_containsKnownHash(_op, _key, hash);
}

KafIntT kafDict_containsString(KafObject* _op, const char* _key) { // 4605
	KafObject* keyObj = kafUStr_fromString(_key);
	if (keyObj == nullptr) {
		return -1;
	}
	KafIntT res = kafDict_contains(_op, keyObj);
	KAF_DECREF(keyObj);
	return res;
}

KafIntT kafDict_containsKnownHash(KafObject* _op,
	KafObject* _key, KafHashT _hash) { // 4618
	KafDictObject* mp = (KafDictObject*)_op;
	KafObject* value{};
	KafSizeT ix_{};

	ix_ = kafDict_lookupThreadSafe(mp, _key, _hash, &value);
	if (ix_ == DKIX_ERROR)
		return -1;
	if (ix_ != DKIX_EMPTY and value != nullptr) {
		KAF_DECREF(value);
		return 1;
	}
	return 0;
}


static KafSequenceMethods _dictAsSequence_ = { // 4652
	.length = 0,
	.concat = 0,
	.repeat = 0,
	.item = 0,
	.wasSlice = 0,
	.assItem = 0,
	.wasAssSlice = 0,
	.contains = kafDict_contains,
	.inplaceConcat = 0,
	.inplaceRepeat = 0,
};

//static KafNumberMethods _dictAsNumber_ = { // 4665
//	.or_ = dict_or,
//	.inplaceOr = dict_ior,
//};


static KafObject* dict_iter(KafObject* _self) { // 4742
	KafDictObject* dict = (KafDictObject*)_self;
	return dictIter_new(dict, &_kafDictIterKeyType_);
}


KafTypeObject _kafDictType_ = { // 4760
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "فهرس",
	.basicSize = sizeof(KafDictObject),
	.dealloc = dict_dealloc,
	.repr = dict_repr,
	.asSequence = &_dictAsSequence_,
	.asMapping = &_dictAsMapping_,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
		KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_DICT_SUBCLASS |
		_KAF_TPFLAGS_MATCH_SELF | KAF_TPFLAGS_MAPPING,
	.iter = dict_iter,
	.methods = _dictMethods_,
	//.init = dict_init,
	.alloc = kafType_allocNoTrack,
	//.new_ = dict_new,
	.free = kafObject_gcDel,
	.versionTag = _KAF_TYPE_VERSION_DICT,
};


KafIntT kafDict_getItemStringRef(KafObject* _v,
	const char* _key, KafObject** _result) { // 4826
	KafObject* keyObj = kafUStr_fromString(_key);
	if (keyObj == nullptr) {
		*_result = nullptr;
		return -1;
	}
	KafIntT res = kafDict_getItemRef(_v, keyObj, _result);
	KAF_DECREF(keyObj);
	return res;
}

KafIntT kafDict_delItemString(KafObject* _v, const char* _key) { // 4873
	KafObject* kv_{};
	KafIntT err_{};
	kv_ = kafUStr_fromString(_key);
	if (kv_ == nullptr)
		return -1;
	err_ = kafDict_delItem(_v, kv_);
	KAF_DECREF(kv_);
	return err_;
}

KafIntT kafDict_setItemString(KafObject* _v,
	const char* _key, KafObject* _item) { // 4848
	KafObject* kv{};
	KafIntT err{};
	kv = kafUStr_fromString(_key);
	if (kv == nullptr) return -1;
	KafInterpreter* interp = _kafInterpreter_get();
	_kafUStr_internImmortal(interp, &kv);
	err = kafDict_setItem(_v, kv, _item);
	KAF_DECREF(kv);
	return err;
}

class DictIterObject { // 4887
public:
	KAFOBJECT_HEAD{};
	KafDictObject* dict{}; /* Set to nullptr when iterator is exhausted */
	KafSizeT used{};
	KafSizeT pos{};
	KafObject* result{}; /* reusable result tuple for iteritems */
	KafSizeT len{};
};

static KafObject* dictIter_new(KafDictObject* _dict,
	KafTypeObject* _itertype) { // 4896
	KafSizeT used{};
	DictIterObject* di{};
	di = KAFOBJECT_GC_NEW(DictIterObject, _itertype);
	if (di == nullptr) {
		return nullptr;
	}
	di->dict = (KafDictObject*)KAF_NEWREF(_dict);
	used = kafAtomic_loadSizeRelaxed(&_dict->used);
	di->used = used;
	di->len = used;
	if (_itertype == &_kafDictRevIterKeyType_ or
		_itertype == &_kafDictRevIterItemType_ or
		_itertype == &_kafDictRevIterValueType_) {
		if (KAFDICT_HASSPLITTABLE(_dict)) {
			di->pos = used - 1;
		}
		else {
			di->pos = load_keysNentries(_dict) - 1;
		}
	}
	else {
		di->pos = 0;
	}
	if (_itertype == &_kafDictIterItemType_ or
		_itertype == &_kafDictRevIterItemType_) {
		di->result = kafTuple_pack(2, KAF_NONE, KAF_NONE);
		if (di->result == nullptr) {
			KAF_DECREF(di);
			return nullptr;
		}
	}
	else {
		di->result = nullptr;
	}
	KAFOBJECT_GC_TRACK(di);
	return (KafObject*)di;
}



static KafIntT dictIter_iterNextThreadSafe(KafDictObject*, KafObject*,
	KafObject**, KafObject**); // 4986



static KafObject* dictIter_iterNextKey(KafObject* self) { // 5060
	DictIterObject* di = (DictIterObject*)self;
	KafDictObject* d = di->dict;

	if (d == nullptr)
		return nullptr;

	KafObject* value{};
	if (dictIter_iterNextThreadSafe(d, self, &value, nullptr) < 0) {
		value = nullptr;
	}

	return value;
}


KafTypeObject _kafDictIterKeyType_ = { // 5081
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "فهرس_تكرار_المفاتيح",
	.basicSize = sizeof(DictIterObject),
	/* methods */
	//.dealloc = dictIter_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = dictIter_traverse,
	.iter = kafObject_selfIter,
	.iterNext = dictIter_iterNextKey,
	//.methods = dictIter_methods,
};





static KafIntT dictIter_iterNextItemLockHeld(KafDictObject* d, KafObject* self,
	KafObject** out_key, KafObject** out_value) { // 5237
	DictIterObject* di = (DictIterObject*)self;
	KafObject* key{}, * value{};
	KafSizeT i{};

	if (di->used != d->used) {
		kafErr_setString(_kafExcRuntimeError_,
			"تم تغيير حجم الفهرس اثناء التكرار عليه");
		di->used = -1; /* Make this state sticky */
		return -1;
	}

	i = kafAtomic_loadSizeRelaxed(&di->pos);

	if (KAFDICT_HASSPLITTABLE(d)) {
		if (i >= d->used)
			goto fail;
		KafIntT index = getIndex_fromOrder(d, i);
		key = (KafObject*)LOAD_SHARED_KEY(dk_uStrEntries(d->keys)[index].key);
		value = d->values->values[index];
	}
	else {
		KafSizeT n = d->keys->nentries;
		if (DK_IS_USTR(d->keys)) {
			KafDictUStrEntry* entry_ptr = &dk_uStrEntries(d->keys)[i];
			while (i < n and entry_ptr->value == nullptr) {
				entry_ptr++;
				i++;
			}
			if (i >= n)
				goto fail;
			key = entry_ptr->key;
			value = entry_ptr->value;
		}
		else {
			KafDictKeyEntry* entry_ptr = &dk_entries(d->keys)[i];
			while (i < n and entry_ptr->value == nullptr) {
				entry_ptr++;
				i++;
			}
			if (i >= n)
				goto fail;
			key = entry_ptr->key;
			value = entry_ptr->value;
		}
	}
	// We found an element, but did not expect it
	if (di->len == 0) {
		kafErr_setString(_kafExcRuntimeError_,
			"تم تغيير مفاتيح الفهرس اثناء التكرار عليه");
		goto fail;
	}
	di->pos = i + 1;
	di->len--;
	if (out_key != nullptr) {
		*out_key = KAF_NEWREF(key);
	}
	if (out_value != nullptr) {
		*out_value = KAF_NEWREF(value);
	}
	return 0;

fail:
	di->dict = nullptr;
	KAF_DECREF(d);
	return -1;
}

static KafIntT acquire_keyValue(KafObject** key_loc, KafObject* value,
	KafObject** value_loc, KafObject** out_key, KafObject** out_value) { // 5318
	if (out_key) {
		*out_key = kaf_tryXGetRef(key_loc);
		if (*out_key == nullptr) {
			return -1;
		}
	}

	if (out_value) {
		if (!kaf_tryIncRefCompare(value_loc, value)) {
			if (out_key) {
				KAF_DECREF(*out_key);
			}
			return -1;
		}
		*out_value = value;
	}

	return 0;
}

static KafIntT dictIter_iterNextThreadSafe(KafDictObject* _d, KafObject* _self,
	KafObject** _outKey, KafObject** _outValue) { // 5342
	KafIntT res{};
	DictIterObject* di = (DictIterObject*)_self;
	KafSizeT i{};
	KafDictKeysObject* k{};

	if (di->used != kafAtomic_loadSizeRelaxed(&_d->used)) {
		kafErr_setString(_kafExcRuntimeError_,
			"تم تغيير حجم الفهرس اثناء التكرار عليه");
		di->used = -1; /* Make this state sticky */
		return -1;
	}

	ensureShared_onRead(_d);

	i = kafAtomic_loadSizeRelaxed(&di->pos);
	k = (KafDictKeysObject*)kafAtomic_loadPtrRelaxed(&_d->keys);
	if (KAFDICT_HASSPLITTABLE(_d)) {
		KafDictValues* values = (KafDictValues*)kafAtomic_loadPtrRelaxed(&_d->values);
		if (values == nullptr) {
			goto concurrent_modification;
		}

		KafSizeT used = (KafSizeT)kafAtomic_loadUint8(&values->size);
		if (i >= used) {
			goto fail;
		}

		KafIntT index = getIndex_fromOrder(_d, i);
		KafObject* value = (KafObject*)kafAtomic_loadPtr(&values->values[index]);
		if (acquire_keyValue(&dk_uStrEntries(k)[index].key, value,
			&values->values[index], _outKey, _outValue) < 0) {
			goto try_locked;
		}
	}
	else {
		KafSizeT n = kafAtomic_loadSizeRelaxed(&k->nentries);
		if (DK_IS_USTR(k)) {
			KafDictUStrEntry* entryPtr = &dk_uStrEntries(k)[i];
			KafObject* value{};
			while (i < n and
				(value = (KafObject*)kafAtomic_loadPtr(&entryPtr->value)) == nullptr) {
				entryPtr++;
				i++;
			}
			if (i >= n)
				goto fail;

			if (acquire_keyValue(&entryPtr->key, value,
				&entryPtr->value, _outKey, _outValue) < 0) {
				goto try_locked;
			}
		}
		else {
			KafDictKeyEntry* entry_ptr = &dk_entries(k)[i];
			KafObject* value{};
			while (i < n and
				(value = (KafObject*)kafAtomic_loadPtr(&entry_ptr->value)) == nullptr) {
				entry_ptr++;
				i++;
			}

			if (i >= n)
				goto fail;

			if (acquire_keyValue(&entry_ptr->key, value,
				&entry_ptr->value, _outKey, _outValue) < 0) {
				goto try_locked;
			}
		}
	}
	// We found an element (key), but did not expect it
	KafSizeT len;
	if ((len = kafAtomic_loadSizeRelaxed(&di->len)) == 0) {
		goto concurrent_modification;
	}

	kafAtomic_storeSizeRelaxed(&di->pos, i + 1);
	kafAtomic_storeSizeRelaxed(&di->len, len - 1);
	return 0;

concurrent_modification:
	kafErr_setString(_kafExcRuntimeError_,
		"تم تغيير مفاتيح الفهرس اثناء التكرار عليه");

fail:
	di->dict = nullptr;
	KAF_DECREF(_d);
	return -1;

try_locked:
	KAF_BEGIN_CRITICAL_SECTION(_d);
	res = dictIter_iterNextItemLockHeld(_d, _self, _outKey, _outValue);
	KAF_END_CRITICAL_SECTION();
	return res;
}


static bool has_uniqueReference(KafObject* op) { // 5451
	return (kaf_isOwnedByCurrentThread(op) and
		op->refLocal == 1 and
		kafAtomic_loadSizeRelaxed(&op->refShared) == 0);
}

static bool acquire_iterResult(KafObject* result) { // 5463
	if (has_uniqueReference(result)) {
		KAF_INCREF(result);
		return true;
	}
	return false;
}

static KafObject* dictIter_iterNextItem(KafObject* self) { // 5473
	DictIterObject* di = (DictIterObject*)self;
	KafDictObject* d = di->dict;

	if (d == nullptr)
		return nullptr;

	KafObject* key{}, * value{};
	if (dictIter_iterNextThreadSafe(d, self, &key, &value) == 0) {
		KafObject* result = di->result;
		if (acquire_iterResult(result)) {
			KafObject* oldkey = KAFTUPLE_GET_ITEM(result, 0);
			KafObject* oldvalue = KAFTUPLE_GET_ITEM(result, 1);
			KAFTUPLE_SET_ITEM(result, 0, key);
			KAFTUPLE_SET_ITEM(result, 1, value);
			KAF_DECREF(oldkey);
			KAF_DECREF(oldvalue);

			if (!KAFOBJECT_GC_IS_TRACKED(result)) {
				KAFOBJECT_GC_TRACK(result);
			}
		}
		else {
			result = kafTuple_new(2);
			if (result == nullptr)
				return nullptr;
			KAFTUPLE_SET_ITEM(result, 0, key);
			KAFTUPLE_SET_ITEM(result, 1, value);
		}
		return result;
	}
	return nullptr;
}


KafTypeObject _kafDictIterItemType_ = { // 5515
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "فهرس_تكرار_عنصر",
	.basicSize = sizeof(DictIterObject),
	/* methods */
	//.dealloc = dictIter_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = dictIter_traverse,
	.iter = kafObject_selfIter,
	.iterNext = dictIter_iterNextItem,
	//.methods = _dictIterMethods_,
};



KafTypeObject _kafDictRevIterKeyType_ = { // 5665
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "فهرس_تكرار_المفاتيح_العكسي",
	.basicSize = sizeof(DictIterObject),
	//.dealloc = dictIter_dealloc,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = dictIter_traverse,
	.iter = kafObject_selfIter,
	//.iternext = dictRevIter_iterNext,
	//.methods = dictiter_methods
};





KafTypeObject _kafDictRevIterItemType_ = { // 5707
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "فهرس_تكرار_عنصر_عكسي",
	.basicSize = sizeof(DictIterObject),
	//.dealloc = dictIter_dealloc,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = dictIter_traverse,
	.iter = kafObject_selfIter,
	//.iterNext = dictRevIter_iterNext,
	//.methods = dictIter_methods
};

KafTypeObject _kafDictRevIterValueType_ = { // 5719
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "فهرس_تكرار_قيمة_عكسية",
	.basicSize = sizeof(DictIterObject),
	//.dealloc = dictIter_dealloc,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = dictIter_traverse,
	.iter = kafObject_selfIter,
	//.iterNext = dictRevIter_iterNext,
	//.methods = dictIter_methods
};

/***********************************************/
/* View objects for مفاتيح(), عناصر(), قيم(). */
/***********************************************/

static void dictView_dealloc(KafObject* _self) { // 5850
	KafDictViewObject* dv = (KafDictViewObject*)_self;
	KAFOBJECT_GC_UNTRACK(dv);
	KAF_XDECREF(dv->dict);
	kafObject_gcDel(dv);
}

KafObject* _kafDictView_new(KafObject* dict, KafTypeObject* type) { // 5765
	KafDictViewObject* dv{};
	if (dict == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	if (!KAFDICT_CHECK(dict)) {
		kafErr_format(_kafExcTypeError_,
			"%s() يتطلب وسيط من نوع فهرس, وليس '%s'",
			type->name, KAF_TYPE(dict)->name);
		return nullptr;
	}
	dv = KAFOBJECT_GC_NEW(KafDictViewObject, type);
	if (dv == nullptr)
		return nullptr;
	dv->dict = (KafDictObject*)KAF_NEWREF(dict);
	KAFOBJECT_GC_TRACK(dv);
	return (KafObject*)dv;
}


static KafObject* dictView_repr(KafObject* self) { // 5897
	KafDictViewObject* dv = (KafDictViewObject*)self;
	KafObject* seq{};
	KafObject* result = nullptr;
	KafSizeT rc{};

	rc = kaf_reprEnter((KafObject*)dv);
	if (rc != 0) {
		return rc > 0 ? kafUStr_fromString("...") : nullptr;
	}
	seq = kafSequence_list((KafObject*)dv);
	if (seq == nullptr) {
		goto Done;
	}
	result = kafUStr_fromFormat("%s(%R)", KAF_TYPE(dv)->name, seq);
	KAF_DECREF(seq);

Done:
	kaf_reprLeave((KafObject*)dv);
	return result;
}



KafTypeObject _kafDictKeysType_ = { // 6300
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مفاتيح_فهرس",
	.basicSize = sizeof(KafDictViewObject),
	/* methods */
	.repr = dictView_repr,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
};


static KafObject* dict_keysImpl(KafDictObject* self) { // 6339
	return _kafDictView_new((KafObject*)self, &_kafDictKeysType_);
}

static KafObject* dictItems_iter(KafObject* _self) { // 6471
	KafDictViewObject* dv = (KafDictViewObject*)_self;
	if (dv->dict == nullptr) {
		return KAF_NONE;
	}
	return dictIter_new(dv->dict, &_kafDictIterItemType_);
}

KafTypeObject _kafDictItemsType_ = { // 6525
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "عناصر_فهرس",
	.basicSize = sizeof(KafDictViewObject),
	/* methods */
	.dealloc = dictView_dealloc,
	.repr = dictView_repr,
	//.asSequence = &_dictItemsAsSequence_,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	.iter = dictItems_iter,
};

static KafObject* dict_itemsImpl(KafDictObject* _self) { // 6564
	return _kafDictView_new((KafObject*)_self, &_kafDictItemsType_);
}


KafTypeObject _kafDictValuesType_ = { // 6562
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "قيم_فهرس",
	.basicSize = sizeof(KafDictViewObject),
	/* methods */
	.repr = dictView_repr,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
};


static KafObject* dict_valuesImpl(KafDictObject* self) { // 6601
	return _kafDictView_new((KafObject*)self, &_kafDictValuesType_);
}


KafDictKeysObject* _kafDict_newKeysForClass(KafHeapTypeObject* _cls) { // 6561
	KafInterpreter* interp = _kafInterpreter_get();
	KafDictKeysObject* keys = new_keysObject(
		interp, NEXT_LOG2_SHARED_KEYS_MAX_SIZE, 1);
	if (keys == nullptr) {
		kafErr_clear();
	}
	else {
		keys->usable = SHARED_KEYS_MAX_SIZE;
		keys->kind = DictKeysKind_::Dict_Keys_Split;
	}
	if (_cls->type.dict) {
		KafObject* attrs = kafDict_getItem(_cls->type.dict, &KAF_ID(__staticAttributes__));
		if (attrs != nullptr and KAFTUPLE_CHECK(attrs)) {
			for (KafSizeT i = 0; i < KAFTUPLE_GET_SIZE(attrs); i++) {
				KafObject* key = KAFTUPLE_GET_ITEM(attrs, i);
				KafHashT hash{};
				if (KAFUSTR_CHECKEXACT(key) and (hash = uStr_getHash(key)) != -1) {
					if (insert_splitKey(keys, key, hash) == DKIX_EMPTY) {
						break;
					}
				}
			}
		}
	}
	return keys;
}


void kafObject_initInlineValues(KafObject* _obj, KafTypeObject* _tp) {  // 6594
	KafDictKeysObject* keys = CACHED_KEYS(_tp);
	KafSizeT usable = kafAtomic_loadSizeRelaxed(&keys->usable);
	if (usable > 1) {
		LOCK_KEYS(keys);
		if (keys->usable > 1) {
			kafAtomic_storeSize(&keys->usable, keys->usable - 1);
		}
		UNLOCK_KEYS(keys);
	}
	KafUSizeT size = sharedKeys_usableSize(keys);
	KafDictValues* values = kafObject_inlineValues(_obj);
	values->capacity = (uint8_t)size;
	values->size = 0;
	values->embedded = 1;
	values->valid = 1;
	for (KafUSizeT i = 0; i < size; i++) {
		values->values[i] = nullptr;
	}
	_kafObject_managedDictPointer(_obj)->dict = nullptr;
}

static KafDictObject* makeDict_fromInstanceAttributes(KafInterpreter* _interp,
	KafDictKeysObject* _keys, KafDictValues* _values) { // 6616
	dictKeys_incRef(_keys);
	KafSizeT used = 0;
	KafUSizeT size = sharedKeys_usableSize(_keys);
	for (KafUSizeT i = 0; i < size; i++) {
		KafObject* val = _values->values[i];
		if (val != nullptr) {
			used += 1;
		}
	}
	KafDictObject* res = (KafDictObject*)new_dict(_interp, _keys, _values, used, 0);
	return res;
}

KafDictObject* kafObject_materializeManagedDictLockHeld(KafObject* _obj) { // 6638

	KafDictValues* values = kafObject_inlineValues(_obj);
	KafDictObject* dict{};
	if (values->valid) {
		KafInterpreter* interp = _kafInterpreter_get();
		KafDictKeysObject* keys = CACHED_KEYS(KAF_TYPE(_obj));
		dict = makeDict_fromInstanceAttributes(interp, keys, values);
	}
	else {
		dict = (KafDictObject*)kafDict_new();
	}
	kafAtomic_storePtrRelease(&_kafObject_managedDictPointer(_obj)->dict, dict);
	return dict;
}

KafDictObject* _kafObject_materializeManagedDict(KafObject* _obj) { // 6660
	KafDictObject* dict = _kafObject_getManagedDict(_obj);
	if (dict != nullptr) {
		return dict;
	}

	KAF_BEGIN_CRITICAL_SECTION(_obj);

	dict = _kafObject_getManagedDict(_obj);
	if (dict != nullptr) {
		goto exit;
	}
	dict = kafObject_materializeManagedDictLockHeld(_obj);

exit:
	KAF_END_CRITICAL_SECTION();
	return dict;
}



static KafIntT storeInstance_attrLockHeld(KafObject* obj, KafDictValues* values,
	KafObject* name, KafObject* value) { // 6702
	KafDictKeysObject* keys = CACHED_KEYS(KAF_TYPE(obj));
	KafSizeT ix = DKIX_EMPTY;
	KafDictObject* dict = _kafObject_getManagedDict(obj);
	if (KAFUSTR_CHECKEXACT(name)) {
		KafHashT hash = uStr_getHash(name);
		if (hash == -1) {
			hash = _kafUStrType_.hash(name);
		}

		ix = insert_splitKey(keys, name, hash);

	#ifdef KAF_STATS
		if (ix == DKIX_EMPTY) {
			if (KAFUSTR_CHECKEXACT(name)) {
				if (sharedKeys_usableSize(keys) == SHARED_KEYS_MAX_SIZE) {
					OBJECT_STAT_INC(dictMaterializedTooBig);
				}
				else {
					OBJECT_STAT_INC(dictMaterializedNewKey);
				}
			}
			else {
				OBJECT_STAT_INC(dictMaterializedStrSubclass);
			}
		}
	#endif
	}

	if (ix == DKIX_EMPTY) {
		KafIntT res{};
		if (dict == nullptr) {
			dict = makeDict_fromInstanceAttributes(kafInterpreter_get(), keys, values);
			if (dict == nullptr or
				kafDict_setItemLockHeld(dict, name, value) < 0) {
				KAF_XDECREF(dict);
				return -1;
			}

			kafAtomic_storePtrRelease(&_kafObject_managedDictPointer(obj)->dict,
				(KafDictObject*)dict);
			return 0;
		}

		res = kafDict_setItemLockHeld(dict, name, value);
		return res;
	}

	KafObject* oldValue = values->values[ix];

	if (oldValue == nullptr and value == nullptr) {
		kafErr_format(_kafExcAttributeError_,
			"'%.100s' الكائن لا يحتوي الصفة '%U'",
			KAF_TYPE(obj)->name, name);
		return -1;
	}
	if (dict) {
		KafInterpreter* interp = _kafInterpreter_get();
		KafDictWatchEvent_ event = (oldValue == nullptr ? KafDictWatchEvent_::KafDict_Event_Added :
			value == nullptr ? KafDictWatchEvent_::KafDict_Event_Deleted :
			KafDictWatchEvent_::KafDict_Event_Modified);
		_kafDict_notifyEvent(interp, event, dict, name, value);
	}

	kafAtomic_storePtrRelease(&values->values[ix], KAF_XNEWREF(value));

	if (oldValue == nullptr) {
		kafDictValues_addToInsertionOrder(values, ix);
		if (dict) {
			STORE_USED(dict, dict->used + 1);
		}
	}
	else {
		if (value == nullptr) {
			deleteIndex_fromValues(values, ix);
			if (dict) {
				STORE_USED(dict, dict->used - 1);
			}
		}
		KAF_DECREF(oldValue);
	}
	return 0;
}



static inline KafIntT storeInstance_attrDict(KafObject* _obj,
	KafDictObject* _dict, KafObject* _name, KafObject* _value) { // 6791
	KafDictValues* values = kafObject_inlineValues(_obj);
	KafIntT res{};
	KAF_BEGIN_CRITICAL_SECTION(_dict);
	if (_dict->values == values) {
		res = storeInstance_attrLockHeld(_obj, values, _name, _value);
	}
	else {
		res = kafDict_setItemLockHeld(_dict, _name, _value);
	}
	KAF_END_CRITICAL_SECTION();
	return res;
}


KafIntT kafObject_storeInstanceAttribute(KafObject* _obj,
	KafObject* _name, KafObject* _value) { // 6807
	KafDictValues* values = kafObject_inlineValues(_obj);
	if (!kafAtomic_loadUint8(&values->valid)) {
		KafDictObject* dict = _kafObject_getManagedDict(_obj);
		if (dict == nullptr) {
			dict = (KafDictObject*)kafObject_genericGetDict(_obj, nullptr);
			if (dict == nullptr) {
				return -1;
			}
			KafIntT res = storeInstance_attrDict(_obj, dict, _name, _value);
			KAF_DECREF(dict);
			return res;
		}
		return storeInstance_attrDict(_obj, dict, _name, _value);
	}

	KafDictObject* dict = _kafObject_getManagedDict(_obj);
	if (dict == nullptr) {
		KafIntT res{};
		KAF_BEGIN_CRITICAL_SECTION(_obj);
		dict = _kafObject_getManagedDict(_obj);

		if (dict == nullptr) {
			res = storeInstance_attrLockHeld(_obj, values, _name, _value);
		}
		KAF_END_CRITICAL_SECTION();

		if (dict == nullptr) {
			return res;
		}
	}
	return storeInstance_attrDict(_obj, dict, _name, _value);
}

bool kafObject_tryGetInstanceAttribute(KafObject* _obj,
	KafObject* _name, KafObject** _attr) { // 6891
	KafDictValues* values = kafObject_inlineValues(_obj);
	if (!kafAtomic_loadUint8(&values->valid)) {
		return false;
	}

	KafDictKeysObject* keys = CACHED_KEYS(KAF_TYPE(_obj));
	KafSizeT ix_ = kafDictKeys_stringLookup(keys, _name);
	if (ix_ == DKIX_EMPTY) {
		*_attr = nullptr;
		return true;
	}

	KafObject* value = (KafObject*)kafAtomic_loadPtrAcquire(&values->values[ix_]);
	if (value == nullptr or kaf_tryIncRefCompare(&values->values[ix_], value)) {
		*_attr = value;
		return true;
	}

	KafDictObject* dict = _kafObject_getManagedDict(_obj);
	if (dict == nullptr) {
		bool success = false;
		KAF_BEGIN_CRITICAL_SECTION(_obj);

		dict = _kafObject_getManagedDict(_obj);
		if (dict == nullptr) {
			value = values->values[ix_];
			*_attr = KAF_XNEWREF(value);
			success = true;
		}

		KAF_END_CRITICAL_SECTION();

		if (success) {
			return true;
		}
	}


	bool success{};
	KAF_BEGIN_CRITICAL_SECTION(dict);

	if (dict->values == values and kafAtomic_loadUint8(&values->valid)) {
		value = (KafObject*)kafAtomic_loadPtrRelaxed(&values->values[ix_]);
		*_attr = KAF_XNEWREF(value);
		success = true;
	}
	else {
		success = false;
	}

	KAF_END_CRITICAL_SECTION();

	return success;
}



KafIntT kafDict_setItemLockHeld(KafDictObject* _dict,
	KafObject* _name, KafObject* _value) { // 6685
	if (_value == nullptr) {
		KafHashT hash = kafObject_hashFast(_name);
		if (hash == -1) {
			return -1;
		}
		return delItem_knownHashLockHeld((KafObject*)_dict, _name, hash);
	}
	else {
		return setItem_lockHeld(_dict, _name, _value);
	}
}







static inline KafObject* ensure_nonManagedDict(KafObject* obj,
	KafObject** dictptr) { // 7171
	KafDictKeysObject* cached{};
	KafTypeObject* tp{};

	KafObject* dict = (KafObject*)kafAtomic_loadPtrAcquire(&*dictptr);
	if (dict == nullptr) {
		KAF_BEGIN_CRITICAL_SECTION(obj);
		dict = *dictptr;
		if (dict != nullptr) {
			goto done;
		}
		tp = KAF_TYPE(obj);
		if (_kafType_hasFeature(tp, KAF_TPFLAGS_HEAPTYPE) and (cached = CACHED_KEYS(tp))) {
			KafInterpreter* interp = _kafInterpreter_get();
			dict = newDict_withSharedKeys(interp, cached);
		}
		else {
			dict = kafDict_new();
		}
		kafAtomic_storePtrRelease(&*dictptr, dict);
done:
		KAF_END_CRITICAL_SECTION();
	}
	return dict;
}


static inline KafObject* ensure_managedDict(KafObject* _obj) { // 7138
	KafDictObject* dict = _kafObject_getManagedDict(_obj);
	if (dict == nullptr) {
		KafTypeObject* tp = KAF_TYPE(_obj);
		if ((tp->flags & KAF_TPFLAGS_INLINE_VALUES) &&
			kafAtomic_loadUint8(&kafObject_inlineValues(_obj)->valid)) {
			dict = _kafObject_materializeManagedDict(_obj);
		}
		else {
			KAF_BEGIN_CRITICAL_SECTION(_obj);
			dict = _kafObject_getManagedDict(_obj);
			if (dict != nullptr) {
				goto done;
			}
			dict = (KafDictObject*)newDict_withSharedKeys(_kafInterpreter_get(), CACHED_KEYS(tp));
			kafAtomic_storePtrRelease(&_kafObject_managedDictPointer(_obj)->dict, (KafDictObject*)dict);

done:
			KAF_END_CRITICAL_SECTION();
		}
	}
	return (KafObject*)dict;
}


KafObject* kafObject_genericGetDict(KafObject* _obj, void* _context) { // 7203
	KafTypeObject* tp = KAF_TYPE(_obj);
	if (_kafType_hasFeature(tp, KAF_TPFLAGS_MANAGED_DICT)) {
		return KAF_XNEWREF(ensure_managedDict(_obj));
	}
	else {
		KafObject** dictptr = _kafObject_computedDictPointer(_obj);
		if (dictptr == nullptr) {
			kafErr_setString(_kafExcAttributeError_,
				"هذا الكائن لا يحتوي __فهرس__");
			return nullptr;
		}

		return KAF_XNEWREF(ensure_nonManagedDict(_obj, dictptr));
	}
}



KafIntT kafObjectDict_setItem(KafTypeObject* _tp, KafObject* _obj, KafObject** _dictptr,
	KafObject* _key, KafObject* _value) { // 7222
	KafObject* dict{};
	KafIntT res{};

	dict = ensure_nonManagedDict(_obj, _dictptr);
	if (dict == nullptr) {
		return -1;
	}

	KAF_BEGIN_CRITICAL_SECTION(dict);
	res = kafDict_setItemLockHeld((KafDictObject*)dict, _key, _value);
	KAF_END_CRITICAL_SECTION();
	return res;
}


void kafDictKeys_decRef(KafDictKeysObject* _keys) { // 7246
	KafInterpreter* interp = _kafInterpreter_get();
	dictKeys_decRef(interp, _keys, false);
}


void _kafDict_sendEvent(KafIntT _watcherBits,
	KafDictWatchEvent_ _event, KafDictObject* _mp,
	KafObject* _key, KafObject* _value) { // 7348
	KafInterpreter* interp = kafInterpreter_get();
	for (KafIntT i = 0; i < DICT_MAX_WATCHERS; i++) {
		if (_watcherBits & 1) {
			KafDictWatchCallback cb_ = interp->dictState.watchers[i];
			if (cb_ and (cb_(_event, (KafObject*)_mp, _key, _value) < 0)) {
				//kafErr_formatUnraisable(
					//"Exception ignored in %s watcher callback for <dict at %p>",
					//dict_eventName(event), mp);
			}
		}
		_watcherBits >>= 1;
	}
}
