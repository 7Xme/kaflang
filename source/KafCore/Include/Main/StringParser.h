#pragma once

#include "kaf.h"

#include "KafCore_AST.h"
#include "KafParserEngine.h"

KafObject* kafParserEngine_parseString(KafParser*, KafPToken*);
KafObject* kafParserEngine_decodeString(KafParser*, KafIntT, const char*, KafUSizeT, KafPToken*);
