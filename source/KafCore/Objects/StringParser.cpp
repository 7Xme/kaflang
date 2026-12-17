#include "kaf.h"

#include "KafCore_BytesObject.h"
#include "KafCore_UStrObject.h"

#include "KafTokenState.h"
#include "KafParserEngine.h"
#include "StringParser.h"

//* kaf //* review
#define IS_2BYTE_IDENTIFIER(_c) ((_c == 216) or (_c == 217))

#define IS_ARABIC_CHAR(_c) ((_c >= 161 and _c <= 191)	\
								or (_c >= 128 and _c <= 138)) /* الاحرف العربية - الثمانية الثانية منها */
//* kaf

static KafObject* decode_utf8(const char** _sPtr, const char* _end) { // 70
	const char* s_{};
	const char* t_{};
	t_ = s_ = *_sPtr;
	while (s_ < _end and (*s_ & 0x80)) {
		s_++;
	}
	*_sPtr = s_;
	return kafUStr_decodeUTF8(t_, s_ - t_, nullptr);
}



static KafObject* decode_uStrWithEscapes(KafParser* _parser,
	const char* _str, KafUSizeT _len, KafPToken* _t) { // 83
	KafObject* v_{};
	KafObject* u_{};
	char* buf{};
	char* p_{};
	const char* end{};

	/* check for integer overflow */
	if (_len > (KafUSizeT)KAF_SIZET_MAX / 6) {
		return nullptr;
	}
	/* "ä" (2 bytes) may become "\U000000E4" (10 bytes), or 1:5
	   "\ä" (3 bytes) may become "\u005c\U000000E4" (16 bytes), or ~1:6 */
	u_ = kafBytes_fromStringAndSize((char*)nullptr, (KafSizeT)_len * 6);
	if (u_ == nullptr) {
		return nullptr;
	}
	p_ = buf = kafBytes_asString(u_);
	if (p_ == nullptr) {
		return nullptr;
	}
	end = _str + _len;
	while (_str < end) {
		if (*_str == '\\') {
			*p_++ = *_str++;
			if (_str >= end or *_str & 0x80) {
				strcpy(p_, "u005c");
				p_ += 5;
				if (_str >= end) {
					break;
				}
			}
		}
		if (*_str & 0x80) {
			KafObject* w_{};
			KafIntT kind{};
			const void* data{};
			KafSizeT wLen{};
			KafSizeT i_{};
			w_ = decode_utf8(&_str, end);
			if (w_ == nullptr) {
				KAF_DECREF(u_);
				return nullptr;
			}
			kind = KAFUSTR_KIND(w_);
			data = KAFUSTR_DATA(w_);
			wLen = KAFUSTR_GET_LENGTH(w_);
			for (i_ = 0; i_ < wLen; i_++) {
				KafUCS4 chr = KAFUSTR_READ(kind, data, i_);
				sprintf(p_, "\\U%08x", chr);
				p_ += 10;
			}
			/* Should be impossible to overflow */
			KAF_DECREF(w_);
		}
		else {
			*p_++ = *_str++;
		}
	}
	_len = (KafUSizeT)(p_ - buf);
	_str = buf;

	const char* firstInvalidEscape{};
	v_ = kafUStr_decodeUStrEscapeInternal(_str, (KafSizeT)_len, nullptr, nullptr, &firstInvalidEscape);
	// HACK: later we can simply pass the line no, since we don't preserve the tokens
	// when we are decoding the string but we preserve the line numbers.
	//if (v_ != nullptr && first_invalid_escape != nullptr and _t != nullptr) {
	//	if (warn_invalidEscapeSequence(_parser, first_invalid_escape, _t) < 0) {
	//		/* We have not decref u before because first_invalid_escape points
	//		   inside u. */
	//		KAF_XDECREF(u_);
	//		KAF_DECREF(v_);
	//		return nullptr;
	//	}
	//}
	KAF_XDECREF(u_);
	return v_;
}

static KafObject* decode_bytesWithEscapes(KafParser* _p, const char* _str,
	KafSizeT _len, KafPToken* _t) { // 166
	const char* first_invalid_escape;
	KafObject* result = _kafBytes_decodeEscape(_str, _len, nullptr, &first_invalid_escape);
	if (result == nullptr) {
		return nullptr;
	}

	if (first_invalid_escape != nullptr) {
		//if (warn_invalidEscapeSequence(_p, first_invalid_escape, _t) < 0) {
		//	KAF_DECREF(result);
		//	return nullptr;
		//}
	}
	return result;
}



KafObject* kafParserEngine_decodeString(KafParser* _p, KafIntT _raw,
	const char* _s, KafUSizeT _len, KafPToken* _t) { // 184
	if (_raw) {
		return kafUStr_decodeUTF8Stateful(_s, (KafSizeT)_len, nullptr, nullptr);
	}
	return decode_uStrWithEscapes(_p, _s, _len, _t);
}

KafObject* kafParserEngine_parseString(KafParser* _p, KafPToken* _t) { // 196
	const char* s = kafBytes_asString(_t->bytes);
	if (s == nullptr) return nullptr;

	KafUSizeT len{};
	KafIntT quote = KAF_CHARMASK(*s);
	KafIntT bytesMode{};
	KafIntT rawMode{};

	//* kaf
	if (IS_2BYTE_IDENTIFIER(quote)) {
		quote = (unsigned char)*++s;
	}
	if (IS_ARABIC_CHAR(quote)) {
		while (!bytesMode or !rawMode) {
			if (IS_2BYTE_IDENTIFIER(quote)) {
				quote = (unsigned char)*++s;
			}
			if ((unsigned char)quote == 171 /* 'ث' */) {
				quote = (unsigned char)*++s;
				bytesMode = 1;
			}
			//* review
			// هذه قد لا يكون لها داعي لان اللغة تعتبر النص مرمز دون إضافة أي لاحقة قبله
			//else if ((unsigned char)quote == 170 /* 'ت' */) {
			//	quote = (unsigned char)*++s;
			//}
			// ---------------------
			else if ((unsigned char)quote == 174 /* 'خ' */) {
				quote = (unsigned char)*++s;
				rawMode = 1;
			}
			else {
				break;
			}
		}
	}
	//* kaf

	if (quote != L'\'' and quote != L'\"') {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	// skip the leading quote char
	s++;
	len = strlen(s);

	if (len > INT_MAX) {
		kafErr_setString(_kafExcOverflowError_, "النص الممرر للتحليل طويل جداً");
		return nullptr;
	}
	if (s[--len] != quote) {
		/* Last quote char must match the first. */
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	if (len >= 4 and s[0] == quote and s[1] == quote) {
		s += 2;
		len -= 2;
		if (s[--len] != quote or s[--len] != quote) {
			//KAFERR_BADINTERNALCALL();
			return nullptr;
		}
	}

	rawMode = rawMode or strchr(s, '\\') == nullptr;
	if (bytesMode) {
		/* Allow all characters because this is an arabic programming language :) */ //* important
		//const char* ch{};
		//for (ch = s; *ch; ch++) {
		//	if (KAF_CHARMASK(*ch) >= 0x80) {
		//		RAISE_SYNTAX_ERROR_KNOWN_LOCATION( _t,
		//			"النص 'نوع ثمانية' يمكن أن يحتوي حروف ذات ترميز بدائي (ascii) فقط");
		//		return nullptr;
		//	}
		//}
		if (rawMode) {
			return kafBytes_fromStringAndSize(s, (KafSizeT)len);
		}
		return decode_bytesWithEscapes(_p, s, (KafSizeT)len, _t);
	}

	return kafParserEngine_decodeString(_p, rawMode, s, len, _t);
}
