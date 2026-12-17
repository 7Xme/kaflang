


KAF_LOCAL_INLINE(KafSizeT)
STRINGLIB(find)(const STRINGLIB_CHAR* str, KafSizeT str_len,
	const STRINGLIB_CHAR* sub, KafSizeT sub_len,
	KafSizeT offset) {
	KafSizeT pos;

	if (sub_len == 0)
		return offset;

	pos = FASTSEARCH(str, str_len, sub, sub_len, -1, FAST_SEARCH);

	if (pos >= 0)
		pos += offset;

	return pos;
}

KAF_LOCAL_INLINE(KafSizeT)
STRINGLIB(rfind)(const STRINGLIB_CHAR* str, KafSizeT str_len,
	const STRINGLIB_CHAR* sub, KafSizeT sub_len,
	KafSizeT offset) {
	KafSizeT pos;

	if (sub_len == 0)
		return str_len + offset;

	pos = FASTSEARCH(str, str_len, sub, sub_len, -1, FAST_RSEARCH);

	if (pos >= 0)
		pos += offset;

	return pos;
}

KAF_LOCAL_INLINE(KafSizeT)
STRINGLIB(findSlice)(const STRINGLIB_CHAR* str, KafSizeT str_len,
	const STRINGLIB_CHAR* sub, KafSizeT sub_len,
	KafSizeT start, KafSizeT end) {
	return STRINGLIB(find)(str + start, end - start, sub, sub_len, start);
}

KAF_LOCAL_INLINE(KafSizeT)
STRINGLIB(rfindSlice)(const STRINGLIB_CHAR* str, KafSizeT str_len,
	const STRINGLIB_CHAR* sub, KafSizeT sub_len,
	KafSizeT start, KafSizeT end) {
	return STRINGLIB(rfind)(str + start, end - start, sub, sub_len, start);
}
