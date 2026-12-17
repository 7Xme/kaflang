


























#define BYTEARRAY_EXTEND_METHODDEF    \
    {"اطل", (KafCPPFunction)byteArray_extend, METHOD_O}, // 1070






// 1040
#define BYTEARRAY_APPEND_METHODDEF    \
    {"اضف", (KafCPPFunction)byteArray_append, METHOD_O},

static KafObject* byteArray_appendImpl(KafByteArrayObject*, KafIntT);

static KafObject* byteArray_append(KafByteArrayObject* _self,
	KafObject* _arg) { // 1046
	KafObject* returnValue{};
	KafIntT item{};

	if (!_get_bytevalue(_arg, &item)) {
		goto exit;
	}
	returnValue = byteArray_appendImpl(_self, item);

exit:
	return returnValue;
}
