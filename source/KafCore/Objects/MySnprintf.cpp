#include "kaf.h"






KafIntT kafOS_snprintf(char* _str,
	KafUSizeT _size, const  char* _format, ...) {
	KafIntT rc{};
	va_list va;

	va_start(va, _format);
	rc = kafOS_vsnprintf(_str, _size, _format, va);
	va_end(va);
	return rc;
}


KafIntT kafOS_vsnprintf(char* _str,
	KafUSizeT _size, const char* _format, va_list _va) {
	KafIntT len{};  
	if (_size > INT_MAX - 1) {
		len = -666;
		goto Done;
	}

#if defined(_MSC_VER)
	len = _vsnprintf(_str, _size, _format, _va);
#else
	len = vsnprintf(_str, _size, _format, _va);
#endif

Done:
	if (_size > 0) {
		_str[_size - 1] = '\0';
	}
	return len;
}
