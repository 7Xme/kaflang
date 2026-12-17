#include "kaf.h"

#include "KafCore_FileUtils.h"
#include "KafCore_Object.h"
#include "KafCore_Errors.h"

#ifdef HAVE_WINDOWS_CONSOLE_IO // 14


#ifdef HAVE_SYS_TYPES_H
#include <sys/types.h>
#endif
#ifdef HAVE_SYS_STAT_H
#include <sys/stat.h>
#endif
#include <stddef.h> /* For offsetof */

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <fcntl.h>

#include "_IOModule.h"



#define BUFMAX (32*1024*1024) // 44

#define SMALLBUF 4 // 49



char _get_consoleType(HANDLE handle) { // 51
	DWORD mode{}, peek_count{};

	if (handle == INVALID_HANDLE_VALUE)
		return '\0';

	if (!GetConsoleMode(handle, &mode))
		return '\0';

	/* Peek at the handle to see whether it is an input or output handle */
	if (GetNumberOfConsoleInputEvents(handle, &peek_count))
		return 'r';
	return 'w';
}


char _kafIO_getConsoleType(KafObject* _pathOrFd) { // 66
	KafIntT fd = kafLong_asLong(_pathOrFd);
	kafErr_clear();
	if (fd >= 0) {
		HANDLE handle = _kafGet_osfHandleNoRaise(fd);
		if (handle == INVALID_HANDLE_VALUE)
			return '\0';
		return _get_consoleType(handle);
	}

	KafObject* decoded{};
	wchar_t* decodedWstr{};

	if (!kafUStr_fsDecoder(_pathOrFd, &decoded)) {
		kafErr_clear();
		return '\0';
	}
	decodedWstr = kafUStr_asWideCharString(decoded, nullptr);
	KAF_CLEAR(decoded);
	if (!decodedWstr) {
		kafErr_clear();
		return '\0';
	}

	char m = '\0';
	if (!_wcsicmp(decodedWstr, L"CONIN$")) {
		m = 'r';
	}
	else if (!_wcsicmp(decodedWstr, L"CONOUT$")) {
		m = 'w';
	}
	else if (!_wcsicmp(decodedWstr, L"CON")) {
		m = 'x';
	}
	if (m) {
		kafMem_dataFree(decodedWstr);
		return m;
	}

	DWORD length{};
	wchar_t nameBuf[MAX_PATH], * pnameBuf = nameBuf;

	length = GetFullPathNameW(decodedWstr, MAX_PATH, pnameBuf, nullptr);
	if (length > MAX_PATH) {
		pnameBuf = (KafUSizeT)(length) > KAF_SIZET_MAX / sizeof(wchar_t) ? nullptr : \
			(wchar_t*)kafMem_dataAlloc((length) * sizeof(length));
		if (pnameBuf)
			length = GetFullPathNameW(decodedWstr, length, pnameBuf, nullptr);
		else
			length = 0;
	}
	kafMem_dataFree(decodedWstr);

	if (length) {
		wchar_t* name = pnameBuf;
		if (length >= 4 && name[3] == L'\\' &&
			(name[2] == L'.' || name[2] == L'?') &&
			name[1] == L'\\' && name[0] == L'\\') {
			name += 4;
		}
		if (!_wcsicmp(name, L"CONIN$")) {
			m = 'r';
		}
		else if (!_wcsicmp(name, L"CONOUT$")) {
			m = 'w';
		}
		else if (!_wcsicmp(name, L"CON")) {
			m = 'x';
		}
	}

	if (pnameBuf != nameBuf)
		kafMem_dataFree(pnameBuf);
	return m;
}









static DWORD _find_lastUTF8Boundary(const char* _buf, DWORD _len) { // 137
	DWORD count = 1;
	if (_len == 0 or (_buf[_len - 1] & 0x80) == 0) {
		return _len;
	}
	for (;; count++) {
		if (count > 3 or count >= _len) {
			return _len;
		}
		if ((_buf[_len - count] & 0xc0) != 0x80) {
			return _len - count;
		}
	}
}







class WinConsoleIO { // 161
public:
	KAFOBJECT_HEAD;
	KafIntT fd{};
	KafUIntT created : 1;
	KafUIntT readable : 1;
	KafUIntT writable : 1;
	KafUIntT closefd : 1;
	char finalizing{};
	KafUIntT blkSize{};
	KafObject* weakRefList{};
	KafObject* dict{};
	char buf[SMALLBUF]{};
	wchar_t wbuf{};
};



static KafIntT internal_close(WinConsoleIO* _self) { // 184
	if (_self->fd != -1) {
		if (_self->closefd) {
			KAF_BEGIN_SUPPRESS_IPH
				close(_self->fd);
			KAF_END_SUPPRESS_IPH
		}
		_self->fd = -1;
	}
	return 0;
}




static KafObject* winconsoleio_new(KafTypeObject* _type,
	KafObject* _args, KafObject* _kwds) { // 237
	WinConsoleIO* self{};

	self = (WinConsoleIO*)_type->alloc(_type, 0);
	if (self != nullptr) {
		self->fd = -1;
		self->created = 0;
		self->readable = 0;
		self->writable = 0;
		self->closefd = 0;
		self->blkSize = 0;
		self->weakRefList = nullptr;
	}

	return (KafObject*)self;
}




static KafIntT _io_windowsConsoleIO__init__Impl(WinConsoleIO* self, KafObject* nameobj,
	const char* mode, KafIntT closefd, KafObject* opener) { // 272
	const char* s{};
	wchar_t* name{};
	char console_type = '\0';
	KafIntT ret = 0;
	KafIntT rwa = 0;
	KafIntT fd = -1;
	KafIntT fd_is_own = 0;
	HANDLE handle{};

#ifndef NDEBUG
	KafIOState* state = findIOState_byDef(KAF_TYPE(self));
#endif
	if (self->fd >= 0) {
		if (self->closefd) {
			/* Have to close the existing file first. */
			if (internal_close(self) < 0)
				return -1;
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
	self->fd = fd;

	if (fd < 0) {
		KafObject* decodedname{};

		KafIntT d = kafUStr_fsDecoder(nameobj, (void*)&decodedname);
		if (!d)
			return -1;

		name = kafUStr_asWideCharString(decodedname, nullptr);
		console_type = _kafIO_getConsoleType(decodedname);
		KAF_CLEAR(decodedname);
		if (name == nullptr)
			return -1;
	}

	s = mode;
	while (*s) {
		switch (*s++) {
		case '+':
		case 'a':
		case 'b':
		case 'x':
			break;
		case 'r':
			if (rwa)
				goto bad_mode;
			rwa = 1;
			self->readable = 1;
			if (console_type == 'x')
				console_type = 'r';
			break;
		case 'w':
			if (rwa)
				goto bad_mode;
			rwa = 1;
			self->writable = 1;
			if (console_type == 'x')
				console_type = 'w';
			break;
		default:
			kafErr_format(_kafExcValueError_,
				"invalid mode: %.200s", mode);
			goto error;
		}
	}

	if (!rwa)
		goto bad_mode;

	if (fd >= 0) {
		handle = _kafGet_osfHandleNoRaise(fd);
		self->closefd = 0;
	}
	else {
		DWORD access = GENERIC_READ;

		self->closefd = 1;
		if (!closefd) {
			kafErr_setString(_kafExcValueError_,
				"Cannot use closefd=False with file name");
			goto error;
		}

		if (self->writable)
			access = GENERIC_WRITE;

		KAF_BEGIN_ALLOW_THREADS
			handle = CreateFileW(name, GENERIC_READ | GENERIC_WRITE,
				FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
		if (handle == INVALID_HANDLE_VALUE)
			handle = CreateFileW(name, access,
				FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
		KAF_END_ALLOW_THREADS

			if (handle == INVALID_HANDLE_VALUE) {
				kafErr_setExcFromWindowsErrWithFilenameObject(_kafExcOSError_, GetLastError(), nameobj);
				goto error;
			}

		if (self->writable)
			self->fd = _kafOpen_osfHandleNoRaise(handle, _O_WRONLY | _O_BINARY | _O_NOINHERIT);
		else
			self->fd = _kafOpen_osfHandleNoRaise(handle, _O_RDONLY | _O_BINARY | _O_NOINHERIT);
		if (self->fd < 0) {
			kafErr_setFromErrnoWithFilenameObject(_kafExcOSError_, nameobj);
			CloseHandle(handle);
			goto error;
		}
	}

	if (console_type == '\0')
		console_type = _get_consoleType(handle);

	if (self->writable and console_type != 'w') {
		kafErr_setString(_kafExcValueError_,
			"Cannot open console input buffer for writing");
		goto error;
	}
	if (self->readable and console_type != 'r') {
		kafErr_setString(_kafExcValueError_,
			"Cannot open console output buffer for reading");
		goto error;
	}

	self->blkSize = DEFAULT_BUFFER_SIZE;
	memset(self->buf, 0, 4);

	if (kafObject_setAttr((KafObject*)self, &KAF_STR(Name), nameobj) < 0)
		goto error;

	goto done;

bad_mode:
	kafErr_setString(_kafExcValueError_,
		"Must have exactly one of read or write mode");
error:
	ret = -1;
	internal_close(self);

done:
	if (name)
		kafMem_dataFree(name);
	return ret;
}




static KafIntT winconsoleio_traverse(WinConsoleIO* self,
	VisitProc visit, void* arg) { // 446
	KAF_VISIT(KAF_TYPE(self));
	KAF_VISIT(self->dict);
	return 0;
}


static KafObject* err_closed(void) { // 476
	kafErr_setString(_kafExcValueError_, "I/O operation on closed file");
	return nullptr;
}


static KafObject* _io_WindowsConsoleIO_filenoImpl(WinConsoleIO* self) { // 497
	if (self->fd < 0)
		return err_closed();
	return kafLong_fromLong(self->fd);
}


static KafObject* _io_windowsConsoleIO_readableImpl(WinConsoleIO* self) { // 512
	if (self->fd == -1)
		return err_closed();
	return kafBool_fromLong((long)self->readable);
}

static KafObject* _io_WindowsConsoleIO_writableImpl(WinConsoleIO* _self) { // 527
	if (_self->fd == -1)
		return err_closed();
	return kafBool_fromLong((long)_self->writable);
}





static KafObject* _io_WindowsConsoleIO_writeImpl(WinConsoleIO* self,
	KafTypeObject* cls, KafBuffer* b) { // 995
	BOOL res = TRUE;
	wchar_t* wbuf{};
	DWORD len, wlen, n = 0;
	HANDLE handle;

	if (self->fd == -1)
		return err_closed();
	if (!self->writable) {
		KafIOState* state = getIOState_byCls(cls);
		//return err_mode(state, "writing");
	}

	handle = _kafGet_osfHandle(self->fd);
	if (handle == INVALID_HANDLE_VALUE)
		return nullptr;

	if (!b->len) {
		return kafLong_fromLong(0);
	}
	if (b->len > BUFMAX)
		len = BUFMAX;
	else
		len = (DWORD)b->len;

	KAF_BEGIN_ALLOW_THREADS;
	wlen = MultiByteToWideChar(CP_UTF8, 0, (LPCCH)b->buf, len, nullptr, 0);

	while (wlen > 32766 / sizeof(wchar_t)) {
		len /= 2;
		len = _find_lastUTF8Boundary((const char*)b->buf, len);
		wlen = MultiByteToWideChar(CP_UTF8, 0, (LPCCH)b->buf, len, nullptr, 0);
	}
	KAF_END_ALLOW_THREADS;

	//if (!wlen)
	//	return kafErr_setFromWindowsErr(0);

	wbuf = (wchar_t*)kafMem_dataAlloc(wlen * sizeof(wchar_t));

	KAF_BEGIN_ALLOW_THREADS;
	wlen = MultiByteToWideChar(CP_UTF8, 0, (LPCCH)b->buf, len, wbuf, wlen);
	if (wlen) {
		res = WriteConsoleW(handle, wbuf, wlen, &n, nullptr);
		if (res and n < wlen) {
			len = WideCharToMultiByte(CP_UTF8, 0, wbuf, n,
				nullptr, 0, nullptr, nullptr);
			if (len) {
				wlen = MultiByteToWideChar(CP_UTF8, 0, (LPCCH)b->buf, len,
					nullptr, 0);
			}
		}
	}
	else
		res = 0;
	KAF_END_ALLOW_THREADS;

	if (!res) {
		DWORD err = GetLastError();
		kafMem_dataFree(wbuf);
		//return kafErr_setFromWindowsErr(err);
	}

	kafMem_dataFree(wbuf);
	return kafLong_fromSizeT(len);
}



static KafObject* _io_windowsConsoleIOIsAttyImpl(WinConsoleIO* _self) { // 1107
	if (_self->fd == -1)
		return err_closed();

	KAF_RETURN_TRUE;
}


#include "clinic/WinConsoleIO.cpp.h" // 1118



static KafMethodDef _winConsoleIOMethods_[] = { // 1121
	//_IO__WINDOWSCONSOLEIO_READ_METHODDEF
	//_IO__WINDOWSCONSOLEIO_READALL_METHODDEF
	//_IO__WINDOWSCONSOLEIO_READINTO_METHODDEF
	_IO__WINDOWSCONSOLEIO_WRITE_METHODDEF
	//_IO__WINDOWSCONSOLEIO_CLOSE_METHODDEF
	_IO__WINDOWSCONSOLEIO_READABLE_METHODDEF
	_IO__WINDOWSCONSOLEIO_WRITABLE_METHODDEF
	_IO__WINDOWSCONSOLEIO_FILENO_METHODDEF
	_IO__WINDOWSCONSOLEIO_ISATTY_METHODDEF
	{"_isAttyOpenOnly", (KafCPPFunction)_io_windowsConsoleIOIsAtty, METHOD_NOARGS},
	{nullptr, nullptr}             /* sentinel */
};

static KafObject* get_closed(WinConsoleIO* _self, void* cl_osure) { // 1137
	return kafBool_fromLong((long)(_self->fd == -1));
}

static KafObject* get_closefd(WinConsoleIO* _self, void* _closure) { // 1143
	return kafBool_fromLong((long)(_self->closefd));
}

static KafObject* get_mode(WinConsoleIO* _self, void* _closure) {
	return kafUStr_fromString(_self->readable ? "rb" : "wb");
}

static KafGetSetDef _winConsoleIOGetSetList_[] = { // 1155
	{"Closed", (Getter)get_closed, nullptr, "True if the file is closed"},
	{"Closefd", (Getter)get_closefd, nullptr,
		"True if the file descriptor will be closed by close()."},
	{"Mode", (Getter)get_mode, nullptr, "String giving the file mode"},
	{nullptr},
};

static KafMemberDef _winConsoleIOMembers_[] = { // 1163
	{"_blksize", KAF_T_UINT, offsetof(WinConsoleIO, blkSize), 0},
	{"_finalizing", KAF_T_BOOL, offsetof(WinConsoleIO, finalizing), 0},
	{"__weakListOffset__", KAF_T_KAFSIZET, offsetof(WinConsoleIO, weakRefList), KAF_READONLY},
	{"__dictOffset__", KAF_T_KAFSIZET, offsetof(WinConsoleIO, dict), KAF_READONLY},
	{nullptr}
};


static KafTypeSlot _winConsoleIOSlots_[] = { // 1171
	{KAF_TP_GETATTRO, kafObject_genericGetAttr},
	{KAF_TP_TRAVERSE, winconsoleio_traverse},
	{KAF_TP_METHODS, _winConsoleIOMethods_},
	{KAF_TP_MEMBERS, _winConsoleIOMembers_},
	{KAF_TP_GETSET, _winConsoleIOGetSetList_},
	{KAF_TP_INIT, _io_windowsConsoleIO__init__},
	{KAF_TP_NEW, winconsoleio_new},
	{0, nullptr},
};


KafTypeSpec _winConsoleIOSpec_ = { // 1186
	.name = "تبادل.طرفية_ويندوز",
	.basicsize = sizeof(WinConsoleIO),
	.flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC |
			  KAF_TPFLAGS_IMMUTABLETYPE),
	.slots = _winConsoleIOSlots_,
};


#endif /* HAVE_WINDOWS_CONSOLE_IO */
