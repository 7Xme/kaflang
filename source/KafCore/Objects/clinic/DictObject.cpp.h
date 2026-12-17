#include "KafCore_CriticalSection.h"
#include "KafCore_ModSupport.h"








// 75
#define DICT_GET_METHODDEF    \
    {"احضر", KAF_CPPFUNCTION_CAST(dict_get), METHOD_FASTCALL},

static KafObject* dict_getImpl(KafDictObject*, KafObject*, KafObject*);

static KafObject* dict_get(KafDictObject* _self,
	KafObject* const* _args, KafSizeT _nargs) { // 81
	KafObject* returnValue = nullptr;
	KafObject* key{};
	KafObject* defaultValue = KAF_NONE;

	if (!_KAFARG_CHECKPOSITIONAL("احضر", _nargs, 1, 2)) {
		goto exit;
	}
	key = _args[0];
	if (_nargs < 2) {
		goto skip_optional;
	}
	defaultValue = _args[1];
skip_optional:
	KAF_BEGIN_CRITICAL_SECTION(_self);
	returnValue = dict_getImpl(_self, key, defaultValue);
	KAF_END_CRITICAL_SECTION();

exit:
	return returnValue;
}


// 171
#define DICT_POP_METHODDEF    \
    {"اسحب", KAF_CPPFUNCTION_CAST(dict_pop), METHOD_FASTCALL},

static KafObject* dict_popImpl(KafDictObject*, KafObject*, KafObject*);

static KafObject* dict_pop(KafDictObject* _self,
	KafObject* const* _args, KafSizeT _nargs) { // 177
	KafObject* returnValue = nullptr;
	KafObject* key{};
	KafObject* defaultValue = nullptr;

	if (!_KAFARG_CHECKPOSITIONAL("اسحب", _nargs, 1, 2)) {
		goto exit;
	}
	key = _args[0];
	if (_nargs < 2) {
		goto skip_optional;
	}
	defaultValue = _args[1];
skip_optional:
	returnValue = dict_popImpl(_self, key, defaultValue);

exit:
	return returnValue;
}





#define DICT_KEYS_METHODDEF    \
    {"مفاتيح", (KafCPPFunction)dict_keys, METHOD_NOARGS}, // 268

static KafObject* dict_keysImpl(KafDictObject*); // 271

static KafObject* dict_keys(KafDictObject* self, KafObject* KAF_UNUSED(ignored)) { // 274
	return dict_keysImpl(self);
}

// 286
#define DICT_ITEMS_METHODDEF    \
    {"عناصر", (KafCPPFunction)dict_items, METHOD_NOARGS},

static KafObject* dict_itemsImpl(KafDictObject*);

static KafObject* dict_items(KafDictObject* _self,
	KafObject* KAF_UNUSED(ignored)) { // 292
	return dict_itemsImpl(_self);
}


#define DICT_VALUES_METHODDEF    \
    {"قيم", (KafCPPFunction)dict_values, METHOD_NOARGS}, // 304

static KafObject* dict_valuesImpl(KafDictObject*); // 307

static KafObject* dict_values(KafDictObject* self,
	KafObject* KAF_UNUSED(ignored)) { // 310
	return dict_valuesImpl(self);
}
