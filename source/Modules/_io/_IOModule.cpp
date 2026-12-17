#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_InitConfig.h"

#include "KafCore_State.h"


#include "_IOModule.h"





static KafObject* _io_openImpl(KafObject* _module, KafObject* _file, const char* _mode,
	KafIntT _buffering, const char* _encoding, const char* _errors,
	const char* _newline, KafIntT _closefd, KafObject* _opener) { // 199
	KafUSizeT i{};

	KafIntT creating = 0, reading = 0, writing = 0, appending = 0, updating = 0;
	KafIntT text = 0, binary = 0;

	char rawmode[6]{}, * m{};
	KafIntT lineBuffering{}, isNumber{}, isatty = 0;

	KafObject* raw{}, * modeobj = nullptr, * buffer{}, * wrapper{}, * result = nullptr, * pathOrFD = nullptr;

	isNumber = kafNumber_check(_file);

	if (isNumber) {
		pathOrFD = KAF_NEWREF(_file);
	}
	else {
		pathOrFD = kafOS_fsPath(_file);
		if (pathOrFD == nullptr) {
			return nullptr;
		}
	}

	if (!isNumber and
		!KAFUSTR_CHECK(pathOrFD) and
		!KAFBYTES_CHECK(pathOrFD)) {
		kafErr_format(_kafExcTypeError_, "ملف غير مجدي: %R", _file);
		goto error;
	}

	/* Decode mode */
	//* kaf  //* todo
	for (i = 0; i < strlen(_mode); i++) {
		unsigned char c = (unsigned char)_mode[i];
		if (c == 216 or c == 217) {
			continue;
		}

		switch (c) {
		case 172: // 'ج' جديد
			creating = 1;
			break;
		case 'x':
			creating = 1;
			break;
		case 130: // 'ق' قراءة
			reading = 1;
			break;
		case 'r':
			reading = 1;
			break;
		case 131: // 'ك' كتابة
			writing = 1;
			break;
		case 'w':
			writing = 1;
			break;
		case 182: // 'ض' إضافة
			appending = 1;
			break;
		case 'a':
			appending = 1;
			break;
		case '+':
			updating = 1;
			break;
		case 't':
			text = 1;
			break;
		case 171: // 'ث' ثنائي
			binary = 1;
			break;
		case 'b':
			binary = 1;
			break;
		default:
			goto invalid_mode;
		}

		/* c must not be duplicated */
		if (strchr(_mode + i + 1, c)) {
invalid_mode:
			kafErr_format(_kafExcValueError_, "مُدخل غير صحيح: '%s'", _mode);
			goto error;
		}
	}
	//* kaf

	m = rawmode;
	if (creating)  *(m++) = 'x';
	if (reading)   *(m++) = 'r';
	if (writing)   *(m++) = 'w';
	if (appending) *(m++) = 'a';
	if (updating)  *(m++) = '+';
	*m = '\0';

	/* Parameters validation */
	if (text and binary) {
		kafErr_setString(_kafExcValueError_,
			"can't have text and binary mode at once");
		goto error;
	}

	if (creating + reading + writing + appending > 1) {
		kafErr_setString(_kafExcValueError_,
			"يجب أن يمتلك واحد فقط من هذه الخيارات جديد/قراءة/كتابة/إضافة");
		goto error;
	}

	if (binary and _encoding != nullptr) {
		kafErr_setString(_kafExcValueError_,
			"binary mode doesn't take an encoding argument");
		goto error;
	}

	if (binary and _errors != nullptr) {
		kafErr_setString(_kafExcValueError_,
			"binary mode doesn't take an errors argument");
		goto error;
	}

	if (binary and _newline != nullptr) {
		kafErr_setString(_kafExcValueError_,
			"binary mode doesn't take a newline argument");
		goto error;
	}

	if (binary and _buffering == 1) {
		//if (kafErr_warnEx(_kafExcRuntimeWarning_,
		//	"line buffering (buffering=1) isn't supported in "
		//	"binary mode, the default buffer size will be used",
		//	1) < 0) {
		//	goto error;
		//}
	}

	/* Create the Raw file stream */
	KafIOState* state; state = get_ioState(_module); // because of "goto" error
	{
		KafObject* RawIOClass = (KafObject*)state->kafFileIOType;
	#ifdef HAVE_WINDOWS_CONSOLE_IO
		const KafConfig* config = _kaf_getConfig();
		if (!config->legacyWindowsStdio and _kafIO_getConsoleType(pathOrFD) != '\0') {
			RawIOClass = (KafObject*)state->kafWindowsConsoleIOType;
			_encoding = "utf-8";
		}
	#endif
		raw = kafObject_callFunction(RawIOClass, "OsOO",
			pathOrFD, rawmode,
			_closefd ? KAF_TRUE : KAF_FALSE,
			_opener);
	}

	if (raw == nullptr)
		goto error;
	result = raw;

	KAF_SETREF(pathOrFD, nullptr);

	modeobj = kafUStr_fromString(_mode);
	if (modeobj == nullptr)
		goto error;

	/* buffering */
	if (_buffering < 0) {
		KafObject* res = kafObject_callMethodNoArgs(raw, &KAF_ID(_isAttyOpenOnly));
		if (res == nullptr)
			goto error;
		isatty = kafObject_isTrue(res);
		KAF_DECREF(res);
		if (isatty < 0)
			goto error;
	}

	if (_buffering == 1 or isatty) {
		_buffering = -1;
		lineBuffering = 1;
	}
	else
		lineBuffering = 0;

	if (_buffering < 0) {
		KafObject* blkSizeObj{};
		blkSizeObj = kafObject_getAttr(raw, &KAF_ID(_blksize));
		if (blkSizeObj == nullptr)
			goto error;
		_buffering = kafLong_asLong(blkSizeObj);
		KAF_DECREF(blkSizeObj);
		if (_buffering == -1 and kafErr_occurred())
			goto error;
	}
	if (_buffering < 0) {
		kafErr_setString(_kafExcValueError_,
			"invalid buffering size");
		goto error;
	}

	/* if not buffering, returns the raw file object */
	if (_buffering == 0) {
		if (!binary) {
			kafErr_setString(_kafExcValueError_,
				"can't have unbuffered text I/O");
			goto error;
		}

		KAF_DECREF(modeobj);
		return result;
	}

	/* wraps into a buffered file */
	{
		KafObject* BufferedClass{};

		if (updating) {
			BufferedClass = (KafObject*)state->kafBufferedRandomType;
		}
		else if (creating or writing or appending) {
			BufferedClass = (KafObject*)state->kafBufferedWriterType;
		}
		else if (reading) {
			BufferedClass = (KafObject*)state->kafBufferedReaderType;
		}
		else {
			kafErr_format(_kafExcValueError_,
				"unknown mode: '%s'", _mode);
			goto error;
		}

		buffer = kafObject_callFunction(BufferedClass, "Oi", raw, _buffering);
	}
	if (buffer == nullptr)
		goto error;
	result = buffer;
	KAF_DECREF(raw);


	/* if binary, returns the buffered file */
	if (binary) {
		KAF_DECREF(modeobj);
		return result;
	}

	/* wraps into a TextIOWrapper */
	wrapper = kafObject_callFunction((KafObject*)state->kafTextIOWrapperType,
		"OsssO",
		buffer,
		_encoding, _errors, _newline,
		lineBuffering ? KAF_TRUE : KAF_FALSE);
	if (wrapper == nullptr)
		goto error;
	result = wrapper;
	KAF_DECREF(buffer);

	if (kafObject_setAttr(wrapper, &KAF_ID(Mode), modeobj) < 0)
		goto error;
	KAF_DECREF(modeobj);
	return result;

error:
	if (result != nullptr) {
		KafObject* exc = kafErr_getRaisedException();
		KafObject* close_result = kafObject_callMethodNoArgs(result, &KAF_STR(Close));
		_kafErr_chainExceptions1(exc);
		KAF_XDECREF(close_result);
		KAF_DECREF(result);
	}
	KAF_XDECREF(pathOrFD);
	KAF_XDECREF(modeobj);
	return nullptr;
}



static KafObject* _io_openCodeImpl(KafObject* _module,
	KafObject* _path) { // 512
	return kafFile_openCodeObject(_path);
}




static KafIntT ioModule_traverse(KafObject* mod, VisitProc visit, void* arg) { // 564
	KafIOState* state = get_ioState(mod);
	KAF_VISIT(state->unsupportedOperation);

	KAF_VISIT(state->kafIOBaseType);
	KAF_VISIT(state->kafIncrementalNewlineDecoderType);
	KAF_VISIT(state->kafRawIOBaseType);
	KAF_VISIT(state->kafBufferedIOBaseType);
	KAF_VISIT(state->kafBufferedRWPairType);
	KAF_VISIT(state->kafBufferedRandomType);
	KAF_VISIT(state->kafBufferedReaderType);
	KAF_VISIT(state->kafBufferedWriterType);
	KAF_VISIT(state->kafBytesIOBufferType);
	KAF_VISIT(state->kafBytesIOType);
	KAF_VISIT(state->kafFileIOType);
	KAF_VISIT(state->kafStringIOType);
	KAF_VISIT(state->kafTextIOBaseType);
	KAF_VISIT(state->kafTextIOWrapperType);
#ifdef HAVE_WINDOWS_CONSOLE_IO
	KAF_VISIT(state->kafWindowsConsoleIOType);
#endif
	return 0;
}




#include "clinic/_IOModule.cpp.h" // 627





static KafMethodDef _moduleMethods_[] = { // 630
	_IO_OPEN_METHODDEF,
	//_IO_TEXT_ENCODING_METHODDEF
	_IO_OPEN_CODE_METHODDEF
	{nullptr, nullptr}
};

// 637
#define ADD_TYPE(_module, _type, _spec, _base)                               \
do {                                                                     \
    _type = (KafTypeObject *)kafType_fromModuleAndSpec(_module, _spec,        \
                                                    (KafObject *)_base);   \
    if (_type == nullptr) {                                                  \
        return -1;                                                       \
    }                                                                    \
    if (kafModule_addType(_module, _type) < 0) {                            \
        return -1;                                                       \
    }                                                                    \
} while (0)



static KafIntT iomodule_exec(KafObject* m) { // 650
	KafIOState* state = get_ioState(m);

	/* DEFAULT_BUFFER_SIZE */
	if (KAFMODULE_ADDINTMACRO(m, DEFAULT_BUFFER_SIZE, DEFAULT_BUFFER_SIZE) < 0)
		return -1;

	state->unsupportedOperation = kafObject_callFunction(
		(KafObject*)&_kafTypeType_, "s(OO){}",
		"UnsupportedOperation", _kafExcOSError_, _kafExcValueError_);
	if (state->unsupportedOperation == nullptr)
		return -1;
	if (kafModule_addObjectRef(m, "UnsupportedOperation",
		state->unsupportedOperation) < 0) {
		return -1;
	}

	/* BlockingIOError, for compatibility */
	if (kafModule_addObjectRef(m, "BlockingIOError",
		(KafObject*)_kafExcBlockingIOError_) < 0) {
		return -1;
	}

	// Base classes
	ADD_TYPE(m, state->kafIncrementalNewlineDecoderType, &_nlDecoderSpec_, nullptr);
	//ADD_TYPE(m, state->kafBytesIOBufferType, &_bytesIOBufSpec_, nullptr);
	ADD_TYPE(m, state->kafIOBaseType, &_ioBaseSpec_, nullptr);

	// kafIOBaseType subclasses
	ADD_TYPE(m, state->kafTextIOBaseType, &_textIOBaseSpec_,
		state->kafIOBaseType);
	ADD_TYPE(m, state->kafBufferedIOBaseType, &_bufferedIOBaseSpec_,
		state->kafIOBaseType);
	ADD_TYPE(m, state->kafRawIOBaseType, &_rawIOBaseSpec_,
		state->kafIOBaseType);

	// kafBufferedIOBaseType(kafIOBaseType) subclasses
	//ADD_TYPE(m, state->kafBytesIOType, &_bytesIOSpec_, state->kafBufferedIOBaseType);
	ADD_TYPE(m, state->kafBufferedWriterType, &_bufferedWriterSpec_,
		state->kafBufferedIOBaseType);
	ADD_TYPE(m, state->kafBufferedReaderType, &_bufferedReaderSpec_,
		state->kafBufferedIOBaseType);
	//ADD_TYPE(m, state->kafBufferedRWPairType, &_bufferedRWPairSpec_,
	//	state->kafBufferedIOBaseType);
	ADD_TYPE(m, state->kafBufferedRandomType, &_bufferedRandomSpec_,
		state->kafBufferedIOBaseType);

	// kafRawIOBaseType(kafIOBaseType) subclasses
	ADD_TYPE(m, state->kafFileIOType, &_fileIOSpec_, state->kafRawIOBaseType);

#ifdef HAVE_WINDOWS_CONSOLE_IO
	ADD_TYPE(m, state->kafWindowsConsoleIOType, &_winConsoleIOSpec_,
		state->kafRawIOBaseType);
#endif

	// kafTextIOBaseType(kafIOBaseType) subclasses
	//ADD_TYPE(m, state->kafStringIOType, &_stringIOSpec_, state->kafTextIOBaseType);
	ADD_TYPE(m, state->kafTextIOWrapperType, &_textIOWrapperSpec_,
		state->kafTextIOBaseType);

#undef ADD_TYPE
	return 0;
}



static KafModuleDefSlot _ioModuleSlots_[] = { // 717
	{KAF_MOD_EXEC, (void*)iomodule_exec},
	{KAF_MOD_MULTIPLE_INTERPRETERS, KAF_MOD_PER_INTERPRETER_GIL_SUPPORTED},
	{KAF_MOD_GIL, KAF_MOD_GIL_NOT_USED},
	{0, nullptr},
};

KafModuleDef _kafIOModule_ = { // 724
	.base = KAFMODULEDEF_HEAD_INIT,
	.name = "تبادل",
	//.doc = module_doc,
	.size = sizeof(KafIOState),
	.methods = _moduleMethods_,
	//.clear = iomodule_clear,
	//.free = iomodule_free,
	.slots = _ioModuleSlots_,
	.traverse = ioModule_traverse,
};

KAFMODINIT_FUNC kafInit__io(void) { // 736
	return kafModuleDef_init(&_kafIOModule_);
}
