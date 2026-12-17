#include "kaf.h"

#include "ErrorCode.h"
#include "KafTokenState.h"





void _kafLexer_rememberFStringBuffers(TokenState* _tok) {
	KafIntT index{};
	TokenizerMode* mode{};

	for (index = _tok->tokModeStackIndex; index >= 0; --index) {
		mode = &(_tok->tokModeStack[index]);
		mode->fStringStartOffset = mode->fStringStart - _tok->buf;
		mode->fStringMultiLineStartOffset = mode->fStringMultiLineStart - _tok->buf;
	}
}

void _kafLexer_restoreFStringBuffers(TokenState* _tok) {
	KafIntT index{};
	TokenizerMode* mode{};

	for (index = _tok->tokModeStackIndex; index >= 0; --index) {
		mode = &(_tok->tokModeStack[index]);
		mode->fStringStart = _tok->buf + mode->fStringStartOffset;
		mode->fStringMultiLineStart = _tok->buf + mode->fStringMultiLineStartOffset;
	}
}






KafIntT _kafLexerTok_reserveBuf(TokenState* _tok, KafSizeT _size) { // 49
	KafSizeT cur = _tok->cur - _tok->buf;
	KafSizeT oldsize = _tok->inp - _tok->buf;
	KafSizeT newsize = oldsize + KAF_MAX(_size, oldsize >> 1);
	if (newsize > _tok->end - _tok->buf) {
		char* newbuf = _tok->buf;
		KafSizeT start = _tok->start == nullptr ? -1 : _tok->start - _tok->buf;
		KafSizeT lineStart = _tok->start == nullptr ? -1 : _tok->lineStart - _tok->buf;
		KafSizeT multiLineStart = _tok->multiLineStart - _tok->buf;
		_kafLexer_rememberFStringBuffers(_tok);
		newbuf = (char*)kafMem_dataRealloc(newbuf, newsize);
		if (newbuf == nullptr) {
			_tok->done = E_NOMEM;
			return 0;
		}
		_tok->buf = newbuf;
		_tok->cur = _tok->buf + cur;
		_tok->inp = _tok->buf + oldsize;
		_tok->end = _tok->buf + newsize;
		_tok->start = start < 0 ? nullptr : _tok->buf + start;
		_tok->lineStart = lineStart < 0 ? nullptr : _tok->buf + lineStart;
		_tok->multiLineStart = multiLineStart < 0 ? nullptr : _tok->buf + multiLineStart;
		_kafLexer_restoreFStringBuffers(_tok);
	}
	return 1;
}
