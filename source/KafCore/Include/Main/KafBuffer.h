#pragma once


class KafBuffer { // 20
public:
	void* buf{};
	KafObject* obj{};
	KafSizeT len{};
	KafSizeT itemSize{};
	KafIntT readonly{};
	KafIntT nDim{};
	char* format{};
	KafSizeT* shape{};
	KafSizeT* strides{};
	KafSizeT* subOffsets{};
	void* internal{};
};

typedef KafIntT(*GetBufferProc)(KafObject*, KafBuffer*, KafIntT); // 35
typedef void (*ReleaseBufferProc)(KafObject*, KafBuffer*);

KAFAPI_FUNC(KafIntT) kafObject_checkBuffer(KafObject*); // 39

KAFAPI_FUNC(KafIntT) kafObject_getBuffer(KafObject*, KafBuffer*, KafIntT); // 46

KAFAPI_FUNC(KafIntT) kafBuffer_toContiguous(void*, const KafBuffer*, KafSizeT, char); // 58

KAFAPI_FUNC(KafIntT) kafBuffer_isContiguous(const KafBuffer*, char); // 80

KAFAPI_FUNC(KafIntT) kafBuffer_fillInfo(KafBuffer*, KafObject*, void*,
	KafSizeT, KafIntT, KafIntT); // 97


KAFAPI_FUNC(void) kafBuffer_release(KafBuffer*); // 102


#define KAFBUF_MAX_NDIM 64 // 105


// 108
#define KAFBUF_SIMPLE 0
#define KAFBUF_WRITABLE 0x0001




#define KAFBUF_FORMAT 0x0004
#define KAFBUF_ND 0x0008
#define KAFBUF_STRIDES (0x0010 | KAFBUF_ND)
#define KAFBUF_C_CONTIGUOUS (0x0020 | KAFBUF_STRIDES)
#define KAFBUF_F_CONTIGUOUS (0x0040 | KAFBUF_STRIDES)
#define KAFBUF_ANY_CONTIGUOUS (0x0080 | KAFBUF_STRIDES)
#define KAFBUF_INDIRECT (0x0100 | KAFBUF_STRIDES)

#define KAFBUF_CONTIG (KAFBUF_ND | KAFBUF_WRITABLE) // 124
#define KAFBUF_CONTIG_RO (KAFBUF_ND)



#define KAFBUF_FULL_RO (KAFBUF_INDIRECT | KAFBUF_FORMAT) // 134




 // 137
#define KAFBUF_READ  0x100
#define KAFBUF_WRITE 0x200
