#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Long.h"
#include "KafCore_Object.h"
#include "KafCore_CriticalSection.h"












static inline KafObject* member_getObject(const char* addr, const char* obj_addr, KafMemberDef* l) { // 11
	KafObject* v = (KafObject*)kafAtomic_loadPtr(&(*(KafObject**)addr)); //* kaf
	if (v == nullptr) {
		kafErr_format(_kafExcAttributeError_,
			"الكائن '%T' لا يملك الصفة '%s'",
			(KafObject*)obj_addr, l->name);
	}
	return v;
}



KafObject* kafMember_getOne(const char* obj_addr, KafMemberDef* l) { // 23
	KafObject* v{};
	if (l->flags & KAF_RELATIVE_OFFSET) {
		kafErr_setString(
			_kafExcSystemError_,
			"kafMember_getOne تستخدم مع KAF_RELATIVE_OFFSET");
		return nullptr;
	}

	const char* addr = obj_addr + l->offset;
	switch (l->type) {
	case KAF_T_BOOL:
		v = kafBool_fromLong(*(char*)addr);
		break;
	case KAF_T_BYTE:
		v = kafLong_fromLong(*(char*)addr);
		break;
	case KAF_T_UBYTE:
		v = kafLong_fromUnsignedLong(*(unsigned char*)addr);
		break;
	case KAF_T_SHORT:
		v = kafLong_fromLong(*(short*)addr);
		break;
	case KAF_T_USHORT:
		v = kafLong_fromUnsignedLong(*(unsigned short*)addr);
		break;
	case KAF_T_INT:
		v = kafLong_fromLong(*(int*)addr);
		break;
	case KAF_T_UINT:
		v = kafLong_fromUnsignedLong(*(unsigned int*)addr);
		break;
	case KAF_T_LONG:
		v = kafLong_fromLong(*(long*)addr);
		break;
	case KAF_T_ULONG:
		v = kafLong_fromUnsignedLong(*(unsigned long*)addr);
		break;
	case KAF_T_KAFSIZET:
		v = kafLong_fromSizeT(*(KafSizeT*)addr);
		break;
	case KAF_T_FLOAT:
		v = kafFloat_fromDouble((double)*(float*)addr);
		break;
	case KAF_T_DOUBLE:
		v = kafFloat_fromDouble(*(double*)addr);
		break;
	case KAF_T_STRING:
		if (*(char**)addr == nullptr) {
			v = KAF_NEWREF(KAF_NONE);
		}
		else
			v = kafUStr_fromString(*(char**)addr);
		break;
	case KAF_T_STRING_INPLACE:
		v = kafUStr_fromString((char*)addr);
		break;
	case KAF_T_CHAR:
		v = kafUStr_fromStringAndSize((char*)addr, 1);
		break;
	case KAF_T_OBJECT:
		v = *(KafObject**)addr;
		if (v == nullptr)
			v = KAF_NONE;
		KAF_INCREF(v);
		break;
	case KAF_T_OBJECT_EX:
		v = member_getObject(addr, obj_addr, l);
		KAF_XINCREF(v);
		break;
	case KAF_T_LONGLONG:
		v = kafLong_fromLongLong(*(long long*)addr);
		break;
	case KAF_T_ULONGLONG:
		v = kafLong_fromUnsignedLongLong(*(unsigned long long*)addr);
		break;
	case _KAF_T_NONE:
		// doesn't require free-threading code path
		v = KAF_NEWREF(KAF_NONE);
		break;
	default:
		kafErr_setString(_kafExcSystemError_, "نوع memberdescr غير مناسب");
		v = nullptr;
	}
	return v;
}



KafIntT kafMember_setOne(char* addr, KafMemberDef* l, KafObject* v) { // 129
	KafObject* oldv{};
	if (l->flags & KAF_RELATIVE_OFFSET) {
		kafErr_setString(
			_kafExcSystemError_,
			"kafMember_setOne مستخدم مع KAF_RELATIVE_OFFSET");
		return -1;
	}

	KafObject* obj = (KafObject*)addr;
	addr += l->offset;

	if ((l->flags & KAF_READONLY))
	{
		kafErr_setString(_kafExcAttributeError_, "صفة للقراءة-فقط");
		return -1;
	}
	if (v == nullptr) {
		if (l->type == KAF_T_OBJECT_EX) {
			/* Check if the attribute is set. */
			if (*(KafObject**)addr == nullptr) {
				kafErr_setString(_kafExcAttributeError_, l->name);
				return -1;
			}
		}
		else if (l->type != KAF_T_OBJECT) {
			kafErr_setString(_kafExcTypeError_,
				"can't delete numeric/char attribute");
			return -1;
		}
	}
	switch (l->type) {
	case KAF_T_BOOL: {
		if (!KAFBOOL_CHECK(v)) {
			kafErr_setString(_kafExcTypeError_,
				"attribute value type must be bool");
			return -1;
		}
		if (v == KAF_TRUE)
			*(char*)addr = (char)1;
		else
			*(char*)addr = (char)0;
		break;
	}
	case KAF_T_BYTE: {
		long long_val = kafLong_asLong(v);
		if ((long_val == -1) and kafErr_occurred())
			return -1;
		*(char*)addr = (char)long_val;
		//if ((long_val > CHAR_MAX) || (long_val < CHAR_MIN))
		//	WARN("Truncation of value to char");
		break;
	}
	case KAF_T_UBYTE: {
		long long_val = kafLong_asLong(v);
		if ((long_val == -1) and kafErr_occurred())
			return -1;
		*(unsigned char*)addr = (unsigned char)long_val;
		//if ((long_val > UCHAR_MAX) or (long_val < 0))
		//	WARN("Truncation of value to unsigned char");
		break;
	}
	case KAF_T_SHORT: {
		long long_val = kafLong_asLong(v);
		if ((long_val == -1) and kafErr_occurred())
			return -1;
		*(short*)addr = (short)long_val;
		//if ((long_val > SHRT_MAX) or (long_val < SHRT_MIN))
		//	WARN("Truncation of value to short");
		break;
	}
	case KAF_T_USHORT: {
		long long_val = kafLong_asLong(v);
		if ((long_val == -1) and kafErr_occurred())
			return -1;
		*(unsigned short*)addr = (unsigned short)long_val;
		//if ((long_val > USHRT_MAX) or (long_val < 0))
		//	WARN("Truncation of value to unsigned short");
		break;
	}
	case KAF_T_INT: {
		long long_val = kafLong_asLong(v);
		if ((long_val == -1) and kafErr_occurred())
			return -1;
		*(int*)addr = (int)long_val;
		//if ((long_val > INT_MAX) or (long_val < INT_MIN))
		//	WARN("Truncation of value to int");
		break;
	}
	case KAF_T_UINT: {
		v = _kafNumber_index(v);
		if (v == NULL) {
			return -1;
		}
		if (_kafLong_isNegative((KafLongObject*)v)) {
			long long_val = kafLong_asLong(v);
			KAF_DECREF(v);
			if (long_val == -1 and kafErr_occurred()) {
				return -1;
			}
			*(unsigned int*)addr = (unsigned int)(unsigned long)long_val;
			//WARN("Writing negative value into unsigned field");
		}
		else {
			unsigned long ulong_val = kafLong_asUnsignedLong(v);
			KAF_DECREF(v);
			if (ulong_val == (unsigned long)-1 and kafErr_occurred()) {
				return -1;
			}
			*(unsigned int*)addr = (unsigned int)ulong_val;
			if (ulong_val > UINT_MAX) {
				//WARN("Truncation of value to unsigned int");
			}
		}
		break;
	}
	case KAF_T_LONG: {
		*(long*)addr = kafLong_asLong(v);
		if ((*(long*)addr == -1) and kafErr_occurred())
			return -1;
		break;
	}
	case KAF_T_ULONG: {
		v = _kafNumber_index(v);
		if (v == nullptr) {
			return -1;
		}
		if (_kafLong_isNegative((KafLongObject*)v)) {
			long long_val = kafLong_asLong(v);
			KAF_DECREF(v);
			if (long_val == -1 and kafErr_occurred()) {
				return -1;
			}
			*(unsigned long*)addr = (unsigned long)long_val;
			//WARN("Writing negative value into unsigned field");
		}
		else {
			unsigned long ulong_val = kafLong_asUnsignedLong(v);
			KAF_DECREF(v);
			if (ulong_val == (unsigned long)-1 and kafErr_occurred()) {
				return -1;
			}
			*(unsigned long*)addr = ulong_val;
		}
		break;
	}
	case KAF_T_KAFSIZET: {
		*(KafSizeT*)addr = kafLong_asSizeT(v);
		if ((*(KafSizeT*)addr == (KafSizeT)-1)
			and kafErr_occurred())
			return -1;
		break;
	}
	case KAF_T_FLOAT: {
		double double_val = kafFloat_asDouble(v);
		if ((double_val == -1) and kafErr_occurred())
			return -1;
		*(float*)addr = (float)double_val;
		break;
	}
	case KAF_T_DOUBLE:
		*(double*)addr = kafFloat_asDouble(v);
		if ((*(double*)addr == -1) and kafErr_occurred())
			return -1;
		break;
	case KAF_T_OBJECT:
	case KAF_T_OBJECT_EX:
		KAF_BEGIN_CRITICAL_SECTION(obj);
		oldv = *(KafObject**)addr;
		kafAtomic_storePtrRelease(&(*(KafObject**)addr), KAF_XNEWREF(v));
		KAF_END_CRITICAL_SECTION();
		KAF_XDECREF(oldv);
		break;
	case KAF_T_CHAR: {
		const char* string{};
		KafSizeT len{};

		string = kafUStr_asUTF8AndSize(v, &len);
		if (string == nullptr or len != 1) {
			//KAFERR_BADARGUMENT();
			return -1;
		}
		*(char*)addr = string[0];
		break;
	}
	case KAF_T_STRING:
	case KAF_T_STRING_INPLACE:
		kafErr_setString(_kafExcTypeError_, "readonly attribute");
		return -1;
	case KAF_T_LONGLONG: {
		long long value;
		*(long long*)addr = value = kafLong_asLongLong(v);
		if ((value == -1) and kafErr_occurred())
			return -1;
		break;
	}
	case KAF_T_ULONGLONG: {
		v = _kafNumber_index(v);
		if (v == nullptr) {
			return -1;
		}
		if (_kafLong_isNegative((KafLongObject*)v)) {
			long long_val = kafLong_asLong(v);
			KAF_DECREF(v);
			if (long_val == -1 and kafErr_occurred()) {
				return -1;
			}
			*(unsigned long long*)addr = (unsigned long long)(long long)long_val;
			//WARN("Writing negative value into unsigned field");
		}
		else {
			unsigned long long ulonglong_val = kafLong_asUnsignedLongLong(v);
			KAF_DECREF(v);
			if (ulonglong_val == (unsigned long long) - 1 and kafErr_occurred()) {
				return -1;
			}
			*(unsigned long long*)addr = ulonglong_val;
		}
		break;
	}
	default:
		kafErr_format(_kafExcSystemError_,
			"نوع memberdescr غير مناسب لـ %s", l->name);
		return -1;
	}
	return 0;
}
