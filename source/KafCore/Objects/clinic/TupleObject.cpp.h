






















// 73
static KafObject* tuple_newImpl(KafTypeObject*, KafObject*);

static KafObject* tuple_new(KafTypeObject* _type,
	KafObject* _args, KafObject* _kwargs) {
	KafObject* returnValue{};
	KafTypeObject* base_tp = &_kafTupleType_;
	KafObject* iterable{};

	if ((_type == base_tp or _type->init == base_tp->init) and
		!_kafArg_noKeywords("مترابطة", _kwargs)) {
		goto exit;
	}
	if (!_KAFARG_CHECKPOSITIONAL("مترابطة", KAFTUPLE_GET_SIZE(_args), 0, 1)) {
		goto exit;
	}
	if (KAFTUPLE_GET_SIZE(_args) < 1) {
		goto skip_optional;
	}
	iterable = KAFTUPLE_GET_ITEM(_args, 0);
skip_optional:
	returnValue = tuple_newImpl(_type, iterable);

exit:
	return returnValue;
}













// 106
#define TUPLE___GETNEWARGS___METHODDEF    \
    {"__اجلب_وسيطات_جديدة__", (KafCPPFunction)tuple___getnewargs__, METHOD_NOARGS},

static KafObject* tuple___getnewargs__Impl(KafTupleObject*);

static KafObject* tuple___getnewargs__(KafTupleObject* self,
	KafObject* KAF_UNUSED(ignored)) {
	return tuple___getnewargs__Impl(self);
}
