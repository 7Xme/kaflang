#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_Object.h"
#include "KafCore_Errors.h"
#include "KafCore_LifeCycle.h"

#include "_IOModule.h"




static KafObject* bufferedIOBase_unsupported(KafIOState* _state,
	const char* _message) { // 111
	kafErr_setString(_state->unsupportedOperation, _message);
	return nullptr;
}

static KafObject* _io_BufferedIOBase_read1Impl(KafObject* self, KafTypeObject* cls,
	KafIntT KAF_UNUSED(size)) { // 185
	KafIOState* state = getIOState_byCls(cls);
	return bufferedIOBase_unsupported(state, "read1");
}



class Buffered { // 220
public:
	KAFOBJECT_HEAD;
	KafObject* raw{};
	KafIntT ok{};    /* Initialized? */
	KafIntT detached{};
	KafIntT readable{};
	KafIntT writable{};
	char finalizing{};

	/* True if this is a vanilla Buffered object (rather than a user derived
	   class) *and* the raw stream is a vanilla FileIO object. */
	KafIntT fastClosedChecks{};

	/* Absolute position inside the raw stream (-1 if unknown). */
	KafOffT absPos{};

	/* A static buffer of size `buffer_size` */
	char* buffer{};
	/* Current logical position in the buffer. */
	KafOffT pos{};
	/* Position of the raw stream in the buffer. */
	KafOffT rawPos{};

	/* Just after the last buffered byte in the buffer, or -1 if the buffer
	   isn't ready for reading. */
	KafOffT readEnd{};

	/* Just after the last byte actually written */
	KafOffT writePos{};
	/* Just after the last byte waiting to be written, or -1 if the buffer
	   isn't ready for writing. */
	KafOffT writeEnd{};

	KafThreadTypeLock lock{};
	volatile unsigned long owner{};

	KafSizeT bufferSize{};
	KafSizeT bufferMask{};

	KafObject* dict{};
	KafObject* weakRefList{};
};

//* todo
static KafIntT _enterBuffered_busy(Buffered *self) { // 289
	KafIntT relaxLocking{};
	//KafLockStatus st{};
	//if (self->owner == kafThread_getThreadID()) {
	//	kafErr_format(_kafExcRuntimeError_,
	//		"reentrant call inside %R", self);
	//	return 0;
	//}
	//KafInterpreter *interp = _kafInterpreter_get();
	//relaxLocking = _kaf_isInterpreterFinalizing(interp);
	//KAF_BEGIN_ALLOW_THREADS
	//if (!relaxLocking)
	//	st = kafThread_acquireLock(self->lock, 1);
	//else {
	//	st = kafThread_acquireLockTimed(self->lock, (KAF_TIMEOUT_T)1e6, 0);
	//}
	//KAF_END_ALLOW_THREADS
	//if (relaxLocking and st != KafLockStatus_::Kaf_Lock_Acquired) {
	//	KafObject *ascii = kafObject_ascii((KafObject*)self);
	//	_kaf_fatalErrorFormat(__func__,
	//		"could not acquire lock for %s at interpreter "
	//		"shutdown, possibly due to daemon threads",
	//		ascii ? kafUStr_asUTF8(ascii) : "<ascii(self) failed>");
	//}
	return 1;
}

// 324
#define ENTER_BUFFERED(_self) \
    ( (kafThread_acquireLock(_self->lock, 0) ? \
       1 : _enterBuffered_busy(_self)) \
     and (_self->owner = kafThread_getThreadID(), 1) )

#define LEAVE_BUFFERED(_self) \
    do { \
        _self->owner = 0; \
        kafThread_releaseLock(_self->lock); \
    } while(0);

#define CHECK_INITIALIZED(_self) \
    if (_self->ok <= 0) { \
        if (_self->detached) { \
            kafErr_setString(_kafExcValueError_, \
                 "التدفق الخام للنص قد تم فصله"); \
        } else { \
            kafErr_setString(_kafExcValueError_, \
                "عمليات بتادل على كائن غير مهيئ"); \
        } \
        return nullptr; \
    }
// 347
#define CHECK_INITIALIZED_INT(_self) \
    if (_self->ok <= 0) { \
        if (_self->detached) { \
            kafErr_setString(_kafExcValueError_, \
                 "التدفق الخام للنص قد تم فصله"); \
        } else { \
            kafErr_setString(_kafExcValueError_, \
                "عمليات بتادل على كائن غير مهيئ"); \
        } \
        return -1; \
    }

// 359
#define IS_CLOSED(_self) \
    (!_self->buffer or \
    (_self->fastClosedChecks \
     ? _kafFileIO_closed(_self->raw) \
     : buffered_closed(_self)))
// 365
#define CHECK_CLOSED(_self, _errorMsg) \
    if (IS_CLOSED(_self) and (KAF_SAFE_DOWNCAST(READAHEAD(_self), KafOffT, KafSizeT) == 0)) { \
        kafErr_setString(_kafExcValueError_, _errorMsg); \
        return nullptr; \
    } \

#define VALID_READ_BUFFER(_self) \
    (_self->readable and self->readEnd != -1) // 371

#define VALID_WRITE_BUFFER(self) \
    (self->writable and self->writeEnd != -1) // 374

// 377
#define ADJUST_POSITION(self, _new_pos) \
    do { \
        self->pos = _new_pos; \
        if (VALID_READ_BUFFER(self) && self->readEnd < self->pos) \
            self->readEnd = self->pos; \
    } while(0)

#define READAHEAD(_self) \
    ((self->readable and VALID_READ_BUFFER(_self)) \
        ? (_self->readEnd - _self->pos) : 0) // 384

#define RAW_OFFSET(self) \
    (((VALID_READ_BUFFER(self) or VALID_WRITE_BUFFER(self)) \
        and self->rawPos >= 0) ? self->rawPos - self->pos : 0) // 388



static KafIntT buffered_traverse(Buffered* self, VisitProc visit, void* arg) { // 450
	KAF_VISIT(KAF_TYPE(self));
	KAF_VISIT(self->raw);
	KAF_VISIT(self->dict);
	return 0;
}

static KafObject* _io_Buffered__deallocWarn(Buffered* self, KafObject* source) { // 470
	if (self->ok and self->raw) {
		KafObject* r{};
		r = kafObject_callMethodOneArg(self->raw, &KAF_ID(_deallocWarn), source);
		if (r)
			KAF_DECREF(r);
		else
			kafErr_clear();
	}
	return KAF_NONE;
}


static KafObject* _io_Buffered_simpleFlushImpl(Buffered* _self) { // 497
	CHECK_INITIALIZED(_self);
	return kafObject_callMethodNoArgs(_self->raw, &KAF_STR(Flush));
}



static KafIntT buffered_closed(Buffered* _self) { // 505
	KafIntT closed{};
	KafObject* res{};
	CHECK_INITIALIZED_INT(_self);
	res = kafObject_getAttr(_self->raw, &KAF_ID(Closed));
	if (res == nullptr)
		return -1;
	closed = kafObject_isTrue(res);
	KAF_DECREF(res);
	return closed;
}


static KafObject* _io_Buffered_closedGetImpl(Buffered* self) { // 525
	CHECK_INITIALIZED(self)
		return kafObject_getAttr(self->raw, &KAF_ID(Closed));
}


static KafObject* _io_Buffered_closeImpl(Buffered* self) { // 538
	KafObject* res = nullptr;
	KafIntT r{};

	CHECK_INITIALIZED(self);
	//if (!ENTER_BUFFERED(self)) {
	//	return nullptr;
	//}

	r = buffered_closed(self);
	if (r < 0)
		goto end;
	if (r > 0) {
		res = KAF_NEWREF(KAF_NONE);
		goto end;
	}

	if (self->finalizing) {
		KafObject* r = _io_Buffered__deallocWarn(self, (KafObject*)self);
		if (r)
			KAF_DECREF(r);
		else
			kafErr_clear();
	}
	/* flush() will most probably re-take the lock, so drop it first */
	//LEAVE_BUFFERED(self)
	//r = _kafFile_flush((KafObject*)self);
	//if (!ENTER_BUFFERED(self)) {
	//	return nullptr;
	//}
	KafObject* exc; exc = nullptr;
	if (r < 0) {
		exc = kafErr_getRaisedException();
	}

	res = kafObject_callMethodNoArgs(self->raw, &KAF_STR(Close));

	if (self->buffer) {
		kafMem_dataFree(self->buffer);
		self->buffer = nullptr;
	}

	if (exc != nullptr) {
		_kafErr_chainExceptions1(exc);
		KAF_CLEAR(res);
	}

	self->readEnd = 0;
	self->pos = 0;

end:
	//LEAVE_BUFFERED(self)
	return res;
}


static KafObject* _io_Buffered_seekableImpl(Buffered* self) { // 624
	CHECK_INITIALIZED(self);
	return kafObject_callMethodNoArgs(self->raw, &KAF_ID(Seekable));
}


static KafObject* _io_Buffered_readableImpl(Buffered* self) { // 637
	CHECK_INITIALIZED(self);
	return kafObject_callMethodNoArgs(self->raw, &KAF_ID(Readable));
}


static KafObject* _io_Buffered_writableImpl(Buffered* _self) { // 650
	CHECK_INITIALIZED(_self);
	return kafObject_callMethodNoArgs(_self->raw, &KAF_ID(Writable));
}


static KafObject* _io_Buffered_filenoImpl(Buffered* _self) { // 694
	CHECK_INITIALIZED(_self);
	return kafObject_callMethodNoArgs(_self->raw, &KAF_ID(Fileno));
}


static KafObject* _bufferedWriter_flushUnlocked(Buffered*); // 717
static void _bufferedReader_resetBuf(Buffered*); // 720
static KafObject* _bufferedReader_readAll(Buffered*); // 727
static KafObject* _bufferedReader_readFast(Buffered*, KafSizeT); // 728
static KafSizeT _bufferedReader_rawRead(Buffered*, char*, KafSizeT); // 732




static KafSizeT* _buffered_checkBlockingError(void) { // 754
	KafObject* exc = kafErr_getRaisedException();
	if (exc == nullptr or !kafErr_givenExceptionMatches(exc, _kafExcBlockingIOError_)) {
		kafErr_setRaisedException(exc);
		return nullptr;
	}
	KafOSErrorObject* err = (KafOSErrorObject*)exc;
	kafErr_setRaisedException(exc);
	return &err->written;
}


static KafIntT _buffered_init(Buffered* self) { // 822
	KafSizeT n{};
	if (self->bufferSize <= 0) {
		kafErr_setString(_kafExcValueError_,
			"buffer size must be strictly positive");
		return -1;
	}
	if (self->buffer)
		kafMem_dataFree(self->buffer);
	self->buffer = (char*)kafMem_dataAlloc(self->bufferSize);
	if (self->buffer == nullptr) {
		//kafErr_noMemory();
		return -1;
	}
	if (self->lock)
		kafThread_freeLock(self->lock);
	self->lock = kafThread_allocateLock();
	if (self->lock == nullptr) {
		kafErr_setString(_kafExcRuntimeError_, "لم يستطع حجز قفل القراءة");
		return -1;
	}
	self->owner = 0;
	/* Find out whether bufferSize is a power of 2 */
	/* XXX is this optimization useful? */
	for (n = self->bufferSize - 1; n & 1; n >>= 1)
		;
	if (n == 0)
		self->bufferMask = self->bufferSize - 1;
	else
		self->bufferMask = 0;
	//if (_buffered_rawTell(self) == -1)
	//	kafErr_clear();
	return 0;
}


KafIntT _kafIO_trapEintr(void) { // 863
	if (!kafErr_exceptionMatches(_kafExcOSError_)) {
		return 0;
	}
	KafObject* exc = kafErr_getRaisedException();
	KafOSErrorObject* env_err = (KafOSErrorObject*)exc;
	if (env_err->myErrno != nullptr) {
		KafIntT overflow;
		KafIntT myerrno = kafLong_asLongAndOverflow(env_err->myErrno, &overflow);
		kafErr_clear();
		if (myerrno == EINTR) {
			KAF_DECREF(exc);
			return 1;
		}
	}
	kafErr_setRaisedException(exc);
	return 0;
}


static KafObject* buffered_flushAndRewindUnlocked(Buffered* self) { // 892
	KafObject* res{};

	res = _bufferedWriter_flushUnlocked(self);
	if (res == nullptr)
		return nullptr;
	KAF_DECREF(res);

	if (self->readable) {
		KafOffT n{};
		//n = _buffered_rawSeek(self, -RAW_OFFSET(self), 1);
		_bufferedReader_resetBuf(self);
		if (n == -1)
			return nullptr;
	}
	return KAF_NONE;
}


static KafObject* _io_Buffered_flushImpl(Buffered* self) { // 919
	KafObject* res{};

	CHECK_INITIALIZED(self);
	CHECK_CLOSED(self, "flush of closed file");

	//if (!ENTER_BUFFERED(self))
	//	return nullptr;
	res = buffered_flushAndRewindUnlocked(self);
	//LEAVE_BUFFERED(self);

	return res;
}


static KafObject* _io_Buffered_readImpl(Buffered* self, KafSizeT n) { // 976
	KafObject* res{};

	CHECK_INITIALIZED(self)
		if (n < -1) {
			kafErr_setString(_kafExcValueError_,
				"read length must be non-negative or -1");
			return nullptr;
		}

	CHECK_CLOSED(self, "محاولة قراءة ملف مغلق");

	if (n == -1) {
		/* The number of bytes is unspecified, read until the end of stream */
		//if (!ENTER_BUFFERED(self))
		//	return nullptr;
		res = _bufferedReader_readAll(self);
	}
	else {
		res = _bufferedReader_readFast(self, n);
		if (res != KAF_NONE)
			return res;
		KAF_DECREF(res);
		//if (!ENTER_BUFFERED(self))
		//	return nullptr;
		//res = _bufferedReader_readGeneric(self, n);
	}

	//LEAVE_BUFFERED(self)
	return res;
}


static KafObject* _io_Buffered_read1Impl(Buffered* self, KafSizeT n) { // 1018
	KafSizeT have{}, r{};
	KafObject* res = nullptr;

	CHECK_INITIALIZED(self)
		if (n < 0) {
			n = self->bufferSize;
		}

	CHECK_CLOSED(self, "read of closed file");

	if (n == 0)
		return kafBytes_fromStringAndSize(nullptr, 0);

	have = KAF_SAFE_DOWNCAST(READAHEAD(self), KafOffT, KafSizeT);
	if (have > 0) {
		n = KAF_MIN(have, n);
		res = _bufferedReader_readFast(self, n);
		return res;
	}
	res = kafBytes_fromStringAndSize(nullptr, n);
	if (res == nullptr)
		return nullptr;
	if (!ENTER_BUFFERED(self)) {
		KAF_DECREF(res);
		return nullptr;
	}
	/* Flush the write buffer if necessary */
	if (self->writable) {
		KafObject* r = buffered_flushAndRewindUnlocked(self);
		if (r == nullptr) {
			LEAVE_BUFFERED(self)
			KAF_DECREF(res);
			return nullptr;
		}
		KAF_DECREF(r);
	}
	_bufferedReader_resetBuf(self);
	r = _bufferedReader_rawRead(self, KAFBYTES_AS_STRING(res), n);
	LEAVE_BUFFERED(self)
	if (r == -1) {
		KAF_DECREF(res);
		return nullptr;
	}
	if (r == -2)
		r = 0;
	if (n > r)
		_kafBytes_resize(&res, r);
	return res;
}

static void _bufferedReader_resetBuf(Buffered* self) { // 1556
	self->readEnd = -1;
}



static KafIntT _ioBufferedReader___init__Impl(Buffered* self, KafObject* raw,
	KafSizeT buffer_size) { // 1569
	self->ok = 0;
	self->detached = 0;

	KafIOState* state = findIOState_byDef(KAF_TYPE(self));
	if (_kafIOBase_checkReadable(state, raw, KAF_TRUE) == nullptr) {
		return -1;
	}

	KAF_XSETREF(self->raw, KAF_NEWREF(raw));
	self->bufferSize = buffer_size;
	self->readable = 1;
	self->writable = 0;

	if (_buffered_init(self) < 0)
		return -1;
	_bufferedReader_resetBuf(self);

	self->fastClosedChecks = (
		KAF_IS_TYPE(self, state->kafBufferedReaderType) and
		KAF_IS_TYPE(raw, state->kafFileIOType)
		);

	self->ok = 1;
	return 0;
}



static KafSizeT _bufferedReader_rawRead(Buffered* self, char* start, KafSizeT len) { // 1600
	KafBuffer buf{};
	KafObject* memobj{}, * res{};
	KafSizeT n{};
	if (kafBuffer_fillInfo(&buf, nullptr, start, len, 0, KAFBUF_CONTIG) == -1)
		return -1;
	memobj = kafMemoryView_fromBuffer(&buf);
	if (memobj == nullptr)
		return -1;
	do {
		res = kafObject_callMethodOneArg(self->raw, &KAF_ID(ReadInto), memobj);
	}
	while (res == nullptr and _kafIO_trapEintr());
	KAF_DECREF(memobj);
	if (res == nullptr)
		return -1;
	if (res == KAF_NONE) {
		/* Non-blocking stream would have blocked. Special return code! */
		KAF_DECREF(res);
		return -2;
	}
	n = kafNumber_asSizeT(res, _kafExcValueError_);
	KAF_DECREF(res);

	if (n == -1 and kafErr_occurred()) {
		//_kafErr_formatFromCause(
		//	_kafExcOSError_,
		//	"raw readinto() failed"
		//);
		return -1;
	}

	if (n < 0 or n > len) {
		kafErr_format(_kafExcOSError_,
			"اقرا_في() الخام تقوم بإرجاع طول غير صحيح %zd "
			"(يجب أن تكون بين 0 و %zd)", n, len);
		return -1;
	}
	if (n > 0 and self->absPos != -1)
		self->absPos += n;
	return n;
}


static KafObject* _bufferedReader_readAll(Buffered* self) { // 1667
	KafSizeT currentSize{};
	KafObject* res = nullptr, * data = nullptr, * tmp = nullptr, * chunks = nullptr, * readall{};

	/* First copy what we have in the current buffer. */
	currentSize = KAF_SAFE_DOWNCAST(READAHEAD(self), KafOffT, KafSizeT);
	if (currentSize) {
		data = kafBytes_fromStringAndSize(
			self->buffer + self->pos, currentSize);
		if (data == nullptr)
			return nullptr;
		self->pos += currentSize;
	}
	/* We're going past the buffer's bounds, flush it */
	//if (self->writable) {
	//	tmp = buffered_flushAndRewindUnlocked(self);
	//	if (tmp == nullptr)
	//		goto cleanup;
	//	KAF_CLEAR(tmp);
	//}
	_bufferedReader_resetBuf(self);

	if (kafObject_getOptionalAttr(self->raw, &KAF_ID(ReadAll), &readall) < 0) {
		goto cleanup;
	}
	if (readall) {
		tmp = _kafObject_callNoArgs(readall);
		KAF_DECREF(readall);
		if (tmp == nullptr)
			goto cleanup;
		if (tmp != KAF_NONE and !KAFBYTES_CHECK(tmp)) {
			kafErr_setString(_kafExcTypeError_, "readall() should return bytes");
			goto cleanup;
		}
		if (currentSize == 0) {
			res = tmp;
		}
		else {
			if (tmp != KAF_NONE) {
				kafBytes_concat(&data, tmp);
			}
			res = data;
		}
		goto cleanup;
	}

	chunks = kafList_new(0);
	if (chunks == nullptr)
		goto cleanup;

	while (1) {
		if (data) {
			if (kafList_append(chunks, data) < 0)
				goto cleanup;
			KAF_CLEAR(data);
		}

		/* Read until EOF or until read() would block. */
		data = kafObject_callMethodNoArgs(self->raw, &KAF_ID(Read));
		if (data == nullptr)
			goto cleanup;
		if (data != KAF_NONE and !KAFBYTES_CHECK(data)) {
			kafErr_setString(_kafExcTypeError_, "read() should return bytes");
			goto cleanup;
		}
		if (data == KAF_NONE or KAFBYTES_GET_SIZE(data) == 0) {
			if (currentSize == 0) {
				res = data;
				goto cleanup;
			}
			else {
				//tmp = kafBytes_join((KafObject*)&KAF_SINGLETON(bytesEmpty), chunks);
				res = tmp;
				goto cleanup;
			}
		}
		currentSize += KAFBYTES_GET_SIZE(data);
		if (self->absPos != -1)
			self->absPos += KAFBYTES_GET_SIZE(data);
	}
cleanup:
	/* res is either nullptr or a borrowed ref */
	KAF_XINCREF(res);
	KAF_XDECREF(data);
	KAF_XDECREF(tmp);
	KAF_XDECREF(chunks);
	return res;
}


static KafObject* _bufferedReader_readFast(Buffered* self, KafSizeT n) { // 1759
	KafSizeT current_size{};

	current_size = KAF_SAFE_DOWNCAST(READAHEAD(self), KafOffT, KafSizeT);
	if (n <= current_size) {
		KafObject* res = kafBytes_fromStringAndSize(self->buffer + self->pos, n);
		if (res != nullptr)
			self->pos += n;
		return res;
	}
	return KAF_NONE;
}





static void _bufferedWriter_resetBuf(Buffered* _self) { // 1906
	_self->writePos = 0;
	_self->writeEnd = -1;
}


static KafIntT _ioBufferedWriter___init__Impl(Buffered* _self, KafObject* _raw,
	KafSizeT _bufferSize) { // 1925
	_self->ok = 0;
	_self->detached = 0;

	KafIOState* state = findIOState_byDef(KAF_TYPE(_self));
	if (_kafIOBase_checkWritable(state, _raw, KAF_TRUE) == nullptr) {
		return -1;
	}

	KAF_INCREF(_raw);
	KAF_XSETREF(_self->raw, _raw);
	_self->readable = 0;
	_self->writable = 1;

	_self->bufferSize = _bufferSize;
	if (_buffered_init(_self) < 0)
		return -1;
	_bufferedWriter_resetBuf(_self);
	_self->pos = 0;

	_self->fastClosedChecks = (
		KAF_IS_TYPE(_self, state->kafBufferedWriterType) and
		KAF_IS_TYPE(_raw, state->kafFileIOType)
		);

	_self->ok = 1;
	return 0;
}


static KafSizeT _bufferedWriter_rawWrite(Buffered* self, char* start, KafSizeT len) { // 1958
	KafBuffer buf{};
	KafObject* memobj{}, * res{};
	KafSizeT n{};
	KafIntT errnum{};
	if (kafBuffer_fillInfo(&buf, nullptr, start, len, 1, KAFBUF_CONTIG_RO) == -1)
		return -1;
	memobj = kafMemoryView_fromBuffer(&buf);
	if (memobj == nullptr)
		return -1;
	do {
		errno = 0;
		res = kafObject_callMethodOneArg(self->raw, &KAF_STR(Write), memobj);
		errnum = errno;
	}
	while (res == nullptr and _kafIO_trapEintr());
	KAF_DECREF(memobj);
	if (res == nullptr)
		return -1;
	if (res == KAF_NONE) {
		KAF_DECREF(res);
		errno = errnum;
		return -2;
	}
	n = kafNumber_asSizeT(res, _kafExcValueError_);
	KAF_DECREF(res);
	if (n < 0 or n > len) {
		kafErr_format(_kafExcOSError_,
			"اكتب() الخام تقوم بإرجاع طول غير صحيح %zd "
			"(يجب أن تكون بين 0 و %zd)", n, len);
		return -1;
	}
	if (n > 0 and self->absPos != -1)
		self->absPos += n;
	return n;
}


static KafObject* _bufferedWriter_flushUnlocked(Buffered* self) { // 2005
	KafOffT n{}, rewind{};

	if (!VALID_WRITE_BUFFER(self) or self->writePos == self->writeEnd)
		goto end;
	/* First, rewind */
	rewind = RAW_OFFSET(self) + (self->pos - self->writePos);
	if (rewind != 0) {
		//n = _buffered_rawSeek(self, -rewind, 1);
		//if (n < 0) {
		//	goto error;
		//}
		//self->rawPos -= rewind;
	}
	while (self->writePos < self->writeEnd) {
		n = _bufferedWriter_rawWrite(self,
			self->buffer + self->writePos,
			KAF_SAFE_DOWNCAST(self->writeEnd - self->writePos,
				KafoffT, KafSizeT));
		if (n == -1) {
			goto error;
		}
		else if (n == -2) {
			//_set_BlockingIOError("write could not complete without blocking", 0);
			goto error;
		}
		self->writePos += n;
		self->rawPos = self->writePos;
		//if (kafErr_checkSignals() < 0)
		//	goto error;
	}


end:
	_bufferedWriter_resetBuf(self);
	return KAF_NONE;

error:
	return nullptr;
}



static KafObject* _ioBufferedWriter_writeImpl(Buffered* self,
	KafBuffer* buffer) { // 2068
	KafObject* res = nullptr;
	KafSizeT written{}, avail{}, remaining{};
	KafOffT offset{};

	CHECK_INITIALIZED(self);

	//if (!ENTER_BUFFERED(self))
	//	return nullptr;

	if (IS_CLOSED(self)) {
		kafErr_setString(_kafExcValueError_, "write to closed file");
		goto error;
	}

	/* Fast path: the data to write can be fully buffered. */
	if (!VALID_READ_BUFFER(self) and !VALID_WRITE_BUFFER(self)) {
		self->pos = 0;
		self->rawPos = 0;
	}
	avail = KAF_SAFE_DOWNCAST(self->bufferSize - self->pos, KafOffT, KafSizeT);
	if (buffer->len <= avail and buffer->len < self->bufferSize) {
		memcpy(self->buffer + self->pos, buffer->buf, buffer->len);
		if (!VALID_WRITE_BUFFER(self) or self->writePos > self->pos) {
			self->writePos = self->pos;
		}
		ADJUST_POSITION(self, self->pos + buffer->len);
		if (self->pos > self->writeEnd)
			self->writeEnd = self->pos;
		written = buffer->len;
		goto end;
	}

	/* First write the current buffer */
	res = _bufferedWriter_flushUnlocked(self);
	if (res == nullptr) {
		KafSizeT* w = _buffered_checkBlockingError();
		if (w == nullptr)
			goto error;
		if (self->readable)
			_bufferedReader_resetBuf(self);
		memmove(self->buffer, self->buffer + self->writePos,
			KAF_SAFE_DOWNCAST(self->writeEnd - self->writePos,
				KafOffT, KafSizeT));
		self->writeEnd -= self->writePos;
		self->rawPos -= self->writePos;
		self->pos -= self->writePos;
		self->writePos = 0;
		avail = KAF_SAFE_DOWNCAST(self->bufferSize - self->writeEnd,
			KafOffT, KafSizeT);
		if (buffer->len <= avail) {
			/* Everything can be buffered */
			kafErr_clear();
			memcpy(self->buffer + self->writeEnd, buffer->buf, buffer->len);
			self->writeEnd += buffer->len;
			self->pos += buffer->len;
			written = buffer->len;
			goto end;
		}
		/* Buffer as much as possible. */
		memcpy(self->buffer + self->writeEnd, buffer->buf, avail);
		self->writeEnd += avail;
		self->pos += avail;
		//_set_blockingIOError("write could not complete without blocking",
		//	avail);
		goto error;
	}
	KAF_CLEAR(res);

	offset = RAW_OFFSET(self);
	if (offset != 0) {
		//if (_buffered_rawSeek(self, -offset, 1) < 0)
		//	goto error;
		self->rawPos -= offset;
	}

	remaining = buffer->len;
	written = 0;
	while (remaining >= self->bufferSize) {
		KafSizeT n = _bufferedWriter_rawWrite(
			self, (char*)buffer->buf + written, buffer->len - written);
		if (n == -1) {
			goto error;
		}
		else if (n == -2) {
			if (remaining > self->bufferSize) {
				memcpy(self->buffer,
					(char*)buffer->buf + written, self->bufferSize);
				self->rawPos = 0;
				ADJUST_POSITION(self, self->bufferSize);
				self->writeEnd = self->bufferSize;
				written += self->bufferSize;
				//_set_blockingIOError("write could not complete without "
				//	"blocking", written);
				goto error;
			}
			kafErr_clear();
			break;
		}
		written += n;
		remaining -= n;
		//if (kafErr_checkSignals() < 0)
		//	goto error;
	}
	if (self->readable)
		_bufferedReader_resetBuf(self);
	if (remaining > 0) {
		memcpy(self->buffer, (char*)buffer->buf + written, remaining);
		written += remaining;
	}
	self->writePos = 0;
	self->writeEnd = remaining;
	ADJUST_POSITION(self, remaining);
	self->rawPos = 0;

end:
	res = kafLong_fromSizeT(written);

error:
	//LEAVE_BUFFERED(self);
	return res;
}



static KafIntT _ioBufferedRandom___init__Impl(Buffered *self, KafObject *raw,
	KafSizeT buffer_size) { // 2445
	self->ok = 0;
	self->detached = 0;

	KafIOState *state = findIOState_byDef(KAF_TYPE(self));
	if (_kafIOBase_checkSeekable(state, raw, KAF_TRUE) == nullptr) {
		return -1;
	}
	if (_kafIOBase_checkReadable(state, raw, KAF_TRUE) == nullptr) {
		return -1;
	}
	if (_kafIOBase_checkWritable(state, raw, KAF_TRUE) == nullptr) {
		return -1;
	}

	KAF_INCREF(raw);
	KAF_XSETREF(self->raw, raw);
	self->bufferSize = buffer_size;
	self->readable = 1;
	self->writable = 1;

	if (_buffered_init(self) < 0)
		return -1;
	_bufferedReader_resetBuf(self);
	_bufferedWriter_resetBuf(self);
	self->pos = 0;

	self->fastClosedChecks = (KAF_IS_TYPE(self, state->kafBufferedRandomType) and
		KAF_IS_TYPE(raw, state->kafFileIOType));

	self->ok = 1;
	return 0;
}


#include "clinic/BufferedIO.cpp.h" // 2484


static KafMethodDef _bufferedIOBaseMethods_[] = { // 2487
	//_IO__BUFFEREDIOBASE_DETACH_METHODDEF
	//_IO__BUFFEREDIOBASE_READ_METHODDEF
	_IO__BUFFEREDIOBASE_READ1_METHODDEF
	//_IO__BUFFEREDIOBASE_READINTO_METHODDEF
	//_IO__BUFFEREDIOBASE_READINTO1_METHODDEF
	//_IO__BUFFEREDIOBASE_WRITE_METHODDEF
	{nullptr, nullptr}
};

static KafTypeSlot _bufferedIOBaseSlots_[] = { // 2497
	{KAF_TP_METHODS, _bufferedIOBaseMethods_},
	{0, nullptr},
};


KafTypeSpec _bufferedIOBaseSpec_ = { // 2504
	.name = "تبادل.قاعدة_مخزن",
	.flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE |
			  KAF_TPFLAGS_IMMUTABLETYPE),
	.slots = _bufferedIOBaseSlots_,
};


static KafMethodDef _bufferedReaderMethods_[] = { // 2511
	_IO__BUFFERED_SIMPLE_FLUSH_METHODDEF
	_IO__BUFFERED_CLOSE_METHODDEF
	_IO__BUFFERED_SEEKABLE_METHODDEF
	_IO__BUFFERED_READABLE_METHODDEF
	_IO__BUFFERED_FILENO_METHODDEF

	_IO__BUFFERED_READ_METHODDEF
	_IO__BUFFERED_READ1_METHODDEF
	{nullptr, nullptr}
};


static KafMemberDef _bufferedReaderMembers_[] = { // 2538
	{"raw", KAF_T_OBJECT, offsetof(Buffered, raw), KAF_READONLY},
	{"_finalizing", KAF_T_BOOL, offsetof(Buffered, finalizing), 0},
	{"__weakListOffset__", KAF_T_KAFSIZET, offsetof(Buffered, weakRefList), KAF_READONLY},
	{"__dictOffset__", KAF_T_KAFSIZET, offsetof(Buffered, dict), KAF_READONLY},
	{nullptr}
};

static KafGetSetDef _bufferedReaderGetSet_[] = {
	_IO__BUFFERED_CLOSED_GETSETDEF
	{nullptr}
};

static KafTypeSlot _bufferedReaderSlots_[] = { // 2554
	{KAF_TP_TRAVERSE, (void*)buffered_traverse},
	{KAF_TP_METHODS, _bufferedReaderMethods_},
	{KAF_TP_MEMBERS, _bufferedReaderMembers_},
	{KAF_TP_GETSET, _bufferedReaderGetSet_},
	{KAF_TP_INIT, (void*)_ioBufferedReader___init__},

	{0, nullptr},
};




KafTypeSpec _bufferedReaderSpec_ = { // 2568
	.name = "تبادل.قارئ_مخزن",
	.basicsize = sizeof(Buffered),
	.flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC |
			  KAF_TPFLAGS_IMMUTABLETYPE),
	.slots = _bufferedReaderSlots_,
};



static KafMethodDef _bufferedWriterMethods_[] = { // 2576
	/* BufferedIOMixin methods */
	//_IO__BUFFERED_CLOSE_METHODDEF
	//_IO__BUFFERED_DETACH_METHODDEF
	_IO__BUFFERED_SEEKABLE_METHODDEF
	_IO__BUFFERED_WRITABLE_METHODDEF
	_IO__BUFFERED_FILENO_METHODDEF
	//_IO__BUFFERED_ISATTY_METHODDEF
	//_IO__BUFFERED__DEALLOC_WARN_METHODDEF

	_IO_BUFFEREDWRITER_WRITE_METHODDEF
	//_IO__BUFFERED_TRUNCATE_METHODDEF
	_IO__BUFFERED_FLUSH_METHODDEF
	//_IO__BUFFERED_SEEK_METHODDEF
	//_IO__BUFFERED_TELL_METHODDEF
	//_IO__BUFFERED___SIZEOF___METHODDEF

	//{"__reduce__", _kafIOBase_cannotPickle, METHOD_NOARGS},
	//{"__reduce_ex__", _kafIOBase_cannotPickle, METHOD_O},
	{nullptr, nullptr}
};

static KafMemberDef _bufferedWriterMembers_[] = { // 2598
	{"raw", KAF_T_OBJECT, offsetof(Buffered, raw), KAF_READONLY},
	{"_finalizing", KAF_T_BOOL, offsetof(Buffered, finalizing), 0},
	{"__weakListOffset__", KAF_T_KAFSIZET, offsetof(Buffered, weakRefList), KAF_READONLY},
	{"__dictOffset__", KAF_T_KAFSIZET, offsetof(Buffered, dict), KAF_READONLY},
	{nullptr}
};

static KafGetSetDef _bufferedWriterGetSet_[] = { // 2606
	_IO__BUFFERED_CLOSED_GETSETDEF
	//_IO__BUFFERED_NAME_GETSETDEF
	//_IO__BUFFERED_MODE_GETSETDEF
	{nullptr}
};

static KafTypeSlot _bufferedWriterSlots_[] = { // 2614
	//{KAF_TP_DEALLOC, buffered_dealloc},
	//{KAF_TP_REPR, buffered_repr},
	//{KAF_TP_DOC, (void*)_ioBufferedWriter___init____Doc__},
	{KAF_TP_TRAVERSE, (void*)buffered_traverse},
	//{KAF_TP_CLEAR, buffered_clear},
	{KAF_TP_METHODS, _bufferedWriterMethods_},
	{KAF_TP_MEMBERS, _bufferedWriterMembers_},
	{KAF_TP_GETSET, _bufferedWriterGetSet_},
	{KAF_TP_INIT, (void*)_ioBufferedWriter___init__},
	{0, nullptr},
};

KafTypeSpec _bufferedWriterSpec_ = { // 2627
	.name = "تبادل.كاتب_مخزن",
	.basicsize = sizeof(Buffered),
	.flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC |
			  KAF_TPFLAGS_IMMUTABLETYPE),
	.slots = _bufferedWriterSlots_,
};














static KafMethodDef _bufferedRandomMethods_[] = { // 2686
	/* BufferedIOMixin methods */
	_IO__BUFFERED_CLOSE_METHODDEF
	//_IO__BUFFERED_DETACH_METHODDEF
	_IO__BUFFERED_SEEKABLE_METHODDEF
	_IO__BUFFERED_READABLE_METHODDEF
	_IO__BUFFERED_WRITABLE_METHODDEF
	_IO__BUFFERED_FILENO_METHODDEF
	//_IO__BUFFERED_ISATTY_METHODDEF
	//_IO__BUFFERED__DEALLOC_WARN_METHODDEF

	_IO__BUFFERED_FLUSH_METHODDEF

	//_IO__BUFFERED_SEEK_METHODDEF
	//_IO__BUFFERED_TELL_METHODDEF
	//_IO__BUFFERED_TRUNCATE_METHODDEF
	_IO__BUFFERED_READ_METHODDEF
	_IO__BUFFERED_READ1_METHODDEF
	//_IO__BUFFERED_READINTO_METHODDEF
	//_IO__BUFFERED_READINTO1_METHODDEF
	//_IO__BUFFERED_READLINE_METHODDEF
	//_IO__BUFFERED_PEEK_METHODDEF
	_IO_BUFFEREDWRITER_WRITE_METHODDEF
	//_IO__BUFFERED___SIZEOF___METHODDEF

	//{"__reduce__", _kafIOBase_cannotPickle, METHOD_NOARGS},
	//{"__reduce_ex__", _kafIOBase_cannotPickle, METHOD_O},
	{nullptr, nullptr}
};

static KafMemberDef _bufferedRandomMembers_[] = { // 2716
	{"raw", KAF_T_OBJECT, offsetof(Buffered, raw), KAF_READONLY},
	{"_finalizing", KAF_T_BOOL, offsetof(Buffered, finalizing), 0},
	{"__weakListOffset__", KAF_T_KAFSIZET, offsetof(Buffered, weakRefList), KAF_READONLY},
	{"__dictOffset__", KAF_T_KAFSIZET, offsetof(Buffered, dict), KAF_READONLY},
	{nullptr}
};

static KafGetSetDef _bufferedRandomGetSet_[] = {
	_IO__BUFFERED_CLOSED_GETSETDEF
	//_IO__BUFFERED_NAME_GETSETDEF
	//_IO__BUFFERED_MODE_GETSETDEF
	{nullptr}
};

static KafTypeSlot _bufferedRandomSlots_[] = { // 2732
	//{KAF_TP_DEALLOC, buffered_dealloc},
	//{KAF_TP_REPR, buffered_repr},
	//{KAF_TP_DOC, (void *)_ioBufferedRandom___init____doc__},
	{KAF_TP_TRAVERSE, (void*)buffered_traverse},
	//{KAF_TP_CLEAR, buffered_clear},
	//{KAF_TP_ITERNEXT, buffered_iterNext},
	{KAF_TP_METHODS, _bufferedRandomMethods_},
	{KAF_TP_MEMBERS, _bufferedRandomMembers_},
	{KAF_TP_GETSET, _bufferedRandomGetSet_},
	{KAF_TP_INIT, (void*)_ioBufferedRandom___init__},
	{0, nullptr},
};

KafTypeSpec _bufferedRandomSpec_ = { // 2746
	.name = "تبادل.عشوائي_مخزن",
	.basicsize = sizeof(Buffered),
	.flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC |
		KAF_TPFLAGS_IMMUTABLETYPE),
	.slots = _bufferedRandomSlots_,
};
