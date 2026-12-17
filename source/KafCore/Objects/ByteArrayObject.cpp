#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_BytesObject.h"
#include "KafCore_Eval.h"
#include "KafCore_Object.h"
#include "KafCore_Long.h"
#include "BytesObject.h"






char _kafByteArrayEmptyString_[] = "";

static KafIntT _get_bytevalue(KafObject* _arg, KafIntT* _value) { // 23
	KafIntT overflow{};
	long faceValue = kafLong_asLongAndOverflow(_arg, &overflow);

	if (faceValue == -1 and kafErr_occurred()) {
		*_value = -1;
		return 0;
	}
	if (faceValue < 0 or faceValue >= 256) {
		/* this includes an overflow in converting to C long */
		kafErr_setString(_kafExcValueError_, "الثمانية يجب أن تكون في المدى(0, 256)");
		*_value = -1;
		return 0;
	}

	*_value = faceValue;
	return 1;
}



static KafIntT can_resize(KafByteArrayObject* self) { // 67
	if (self->exports > 0) {
		//kafErr_setString(_kafExcBufferError_, "Existing exports of data: object cannot be re-sized");
		return 0;
	}
	return 1;
}


static KafIntT _can_resize(KafByteArrayObject* _self) { // 70
	if (_self->exports > 0) {
		//kafErr_setString(_kafExcBufferError_,
		//	"تصدير بيانات متاحة: كائن لا يمكن إعادة تحجيمه");
		return 0;
	}
	return 1;
}

#include "clinic/ByteArrayObject.cpp.h"



KafObject* kafByteArray_fromStringAndSize(const char* _bytes, KafSizeT _size) { // 108
	KafByteArrayObject* new_{};
	KafSizeT alloc{};

	if (_size < 0) {
		kafErr_setString(_kafExcSystemError_,
			"تم تمرير حجم بالقيمة السالبة لـ kafByteArray_fromStringAndSize");
		return nullptr;
	}

	/* Prevent buffer overflow when setting alloc to size+1. */
	if (_size == KAF_SIZET_MAX) {
		//return kafErr_noMemory();
		return nullptr; //* kaf
	}

	new_ = KAFOBJECT_NEW(KafByteArrayObject, &_kafByteArrayType_);
	if (new_ == nullptr)
		return nullptr;

	if (_size == 0) {
		new_->bytes = nullptr;
		alloc = 0;
	}
	else {
		alloc = _size + 1;
		new_->bytes = (char*)kafMem_dataAlloc(alloc);
		if (new_->bytes == nullptr) {
			KAF_DECREF(new_);
			//return kafErr_noMemory();
			return nullptr; //* kaf
		}
		if (_bytes != nullptr and _size > 0)
			memcpy(new_->bytes, _bytes, _size);
		new_->bytes[_size] = '\0';  /* Trailing null byte */
	}
	KAF_SET_SIZE(new_, _size);
	new_->alloc = alloc;
	new_->start = new_->bytes;
	new_->exports = 0;

	return (KafObject*)new_;
}



KafIntT kafByteArray_resize(KafObject* _self, KafSizeT _requestedSize) { // 170
	void* sval{};
	KafByteArrayObject* obj = ((KafByteArrayObject*)_self);
	size_t alloc = (size_t)obj->alloc;
	size_t logicalOffset = (size_t)(obj->start - obj->bytes);
	size_t size = (size_t)_requestedSize;

	if (_requestedSize == KAF_SIZE(_self)) {
		return 0;
	}
	if (!can_resize(obj)) {
		return -1;
	}

	if (size + logicalOffset + 1 <= alloc) {
		/* Current buffer is large enough to host the requested size,
		   decide on a strategy. */
		if (size < alloc / 2) {
			/* Major downsize; resize down to exact size */
			alloc = size + 1;
		}
		else {
			/* Minor downsize; quick exit */
			KAF_SET_SIZE(_self, size);
			KAFBYTEARRAY_AS_STRING(_self)[size] = '\0'; /* Trailing null */
			return 0;
		}
	}
	else {
		/* Need growing, decide on a strategy */
		if (size <= alloc * 1.125) {
			/* Moderate upsize; overallocate similar to list_resize() */
			alloc = size + (size >> 3) + (size < 9 ? 3 : 6);
		}
		else {
			/* Major upsize; resize up to exact size */
			alloc = size + 1;
		}
	}
	if (alloc > KAF_SIZET_MAX) {
		//kafErr_noMemory();
		return -1;
	}

	if (logicalOffset > 0) {
		sval = kafMem_dataAlloc(alloc);
		if (sval == nullptr) {
			//kafErr_noMemory();
			return -1;
		}
		memcpy(sval, KAFBYTEARRAY_AS_STRING(_self),
			KAF_MIN((KafUSizeT)_requestedSize, (KafUSizeT)KAF_SIZE(_self)));
		kafMem_dataFree(obj->bytes);
	}
	else {
		sval = kafMem_dataRealloc(obj->bytes, alloc);
		if (sval == nullptr) {
			//kafErr_noMemory();
			return -1;
		}
	}

	obj->bytes = obj->start = (char*)sval;
	KAF_SET_SIZE(_self, size);
	obj->alloc = alloc;
	obj->bytes[size] = '\0'; /* Trailing null byte */

	return 0;
}












static KafIntT byteArray_setSliceLinear(KafByteArrayObject* _self, KafSizeT _lo,
	KafSizeT _hi, char* _bytes, KafSizeT _bytesLen) { // 443
	KafSizeT avail = _hi - _lo;
	char* buf = KAFBYTEARRAY_AS_STRING(_self);
	KafSizeT growth = _bytesLen - avail;
	KafIntT res = 0;

	if (growth < 0) {
		if (!_can_resize(_self))
			return -1;

		if (_lo == 0) {
			/* Shrink the buffer by advancing its logical start */
			_self->start -= growth;
			/*
			0   lo               hi             old_size
			|   |<----avail----->|<-----tail------>|
			|      |<-bytes_len->|<-----tail------>|
			0    new_lo         new_hi          new_size
			*/
		}
		else {
			/*
			0   lo               hi               old_size
			|   |<----avail----->|<-----tomove------>|
			|   |<-bytes_len->|<-----tomove------>|
			0   lo         new_hi              new_size
			*/
			memmove(buf + _lo + _bytesLen, buf + _hi,
				KAF_SIZE(_self) - _hi);
		}
		if (kafByteArray_resize((KafObject*)_self,
			KAF_SIZE(_self) + growth) < 0) {
			if (_lo == 0) {
				_self->start += growth;
				return -1;
			}
			KAF_SET_SIZE(_self, KAF_SIZE(_self) + growth);
			res = -1;
		}
		buf = KAFBYTEARRAY_AS_STRING(_self);
	}
	else if (growth > 0) {
		if (KAF_SIZE(_self) > (KafSizeT)KAF_SIZET_MAX - growth) {
			//kafErr_noMemory();
			return -1;
		}

		if (kafByteArray_resize((KafObject*)_self,
			KAF_SIZE(_self) + growth) < 0) {
			return -1;
		}
		buf = KAFBYTEARRAY_AS_STRING(_self);
		/* Make the place for the additional bytes */
		/*
		0   lo        hi               old_size
		|   |<-avail->|<-----tomove------>|
		|   |<---bytes_len-->|<-----tomove------>|
		0   lo            new_hi              new_size
		*/
		memmove(buf + _lo + _bytesLen, buf + _hi,
			KAF_SIZE(_self) - _lo - _bytesLen);
	}

	if (_bytesLen > 0)
		memcpy(buf + _lo, _bytes, _bytesLen);
	return res;
}

static KafIntT byteArray_setSlice(KafByteArrayObject* _self,
	KafSizeT _lo, KafSizeT _hi, KafObject* _values) { // 527
	KafSizeT needed{};
	void* bytes{};
	KafBuffer vbytes{};
	KafIntT res = 0;

	vbytes.len = -1;
	if (_values == (KafObject*)_self) {
		KafIntT err;
		_values = kafByteArray_fromStringAndSize(KAFBYTEARRAY_AS_STRING(_values),
			KAFBYTEARRAY_GET_SIZE(_values));
		if (_values == nullptr)
			return -1;
		err = byteArray_setSlice(_self, _lo, _hi, _values);
		KAF_DECREF(_values);
		return err;
	}
	if (_values == nullptr) {
		bytes = nullptr;
		needed = 0;
	}
	else {
		if (kafObject_getBuffer(_values, &vbytes, KAFBUF_SIMPLE) != 0) {
			kafErr_format(_kafExcTypeError_,
				"لا يمكن ضبط قطع مصفوفة_ثمانية من %.100s",
				KAF_TYPE(_values)->name);
			return -1;
		}
		needed = vbytes.len;
		bytes = vbytes.buf;
	}

	if (_lo < 0)
		_lo = 0;
	if (_hi < _lo)
		_hi = _lo;
	if (_hi > KAF_SIZE(_self))
		_hi = KAF_SIZE(_self);

	res = byteArray_setSliceLinear(_self, _lo, _hi, (char*)bytes, needed);
	if (vbytes.len != -1)
		kafBuffer_release(&vbytes);
	return res;
}





















static KafObject* byteArray_appendImpl(KafByteArrayObject* _self,
	KafIntT _item) { // 1784
	KafSizeT n = KAF_SIZE(_self);

	if (n == KAF_SIZET_MAX) {
		kafErr_setString(_kafExcOverflowError_,
			"لا يمكن إضافة كائنات أكثر إلى مصفوفة_ثمانية");
		return nullptr;
	}
	if (kafByteArray_resize((KafObject*)_self, n + 1) < 0)
		return nullptr;

	KAFBYTEARRAY_AS_STRING(_self)[n] = _item;

	return KAF_NONE;
}



static KafObject* byteArray_extend(KafByteArrayObject* _self,
	KafObject* _iterableOfInts) { // 1813
	KafObject* it{}, * item{}, *byteArrayObj{};
	KafSizeT bufSize = 0, len = 0;
	KafIntT value{};
	char* buf{};

	if (kafObject_checkBuffer(_iterableOfInts)) {
		if (byteArray_setSlice(_self, KAF_SIZE(_self), KAF_SIZE(_self), _iterableOfInts) == -1)
			return nullptr;

		return KAF_NONE;
	}

	it = kafObject_getIter(_iterableOfInts);
	if (it == nullptr) {
		if (kafErr_exceptionMatches(_kafExcTypeError_)) {
			kafErr_format(_kafExcTypeError_,
				"لا يمكن إطالة مصفوفة_ثمانية مع %.100s",
				KAF_TYPE(_iterableOfInts)->name);
		}
		return nullptr;
	}

	bufSize = kafObject_lengthHint(_iterableOfInts, 32);
	if (bufSize == -1) {
		KAF_DECREF(it);
		return nullptr;
	}

	byteArrayObj = kafByteArray_fromStringAndSize(nullptr, bufSize);
	if (byteArrayObj == nullptr) {
		KAF_DECREF(it);
		return nullptr;
	}
	buf = KAFBYTEARRAY_AS_STRING(byteArrayObj);

	while ((item = kafIter_next(it)) != nullptr) {
		if (!_get_bytevalue(item, &value)) {
			if (kafErr_exceptionMatches(_kafExcTypeError_) and KAFUSTR_CHECK(_iterableOfInts)) {
				kafErr_format(_kafExcTypeError_,
					"من المتوقع مجموعة تكرار من الاعداد الصحيحة; ولكن تم تمرير: 'نص'");
			}
			KAF_DECREF(item);
			KAF_DECREF(it);
			KAF_DECREF(byteArrayObj);
			return nullptr;
		}
		buf[len++] = value;
		KAF_DECREF(item);

		if (len >= bufSize) {
			KafSizeT addition;
			if (len == KAF_SIZET_MAX) {
				KAF_DECREF(it);
				KAF_DECREF(byteArrayObj);
				//return kafErr_noMemory();
				return nullptr; //* temp
			}
			addition = len >> 1;
			if (addition > KAF_SIZET_MAX - len - 1)
				bufSize = KAF_SIZET_MAX;
			else
				bufSize = len + addition + 1;
			if (kafByteArray_resize((KafObject*)byteArrayObj, bufSize) < 0) {
				KAF_DECREF(it);
				KAF_DECREF(byteArrayObj);
				return nullptr;
			}
			buf = KAFBYTEARRAY_AS_STRING(byteArrayObj);
		}
	}
	KAF_DECREF(it);

	if (kafErr_occurred()) {
		KAF_DECREF(byteArrayObj);
		return nullptr;
	}

	/* Resize down to exact size. */
	if (kafByteArray_resize((KafObject*)byteArrayObj, len) < 0) {
		KAF_DECREF(byteArrayObj);
		return nullptr;
	}

	if (byteArray_setSlice(_self, KAF_SIZE(_self), KAF_SIZE(_self), byteArrayObj) == -1) {
		KAF_DECREF(byteArrayObj);
		return nullptr;
	}
	KAF_DECREF(byteArrayObj);

	return KAF_NONE;
}









static KafMethodDef _byteArrayMethods_[] = { // 2315
	BYTEARRAY_APPEND_METHODDEF


	BYTEARRAY_EXTEND_METHODDEF


	{nullptr}
};







static KafObject* byteArray_iter(KafObject*); // 2413


KafTypeObject _kafByteArrayType_ = { // 2389
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مصفوفة_ثمانية",
	.basicSize = sizeof(KafByteArrayObject),
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE |
		_KAF_TPFLAGS_MATCH_SELF,
	.iter = byteArray_iter,
	.methods = _byteArrayMethods_,
	.alloc = kafType_genericAlloc,
	.new_ = kafType_genericNew,
	.free = kafMem_objFree,
	.versionTag = _KAF_TYPE_VERSION_BYTEARRAY,
};





/*********************** Bytearray Iterator ****************************/

class BytesIterObject { // 2461
public:
	KAFOBJECT_HEAD;
	KafSizeT itIndex{};
	KafByteArrayObject *itSeq{}; /* Set to nullptr when iterator is exhausted */
};

static void byteArrayIter_dealloc(BytesIterObject* _it) { // 2467
	KAFOBJECT_GC_UNTRACK(_it);
	KAF_XDECREF(_it->itSeq);
	kafObject_gcDel(_it);
}

static KafObject* byteArrayIter_next(BytesIterObject* _it) { // 2482
	KafByteArrayObject* seq{};

	seq = _it->itSeq;
	if (seq == nullptr)
		return nullptr;

	if (_it->itIndex < KAFBYTEARRAY_GET_SIZE(seq)) {
		return _kafLong_fromUnsignedChar(
			(unsigned char)KAFBYTEARRAY_AS_STRING(seq)[_it->itIndex++]);
	}

	_it->itSeq = nullptr;
	KAF_DECREF(seq);
	return nullptr;
}

KafTypeObject _kafByteArrayIterType_ = { // 2563
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "تكرار_مصفوفة_ثمانية",
	.basicSize = sizeof(BytesIterObject),
	/* methods */
	.dealloc = (Destructor)byteArrayIter_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = (TraverseProc)byteArrayIter_traverse,
	.iter = kafObject_selfIter,
	.iterNext = (IterNextFunc)byteArrayIter_next,
	//.methods = _byteArrayIterMethods_,
};




static KafObject* byteArray_iter(KafObject* _seq) { // 2596
	BytesIterObject* it{};

	if (!KAFBYTEARRAY_CHECK(_seq)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	it = KAFOBJECT_GC_NEW(BytesIterObject, &_kafByteArrayIterType_);
	if (it == nullptr)
		return nullptr;
	it->itIndex = 0;
	it->itSeq = (KafByteArrayObject*)KAF_NEWREF(_seq);
	KAFOBJECT_GC_TRACK(it);
	return (KafObject*)it;
}
