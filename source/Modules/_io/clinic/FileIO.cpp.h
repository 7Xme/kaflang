#include "KafCore_GC.h"         
#include "KafCore_Runtime.h"    
#include "KafCore_Abstract.h"   
#include "KafCore_ModSupport.h" 





// 21
#define _IO_FILEIO_CLOSE_METHODDEF    \
    {"اغلق", KAF_CPPFUNCTION_CAST(_ioFileIO_close), METHOD_METHOD|METHOD_FASTCALL|METHOD_KEYWORDS},

static KafObject* _ioFileIO_closeImpl(FileIO*, KafTypeObject*);

static KafObject* _ioFileIO_close(FileIO* self, KafTypeObject* cls,
	KafObject* const* args, KafSizeT nargs, KafObject* kwnames) { // 27
	if (nargs or (kwnames and KAFTUPLE_GET_SIZE(kwnames))) {
		kafErr_setString(_kafExcTypeError_, "close() takes no arguments");
		return nullptr;
	}
	return _ioFileIO_closeImpl(self, cls);
}







static KafIntT _ioFileIO___init__Impl(FileIO*, KafObject*,
	const char*, KafIntT, KafObject*); // 55

static KafIntT _ioFileIO___init__(KafObject* self,
	KafObject* args, KafObject* kwargs) { // 60
	KafIntT returnValue = -1;
#define NUM_KEYWORDS 4
	static struct {
		KafGCHead thisNotUsed;
		KAFOBJECT_VAR_HEAD;
		KafObject* item[NUM_KEYWORDS];
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_ID(File), &KAF_ID(Mode), &KAF_ID(CloseFD), &KAF_ID(Opener), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)


	static const char* const _keywords[] = { "file", "mode", "closefd", "opener", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "FileIO",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[4];
	KafObject* const* fastargs{};
	KafSizeT nargs = KAFTUPLE_GET_SIZE(args);
	KafSizeT noptargs = nargs + (kwargs ? KAFDICT_GET_SIZE(kwargs) : 0) - 1;
	KafObject* nameobj{};
	const char* mode = "r";
	KafIntT closefd = 1;
	KafObject* opener = KAF_NONE;

	fastargs = _KAFARG_UNPACKKEYWORDS(KAFTUPLE_CAST(args)->item, nargs, kwargs, nullptr, &_parser,
		/*minpos*/ 1, /*maxpos*/ 4, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	nameobj = fastargs[0];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	if (fastargs[1]) {
		if (!KAFUSTR_CHECK(fastargs[1])) {
			//_kafArg_badArgument("FileIO", "argument 'mode'", "str", fastargs[1]);
			goto exit;
		}
		KafSizeT mode_length{};
		mode = kafUStr_asUTF8AndSize(fastargs[1], &mode_length);
		if (mode == nullptr) {
			goto exit;
		}
		if (strlen(mode) != (size_t)mode_length) {
			kafErr_setString(_kafExcValueError_, "embedded null character");
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (fastargs[2]) {
		closefd = kafObject_isTrue(fastargs[2]);
		if (closefd < 0) {
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	opener = fastargs[3];
skip_optional_pos:
	returnValue = _ioFileIO___init__Impl((FileIO*)self, nameobj, mode, closefd, opener);

exit:
	return returnValue;
}

// 146
#define _IO_FILEIO_FILENO_METHODDEF    \
    {"Fileno", (KafCPPFunction)_ioFileIO_fileno, METHOD_NOARGS},

static KafObject* _ioFileIO_filenoImpl(FileIO*);

static KafObject* _ioFileIO_fileno(FileIO* self,
	KafObject* KAF_UNUSED(ignored)) { // 152
	return _ioFileIO_filenoImpl(self);
}



// 164
#define _IO_FILEIO_READABLE_METHODDEF    \
    {"Readable", (KafCPPFunction)_ioFileIO_readable, METHOD_NOARGS},

static KafObject* _ioFileIO_readableImpl(FileIO*);

static KafObject* _ioFileIO_readable(FileIO* self, KafObject* KAF_UNUSED(ignored)) { // 170
	return _ioFileIO_readableImpl(self);
}

// 182
#define _IO_FILEIO_WRITABLE_METHODDEF    \
    {"Writable", (KafCPPFunction)_ioFileIO_writable, METHOD_NOARGS},

static KafObject* _ioFileIO_writableImpl(FileIO*);

static KafObject* _ioFileIO_writable(FileIO* self, KafObject* KAF_UNUSED(ignored)) { // 188
	return _ioFileIO_writableImpl(self);
}

// 200
#define _IO_FILEIO_SEEKABLE_METHODDEF    \
    {"Seekable", (KafCPPFunction)_ioFileIO_seekable, METHOD_NOARGS},

static KafObject* _ioFileIO_seekableImpl(FileIO*);

static KafObject* _ioFileIO_seekable(FileIO* self, KafObject* KAF_UNUSED(ignored)) { // 206
	return _ioFileIO_seekableImpl(self);
}


// 218
#define _IO_FILEIO_READINTO_METHODDEF    \
    {"ReadInto", KAF_CPPFUNCTION_CAST(_ioFileIO_readinto), METHOD_METHOD|METHOD_FASTCALL|METHOD_KEYWORDS},

static KafObject* _ioFileIO_readintoImpl(FileIO*, KafTypeObject*, KafBuffer*);

static KafObject* _ioFileIO_readinto(FileIO* self, KafTypeObject* cls,
	KafObject* const* args, KafSizeT nargs, KafObject* kwnames) { // 224
	KafObject* returnValue = nullptr;

#define KWTUPLE (KafObject *)&KAF_SINGLETON(tupleEmpty)


	static const char* const _keywords[] = { "", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "ReadInto",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[1];
	KafBuffer buffer = { nullptr, nullptr };

	args = _KAFARG_UNPACKKEYWORDS(args, nargs, nullptr, kwnames, &_parser,
		/*minpos*/ 1, /*maxpos*/ 1, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!args) {
		goto exit;
	}
	if (kafObject_getBuffer(args[0], &buffer, KAFBUF_WRITABLE) < 0) {
		//_kafArg_badArgument("readinto", "argument 1", "read-write bytes-like object", args[0]);
		goto exit;
	}
	returnValue = _ioFileIO_readintoImpl(self, cls, &buffer);

exit:
	/* Cleanup for buffer */
	if (buffer.obj) {
		kafBuffer_release(&buffer);
	}

	return returnValue;
}


// 272
#define _IO_FILEIO_READALL_METHODDEF    \
    {"ReadAll", (KafCPPFunction)_ioFileIO_readall, METHOD_NOARGS},

static KafObject* _ioFileIO_readallImpl(FileIO*);

static KafObject* _ioFileIO_readall(FileIO* self, KafObject* KAF_UNUSED(ignored)) { // 278
	return _ioFileIO_readallImpl(self);
}



// 347
#define _IO_FILEIO_WRITE_METHODDEF    \
    {"اكتب", KAF_CPPFUNCTION_CAST(_ioFileIO_write), METHOD_METHOD|METHOD_FASTCALL|METHOD_KEYWORDS},

static KafObject* _ioFileIO_writeImpl(FileIO*, KafTypeObject*, KafBuffer*);

static KafObject* _ioFileIO_write(FileIO* self, KafTypeObject* cls,
	KafObject* const* args, KafSizeT nargs, KafObject* kwnames) {
	KafObject* return_value = nullptr;
#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)
#  define KWTUPLE (KafObject *)&KAF_SINGLETON(tupleEmpty)
#else
#  define KWTUPLE nullptr
#endif

	static const char* const _keywords[] = { "", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "اكتب",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[1];
	KafBuffer b = { nullptr, nullptr };

	args = _KAFARG_UNPACKKEYWORDS(args, nargs, nullptr, kwnames, &_parser,
		/*minpos*/ 1, /*maxpos*/ 1, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!args) {
		goto exit;
	}
	if (kafObject_getBuffer(args[0], &b, KAFBUF_SIMPLE) != 0) {
		goto exit;
	}
	return_value = _ioFileIO_writeImpl(self, cls, &b);

exit:
	/* Cleanup for b */
	if (b.obj) {
		kafBuffer_release(&b);
	}

	return return_value;
}




// 516
#define _IO_FILEIO_ISATTY_METHODDEF    \
    {"isatty", (KafCPPFunction)_ioFileIO_isAtty, METHOD_NOARGS},

static KafObject* _ioFileIO_isAttyImpl(FileIO*);

static KafObject* _ioFileIO_isAtty(FileIO* self, KafObject* KAF_UNUSED(ignored)) { // 522
	return _ioFileIO_isAttyImpl(self);
}
