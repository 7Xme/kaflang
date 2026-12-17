#include "kaf.h"

#include "KafCore_FileUtils.h"     
#include "KafCore_Object.h"       
#include "KafCore_Errors.h"     

#include <stdbool.h>              // bool
#ifdef HAVE_UNISTD_H
#  include <unistd.h>             // lseek()
#endif
#ifdef HAVE_SYS_TYPES_H
#  include <sys/types.h>
#endif
#ifdef HAVE_IO_H
#  include <io.h>
#endif
#ifdef HAVE_FCNTL_H
#  include <fcntl.h>              // open()
#endif

#include "_IOModule.h"



// 46
#if BUFSIZ < (8*1024)
#  define SMALLCHUNK (8*1024)
#elif (BUFSIZ >= (2 << 25))
#  error "unreasonable BUFSIZ > 64 MiB defined"
#else
#  define SMALLCHUNK BUFSIZ
#endif

#define LARGE_BUFFER_CUTOFF_SIZE 65536


class FileIO { // 64
public:
	KAFOBJECT_HEAD{};
	KafIntT fd{};
	KafUIntT created : 1;
	KafUIntT readable : 1;
	KafUIntT writable : 1;
	KafUIntT appending : 1;
	signed int seekable : 2; /* -1 means unknown */
	KafUIntT closefd : 1;
	char finalizing{};
	class KafStatStruct* statAtOpen{};
	KafObject* weakRefList{};
	KafObject* dict{};
};


#define KAFFILEIO_CAST(_op) KAF_CAST(FileIO*, (_op)) // 86

static KafObject* portable_lseek(FileIO* _self, KafObject* _posObj,
	KafIntT _whence, bool _suppressPipeError); // 89


KafIntT _kafFileIO_closed(KafObject* _self) { // 91
	return (KAFFILEIO_CAST(_self)->fd < 0);
}

static KafObject* fileIO_deallocWarn(KafObject* op, KafObject* source) { // 100
	FileIO* self = KAFFILEIO_CAST(op);
	if (self->fd >= 0 and self->closefd) {
		KafObject* exc = kafErr_getRaisedException();
		//if (kafErr_resourceWarning(source, 1, "unclosed file %R", source)) {
		//	if (kafErr_exceptionMatches(_kafExcWarning_))
		//		kafErr_writeUnraisable((KafObject*)self);
		//}
		kafErr_setRaisedException(exc);
	}
	return KAF_NONE;
}

static KafIntT internal_close(FileIO* self) { // 117
	KafIntT err = 0;
	KafIntT save_errno = 0;
	if (self->fd >= 0) {
		KafIntT fd = self->fd;
		self->fd = -1;
		/* fd is accessible and someone else may have closed it */
		KAF_BEGIN_ALLOW_THREADS
			KAF_BEGIN_SUPPRESS_IPH
			err = close(fd);
		if (err < 0)
			save_errno = errno;
		KAF_END_SUPPRESS_IPH
			KAF_END_ALLOW_THREADS
	}
	kafMem_dataFree(self->statAtOpen);
	self->statAtOpen = nullptr;
	if (err < 0) {
		errno = save_errno;
		//kafErr_setFromErrno(_kafExcOSError_);
		return -1;
	}
	return 0;
}


static KafObject* _ioFileIO_closeImpl(FileIO* self, KafTypeObject* cls) { // 154
	KafObject* res{};
	KafIntT rc{};
	KafIOState* state = getIOState_byCls(cls);
	res = kafObject_callMethodOneArg((KafObject*)state->kafRawIOBaseType,
		&KAF_STR(Close), (KafObject*)self);
	if (!self->closefd) {
		self->fd = -1;
		return res;
	}

	KafObject* exc = nullptr;
	if (res == nullptr) {
		exc = kafErr_getRaisedException();
	}
	if (self->finalizing) {
		KafObject* r = fileIO_deallocWarn((KafObject*)self, (KafObject*)self);
		if (r) {
			KAF_DECREF(r);
		}
		else {
			kafErr_clear();
		}
	}
	rc = internal_close(self);
	if (res == nullptr) {
		_kafErr_chainExceptions1(exc);
	}
	if (rc < 0) {
		KAF_CLEAR(res);
	}
	return res;
}


static KafObject* fileio_new(KafTypeObject* type,
	KafObject* args, KafObject* kwds) { // 191
	FileIO* self = (FileIO*)type->alloc(type, 0);
	if (self == nullptr) {
		return nullptr;
	}

	self->fd = -1;
	self->created = 0;
	self->readable = 0;
	self->writable = 0;
	self->appending = 0;
	self->seekable = -1;
	self->statAtOpen = nullptr;
	self->closefd = 1;
	self->weakRefList = nullptr;
	return (KafObject*)self;
}

// 213
#ifdef O_CLOEXEC
extern KafIntT _kafOpenCloExecWorks_;
#endif


static KafIntT _ioFileIO___init__Impl(FileIO* self, KafObject* nameobj, const char* mode,
	KafIntT closefd, KafObject* opener) { // 239
#ifdef _WINDOWS
	wchar_t* widename = nullptr;
#else
	const char* name = nullptr;
#endif
	KafObject* stringobj = nullptr;
	const char* s{};
	KafIntT ret = 0;
	KafIntT rwa = 0, plus = 0;
	KafIntT flags = 0;
	KafIntT fd = -1;
	KafIntT fd_is_own = 0;
#ifdef O_CLOEXEC
	KafIntT* atomic_flag_works = &_kafOpenCloExecWorks_;
#elif !defined(_WINDOWS)
	KafIntT* atomic_flag_works = nullptr;
#endif
	KafIntT fstat_result;
	KafIntT async_err = 0;

	if (self->fd >= 0) {
		if (self->closefd) {
			/* Have to close the existing file first. */
			if (internal_close(self) < 0) {
				return -1;
			}
		}
		else
			self->fd = -1;
	}

	if (KAFBOOL_CHECK(nameobj)) {
		//if (kafErr_warnEx(_kafExcRuntimeWarning_,
		//	"bool is used as a file descriptor", 1))
		//{
		//	return -1;
		//}
	}
	fd = kafLong_asInt(nameobj);
	if (fd < 0) {
		if (!kafErr_occurred()) {
			kafErr_setString(_kafExcValueError_,
				"negative file descriptor");
			return -1;
		}
		kafErr_clear();
	}

	if (fd < 0) {
	#ifdef _WINDOWS
		if (!kafUStr_fsDecoder(nameobj, &stringobj)) {
			return -1;
		}
		widename = kafUStr_asWideCharString(stringobj, nullptr);
		if (widename == nullptr)
			return -1;
	#else
		if (!kafUStr_fsConverter(nameobj, &stringobj)) {
			return -1;
		}
		name = KAFBYTES_AS_STRING(stringobj);
	#endif
	}

	s = mode;
	while (*s) {
		switch (*s++) {
		case 'x':
			if (rwa) {
bad_mode:
				//kafErr_setString(_kafExcValueError_,
				//	"Must have exactly one of create/read/write/append "
				//	"mode and at most one plus");
				goto error;
			}
			rwa = 1;
			self->created = 1;
			self->writable = 1;
			flags |= O_EXCL | O_CREAT;
			break;
		case 'r':
			if (rwa)
				goto bad_mode;
			rwa = 1;
			self->readable = 1;
			break;
		case 'w':
			if (rwa)
				goto bad_mode;
			rwa = 1;
			self->writable = 1;
			flags |= O_CREAT | O_TRUNC;
			break;
		case 'a':
			if (rwa)
				goto bad_mode;
			rwa = 1;
			self->writable = 1;
			self->appending = 1;
			flags |= O_APPEND | O_CREAT;
			break;
		case 'b':
			break;
		case '+':
			if (plus)
				goto bad_mode;
			self->readable = self->writable = 1;
			plus = 1;
			break;
		default:
			//kafErr_format(_kafExcValueError_,
			//	"invalid mode: %.200s", mode);
			goto error;
		}
	}

	if (!rwa)
		goto bad_mode;

	if (self->readable && self->writable)
		flags |= O_RDWR;
	else if (self->readable)
		flags |= O_RDONLY;
	else
		flags |= O_WRONLY;

#ifdef O_BINARY
	flags |= O_BINARY;
#endif

#ifdef _WINDOWS
	flags |= O_NOINHERIT;
#elif defined(O_CLOEXEC)
	flags |= O_CLOEXEC;
#endif

	//if (kafSys_audit("open", "Osi", nameobj, mode, flags) < 0) {
	//	goto error;
	//}

	if (fd >= 0) {
		self->fd = fd;
		self->closefd = closefd;
	}
	else {
		self->closefd = 1;
		if (!closefd) {
			//kafErr_setString(_kafExcValueError_,
			//	"Cannot use closefd=False with file name");
			goto error;
		}

		errno = 0;
		if (opener == KAF_NONE) {
			do {
				KAF_BEGIN_ALLOW_THREADS
				#ifdef _WINDOWS
					self->fd = _wopen(widename, flags, 0666);
			#else
					self->fd = open(name, flags, 0666);
			#endif
				KAF_END_ALLOW_THREADS
			}
			while (self->fd < 0 and errno == EINTR /*and
			 !(async_err = kafErr_checkSignals())*/);

			if (async_err)
				goto error;

			if (self->fd < 0) {
				kafErr_setFromErrnoWithFilenameObject(_kafExcOSError_, nameobj);
				goto error;
			}
		}
		else {
			KafObject* fdobj;

		#ifndef _WINDOWS
			/* the opener may clear the atomic flag */
			atomic_flag_works = nullptr;
		#endif

			fdobj = kafObject_callFunction(opener, "Oi", nameobj, flags);
			if (fdobj == nullptr)
				goto error;
			if (!KAFLONG_CHECK(fdobj)) {
				KAF_DECREF(fdobj);
				//kafErr_setString(_kafExcTypeError_,
				//	"expected integer from opener");
				goto error;
			}

			self->fd = kafLong_asInt(fdobj);
			KAF_DECREF(fdobj);
			if (self->fd < 0) {
				if (!kafErr_occurred()) {
					//kafErr_format(_kafExcValueError_,
					//	"opener returned %d", self->fd);
				}
				goto error;
			}
		}
		fd_is_own = 1;

	#ifndef _WINDOWS
		// if (_kaf_setInheritable(self->fd, 0, atomic_flag_works) < 0)
		// 	goto error;
	#endif
	}

	kafMem_dataFree(self->statAtOpen);
	self->statAtOpen = (class KafStatStruct*)kafMem_dataAlloc(sizeof(class KafStatStruct));
	if (self->statAtOpen == nullptr) {
		//kafErr_noMemory();
		goto error;
	}
	KAF_BEGIN_ALLOW_THREADS
		fstat_result = _kafFStat_noraise(self->fd, self->statAtOpen);
	KAF_END_ALLOW_THREADS
		if (fstat_result < 0) {
		#ifdef _WINDOWS
			if (GetLastError() == ERROR_INVALID_HANDLE) {
				//kafErr_setFromWindowsErr(0);
			#else
			if (errno == EBADF) {
				//kafErr_setFromErrno(_kafExcOSError_);
			#endif
				goto error;
			}

			kafMem_dataFree(self->statAtOpen);
			self->statAtOpen = nullptr;
		}
		else {
		#if defined(S_ISDIR) and defined(EISDIR)
			if (S_ISDIR(self->statAtOpen->st_mode)) {
				errno = EISDIR;
				kafErr_setFromErrnoWithFilenameObject(_kafExcOSError_, nameobj);
				goto error;
			}
		#endif /* defined(S_ISDIR) */
		}

#if defined(_WINDOWS) or defined(__CYGWIN__)
	/* don't translate newlines (\r\n <=> \n) */
	_setmode(self->fd, O_BINARY);
#endif

	if (kafObject_setAttr((KafObject*)self, &KAF_STR(Name), nameobj) < 0)
		goto error;

	if (self->appending) {
		KafObject* pos = portable_lseek(self, nullptr, 2, true);
		if (pos == nullptr)
			goto error;
		KAF_DECREF(pos);
	}

	goto done;

error:
	ret = -1;
	if (!fd_is_own)
		self->fd = -1;
	if (self->fd >= 0) {
		KafObject* exc = kafErr_getRaisedException();
		internal_close(self);
		_kafErr_chainExceptions1(exc);
	}
	kafMem_dataFree(self->statAtOpen);
	self->statAtOpen = nullptr;

done:
#ifdef _WINDOWS
	kafMem_dataFree(widename);
#endif
	KAF_CLEAR(stringobj);
	return ret;
}





static KafIntT fileIO_traverse(KafObject * op, VisitProc visit, void* arg) { // 539
	FileIO* self = KAFFILEIO_CAST(op);
	KAF_VISIT(KAF_TYPE(self));
	KAF_VISIT(self->dict);
	return 0;
}


static KafObject* err_closed(void) { // 580
	kafErr_setString(_kafExcValueError_, "I/O operation on closed file");
	return nullptr;
}


static KafObject* _ioFileIO_filenoImpl(FileIO * _self) { // 600
	if (_self->fd < 0)
		return err_closed();
	return kafLong_fromLong((long)_self->fd);
}


static KafObject* _ioFileIO_readableImpl(FileIO * self) { // 615
	if (self->fd < 0)
		return err_closed();
	return kafBool_fromLong((long)self->readable);
}

static KafObject* _ioFileIO_writableImpl(FileIO * _self) { // 630
	if (_self->fd < 0)
		return err_closed();
	return kafBool_fromLong((long)_self->writable);
}

static KafObject* _ioFileIO_seekableImpl(FileIO * self) { // 645
	if (self->fd < 0)
		return err_closed();
	if (self->seekable < 0) {
		KafObject* pos = portable_lseek(self, NULL, SEEK_CUR, false);
		if (pos == nullptr) {
			kafErr_clear();
		}
		else {
			KAF_DECREF(pos);
		}
	}
	return kafBool_fromLong((long)self->seekable);
}

static KafObject* _ioFileIO_readintoImpl(FileIO * self,
	KafTypeObject * cls, KafBuffer * buffer) { // 674
	KafSizeT n{};
	KafIntT err{};

	if (self->fd < 0)
		return err_closed();
	if (!self->readable) {
		KafIOState* state = getIOState_byCls(cls);
		//return err_mode(state, "reading");
	}

	n = _kaf_read(self->fd, buffer->buf, buffer->len);
	err = errno;

	if (n == -1) {
		if (err == EAGAIN) {
			kafErr_clear();
			return KAF_NONE;
		}
		return nullptr;
	}

	return kafLong_fromSizeT(n);
}


static KafUSizeT new_bufferSize(FileIO * _self, KafUSizeT _currentSize) { // 703
	KafUSizeT addend{};
	if (_currentSize > LARGE_BUFFER_CUTOFF_SIZE)
		addend = _currentSize >> 3;
	else
		addend = 256 + _currentSize;
	if (addend < SMALLCHUNK)
		addend = SMALLCHUNK;
	return addend + _currentSize;
}

static KafObject* _ioFileIO_readallImpl(FileIO * _self) { // 731
	KafOffT pos{}, end{};
	KafObject* result;
	KafSizeT bytesRead = 0;
	KafSizeT n{};
	KafUSizeT bufsize{};

	if (_self->fd < 0) {
		return err_closed();
	}

	if (_self->statAtOpen != nullptr and _self->statAtOpen->st_size < KAF_READ_MAX) {
		end = (KafOffT)_self->statAtOpen->st_size;
	}
	else {
		end = -1;
	}
	if (end <= 0) {
		/* Use a default size and resize as needed. */
		bufsize = SMALLCHUNK;
	}
	else {
		/* This is probably a real file. */
		if (end > KAF_READ_MAX - 1) {
			bufsize = KAF_READ_MAX;
		}
		else {
			bufsize = (KafUSizeT)end + 1;
		}

		if (bufsize > LARGE_BUFFER_CUTOFF_SIZE) {
			KAF_BEGIN_ALLOW_THREADS
				KAF_BEGIN_SUPPRESS_IPH
			#ifdef _WINDOWS
				pos = _lseeki64(_self->fd, 0L, SEEK_CUR);
		#else
				pos = lseek(_self->fd, 0L, SEEK_CUR);
		#endif
			KAF_END_SUPPRESS_IPH
				KAF_END_ALLOW_THREADS

				if (end >= pos and pos >= 0 and (end - pos) < (KAF_READ_MAX - 1)) {
					bufsize = (KafUSizeT)(end - pos) + 1;
				}
		}
	}


	result = kafBytes_fromStringAndSize(nullptr, bufsize);
	if (result == nullptr)
		return nullptr;

	while (1) {
		if (bytesRead >= (KafSizeT)bufsize) {
			bufsize = new_bufferSize(_self, bytesRead);
			if (bufsize > KAF_SIZET_MAX || bufsize <= 0) {
				kafErr_setString(_kafExcOverflowError_,
					"القراءة غير المحدودة قامت بإرجاع عددا من الثمانيات أكبر "
					"من عدد الثمانيات التي يمكن أن يستوعبها كائن كاف");
				KAF_DECREF(result);
				return nullptr;
			}

			if (KAFBYTES_GET_SIZE(result) < (KafSizeT)bufsize) {
				if (_kafBytes_resize(&result, bufsize) < 0)
					return nullptr;
			}
		}

		n = _kaf_read(_self->fd,
			KAFBYTES_AS_STRING(result) + bytesRead,
			bufsize - bytesRead);

		if (n == 0)
			break;
		if (n == -1) {
			if (errno == EAGAIN) {
				kafErr_clear();
				if (bytesRead > 0)
					break;
				KAF_DECREF(result);
				return KAF_NONE;
			}
			KAF_DECREF(result);
			return nullptr;
		}
		bytesRead += n;
	}

	if (KAFBYTES_GET_SIZE(result) > bytesRead) {
		if (_kafBytes_resize(&result, bytesRead) < 0)
			return nullptr;
	}
	return result;
}

static KafObject* _ioFileIO_writeImpl(FileIO * self,
	KafTypeObject * cls, KafBuffer * b) { // 915
	KafSizeT n{};
	KafIntT err{};

	if (self->fd < 0)
		return err_closed();
	if (!self->writable) {
		KafIOState* state = getIOState_byCls(cls);
		//return err_mode(state, "writing");
	}

	n = _kaf_write(self->fd, b->buf, b->len);
	err = errno;

	if (n < 0) {
		if (err == EAGAIN) {
			kafErr_clear();
			return KAF_NONE;
		}
		return nullptr;
	}

	return kafLong_fromSizeT(n);
}

static KafObject* portable_lseek(FileIO * _self, KafObject * _posObj,
	KafIntT _whence, bool _suppressPipeError) { // 947
	KafOffT pos{}, res{};
	KafIntT fd = _self->fd;

#ifdef SEEK_SET
	/* Turn 0, 1, 2 into SEEK_{SET,CUR,END} */
	switch (_whence) {
	#if SEEK_SET != 0
	case 0: _whence = SEEK_SET; break;
	#endif
	#if SEEK_CUR != 1
	case 1: _whence = SEEK_CUR; break;
	#endif
	#if SEEK_END != 2
	case 2: _whence = SEEK_END; break;
	#endif
	}
#endif /* SEEK_SET */

	if (_posObj == nullptr) {
		pos = 0;
	}
	else {
	#if defined(HAVE_LARGEFILE_SUPPORT)
		pos = kafLong_asLongLong(_posObj);
	#else
		pos = kafLong_asLong(_posObj);
	#endif
		if (kafErr_occurred())
			return nullptr;
	}

	KAF_BEGIN_ALLOW_THREADS
		KAF_BEGIN_SUPPRESS_IPH
	#ifdef _WINDOWS
		res = _lseeki64(fd, pos, _whence);
#else
		res = lseek(fd, pos, _whence);
#endif
	KAF_END_SUPPRESS_IPH
		KAF_END_ALLOW_THREADS

		if (_self->seekable < 0) {
			_self->seekable = (res >= 0);
		}

	if (res < 0) {
		if (_suppressPipeError and errno == ESPIPE) {
			res = 0;
		}
		else {
			//return kafErr_setFromErrno(_kafExcOSError_);
		}
	}

#if defined(HAVE_LARGEFILE_SUPPORT)
	return kafLong_fromLongLong(res);
#else
	return kafLong_fromLong(res);
#endif
}


static KafObject* _ioFileIO_isAttyImpl(FileIO * self) { // 1202
	long res{};

	if (self->fd < 0)
		return err_closed();
	KAF_BEGIN_ALLOW_THREADS;
	KAF_BEGIN_SUPPRESS_IPH;
	res = isatty(self->fd);
	KAF_END_SUPPRESS_IPH;
	KAF_END_ALLOW_THREADS;
	return kafBool_fromLong(res);
}


static KafObject* _ioFileIO_isAttyOpenOnly(KafObject * op,
	KafObject * KAF_UNUSED(ignored)) { // 1226
	FileIO* self = KAFFILEIO_CAST(op);
	if (self->statAtOpen != nullptr and !S_ISCHR(self->statAtOpen->st_mode)) {
		KAF_RETURN_FALSE;
	}
	return _ioFileIO_isAttyImpl(self);
}

#include "clinic/FileIO.cpp.h" // 1236

static KafMethodDef _fileIOMethods_[] = { // 1238
	_IO_FILEIO_READALL_METHODDEF
	_IO_FILEIO_READINTO_METHODDEF
	_IO_FILEIO_WRITE_METHODDEF
	_IO_FILEIO_CLOSE_METHODDEF
	_IO_FILEIO_SEEKABLE_METHODDEF
	_IO_FILEIO_READABLE_METHODDEF
	_IO_FILEIO_WRITABLE_METHODDEF
	_IO_FILEIO_FILENO_METHODDEF
	_IO_FILEIO_ISATTY_METHODDEF
	{"_isAttyOpenOnly", _ioFileIO_isAttyOpenOnly, METHOD_NOARGS},
	{"_deallocWarn", fileIO_deallocWarn, METHOD_O},
	{nullptr, nullptr}             /* sentinel */
};


static KafObject* fileIO_getClosed(KafObject * op, void* closure) { // 1261
	FileIO* self = KAFFILEIO_CAST(op);
	return kafBool_fromLong((long)(self->fd < 0));
}


static KafObject* fileIO_getBlkSize(KafObject * op, void* closure) { // 1282
	FileIO* self = KAFFILEIO_CAST(op);
#ifdef HAVE_STRUCT_STAT_ST_BLKSIZE
	if (self->statAtOpen != nullptr and self->statAtOpen->blkSize > 1) {
		return kafLong_fromLong(self->statAtOpen->blkSize);
	}
#endif /* HAVE_STRUCT_STAT_ST_BLKSIZE */
	return kafLong_fromLong(DEFAULT_BUFFER_SIZE);
}

static KafGetSetDef _fileIOGetSetList_[] = { // 1294
	{"Closed", fileIO_getClosed, nullptr, "True if the file is closed"},
	{"_blksize", fileIO_getBlkSize, nullptr, "Stat blksize if available"},
	{nullptr},
};

static KafMemberDef _fileIOMembers_[] = { // 1303
	{"_finalizing", KAF_T_BOOL, offsetof(FileIO, finalizing), 0},
	{"__weakListOffset__", KAF_T_KAFSIZET, offsetof(FileIO, weakRefList), KAF_READONLY},
	{"__dictOffset__", KAF_T_KAFSIZET, offsetof(FileIO, dict), KAF_READONLY},
	{nullptr}
};


static KafTypeSlot _fileIOSlots_[] = { // 1310
	{KAF_TP_TRAVERSE, (void*)fileIO_traverse},
	{KAF_TP_METHODS, _fileIOMethods_},
	{KAF_TP_MEMBERS, _fileIOMembers_},
	{KAF_TP_GETSET, _fileIOGetSetList_},
	{KAF_TP_INIT, (void*)_ioFileIO___init__},
	{KAF_TP_NEW, (void*)fileio_new},
	{0, nullptr},
};



KafTypeSpec _fileIOSpec_ = { // 1324
	.name = "تبادل.ملف",
	.basicsize = sizeof(FileIO),
	.flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC |
			  KAF_TPFLAGS_IMMUTABLETYPE),
	.slots = _fileIOSlots_,
};




