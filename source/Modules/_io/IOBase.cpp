#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_Long.h"
#include "KafCore_Object.h"
#include "KafCore_Errors.h"     

#include <stddef.h>               // offsetof()
#include "_IOModule.h"



class IOBase { // 31
public:
	KAFOBJECT_HEAD;
	KafObject* dict{};
	KafObject* weakRefList{};
};


static KafIntT ioBase_isClosed(KafObject* self) { // 76
	return kafObject_hasAttrWithError(self, &KAF_ID(__IOBaseClosed));
}

static KafObject* _io_IOBase_flushImpl(KafObject* self) { // 165
	KafIntT closed = ioBase_isClosed(self);

	if (!closed) {
		return KAF_NONE;
	}
	if (closed > 0) {
		kafErr_setString(_kafExcValueError_, "عملية تبادل على ملف مغلق.");
	}
	return nullptr;
}

static KafIntT iobase_checkClosed(KafObject* self) { // 191
	KafObject* res{};
	KafIntT closed{};
	closed = kafObject_getOptionalAttr(self, &KAF_ID(Closed), &res);
	if (closed > 0) {
		closed = kafObject_isTrue(res);
		KAF_DECREF(res);
		if (closed > 0) {
			kafErr_setString(_kafExcValueError_, "عملية تبادل على ملف مغلق");
			return -1;
		}
	}
	return closed;
}

KafObject* _kafIOBase_checkClosed(KafObject* self, KafObject* args) { // 210
	if (iobase_checkClosed(self)) {
		return nullptr;
	}
	if (args == KAF_TRUE) {
		return KAF_NONE;
	}
	return KAF_NONE;
}

static KafObject* _io_IOBase_closeImpl(KafObject* self) { // 263
	KafIntT rc1{}, rc2{}, closed = ioBase_isClosed(self);

	if (closed < 0) {
		return nullptr;
	}
	if (closed) {
		return KAF_NONE;
	}

	//rc1 = _kafFile_flush(self);
	KafObject* exc = kafErr_getRaisedException();
	rc2 = kafObject_setAttr(self, &KAF_ID(__IOBaseClosed), KAF_TRUE);
	_kafErr_chainExceptions1(exc);
	if (rc1 < 0 or rc2 < 0) {
		return nullptr;
	}

	return KAF_NONE;
}


static KafIntT ioBase_traverse(IOBase* self, VisitProc visit, void* arg) { // 344
	KAF_VISIT(KAF_TYPE(self));
	KAF_VISIT(self->dict);
	return 0;
}


static KafObject* _io_IOBase_seekableImpl(KafObject* _self) { // 397
	KAF_RETURN_FALSE;
}

KafObject* _kafIOBase_checkSeekable(KafIOState* _state,
	KafObject* _self, KafObject* _args) { // 404
	KafObject *res  = kafObject_callMethodNoArgs(_self, &KAF_ID(Seekable));
	if (res == nullptr)
		return nullptr;
	if (res != KAF_TRUE) {
		KAF_CLEAR(res);
		//ioBase_unsupported(state, "File or stream is not seekable.");
		return nullptr;
	}
	if (_args == KAF_TRUE) {
		KAF_DECREF(res);
	}
	return res;
}

static KafObject* _io_IOBase_readableImpl(KafObject* _self) { // 429
	KAF_RETURN_FALSE;
}


KafObject* _kafIOBase_checkReadable(KafIOState* state,
	KafObject* self, KafObject* args) { // 437
	KafObject* res = kafObject_callMethodNoArgs(self, &KAF_ID(Readable));
	if (res == nullptr)
		return nullptr;
	if (res != KAF_TRUE) {
		KAF_CLEAR(res);
		//iobase_unsupported(state, "File or stream is not readable.");
		return nullptr;
	}
	if (args == KAF_TRUE) {
		KAF_DECREF(res);
	}
	return res;
}


static KafObject* _io_IOBase_writableImpl(KafObject* self) { // 462
	KAF_RETURN_FALSE;
}


KafObject* _kafIOBase_checkWritable(KafIOState* _state,
	KafObject* _self, KafObject* _args) { // 470
	KafObject* res = kafObject_callMethodNoArgs(_self, &KAF_ID(Writable));
	if (res == nullptr)
		return nullptr;
	if (res != KAF_TRUE) {
		KAF_CLEAR(res);
		//iobase_unsupported(state, "File or stream is not writable.");
		return nullptr;
	}
	if (_args == KAF_TRUE) {
		KAF_DECREF(res);
	}
	return res;
}



static KafObject* iobase_enter(KafObject* _self, KafObject* _args) { // 489
	if (iobase_checkClosed(_self))
		return nullptr;

	return KAF_NEWREF(_self);
}

static KafObject* iobase_exit(KafObject* _self, KafObject* _args) { // 498
	return kafObject_callMethodNoArgs(_self, &KAF_STR(Close));
}


static KafObject* _io_IOBase_readlineImpl(KafObject* self, KafSizeT limit) { // 559
	KafObject* peek{}, * buffer{}, * result{};
	KafSizeT oldSize = -1;

	if (kafObject_getOptionalAttr(self, &KAF_ID(Peek), &peek) < 0) {
		return nullptr;
	}

	buffer = kafByteArray_fromStringAndSize(nullptr, 0);
	if (buffer == nullptr) {
		KAF_XDECREF(peek);
		return nullptr;
	}

	while (limit < 0 or KAFBYTEARRAY_GET_SIZE(buffer) < limit) {
		KafSizeT nreadahead = 1;
		KafObject* b{};

		if (peek != nullptr) {
			KafObject* readahead = kafObject_callOneArg(peek, _kafLong_getOne());
			if (readahead == nullptr) {
				if (_kafIO_trapEintr()) {
					continue;
				}
				goto fail;
			}
			if (!KAFBYTES_CHECK(readahead)) {
				kafErr_format(_kafExcOSError_,
					"اختلس() يجب أن تقوم بإرجاع كائن من نوع ثمانيات, "
					"وليس '%.200s'", KAF_TYPE(readahead)->name);
				KAF_DECREF(readahead);
				goto fail;
			}
			if (KAFBYTES_GET_SIZE(readahead) > 0) {
				KafSizeT n = 0;
				const char* buf = KAFBYTES_AS_STRING(readahead);
				if (limit >= 0) {
					do {
						if (n >= KAFBYTES_GET_SIZE(readahead) || n >= limit)
							break;
						if (buf[n++] == '\n')
							break;
					}
					while (1);
				}
				else {
					do {
						if (n >= KAFBYTES_GET_SIZE(readahead))
							break;
						if (buf[n++] == '\n')
							break;
					}
					while (1);
				}
				nreadahead = n;
			}
			KAF_DECREF(readahead);
		}

		b = _kafObject_callMethod(self, &KAF_STR(Read), "n", nreadahead);
		if (b == nullptr) {
			if (_kafIO_trapEintr()) {
				continue;
			}
			goto fail;
		}
		if (!KAFBYTES_CHECK(b)) {
			kafErr_format(_kafExcOSError_,
				"اقرا() يجب أن تقوم بإرجاع كائن من نوع ثمانيات, "
				"وليس '%.200s'", KAF_TYPE(b)->name);
			KAF_DECREF(b);
			goto fail;
		}
		if (KAFBYTES_GET_SIZE(b) == 0) {
			KAF_DECREF(b);
			break;
		}

		oldSize = KAFBYTEARRAY_GET_SIZE(buffer);
		if (kafByteArray_resize(buffer, oldSize + KAFBYTES_GET_SIZE(b)) < 0) {
			KAF_DECREF(b);
			goto fail;
		}
		memcpy(KAFBYTEARRAY_AS_STRING(buffer) + oldSize,
			KAFBYTES_AS_STRING(b), KAFBYTES_GET_SIZE(b));

		KAF_DECREF(b);

		if (KAFBYTEARRAY_AS_STRING(buffer)[KAFBYTEARRAY_GET_SIZE(buffer) - 1] == '\n')
			break;
	}

	result = kafBytes_fromStringAndSize(KAFBYTEARRAY_AS_STRING(buffer),
		KAFBYTEARRAY_GET_SIZE(buffer));
	KAF_XDECREF(peek);
	KAF_DECREF(buffer);
	return result;
fail:
	KAF_XDECREF(peek);
	KAF_DECREF(buffer);
	return nullptr;
}



#include "clinic/IOBase.cpp.h"

static KafMethodDef _ioBaseMethods_[] = { // 824
	_IO__IOBASE_FLUSH_METHODDEF
	_IO__IOBASE_CLOSE_METHODDEF

	_IO__IOBASE_SEEKABLE_METHODDEF
	_IO__IOBASE_READLINE_METHODDEF
	//_IO__IOBASE_READLINES_METHODDEF
	_IO__IOBASE_READABLE_METHODDEF
	_IO__IOBASE_WRITABLE_METHODDEF

	{"__ادخل__", iobase_enter, METHOD_NOARGS},
	{"__اخرج__", iobase_exit, METHOD_VARARGS},

	{nullptr, nullptr}
};

static KafGetSetDef _ioBaseGetSet_[] = { // 853
	{"__فهرس__", kafObject_genericGetDict, nullptr, nullptr},
	{nullptr},
};

static KafMemberDef _ioBaseMembers_[] = { // 859
	{"__weakListOffset__", KAF_T_KAFSIZET, offsetof(IOBase, weakRefList), KAF_READONLY},
	{"__dictOffset__", KAF_T_KAFSIZET, offsetof(IOBase, dict), KAF_READONLY},
	{nullptr},
};




static KafTypeSlot _ioBaseSlots_[] = { // 866
	{KAF_TP_TRAVERSE, (void*)ioBase_traverse},
	{KAF_TP_METHODS, _ioBaseMethods_},
	{KAF_TP_MEMBERS, _ioBaseMembers_},
	{KAF_TP_GETSET, _ioBaseGetSet_},
	{0, nullptr},
};
KafTypeSpec _ioBaseSpec_ = { // 880
	.name = "تبادل.قاعدة",
	.basicsize = sizeof(IOBase),
	.flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC |
			  KAF_TPFLAGS_IMMUTABLETYPE),
	.slots = _ioBaseSlots_,
};


static KafMethodDef _rawIOBaseMethods_[] = { // 1021
	{nullptr, nullptr}
};

static KafTypeSlot _rawIOBaseSlots_[] = { // 1029
	{KAF_TP_METHODS, _rawIOBaseMethods_},
	{0, nullptr},
};


KafTypeSpec _rawIOBaseSpec_ = { // 1036
	.name = "تبادل.خام",
	.flags = (KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE |
			  KAF_TPFLAGS_IMMUTABLETYPE),
	.slots = _rawIOBaseSlots_,
};
