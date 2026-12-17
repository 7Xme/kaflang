#pragma once




extern KafStatus _kafCodec_initRegistry(KafInterpreter*); // 16

extern KafObject* _kafCodec_lookup(const char*); // 22


extern KafObject* _kafCodec_encodeText(KafObject*, const char*, const char*); // 41



extern KafObject* _kafCodec_decodeText(KafObject*, const char*, const char*); // 46

extern KafObject* _kafCodec_lookupTextEncoding(const char*, const char*); // 48

extern KafObject* _kafCodecInfo_getIncrementalEncoder(KafObject*, const char*); // 69


class CodecsState { // 74
public:
	KafObject* searchPath{};
	KafObject* searchCache{};
	KafObject* errorRegistry{};
	KafMutex searchPathMutex{};
	KafIntT initialized{};
};
