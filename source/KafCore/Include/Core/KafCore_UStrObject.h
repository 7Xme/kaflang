#pragma once


#include "KafCore_FileUtils.h"
#include "KafCore_GlobalObjects.h"



/* --- Characters Type APIs ----------------------------------------------- */
extern KafIntT _kafUStr_isXIDStart(KafUCS4); // 18
extern KafIntT _kafUStr_isXIDContinue(KafUCS4); // 19
extern KafIntT _kafUStr_toLowerFull(KafUCS4, KafUCS4*); // 20

extern KafIntT _kafUStr_toUpperFull(KafUCS4, KafUCS4*); // 22

extern KafIntT _kafUStr_isCaseIgnorable(KafUCS4); // 24
extern KafIntT _kafUStr_isCased(KafUCS4); // 25

/* --- Unicode API -------------------------------------------------------- */

void _kafUStr_exactDealloc(KafObject*); // 34

KafObject* _kafUStr_copy(KafObject*); // 40

extern void _kafUStr_fastFill(KafObject*, KafSizeT, KafSizeT, KafUCS4); // 45

extern void _kafUStr_fastCopyCharacters(KafObject*, KafSizeT,
	KafObject*, KafSizeT, KafSizeT); // 55



extern KafObject* _kafUStr_fromASCII(const char*, KafSizeT); // 65

extern KafUCS4 _kafUStr_findMaxChar(KafObject*, KafSizeT, KafSizeT); // 71

extern KafIntT _kafUStr_formatAdvancedWriter(KafUStrWriter*, KafObject*,
	KafObject*, KafSizeT, KafSizeT); // 80

KAFAPI_FUNC(KafObject*) _kafUStr_asUTF8String(KafObject*, const char*); // 98

KAFAPI_FUNC(KafObject*) _kafUStr_encodeUTF32(KafObject*, const char*, KafIntT); // 105

KAFAPI_FUNC(KafObject*) _kafUStr_encodeUTF16(KafObject*, const char*, KafIntT); // 127

KAFAPI_FUNC(KafObject*) kafUStr_decodeUStrEscapeInternal(const char*, KafSizeT,
	const char*, KafSizeT*, const char**); // 144



extern KafObject* _kafUStr_asLatin1String(KafObject*, const char*); // 164


extern KafObject* _kafUStr_asASCIIString(KafObject*, const char*); // 170


KAFAPI_FUNC(KafObject*) _kafUStr_transformDecimalAndSpaceToASCII(KafObject*); // 201

KAFAPI_FUNC(KafObject*) kafUStr_joinArray(KafObject*, KafObject* const*, KafSizeT); // 206


extern KafSizeT _kafUStr_insertThousandsGrouping(KafUStrWriter*, KafSizeT, KafObject*,
	KafSizeT, KafSizeT, KafSizeT, const char*, KafObject*, KafUCS4*); // 240



KAFAPI_FUNC(KafIntT) _kafUStr_equalToASCIIString(KafObject*, const char*); // 224

extern KafObject* _kafUStr_xStrip(KafObject*, KafIntT, KafObject*); // 230

KAFAPI_FUNC(KafIntT) _kafUStr_equal(KafObject*, KafObject*); // 257

KAFAPI_FUNC(KafSizeT) _kafUStr_scanIdentifier(KafObject*); // 263

extern KafStatus kafUStr_initGlobalObjects(KafInterpreter*); // 268

KAFAPI_FUNC(void) _kafUStr_internMortal(KafInterpreter*, KafObject**); // 280
KAFAPI_FUNC(void) _kafUStr_internImmortal(KafInterpreter*, KafObject**); // 281


extern void _kafUStr_internStatic(KafInterpreter*, KafObject**); // 285


class KafUnicodeRuntimeIds { // 289
public:
	KafMutex mutex{};
	KafSizeT nextIndex{};
};

class KafUnicodeRuntimeState { // 296
public:
	KafUnicodeRuntimeIds ids{};
};


class KafUnicodeFSCodec { // 302
public:
	char* encoding{};   // Filesystem encoding (encoded to UTF-8)
	KafIntT utf8{};         // encoding=="utf-8"?
	char* errors{};     // Filesystem errors (encoded to UTF-8)
	KafErrorHandler_ errorHandler{};
};

class KafUnicodeIDs { // 309
public:
	KafSizeT size{};
	KafObject** array{};
};

class KafUnicodeState { // 314
public:
	class KafUnicodeFSCodec fsCodec {};

	//KafUnicodeNameCAPI* ucnhashCapi{};

	class KafUnicodeIDs ids {};
};

KAFAPI_FUNC(const char*) _kafUStr_asUTF8NoNUL(KafObject*); // 327
