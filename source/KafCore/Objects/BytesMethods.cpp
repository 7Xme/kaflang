#include "kaf.h"
#include "KafCore_Abstract.h"





















void _kafBytes_lower(char* _result,
	const char* _cptr, KafSizeT _len) { // 250
	KafSizeT i{};

	for (i = 0; i < _len; i++) {
		_result[i] = KAF_TOLOWER((unsigned char)_cptr[i]);
	}
}


void _kafBytes_upper(char* _result,
	const char* _cptr, KafSizeT _len) {
	KafSizeT i;

	for (i = 0; i < _len; i++) {
		_result[i] = KAF_TOUPPER((unsigned char)_cptr[i]);
	}
}
