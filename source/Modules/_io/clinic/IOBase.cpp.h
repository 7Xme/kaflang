#include "KafCore_Abstract.h"
#include "KafCore_ModSupport.h"








// 158
#define _IO__IOBASE_FLUSH_METHODDEF    \
    {"مباشر", (KafCPPFunction)_io_IOBase_flush, METHOD_NOARGS},

static KafObject* _io_IOBase_flushImpl(KafObject*);

static KafObject* _io_IOBase_flush(KafObject* self,
	KafObject* KAF_UNUSED(ignored)) { // 164
	return _io_IOBase_flushImpl(self);
}

// 178
#define _IO__IOBASE_CLOSE_METHODDEF    \
    {"اغلق", (KafCPPFunction)_io_IOBase_close, METHOD_NOARGS},

static KafObject* _io_IOBase_closeImpl(KafObject*);

static KafObject* _io_IOBase_close(KafObject* self, KafObject* KAF_UNUSED(ignored)) { // 184
	return _io_IOBase_closeImpl(self);
}

// 199
#define _IO__IOBASE_SEEKABLE_METHODDEF    \
    {"Seekable", (KafCPPFunction)_io_IOBase_seekable, METHOD_NOARGS},

static KafObject* _io_IOBase_seekableImpl(KafObject*);

static KafObject* _io_IOBase_seekable(KafObject* _self, KafObject* KAF_UNUSED(ignored)) { // 205
	return _io_IOBase_seekableImpl(_self);
}


// 219
#define _IO__IOBASE_READABLE_METHODDEF    \
    {"Readable", (KafCPPFunction)_io_IOBase_readable, METHOD_NOARGS},

static KafObject* _io_IOBase_readableImpl(KafObject*);

static KafObject* _io_IOBase_readable(KafObject* _self, KafObject* KAF_UNUSED(ignored)) { // 225
	return _io_IOBase_readableImpl(_self);
}

// 239
#define _IO__IOBASE_WRITABLE_METHODDEF    \
    {"Writable", (KafCPPFunction)_io_IOBase_writable, METHOD_NOARGS},

static KafObject* _io_IOBase_writableImpl(KafObject*);

static KafObject* _io_IOBase_writable(KafObject* self, KafObject* KAF_UNUSED(ignored)) { // 245
	return _io_IOBase_writableImpl(self);
}






// 307
#define _IO__IOBASE_READLINE_METHODDEF    \
    {"اقرا_سطر", KAF_CPPFUNCTION_CAST(_io_IOBase_readline), METHOD_FASTCALL},

static KafObject* _io_IOBase_readlineImpl(KafObject*, KafSizeT);

static KafObject* _io_IOBase_readline(KafObject* self,
	KafObject* const* args, KafSizeT nargs) { // 313
	KafObject* returnValue = nullptr;
	KafSizeT limit = -1;

	if (!_KAFARG_CHECKPOSITIONAL("اقرا_سطر", nargs, 0, 1)) {
		goto exit;
	}
	if (nargs < 1) {
		goto skip_optional;
	}
	if (!_kafConvertOptional_toSizeT(args[0], &limit)) {
		goto exit;
	}
skip_optional:
	returnValue = _io_IOBase_readlineImpl(self, limit);

exit:
	return returnValue;
}
