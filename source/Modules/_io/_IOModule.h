#pragma once



extern KafTypeSpec _bufferedIOBaseSpec_; // 12
extern KafTypeSpec _bufferedRandomSpec_; // 13
extern KafTypeSpec _bufferedReaderSpec_; // 14
extern KafTypeSpec _bufferedWriterSpec_; // 16
extern KafTypeSpec _fileIOSpec_;
extern KafTypeSpec _ioBaseSpec_; // 20
extern KafTypeSpec _nlDecoderSpec_;
extern KafTypeSpec _rawIOBaseSpec_;

extern KafTypeSpec _textIOBaseSpec_;
extern KafTypeSpec _textIOWrapperSpec_; // 25

#ifdef HAVE_WINDOWS_CONSOLE_IO
extern KafTypeSpec _winConsoleIOSpec_;
#endif



typedef class IOState KafIOState; // 35
extern KafObject* _kafIOBase_checkReadable(KafIOState*, KafObject*, KafObject*); // 36

extern KafObject* _kafIOBase_checkWritable(KafIOState*, KafObject*, KafObject*); // 38
extern KafObject* _kafIOBase_checkSeekable(KafIOState*, KafObject*, KafObject*); // 40
extern KafObject* _kafIOBase_checkClosed(KafObject*, KafObject*); // 42
extern KafIntT _kafFileIO_closed(KafObject*); // 52

extern KafIntT _kafIO_trapEintr(void); // 79

// 81
#define DEFAULT_BUFFER_SIZE (8 * 1024)  /* bytes */



typedef long long KafOffT; // 98





extern KafModuleDef _kafIOModule_; // 143



class IOState { // 145
public:
	KafIntT initialized{};
	KafObject* unsupportedOperation{};

	/* Types */
	KafTypeObject* kafIOBaseType{};
	KafTypeObject* kafIncrementalNewlineDecoderType{};
	KafTypeObject* kafRawIOBaseType{};
	KafTypeObject* kafBufferedIOBaseType{};
	KafTypeObject* kafBufferedRWPairType{};
	KafTypeObject* kafBufferedRandomType{};
	KafTypeObject* kafBufferedReaderType{};
	KafTypeObject* kafBufferedWriterType{};
	KafTypeObject* kafBytesIOBufferType{};
	KafTypeObject* kafBytesIOType{};
	KafTypeObject* kafFileIOType{};
	KafTypeObject* kafStringIOType{};
	KafTypeObject* kafTextIOBaseType{};
	KafTypeObject* kafTextIOWrapperType{};
#ifdef HAVE_WINDOWS_CONSOLE_IO
	KafTypeObject* kafWindowsConsoleIOType{};
#endif
};



static inline KafIOState* get_ioState(KafObject* _module) { // 169
	void* state = _kafModule_getState(_module);
	return (KafIOState*)state;
}

static inline KafIOState* getIOState_byCls(KafTypeObject* _cls) { // 177
	void* state = _kafType_getModuleState(_cls);
	return (KafIOState*)state;
}



static inline KafIOState* findIOState_byDef(KafTypeObject* type) { // 185
	KafObject* mod = kafType_getModuleByDef(type, &_kafIOModule_);
	return get_ioState(mod);
}



#ifdef HAVE_WINDOWS_CONSOLE_IO
extern char _kafIO_getConsoleType(KafObject*); // 195
#endif
