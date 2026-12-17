#pragma once




#  define KAFTUPLE_MAXSAVESIZE 20     // Largest tuple to save on freelist
#  define KAFTUPLE_MAXFREELIST 2000  // Maximum number of tuples of each size to save
#  define KAFLISTS_MAXFREELIST 80
#  define KAFDICTS_MAXFREELIST 80
#  define KAFDICTKEYS_MAXFREELIST 80
#  define KAFFLOATS_MAXFREELIST 100
#  define KAFSLICES_MAXFREELIST 1
#  define KAFCONTEXTS_MAXFREELIST 255
#  define KAFASYNC_GENS_MAXFREELIST 80
#  define KAFASYNC_GEN_ASENDS_MAXFREELIST 80
#  define KAFFUTUREITERS_MAXFREELIST 255
#  define KAFOBJECT_STACK_CHUNKS_MAXFREELIST 4
#  define KAFUSTR_WRITERS_MAXFREELIST 1

class KafFreeList { // 25
public:
	void* freeList{};
	KafSizeT size{};
};



class KafFreeLists { // 40
public:
	KafFreeList floats{};
	KafFreeList tuples[KAFTUPLE_MAXSAVESIZE];
	KafFreeList lists{};
	KafFreeList dicts{};
	KafFreeList dictKeys{};
	KafFreeList slices{};
	KafFreeList contexts{};
	KafFreeList asyncGens{};
	KafFreeList asyncGenAsends{};
	KafFreeList futureIters{};
	KafFreeList objectStackChunks{};
	KafFreeList uStrWriters{};
};

