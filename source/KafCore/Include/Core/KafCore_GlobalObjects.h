#pragma once

#include "KafCore_GC.h"
#include "KafCore_GlobalString.h"
#include "KafCore_HashTable.h"
#include "KafCore_TypeObject.h"





#define KAF_NSMALLPOSINTS           257 // 20
#define KAF_NSMALLNEGINTS           5 // 21



// 27
#define KAF_GLOBAL_OBJECT(_name) \
    _kafRuntime_.staticObjects._name
#define KAF_SINGLETON(_name) \
    KAF_GLOBAL_OBJECT(singletons._name)

class KafCachedObjects { // 32
public:
	KafHashTableT* internedStrings{};
};












class KafStaticObjects { // 37
public:
	class {
	public:
		KafLongObject smallInts[KAF_NSMALLNEGINTS + KAF_NSMALLPOSINTS]{};

		KafBytesObject bytesEmpty{};
		class {
		public:
			KafBytesObject ob{};
			char eos{};
		} bytesCharacters[256];

		KafGlobalStrings strings{};

		KafTupleObject tupleEmpty{};
	} singletons;
};


// 63
#define KAF_INTERP_CACHED_OBJECT(_interp, _name) \
    (_interp)->cachedObjects._name


class KafInterpCachedObjects { // 66
public:
	KafObject* internedStrings{};

	KafObject* typeSlotsPname{};
	KafTypeSlotDef* typeSlotsPtrs[MAX_EQUIV]{};
};
