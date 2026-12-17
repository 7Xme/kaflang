#pragma once










KAFAPI_FUNC(KafObject*) _kafBytes_decodeEscape(const char*, KafSizeT, const char*, const char**); // 23



KAFAPI_FUNC(void) _kafBytes_repeat(char*, KafSizeT, const char*, KafSizeT); // 59




class KafBytesWriter { // 67
public:
	KafObject* buffer{};

	KafSizeT allocated{};

	KafSizeT minSize{};

	KafIntT useByteArray{};

	KafIntT overAllocate{};

	KafIntT useSmallBuffer{};
	char smallBuffer[512]{};
};






KAFAPI_FUNC(void) _kafBytesWriter_init(KafBytesWriter*); // 96

KAFAPI_FUNC(KafObject*) _kafBytesWriter_finish(KafBytesWriter*, void*); // 101

KAFAPI_FUNC(void) _kafBytesWriter_dealloc(KafBytesWriter*); // 105

KAFAPI_FUNC(void*) _kafBytesWriter_alloc(KafBytesWriter*, KafSizeT); // 110


KAFAPI_FUNC(void*) _kafBytesWriter_prepare(KafBytesWriter*, void*, KafSizeT); // 119


KAFAPI_FUNC(void*) _kafBytesWriter_resize(KafBytesWriter*, void*, KafSizeT); // 134


KAFAPI_FUNC(void*) _kafBytesWriter_writeBytes(KafBytesWriter*, void*, const void*, KafSizeT); // 140
