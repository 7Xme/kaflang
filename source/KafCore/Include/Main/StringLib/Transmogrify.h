
static inline KafObject* return_self(KafObject* self) {
#if !STRINGLIB_MUTABLE
	if (STRINGLIB_CHECK_EXACT(self)) {
		return KAF_NEWREF(self);
	}
#endif
	return STRINGLIB_NEW(STRINGLIB_STR(self), STRINGLIB_LEN(self));
}

static KafObject* stringLib_expandtabsImpl(KafObject* self,
	KafIntT tabsize) {
	const char* e, * p;
	char* q;
	KafSizeT i, j;
	KafObject* u;

	i = j = 0;
	e = STRINGLIB_STR(self) + STRINGLIB_LEN(self);
	for (p = STRINGLIB_STR(self); p < e; p++) {
		if (*p == '\t') {
			if (tabsize > 0) {
				KafSizeT incr = tabsize - (j % tabsize);
				if (j > KAF_SIZET_MAX - incr)
					goto overflow;
				j += incr;
			}
		}
		else {
			if (j > KAF_SIZET_MAX - 1)
				goto overflow;
			j++;
			if (*p == '\n' || *p == '\r') {
				if (i > KAF_SIZET_MAX - j)
					goto overflow;
				i += j;
				j = 0;
			}
		}
	}

	if (i > KAF_SIZET_MAX - j)
		goto overflow;

	u = STRINGLIB_NEW(nullptr, i + j);
	if (!u)
		return nullptr;

	j = 0;
	q = STRINGLIB_STR(u);

	for (p = STRINGLIB_STR(self); p < e; p++) {
		if (*p == '\t') {
			if (tabsize > 0) {
				i = tabsize - (j % tabsize);
				j += i;
				while (i--)
					*q++ = ' ';
			}
		}
		else {
			j++;
			*q++ = *p;
			if (*p == '\n' || *p == '\r')
				j = 0;
		}
	}

	return u;
overflow:
	kafErr_setString(_kafExcOverflowError_, "النتائج طويلة جدا");
	return nullptr;
}

static inline KafObject* pad(KafObject* self,
	KafSizeT left, KafSizeT right, char fill) {
	KafObject* u;

	if (left < 0)
		left = 0;
	if (right < 0)
		right = 0;

	if (left == 0 && right == 0) {
		return return_self(self);
	}

	u = STRINGLIB_NEW(nullptr, left + STRINGLIB_LEN(self) + right);
	if (u) {
		if (left)
			memset(STRINGLIB_STR(u), fill, left);
		memcpy(STRINGLIB_STR(u) + left,
			STRINGLIB_STR(self),
			STRINGLIB_LEN(self));
		if (right)
			memset(STRINGLIB_STR(u) + left + STRINGLIB_LEN(self),
				fill, right);
	}

	return u;
}

static KafObject* stringLib_ljustImpl(KafObject* self,
	KafSizeT width, char fillchar) {
	if (STRINGLIB_LEN(self) >= width) {
		return return_self(self);
	}

	return pad(self, 0, width - STRINGLIB_LEN(self), fillchar);
}



static KafObject* stringLib_rjustImpl(KafObject* self,
	KafSizeT width, char fillchar) {
	if (STRINGLIB_LEN(self) >= width) {
		return return_self(self);
	}

	return pad(self, width - STRINGLIB_LEN(self), 0, fillchar);
}



static KafObject* stringLib_centerImpl(KafObject* self,
	KafSizeT width, char fillchar) {
	KafSizeT marg, left;

	if (STRINGLIB_LEN(self) >= width) {
		return return_self(self);
	}

	marg = width - STRINGLIB_LEN(self);
	left = marg / 2 + (marg & width & 1);

	return pad(self, left, marg - left, fillchar);
}


static KafObject* stringLib_zfillImpl(KafObject* self,
	KafSizeT width) {
	KafSizeT fill;
	KafObject* s;
	char* p;

	if (STRINGLIB_LEN(self) >= width) {
		return return_self(self);
	}

	fill = width - STRINGLIB_LEN(self);

	s = pad(self, fill, 0, '0');

	if (s == nullptr)
		return nullptr;

	p = STRINGLIB_STR(s);
	if (p[fill] == '+' || p[fill] == '-') {
		p[0] = p[fill];
		p[fill] = '0';
	}

	return s;
}



#define findchar(target, target_len, c)                         \
  ((char *)memchr((const void *)(target), c, target_len))


static KafSizeT count_char(const char* target, KafSizeT target_len,
	char c, KafSizeT maxcount) {
	KafSizeT count = 0;
	const char* start = target;
	const char* end = target + target_len;

	while ((start = findchar(start, end - start, c)) != nullptr) {
		count++;
		if (count >= maxcount)
			break;
		start += 1;
	}
	return count;
}



static KafObject* stringLib_replaceInterleave(KafObject* self,
	const char* to_s, KafSizeT to_len, KafSizeT maxcount) {
	const char* self_s;
	char* result_s;
	KafSizeT self_len, result_len;
	KafSizeT count, i;
	KafObject* result;

	self_len = STRINGLIB_LEN(self);

	if (maxcount <= self_len) {
		count = maxcount;
	}
	else {
		count = self_len + 1;
	}

	if (to_len > (KAF_SIZET_MAX - self_len) / count) {
		kafErr_setString(_kafExcOverflowError_,
			"ثمانيات الاستبدال طويلة جدا");
		return nullptr;
	}
	result_len = count * to_len + self_len;
	result = STRINGLIB_NEW(nullptr, result_len);
	if (result == nullptr) {
		return nullptr;
	}

	self_s = STRINGLIB_STR(self);
	result_s = STRINGLIB_STR(result);

	if (to_len > 1) {
		memcpy(result_s, to_s, to_len);
		result_s += to_len;
		count -= 1;

		for (i = 0; i < count; i++) {
			*result_s++ = *self_s++;
			memcpy(result_s, to_s, to_len);
			result_s += to_len;
		}
	}
	else {
		result_s[0] = to_s[0];
		result_s += to_len;
		count -= 1;
		for (i = 0; i < count; i++) {
			*result_s++ = *self_s++;
			result_s[0] = to_s[0];
			result_s += to_len;
		}
	}

	memcpy(result_s, self_s, self_len - i);

	return result;
}

static KafObject* stringLib_replaceDeleteSingleCharacter(KafObject* self,
	char from_c, KafSizeT maxcount) {
	const char* self_s, * start, * next, * end;
	char* result_s;
	KafSizeT self_len, result_len;
	KafSizeT count;
	KafObject* result;

	self_len = STRINGLIB_LEN(self);
	self_s = STRINGLIB_STR(self);

	count = count_char(self_s, self_len, from_c, maxcount);
	if (count == 0) {
		return return_self(self);
	}

	result_len = self_len - count;  /* from_len == 1 */

	result = STRINGLIB_NEW(nullptr, result_len);
	if (result == nullptr) {
		return nullptr;
	}
	result_s = STRINGLIB_STR(result);

	start = self_s;
	end = self_s + self_len;
	while (count-- > 0) {
		next = findchar(start, end - start, from_c);
		if (next == nullptr)
			break;
		memcpy(result_s, start, next - start);
		result_s += (next - start);
		start = next + 1;
	}
	memcpy(result_s, start, end - start);

	return result;
}


static KafObject* stringLib_replaceDeleteSubstring(KafObject* self,
	const char* from_s, KafSizeT from_len, KafSizeT maxcount) {
	const char* self_s, * start, * next, * end;
	char* result_s;
	KafSizeT self_len, result_len;
	KafSizeT count, offset;
	KafObject* result;

	self_len = STRINGLIB_LEN(self);
	self_s = STRINGLIB_STR(self);

	count = stringLib_count(self_s, self_len,
		from_s, from_len,
		maxcount);

	if (count == 0) {
		return return_self(self);
	}

	result_len = self_len - (count * from_len);

	result = STRINGLIB_NEW(nullptr, result_len);
	if (result == nullptr) {
		return nullptr;
	}
	result_s = STRINGLIB_STR(result);

	start = self_s;
	end = self_s + self_len;
	while (count-- > 0) {
		offset = stringLib_find(start, end - start,
			from_s, from_len,
			0);
		if (offset == -1)
			break;
		next = start + offset;

		memcpy(result_s, start, next - start);

		result_s += (next - start);
		start = next + from_len;
	}
	memcpy(result_s, start, end - start);
	return result;
}

static KafObject* stringLib_replaceSingleCharacterInPlace(KafObject* self,
	char from_c, char to_c,
	KafSizeT maxcount) {
	const char* self_s, * end;
	char* result_s, * start, * next;
	KafSizeT self_len;
	KafObject* result;

	self_s = STRINGLIB_STR(self);
	self_len = STRINGLIB_LEN(self);

	next = findchar(self_s, self_len, from_c);

	if (next == nullptr) {
		/* No matches; return the original bytes */
		return return_self(self);
	}

	/* Need to make a new bytes */
	result = STRINGLIB_NEW(nullptr, self_len);
	if (result == nullptr) {
		return nullptr;
	}
	result_s = STRINGLIB_STR(result);
	memcpy(result_s, self_s, self_len);

	/* change everything in-place, starting with this one */
	start = result_s + (next - self_s);
	*start = to_c;
	start++;
	end = result_s + self_len;

	while (--maxcount > 0) {
		next = findchar(start, end - start, from_c);
		if (next == nullptr)
			break;
		*next = to_c;
		start = next + 1;
	}

	return result;
}

static KafObject* stringLib_replaceSubstringInPlace(KafObject* self,
	const char* from_s, KafSizeT from_len,
	const char* to_s, KafSizeT to_len,
	KafSizeT maxcount) {
	const char* self_s, * end;
	char* result_s, * start;
	KafSizeT self_len, offset;
	KafObject* result;


	self_s = STRINGLIB_STR(self);
	self_len = STRINGLIB_LEN(self);

	offset = stringLib_find(self_s, self_len,
		from_s, from_len,
		0);
	if (offset == -1) {
		return return_self(self);
	}

	result = STRINGLIB_NEW(nullptr, self_len);
	if (result == nullptr) {
		return nullptr;
	}
	result_s = STRINGLIB_STR(result);
	memcpy(result_s, self_s, self_len);

	start = result_s + offset;
	memcpy(start, to_s, from_len);
	start += from_len;
	end = result_s + self_len;

	while (--maxcount > 0) {
		offset = stringLib_find(start, end - start,
			from_s, from_len,
			0);
		if (offset == -1)
			break;
		memcpy(start + offset, to_s, from_len);
		start += offset + from_len;
	}

	return result;
}

static KafObject* stringLib_replaceSingleCharacter(KafObject* self,
	char from_c,
	const char* to_s, KafSizeT to_len,
	KafSizeT maxcount) {
	const char* self_s, * start, * next, * end;
	char* result_s;
	KafSizeT self_len, result_len;
	KafSizeT count;
	KafObject* result;

	self_s = STRINGLIB_STR(self);
	self_len = STRINGLIB_LEN(self);

	count = count_char(self_s, self_len, from_c, maxcount);
	if (count == 0) {
		return return_self(self);
	}

	if (to_len - 1 > (KAF_SIZET_MAX - self_len) / count) {
		kafErr_setString(_kafExcOverflowError_, "ثمانيات الإستبدال طويلة جدا");
		return nullptr;
	}
	result_len = self_len + count * (to_len - 1);

	result = STRINGLIB_NEW(nullptr, result_len);
	if (result == nullptr) {
		return nullptr;
	}
	result_s = STRINGLIB_STR(result);

	start = self_s;
	end = self_s + self_len;
	while (count-- > 0) {
		next = findchar(start, end - start, from_c);
		if (next == nullptr)
			break;

		if (next == start) {
			memcpy(result_s, to_s, to_len);
			result_s += to_len;
			start += 1;
		}
		else {
			memcpy(result_s, start, next - start);
			result_s += (next - start);
			memcpy(result_s, to_s, to_len);
			result_s += to_len;
			start = next + 1;
		}
	}
	memcpy(result_s, start, end - start);

	return result;
}

static KafObject* stringLib_replaceSubstring(KafObject* self,
	const char* from_s, KafSizeT from_len,
	const char* to_s, KafSizeT to_len,
	KafSizeT maxcount) {
	const char* self_s, * start, * next, * end;
	char* result_s;
	KafSizeT self_len, result_len;
	KafSizeT count, offset;
	KafObject* result;

	self_s = STRINGLIB_STR(self);
	self_len = STRINGLIB_LEN(self);

	count = stringLib_count(self_s, self_len,
		from_s, from_len,
		maxcount);

	if (count == 0) {
		return return_self(self);
	}

	if (to_len - from_len > (KAF_SIZET_MAX - self_len) / count) {
		kafErr_setString(_kafExcOverflowError_, "ثمانيات الإستبدال طويلة جدا");
		return nullptr;
	}
	result_len = self_len + count * (to_len - from_len);

	result = STRINGLIB_NEW(nullptr, result_len);
	if (result == nullptr) {
		return nullptr;
	}
	result_s = STRINGLIB_STR(result);

	start = self_s;
	end = self_s + self_len;
	while (count-- > 0) {
		offset = stringLib_find(start, end - start,
			from_s, from_len,
			0);
		if (offset == -1)
			break;
		next = start + offset;
		if (next == start) {
			memcpy(result_s, to_s, to_len);
			result_s += to_len;
			start += from_len;
		}
		else {
			memcpy(result_s, start, next - start);
			result_s += (next - start);
			memcpy(result_s, to_s, to_len);
			result_s += to_len;
			start = next + from_len;
		}
	}
	memcpy(result_s, start, end - start);

	return result;
}


static KafObject* stringLib_replace(KafObject* self,
	const char* from_s, KafSizeT from_len,
	const char* to_s, KafSizeT to_len,
	KafSizeT maxcount) {
	if (STRINGLIB_LEN(self) < from_len) {
		return return_self(self);
	}
	if (maxcount < 0) {
		maxcount = KAF_SIZET_MAX;
	}
	else if (maxcount == 0) {
		return return_self(self);
	}

	if (from_len == 0) {
		if (to_len == 0) {
			return return_self(self);
		}
		return stringLib_replaceInterleave(self, to_s, to_len, maxcount);
	}

	if (to_len == 0) {
		if (from_len == 1) {
			return stringLib_replaceDeleteSingleCharacter(
				self, from_s[0], maxcount);
		}
		else {
			return stringLib_replaceDeleteSubstring(
				self, from_s, from_len, maxcount);
		}
	}


	if (from_len == to_len) {
		if (from_len == 1) {
			return stringLib_replaceSingleCharacterInPlace(
				self, from_s[0], to_s[0], maxcount);
		}
		else {
			return stringLib_replaceSubstringInPlace(
				self, from_s, from_len, to_s, to_len, maxcount);
		}
	}

	if (from_len == 1) {
		return stringLib_replaceSingleCharacter(
			self, from_s[0], to_s, to_len, maxcount);
	}
	else {
		return stringLib_replaceSubstring(
			self, from_s, from_len, to_s, to_len, maxcount);
	}
}

#undef findchar
