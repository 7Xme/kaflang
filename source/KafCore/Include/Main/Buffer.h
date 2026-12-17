#pragma once


void _kafLexer_rememberFStringBuffers(TokenState*);
void _kafLexer_restoreFStringBuffers(TokenState*);
KafIntT _kafLexerTok_reserveBuf(TokenState*, KafSizeT);
