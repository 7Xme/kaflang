#include "KafCore_Abstract.h"
#include "KafCore_CriticalSection.h"
#include "KafCore_ModSupport.h"




 // 19
#define LIST_INSERT_METHODDEF    \
    {"ادرج", KAF_CPPFUNCTION_CAST(list_insert), METHOD_FASTCALL /*, list_insert__doc__*/},

static KafObject* list_insertImpl(KafListObject*, KafSizeT, KafObject*); // 22

static KafObject* list_insert(KafListObject* _self,
	KafObject* const* _args, KafSizeT _nargs) { // 25
	KafObject* returnValue = nullptr;
	KafSizeT index{};
	KafObject* object{};

	if (!_KAFARG_CHECKPOSITIONAL("ادرج", _nargs, 2, 2)) {
		goto exit;
	}
	{
		KafSizeT ival = -1;
		KafObject* iobj = _kafNumber_index(_args[0]);
		if (iobj != nullptr) {
			ival = kafLong_asSizeT(iobj);
			KAF_DECREF(iobj);
		}
		if (ival == -1 and kafErr_occurred()) {
			goto exit;
		}
		index = ival;
	}
	object = _args[1];
	KAF_BEGIN_CRITICAL_SECTION(_self);
	returnValue = list_insertImpl(_self, index, object);
	KAF_END_CRITICAL_SECTION();

exit:
	return returnValue;
}





 // 110
#define LIST_APPEND_METHODDEF    \
    {"اضف", (KafCPPFunction)list_append, METHOD_O /*, list_append__doc__*/},

static KafObject*
list_appendImpl(KafListObject*, KafObject*); // 113

static KafObject* list_append(KafListObject* _self, KafObject* _object) { // 116
	KafObject* return_value = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(_self);
	return_value = list_appendImpl(_self, _object);
	KAF_END_CRITICAL_SECTION();

	return return_value;
}


#define LIST_EXTEND_METHODDEF    \
    {"اطل", (KafCPPFunction)list_extend, METHOD_O}, // 134


// 145
#define LIST_POP_METHODDEF    \
    {"اسحب", KAF_CPPFUNCTION_CAST(list_pop), METHOD_FASTCALL},

static KafObject* list_popImpl(KafListObject*, KafSizeT);

static KafObject* list_pop(KafListObject* self,
	KafObject* const* args, KafSizeT nargs) { // 151
	KafObject* returnValue{};
	KafSizeT index = -1;

	if (!_KAFARG_CHECKPOSITIONAL("اسحب", nargs, 0, 1)) {
		goto exit;
	}
	if (nargs < 1) {
		goto skip_optional;
	}
	{
		KafSizeT ival = -1;
		KafObject* iobj = _kafNumber_index(args[0]);
		if (iobj != nullptr) {
			ival = kafLong_asSizeT(iobj);
			KAF_DECREF(iobj);
		}
		if (ival == -1 and kafErr_occurred()) {
			goto exit;
		}
		index = ival;
	}
skip_optional:
	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = list_popImpl(self, index);
	KAF_END_CRITICAL_SECTION();

exit:
	return returnValue;
}


//198
#define LIST_SORT_METHODDEF    \
    {"رتب", KAF_CPPFUNCTION_CAST(list_sort), METHOD_FASTCALL|METHOD_KEYWORDS},

static KafObject* list_sortImpl(KafListObject* , KafObject* , KafIntT);

static KafObject* list_sort(KafListObject* _self,
	KafObject* const* _args, KafSizeT _nArgs, KafObject* _kwNames) { // 205
	KafObject* returnValue = nullptr;

	#define KWTUPLE nullptr

	static const char* const _keywords[] = { "مفتاح", "معكوس", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "رتب",
		.kwTuple = KWTUPLE,
	};
	#undef KWTUPLE
	KafObject* argsbuf[2];
	KafSizeT noptargs = _nArgs + (_kwNames ? KAFTUPLE_GET_SIZE(_kwNames) : 0) - 0;
	KafObject* keyfunc = KAF_NONE;
	KafIntT reverse = 0;

	_args = _KAFARG_UNPACKKEYWORDS(_args, _nArgs, nullptr, _kwNames, &_parser,
		/*minpos*/ 0, /*maxpos*/ 0, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!_args) {
		goto exit;
	}
	if (!noptargs) {
		goto skipOptionalkwOnly;
	}
	if (_args[0]) {
		keyfunc = _args[0];
		if (!--noptargs) {
			goto skipOptionalkwOnly;
		}
	}
	reverse = kafObject_isTrue(_args[1]);
	if (reverse < 0) {
		goto exit;
	}
skipOptionalkwOnly:
	KAF_BEGIN_CRITICAL_SECTION(_self);
	returnValue = list_sortImpl(_self, keyfunc, reverse);
	KAF_END_CRITICAL_SECTION();

exit:
	return returnValue;
}







 // 351
#define LIST_REMOVE_METHODDEF    \
    {"امسح", (KafCPPFunction)list_remove, METHOD_O /*, list_remove__doc__*/},

static KafObject* list_removeImpl(KafListObject*, KafObject*); // 354

static KafObject* list_remove(KafListObject* _self, KafObject* _value) { // 357
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(_self);
	returnValue = list_removeImpl(_self, _value);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}
