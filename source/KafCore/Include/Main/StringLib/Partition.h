




// 12
KAF_LOCAL_INLINE(KafObject*)
STRINGLIB(partition)(KafObject* str_obj,
	const STRINGLIB_CHAR* str, KafSizeT str_len,
	KafObject* sep_obj,
	const STRINGLIB_CHAR* sep, KafSizeT sep_len)
{
	KafObject* out{};
	KafSizeT pos{};

	if (sep_len == 0) {
		kafErr_setString(_kafExcValueError_, "لا يوجد فاصل");
		return nullptr;
	}

	out = kafTuple_new(3);
	if (!out)
		return nullptr;

	pos = FASTSEARCH(str, str_len, sep, sep_len, -1, FAST_SEARCH);

	if (pos < 0) {
#if STRINGLIB_MUTABLE
		KAFTUPLE_SET_ITEM(out, 0, STRINGLIB_NEW(str, strLen));
		KAFTUPLE_SET_ITEM(out, 1, STRINGLIB_NEW(nullptr, 0));
		KAFTUPLE_SET_ITEM(out, 2, STRINGLIB_NEW(nullptr, 0));

		if (kafErr_occurred()) {
			KAF_DECREF(out);
			return nullptr;
		}
#else
		KAF_INCREF(str_obj);
		KAFTUPLE_SET_ITEM(out, 0, (KafObject*)str_obj);
		KafObject* empty = (KafObject*)STRINGLIB_GET_EMPTY();
		KAF_INCREF(empty);
		KAFTUPLE_SET_ITEM(out, 1, empty);
		KAF_INCREF(empty);
		KAFTUPLE_SET_ITEM(out, 2, empty);
#endif
		return out;
	}

	KAFTUPLE_SET_ITEM(out, 0, STRINGLIB_NEW(str, pos));
	KAF_INCREF(sep_obj);
	KAFTUPLE_SET_ITEM(out, 1, sep_obj);
	pos += sep_len;
	KAFTUPLE_SET_ITEM(out, 2, STRINGLIB_NEW(str + pos, str_len - pos));

	if (kafErr_occurred()) {
		KAF_DECREF(out);
		return nullptr;
	}

	return out;
}


// 69
KAF_LOCAL_INLINE(KafObject*)
STRINGLIB(rpartition)(KafObject* strObj,
	const STRINGLIB_CHAR* str, KafSizeT strLen,
	KafObject* sepObj,
	const STRINGLIB_CHAR* sep, KafSizeT sepLen) {
	KafObject* out{};
	KafSizeT pos{};

	if (sepLen == 0) {
		kafErr_setString(_kafExcValueError_, "لا يوجد فاصل");
		return nullptr;
	}

	out = kafTuple_new(3);
	if (!out)
		return nullptr;

	pos = FASTSEARCH(str, strLen, sep, sepLen, -1, FAST_RSEARCH);

	if (pos < 0) {
	#if STRINGLIB_MUTABLE
		KAFTUPLE_SET_ITEM(out, 0, STRINGLIB_NEW(nullptr, 0));
		KAFTUPLE_SET_ITEM(out, 1, STRINGLIB_NEW(nullptr, 0));
		KAFTUPLE_SET_ITEM(out, 2, STRINGLIB_NEW(str, strLen));

		if (kafErr_occurred()) {
			KAF_DECREF(out);
			return nullptr;
		}
	#else
		KafObject *empty = (KafObject*)STRINGLIB_GET_EMPTY();
		KAF_INCREF(empty);
		KAFTUPLE_SET_ITEM(out, 0, empty);
		KAF_INCREF(empty);
		KAFTUPLE_SET_ITEM(out, 1, empty);
		KAF_INCREF(strObj);
		KAFTUPLE_SET_ITEM(out, 2, (KafObject*) strObj);
	#endif
		return out;
	}

	KAFTUPLE_SET_ITEM(out, 0, STRINGLIB_NEW(str, pos));
	KAF_INCREF(sepObj);
	KAFTUPLE_SET_ITEM(out, 1, sepObj);
	pos += sepLen;
	KAFTUPLE_SET_ITEM(out, 2, STRINGLIB_NEW(str + pos, strLen - pos));

	if (kafErr_occurred()) {
		KAF_DECREF(out);
		return nullptr;
	}

	return out;
}
