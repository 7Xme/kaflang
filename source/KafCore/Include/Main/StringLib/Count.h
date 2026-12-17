



#if !STRINGLIB_IS_UNICODE or STRINGLIB_MAX_CHAR > 0x7Fu

KAF_LOCAL_INLINE(KafSizeT)
STRINGLIB(count)(const STRINGLIB_CHAR* str, KafSizeT str_len,
	const STRINGLIB_CHAR* sub, KafSizeT sub_len,
	KafSizeT maxcount) {
	KafSizeT count{};

	if (str_len < 0)
		return 0; /* start > len(str) */
	if (sub_len == 0)
		return (str_len < maxcount) ? str_len + 1 : maxcount;

	count = FASTSEARCH(str, str_len, sub, sub_len, maxcount, FAST_COUNT);

	if (count < 0)
		return 0; /* no match */

	return count;
}

#endif
