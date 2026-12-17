
#include "KafCore_Abstract.h"
#include "KafCore_ModSupport.h"



























// 785
#define BYTES_REPLACE_METHODDEF    \
    {"استبدل", KAF_CPPFUNCTION_CAST(bytes_replace), METHOD_FASTCALL},

static KafObject* bytes_replaceImpl(KafBytesObject*, KafBuffer*, KafBuffer*,
	KafSizeT);

static KafObject* bytes_replace(KafBytesObject* _self,
	KafObject* const* _args, KafSizeT _nargs) { // 792
	KafObject* returnValue{};
	KafBuffer old = { nullptr, nullptr };
	KafBuffer new_ = { nullptr, nullptr };
	KafSizeT count = -1;

	if (!_KAFARG_CHECKPOSITIONAL("استبدل", _nargs, 2, 3)) {
		goto exit;
	}
	if (kafObject_getBuffer(_args[0], &old, KAFBUF_SIMPLE) != 0) {
		goto exit;
	}
	if (kafObject_getBuffer(_args[1], &new_, KAFBUF_SIMPLE) != 0) {
		goto exit;
	}
	if (_nargs < 3) {
		goto skip_optional;
	}
	{
		KafSizeT ival = -1;
		KafObject* iobj = _kafNumber_index(_args[2]);
		if (iobj != nullptr) {
			ival = kafLong_asSizeT(iobj);
			KAF_DECREF(iobj);
		}
		if (ival == -1 and kafErr_occurred()) {
			goto exit;
		}
		count = ival;
	}
skip_optional:
	returnValue = bytes_replaceImpl(_self, &old, &new_, count);

exit:
	/* Cleanup for old */
	if (old.obj) {
		kafBuffer_release(&old);
	}
	/* Cleanup for new */
	if (new_.obj) {
		kafBuffer_release(&new_);
	}

	return returnValue;
}


































static KafObject* bytes_newImpl(KafTypeObject*,
	KafObject*, const char*, const char*); // 1302


static KafObject* bytes_new(KafTypeObject* _type,
	KafObject* _args, KafObject* _kwargs) { // 1306
	KafObject* returnValue{};
#  define KWTUPLE nullptr

	static const char* const _keywords[] = { "مصدر", "ترميز", "اخطاء", nullptr };
	static KafArgParser _parser = {
		.keywords = _keywords,
		.fname = "ثمانيات",
		.kwTuple = KWTUPLE,
	};
#undef KWTUPLE
	KafObject* argsbuf[3]{};
	KafObject* const* fastargs{};
	KafSizeT nargs = KAFTUPLE_GET_SIZE(_args);
	KafSizeT noptargs = nargs + (_kwargs ? KAFDICT_GET_SIZE(_kwargs) : 0) - 0;
	KafObject* x = nullptr;
	const char* encoding = nullptr;
	const char* errors = nullptr;

	fastargs = _KAFARG_UNPACKKEYWORDS(KAFTUPLE_CAST(_args)->item, nargs, _kwargs, nullptr, &_parser,
		/*minpos*/ 0, /*maxpos*/ 3, /*minkw*/ 0, /*varpos*/ 0, argsbuf);
	if (!fastargs) {
		goto exit;
	}
	if (!noptargs) {
		goto skip_optional_pos;
	}
	if (fastargs[0]) {
		x = fastargs[0];
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (fastargs[1]) {
		if (!KAFUSTR_CHECK(fastargs[1])) {
			//_kafArg_badArgument("bytes", "argument 'encoding'", "str", fastargs[1]);
			goto exit;
		}
		KafSizeT encodingLength;
		encoding = kafUStr_asUTF8AndSize(fastargs[1], &encodingLength);
		if (encoding == nullptr) {
			goto exit;
		}
		if (strlen(encoding) != (size_t)encodingLength) {
			kafErr_setString(_kafExcValueError_, "يحتوي احرف فارغة");
			goto exit;
		}
		if (!--noptargs) {
			goto skip_optional_pos;
		}
	}
	if (!KAFUSTR_CHECK(fastargs[2])) {
		//_kafArg_badArgument("bytes", "argument 'errors'", "str", fastargs[2]);
		goto exit;
	}
	KafSizeT errorsLength;
	errors = kafUStr_asUTF8AndSize(fastargs[2], &errorsLength);
	if (errors == nullptr) {
		goto exit;
	}
	if (strlen(errors) != (size_t)errorsLength) {
		kafErr_setString(_kafExcValueError_, "يحتوي احرف فارغة");
		goto exit;
	}
skip_optional_pos:
	returnValue = bytes_newImpl(_type, x, encoding, errors);

exit:
	return returnValue;
}










