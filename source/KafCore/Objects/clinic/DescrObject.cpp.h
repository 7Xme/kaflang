


























static KafIntT property_initImpl(PropertyObject*, KafObject*, KafObject*,
	KafObject*, KafObject*); // 103

static KafIntT property_init(KafObject* self,
	KafObject* args, KafObject* kwargs) { // 107

	KafIntT returnValue = -1;

#  define KWTUPLE nullptr

	static const char* const _keywords[] = { "fget", "fset", "fdel", "doc", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "خاصية",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[4]{};
	KafObject* const* fastargs{};
	KafSizeT nargs = KAFTUPLE_GET_SIZE(args);
	KafSizeT noptargs = nargs + (kwargs ? KAFDICT_GET_SIZE(kwargs) : 0) - 0;
	KafObject* fget = nullptr;
	KafObject* fset = nullptr;
	KafObject* fdel = nullptr;
	KafObject* doc = nullptr;

	fastargs = _KAFARG_UNPACKKEYWORDS(KAFTUPLE_CAST(args)->item, nargs, kwargs, nullptr, &_parser,
		/*minpos*/ 0, /*maxpos*/ 4, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	if (!noptargs) {
		goto skip_optional_pos;
	}
	if (fastargs[0]) {
		fget = fastargs[0];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (fastargs[1]) {
		fset = fastargs[1];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (fastargs[2]) {
		fdel = fastargs[2];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	doc = fastargs[3];
skip_optional_pos:
	returnValue = property_initImpl((PropertyObject*)self, fget, fset, fdel, doc);

exit:
	return returnValue;
}
