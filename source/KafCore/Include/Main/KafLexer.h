#pragma once

#include "KafTokenState.h"

KafIntT kafLexer_updateFStringExpr(TokenState*, char);
KafIntT kafTokenizer_get(TokenState*, KafToken*);
