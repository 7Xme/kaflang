#pragma once

#include "kaf.h"


TokenState* _kafTokenizer_fromString(const char*, KafIntT, KafIntT);
TokenState* _kafTokenizer_fromUTF8(const char*, KafIntT, KafIntT);
TokenState* kafTokenizerInfo_fromFile(FILE*, const char*, const char*, const char*);
