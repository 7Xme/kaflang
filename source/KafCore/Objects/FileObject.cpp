#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_Runtime.h"



KafObject* kafFile_getLine(KafObject* _f, KafIntT _n) { // 51
	KafObject* result{};

	if (_f == nullptr) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}

	if (_n <= 0) {
		result = kafObject_callMethodNoArgs(_f, &KAF_STR(ReadLine));
	}
	else {
		result = _kafObject_callMethod(_f, &KAF_STR(ReadLine), "i", _n);
	}
	if (result != nullptr and !KAFBYTES_CHECK(result) and
		!KAFUSTR_CHECK(result)) {
		KAF_SETREF(result, nullptr);
		kafErr_setString(_kafExcTypeError_,
			"object.readline() returned non-string");
	}

	if (_n < 0 and result != nullptr and KAFBYTES_CHECK(result)) {
		const char* s = KAFBYTES_AS_STRING(result);
		KafSizeT len = KAFBYTES_GET_SIZE(result);
		if (len == 0) {
			KAF_SETREF(result, nullptr);
			//kafErr_setString(_kafExcEOFError_,
			//	"EOF when reading a line");
		}
		else if (s[len - 1] == '\n') {
			(void)_kafBytes_resize(&result, len - 1);
		}
	}
	if (_n < 0 and result != nullptr and KAFUSTR_CHECK(result)) {
		KafSizeT len = KAFUSTR_GET_LENGTH(result);
		if (len == 0) {
			KAF_SETREF(result, nullptr);
			//kafErr_setString(_kafExcEOFError_,
			//	"EOF when reading a line");
		}
		else if (KAFUSTR_READ_CHAR(result, len - 1) == '\n') {
			KafObject* v{};
			v = kafUStr_subString(result, 0, len - 1);
			KAF_SETREF(result, v);
		}
	}
	return result;
}


KafIntT kafFile_writeObject(KafObject* _v, KafObject* _f, KafIntT _flags) { // 104
	KafObject* writer{}, * value{}, * result{};

	if (_f == nullptr) {
		kafErr_setString(_kafExcTypeError_, "writeobject with nullptr file");
		return -1;
	}
	writer = kafObject_getAttr(_f, &KAF_STR(Write));
	if (writer == nullptr)
		return -1;
	if (_flags & KAF_PRINT_RAW) {
		value = kafObject_str(_v);
	}
	else
		value = kafObject_repr(_v);
	if (value == nullptr) {
		KAF_DECREF(writer);
		return -1;
	}
	result = kafObject_callOneArg(writer, value);
	KAF_DECREF(value);
	KAF_DECREF(writer);
	if (result == nullptr)
		return -1;
	KAF_DECREF(result);
	return 0;
}


KafIntT kafFile_writeString(const char* _s, KafObject* _f) { // 134
	if (_f == nullptr) {
		/* Should be caused by a pre-existing error */
		if (!kafErr_occurred())
			kafErr_setString(_kafExcSystemError_,
				"ملف فارغ في kafFile_writeString");
		return -1;
	}
	else if (!kafErr_occurred()) {
		KafObject* v = kafUStr_fromString(_s);
		KafIntT err{};
		if (v == nullptr)
			return -1;
		err = kafFile_writeObject(v, _f, KAF_PRINT_RAW);
		KAF_DECREF(v);
		return err;
	}
	else
		return -1;
}

KafIntT kafObject_asFileDescriptor(KafObject* _o) { // 164
	KafIntT fd{};
	KafObject *meth{};

	if (KAFLONG_CHECK(_o)) {
		if (KAFBOOL_CHECK(_o)) {
			//if (kafErr_warnEx(_kafExcRuntimeWarning_,
			//	"نوع منطق تم استخدامه ك واصف ملف", 1))
			//{
			//	return -1;
			//}
		}
		fd = kafLong_asInt(_o);
	}
	else if (kafObject_getOptionalAttr(_o, &KAF_ID(Fileno), &meth) < 0) {
		return -1;
	}
	else if (meth != nullptr) {
		KafObject *fno = _kafObject_callNoArgs(meth);
		KAF_DECREF(meth);
		if (fno == nullptr)
			return -1;

		if (KAFLONG_CHECK(fno)) {
			fd = kafLong_asInt(fno);
			KAF_DECREF(fno);
		}
		else {
			kafErr_setString(_kafExcTypeError_,
				"fileno() قام بإرجاع نوع ليس-صحيح");
			KAF_DECREF(fno);
			return -1;
		}
	}
	else {
		kafErr_setString(_kafExcTypeError_,
			"المعاملات يجب أن تكون نوع صحيح, او تملك دالة fileno().");
		return -1;
	}

	if (fd == -1 and kafErr_occurred())
		return -1;
	if (fd < 0) {
		kafErr_format(_kafExcValueError_,
			"واصف الملف لا يمكن أن يكون عدد صحيح سالب (%i)",
			fd);
		return -1;
	}
	return fd;
}

char* _kafUniversal_newLineFGetsWithSize(char* _buf,
	KafIntT _n, FILE* _stream, KafObject* _fObj, KafUSizeT* _size) { // 228
	char* p = _buf;
	KafIntT c_{};

	if (_fObj) {
		errno = ENXIO;          /* What can you do... */
		return nullptr;
	}

	while (--_n > 0 and (c_ = getc(_stream)) != EOF) {
		if (c_ == '\r') {
			c_ = getc(_stream);
			if (c_ != '\n') {
				ungetc(c_, _stream);
				c_ = '\n';
			}
		}
		*p++ = c_;
		if (c_ == '\n') {
			break;
		}
	}

	*p = '\0';
	if (p == _buf) {
		return nullptr;
	}
	*_size = p - _buf;
	return _buf;

}




class KafStdPrinterObject { // 282
public:
	KAFOBJECT_HEAD;
	int fd{};
};

KafObject* kafFile_newStdPrinter(int fd) { // 287
	KafStdPrinterObject* self{};

	if (fd != fileno(stdout) and fd != fileno(stderr)) {
		return nullptr;
	}

	self = KAFOBJECT_NEW(KafStdPrinterObject,
		&_kafStdPrinterType_);
	if (self != nullptr) {
		self->fd = fd;
	}
	return (KafObject*)self;
}



static KafObject* stdPrinter_write(KafStdPrinterObject* _self,
	KafObject* _args) { // 305
	KafObject* unicode{};
	KafObject* bytes = nullptr;
	const char* str;
	KafSizeT n{};
	KafIntT err{};

	if (_self->fd < 0) {
		return KAF_NONE;
	}

	if (!kafArg_parseTuple(_args, "U", &unicode)) {
		return nullptr;
	}

	/* Encode Unicode to UTF-8/backslashreplace */
	str = kafUStr_asUTF8AndSize(unicode, &n);
	if (str == nullptr) {
		kafErr_clear();
		bytes = _kafUStr_asUTF8String(unicode, "backslashreplace");
		if (bytes == nullptr)
			return nullptr;
		str = KAFBYTES_AS_STRING(bytes);
		n = KAFBYTES_GET_SIZE(bytes);
	}

	n = _kaf_write(_self->fd, str, n);
	err = errno;

	KAF_XDECREF(bytes);

	if (n == -1) {
		if (err == EAGAIN) {
			kafErr_clear();
			return KAF_NONE;
		}
		return NULL;
	}

	return kafLong_fromSizeT(n);
}



static KafMethodDef _stdPrinterMethods_[] = { // 391
	{"اكتب",           (KafCPPFunction)stdPrinter_write, METHOD_VARARGS},
	{nullptr,              nullptr}  /*sentinel */
};







KafTypeObject _kafStdPrinterType_ = { // 425
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "طابع_الخطأ",
	.basicSize = sizeof(KafStdPrinterObject),
	/* methods */
	//.repr = (ReprFunc)stdPrinter_repr,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_DISALLOW_INSTANTIATION,
	.methods = _stdPrinterMethods_,
	//.getSet = _stdPrinterGetSetList_,
	.alloc = kafType_genericAlloc,
	.free = kafMem_objFree,
};




KafObject* kafFile_openCodeObject(KafObject* _path) { // 494
	KafObject* f = nullptr;

	if (!KAFUSTR_CHECK(_path)) {
		kafErr_format(_kafExcTypeError_, "'مسار' يجب أن يكون 'نص', وليس '%.200s'",
			KAF_TYPE(_path)->name);
		return NULL;
	}

	KafOpenCodeHookFunction hook = _kafRuntime_.openCodeHook;
	if (hook) {
		f = hook(_path, _kafRuntime_.openCodeUserdata);
	}
	else {
		KafObject* open = _kafImport_getModuleAttrString("تبادل", "افتح");
		if (open) {
			f = kafObject_callFunction(open, "Os", _path, "rb");
			KAF_DECREF(open);
		}
	}

	return f;
}



KafIntT _kafFile_flush(KafObject* _file) { // 533
	KafObject* tmp = kafObject_callMethodNoArgs(_file, &KAF_STR(Flush));
	if (tmp == nullptr) {
		return -1;
	}
	KAF_DECREF(tmp);
	return 0;
}
