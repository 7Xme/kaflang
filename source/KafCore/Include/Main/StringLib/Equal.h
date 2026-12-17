//#pragma once

// stringlib/eq.h
KAF_LOCAL_INLINE(KafIntT) uStr_eq(KafObject * _str1, KafObject * _str2) { // 6
	KafSizeT len = KAFUSTR_GET_LENGTH(_str1);
	if (KAFUSTR_GET_LENGTH(_str2) != len) {
		return 0;
	}

	KafIntT kind = KAFUSTR_KIND(_str1);
	if (KAFUSTR_KIND(_str2) != kind) {
		return 0;
	}

	const void* data1 = KAFUSTR_DATA(_str1);
	const void* data2 = KAFUSTR_DATA(_str2);
	return (memcmp(data1, data2, len * kind) == 0);
}
