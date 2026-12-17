#include "KafCore_GC.h"          
#include "KafCore_Runtime.h"     
#include "KafCore_Abstract.h"    
#include "KafCore_CriticalSection.h"
#include "KafCore_ModSupport.h"    






// 181
#define _IO__BUFFEREDIOBASE_READ1_METHODDEF    \
    {"Read1", KAF_CPPFUNCTION_CAST(_io_BufferedIOBase_read1), METHOD_METHOD|METHOD_FASTCALL|METHOD_KEYWORDS},

static KafObject* _io_BufferedIOBase_read1Impl(KafObject*, KafTypeObject*,
	KafIntT KAF_UNUSED(size));

static KafObject* _io_BufferedIOBase_read1(KafObject* _self,
	KafTypeObject* _cls, KafObject* const* _args,
	KafSizeT _nargs, KafObject* _kwnames) { // 188
	KafObject* returnValue = nullptr;
#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)
#  define KWTUPLE (KafObject *)&KAF_SINGLETON(tupleEmpty)
#else
#  define KWTUPLE nullptr
#endif

	static const char* const _keywords[] = { "", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "read1",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[1];
	KafIntT size = -1;

	_args = _KAFARG_UNPACKKEYWORDS(_args, _nargs, nullptr, _kwnames, &_parser,
		/*minpos*/ 0, /*maxpos*/ 1, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!_args) {
		goto exit;
	}
	if (_nargs < 1) {
		goto skip_optional_posonly;
	}
	size = kafLong_asInt(_args[0]);
	if (size == -1 and kafErr_occurred()) {
		goto exit;
	}
skip_optional_posonly:
	returnValue = _io_BufferedIOBase_read1Impl(_self, _cls, size);

exit:
	return returnValue;
}

// 305
#define _IO__BUFFERED_SIMPLE_FLUSH_METHODDEF    \
    {"مباشر", (KafCPPFunction)_io_Buffered_simpleFlush, METHOD_NOARGS},

static KafObject* _io_Buffered_simpleFlushImpl(Buffered*);

static KafObject* _io_Buffered_simpleFlush(Buffered* self,
	KafObject* KAF_UNUSED(ignored)) { // 311
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _io_Buffered_simpleFlushImpl(self);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}


// 339
#define _IO__BUFFERED_CLOSED_GETSETDEF \
	{"Closed", (Getter)_io_Buffered_closedGet, nullptr},

static KafObject* _io_Buffered_closedGetImpl(Buffered*);

static KafObject* _io_Buffered_closedGet(Buffered* self, void* KAF_UNUSED(context)) { // 345
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _io_Buffered_closedGetImpl(self);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}


// 362
#define _IO__BUFFERED_CLOSE_METHODDEF    \
    {"اغلق", (KafCPPFunction)_io_Buffered_close, METHOD_NOARGS},

static KafObject* _io_Buffered_closeImpl(Buffered*);

static KafObject* _io_Buffered_close(Buffered* self, KafObject* KAF_UNUSED(ignored)) { // 368
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _io_Buffered_closeImpl(self);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}


#define _IO__BUFFERED_SEEKABLE_METHODDEF    \
    {"Seekable", (KafCPPFunction)_io_Buffered_seekable, METHOD_NOARGS}, // 408

static KafObject* _io_Buffered_seekableImpl(Buffered*);

static KafObject* _io_Buffered_seekable(Buffered* self, KafObject* KAF_UNUSED(ignored)) { // 414
	KafObject* return_value = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(self);
	return_value = _io_Buffered_seekableImpl(self);
	KAF_END_CRITICAL_SECTION();

	return return_value;
}


#define _IO__BUFFERED_READABLE_METHODDEF    \
    {"Readable", (KafCPPFunction)_io_Buffered_readable, METHOD_NOARGS}, // 431

static KafObject* _io_Buffered_readableImpl(Buffered*);

static KafObject* _io_Buffered_readable(Buffered* self, KafObject* KAF_UNUSED(ignored)) { // 437
	KafObject* return_value = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(self);
	return_value = _io_Buffered_readableImpl(self);
	KAF_END_CRITICAL_SECTION();

	return return_value;
}


#define _IO__BUFFERED_WRITABLE_METHODDEF    \
    {"Writable", (KafCPPFunction)_io_Buffered_writable, METHOD_NOARGS}, // 454

static KafObject* _io_Buffered_writableImpl(Buffered*);

static KafObject* _io_Buffered_writable(Buffered* _self, KafObject* KAF_UNUSED(ignored)) { // 460
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(_self);
	returnValue = _io_Buffered_writableImpl(_self);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}

// 515
#define _IO__BUFFERED_FILENO_METHODDEF    \
    {"Fileno", (KafCPPFunction)_io_Buffered_fileno, METHOD_NOARGS},

static KafObject* _io_Buffered_filenoImpl(Buffered*);

static KafObject* _io_Buffered_fileno(Buffered* self,
	KafObject* KAF_UNUSED(ignored)) { // 521
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _io_Buffered_filenoImpl(self);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}


// 577
#define _IO__BUFFERED_FLUSH_METHODDEF    \
    {"مباشر", (KafCPPFunction)_io_Buffered_flush, METHOD_NOARGS},

static KafObject* _io_Buffered_flushImpl(Buffered*);

static KafObject* _io_Buffered_flush(Buffered* self, KafObject* KAF_UNUSED(ignored)) { // 583
	KafObject* returnValue = nullptr;

	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _io_Buffered_flushImpl(self);
	KAF_END_CRITICAL_SECTION();

	return returnValue;
}



// 679
#define _IO__BUFFERED_READ1_METHODDEF    \
    {"Read1", KAF_CPPFUNCTION_CAST(_io_Buffered_read1), METHOD_FASTCALL},

static KafObject* _io_Buffered_read1Impl(Buffered*, KafSizeT);

static KafObject* _io_Buffered_read1(Buffered* self,
	KafObject* const* args, KafSizeT nargs) { // 685
	KafObject* returnValue = nullptr;
	KafSizeT n = -1;

	if (!_kafArg_checkPositional("Read1", nargs, 0, 1)) {
		goto exit;
	}
	if (nargs < 1) {
		goto skip_optional;
	}
	{
		KafSizeT ival = -1;
		KafObject* iobj = kafNumber_index(args[0]);
		if (iobj != nullptr) {
			ival = kafLong_asSizeT(iobj);
			KAF_DECREF(iobj);
		}
		if (ival == -1 and kafErr_occurred()) {
			goto exit;
		}
		n = ival;
	}
skip_optional:
	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _io_Buffered_read1Impl(self, n);
	KAF_END_CRITICAL_SECTION();

exit:
	return returnValue;
}


// 644
#define _IO__BUFFERED_READ_METHODDEF    \
    {"اقرا", KAF_CPPFUNCTION_CAST(_io_Buffered_read), METHOD_FASTCALL},

static KafObject* _io_Buffered_readImpl(Buffered*, KafSizeT);

static KafObject* _io_Buffered_read(Buffered* self, KafObject* const* args, KafSizeT nargs) { // 650
	KafObject* returnValue = nullptr;
	KafSizeT n = -1;

	if (!_KAFARG_CHECKPOSITIONAL("اقرا", nargs, 0, 1)) {
		goto exit;
	}
	if (nargs < 1) {
		goto skip_optional;
	}
	if (!_kafConvertOptional_toSizeT(args[0], &n)) {
		goto exit;
	}
skip_optional:
	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _io_Buffered_readImpl(self, n);
	KAF_END_CRITICAL_SECTION();

exit:
	return returnValue;
}



static KafIntT _ioBufferedReader___init__Impl(Buffered*, KafObject*, KafSizeT); // 936

static KafIntT _ioBufferedReader___init__(KafObject* self, KafObject* args, KafObject* kwargs) { // 940
	KafIntT returnValue = -1;
#define NUM_KEYWORDS 2
	static struct {
		KafGCHead _thisNotUsed{};
		KAFOBJECT_VAR_HEAD;
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_STR(Raw), &KAF_ID(BufferSize), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

	static const char* const _keywords[] = { "raw", "bufferSize", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "قارئ_مخزن",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[2];
	KafObject* const* fastargs;
	KafSizeT nargs = KAFTUPLE_GET_SIZE(args);
	KafSizeT noptargs = nargs + (kwargs ? KAFDICT_GET_SIZE(kwargs) : 0) - 1;
	KafObject* raw{};
	KafSizeT buffer_size = DEFAULT_BUFFER_SIZE;

	fastargs = _KAFARG_UNPACKKEYWORDS(KAFTUPLE_CAST(args)->item, nargs, kwargs, nullptr, &_parser,
		/*minpos*/ 1, /*maxpos*/ 2, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	raw = fastargs[0];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	{
		KafSizeT ival = -1;
		KafObject* iobj = kafNumber_index(fastargs[1]);
		if (iobj != nullptr) {
			ival = kafLong_asSizeT(iobj);
			KAF_DECREF(iobj);
		}
		if (ival == -1 and kafErr_occurred()) {
			goto exit;
		}
		buffer_size = ival;
	}
skip_optional_pos:
	returnValue = _ioBufferedReader___init__Impl((Buffered*)self, raw, buffer_size);

exit:
	return returnValue;
}




static KafIntT _ioBufferedWriter___init__Impl(Buffered*, KafObject*, KafSizeT); // 1013

static KafIntT _ioBufferedWriter___init__(KafObject* _self,
	KafObject* _args, KafObject* _kwargs) {
	KafIntT return_value = -1;
#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)

#define NUM_KEYWORDS 2
	static struct {
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD;
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
		.item = { &KAF_STR(Raw), &KAF_ID(BufferSize), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

#else
#  define KWTUPLE nullptr
#endif

	static const char* const _keywords[] = { "raw", "buffer_size", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "BufferedWriter",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[2];
	KafObject* const* fastargs;
	KafSizeT nargs = KAFTUPLE_GET_SIZE(_args);
	KafSizeT noptargs = nargs + (_kwargs ? KAFDICT_GET_SIZE(_kwargs) : 0) - 1;
	KafObject* raw{};
	KafSizeT buffer_size = DEFAULT_BUFFER_SIZE;

	fastargs = _KAFARG_UNPACKKEYWORDS(KAFTUPLE_CAST(_args)->item, nargs, _kwargs, nullptr, &_parser,
		/*minpos*/ 1, /*maxpos*/ 2, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	raw = fastargs[0];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	{
		KafSizeT ival = -1;
		KafObject* iobj = _kafNumber_index(fastargs[1]);
		if (iobj != nullptr) {
			ival = kafLong_asSizeT(iobj);
			KAF_DECREF(iobj);
		}
		if (ival == -1 and kafErr_occurred()) {
			goto exit;
		}
		buffer_size = ival;
	}
skip_optional_pos:
	return_value = _ioBufferedWriter___init__Impl((Buffered*)_self, raw, buffer_size);

exit:
	return return_value;
}


// 1085
#define _IO_BUFFEREDWRITER_WRITE_METHODDEF    \
    {"اكتب", (KafCPPFunction)_ioBufferedWriter_write, METHOD_O},

static KafObject* _ioBufferedWriter_writeImpl(Buffered*, KafBuffer*);

static KafObject* _ioBufferedWriter_write(Buffered* self, KafObject* arg) { // 1091
	KafObject* returnValue = nullptr;
	KafBuffer buffer = { nullptr, nullptr };

	if (kafObject_getBuffer(arg, &buffer, KAFBUF_SIMPLE) != 0) {
		goto exit;
	}
	KAF_BEGIN_CRITICAL_SECTION(self);
	returnValue = _ioBufferedWriter_writeImpl(self, &buffer);
	KAF_END_CRITICAL_SECTION();

exit:
	/* Cleanup for buffer */
	if (buffer.obj) {
		kafBuffer_release(&buffer);
	}

	return returnValue;
}




// 1182
static KafIntT _ioBufferedRandom___init__Impl(Buffered*, KafObject*, KafSizeT);

static KafIntT _ioBufferedRandom___init__(KafObject *self,
	KafObject *args, KafObject *kwargs) { // 1186
	KafIntT returnValue = -1;

#if defined(KAF_BUILD_CORE) and !defined(KAF_BUILD_CORE_MODULE)
#define NUM_KEYWORDS 2
	static struct {
		KafGCHead thisIsNotUsed{};
		KAFOBJECT_VAR_HEAD{};
		KafObject* item[NUM_KEYWORDS]{};
	} _kwtuple = {
			.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, NUM_KEYWORDS),
			.item = { &KAF_STR(Raw), &KAF_ID(BufferSize), },
	};
#undef NUM_KEYWORDS
#define KWTUPLE (&_kwtuple.objBase.objBase)

#else  // !KAF_BUILD_CORE
#  define KWTUPLE nullptr
#endif  // !KAF_BUILD_CORE

	static const char * const _keywords[] = {"Raw", "BufferSize", nullptr};
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "عشوائي_مخزن",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject *argsbuf[2]{};
	KafObject * const *fastargs{};
	KafSizeT nargs = KAFTUPLE_GET_SIZE(args);
	KafSizeT noptargs = nargs + (kwargs ? KAFDICT_GET_SIZE(kwargs) : 0) - 1;
	KafObject *raw;
	KafSizeT buffer_size = DEFAULT_BUFFER_SIZE;

	fastargs = _KAFARG_UNPACKKEYWORDS(KAFTUPLE_CAST(args)->item, nargs, kwargs, nullptr, &_parser,
		/*minpos*/ 1, /*maxpos*/ 2, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	raw = fastargs[0];
	if (!noptargs) {
		goto skip_optional_pos;
	}
	{
		KafSizeT ival = -1;
		KafObject *iobj = _kafNumber_index(fastargs[1]);
		if (iobj != nullptr) {
			ival = kafLong_asSizeT(iobj);
			KAF_DECREF(iobj);
		}
		if (ival == -1 and kafErr_occurred()) {
			goto exit;
		}
		buffer_size = ival;
	}
skip_optional_pos:
	returnValue = _ioBufferedRandom___init__Impl((Buffered *)self, raw, buffer_size);

exit:
	return returnValue;
}
