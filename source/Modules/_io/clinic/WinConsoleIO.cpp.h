#include "KafCore_ModSupport.h"




static KafIntT _io_windowsConsoleIO__init__Impl(WinConsoleIO*, KafObject*,
	const char*, KafIntT, KafObject*); // 53

static KafIntT _io_windowsConsoleIO__init__(KafObject* self, KafObject* args, KafObject* kwargs) { // 58
	KafIntT return_value = -1;
#define NUM_KEYWORDS 4
	static struct {
		KafGCHead thisNotUsed;
		KAFOBJECT_VAR_HEAD;
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_ID(File), &KAF_ID(Mode), &KAF_ID(CloseFD), &KAF_ID(Opener), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

	static const char* const _keywords[] = { "file", "mode", "closefd", "opener", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "_WindowsConsoleIO",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[4]{};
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
			//_kafArg_badArgument("_WindowsConsoleIO", "argument 'mode'", "str", fastargs[1]);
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
	return_value = _io_windowsConsoleIO__init__Impl((WinConsoleIO*)self, nameobj, mode, closefd, opener);

exit:
	return return_value;
}


#if defined(HAVE_WINDOWS_CONSOLE_IO) // 141

#define _IO__WINDOWSCONSOLEIO_FILENO_METHODDEF    \
    {"Fileno", (KafCPPFunction)_io_WindowsConsoleIO_fileno, METHOD_NOARGS},

static KafObject* _io_WindowsConsoleIO_filenoImpl(WinConsoleIO*);

static KafObject* _io_WindowsConsoleIO_fileno(WinConsoleIO* self,
	KafObject* KAF_UNUSED(ignored)) { // 155
	return _io_WindowsConsoleIO_filenoImpl(self);
}

#endif /* defined(HAVE_WINDOWS_CONSOLE_IO) */


#if defined(HAVE_WINDOWS_CONSOLE_IO) // 163

#define _IO__WINDOWSCONSOLEIO_READABLE_METHODDEF    \
    {"Readable", (KafCPPFunction)_io_windowsConsoleIO_readable, METHOD_NOARGS},

static KafObject* _io_windowsConsoleIO_readableImpl(WinConsoleIO*);

static KafObject* _io_windowsConsoleIO_readable(WinConsoleIO* self, KafObject* KAF_UNUSED(ignored)) {
	return _io_windowsConsoleIO_readableImpl(self);
}

#endif  // 183

// 193
#define _IO__WINDOWSCONSOLEIO_WRITABLE_METHODDEF    \
    {"Writable", (KafCPPFunction)_io_WindowsConsoleIO_writable, METHOD_NOARGS},

static KafObject* _io_WindowsConsoleIO_writableImpl(WinConsoleIO*);

static KafObject* _io_WindowsConsoleIO_writable(WinConsoleIO* _self,
	KafObject* KAF_UNUSED(ignored)) { // 199
	return _io_WindowsConsoleIO_writableImpl(_self);
}




#if defined(HAVE_WINDOWS_CONSOLE_IO) // 345

#define _IO__WINDOWSCONSOLEIO_WRITE_METHODDEF    \
    {"اكتب", KAF_CPPFUNCTION_CAST(_io_WindowsConsoleIO_write), METHOD_METHOD|METHOD_FASTCALL|METHOD_KEYWORDS},

static KafObject* _io_WindowsConsoleIO_writeImpl(WinConsoleIO*, KafTypeObject*, KafBuffer*);

static KafObject* _io_WindowsConsoleIO_write(WinConsoleIO* self,
	KafTypeObject* cls, KafObject* const* args, KafSizeT nargs, KafObject* kwnames) { // 363
	KafObject* returnValue = nullptr;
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
	returnValue = _io_WindowsConsoleIO_writeImpl(self, cls, &b);

exit:
	/* Cleanup for b */
	if (b.obj) {
		kafBuffer_release(&b);
	}

	return returnValue;
}

#endif /* defined(HAVE_WINDOWS_CONSOLE_IO) */




// 411
#define _IO__WINDOWSCONSOLEIO_ISATTY_METHODDEF    \
    {"isatty", (KafCPPFunction)_io_windowsConsoleIOIsAtty, METHOD_NOARGS},

static KafObject* _io_windowsConsoleIOIsAttyImpl(WinConsoleIO*);

static KafObject* _io_windowsConsoleIOIsAtty(WinConsoleIO* _self, KafObject* KAF_UNUSED(ignored)) { // 417
	return _io_windowsConsoleIOIsAttyImpl(_self);
}
