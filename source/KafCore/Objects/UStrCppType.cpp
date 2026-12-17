#include "kaf.h"






#define ALPHA_MASK 0x01 // 13
#define DECIMAL_MASK 0x02 // 14
#define DIGIT_MASK 0x04
#define XID_START_MASK 0x100 // 19
#define XID_CONTINUE_MASK 0x200 // 20
#define PRINTABLE_MASK 0x400 // 21
#define NUMERIC_MASK 0x800
#define CASE_IGNORABLE_MASK 0x1000 // 23
#define CASED_MASK 0x2000 // 24
#define EXTENDED_CASE_MASK 0x4000 // 25

class KafUStrTypeRecord { // 27
public:
	const KafIntT upper{};
	const KafIntT lower{};
	const KafIntT title{};
	const unsigned char decimal{};
	const unsigned char digit{};
	const unsigned short flags{};
};

#include "UStrTypeDB.h" // 41


static const KafUStrTypeRecord* get_typeRecord(KafUCS4 _code) { // 43
	KafIntT index{};

	if (_code >= 0x110000)
		index = 0;
	else
	{
		index = _index1_[(_code >> SHIFT)];
		index = _index2_[(index << SHIFT) + (_code & ((1 << SHIFT) - 1))];
	}

	return &_kafUStrTypeRecords_[index];
}



KafIntT _kafUStr_isXIDStart(KafUCS4 ch) { // 84
	const KafUStrTypeRecord* ctype = get_typeRecord(ch);

	return (ctype->flags & XID_START_MASK) != 0;
}


KafIntT _kafUStr_isXIDContinue(KafUCS4 ch) { // 94
	const KafUStrTypeRecord* ctype = get_typeRecord(ch);

	return (ctype->flags & XID_CONTINUE_MASK) != 0;
}



KafIntT _kafUStr_toDecimalDigit(KafUCS4 ch) { // 104
	const KafUStrTypeRecord* ctype = get_typeRecord(ch);

	return (ctype->flags & DECIMAL_MASK) ? ctype->decimal : -1;
}


KafIntT _kafUStr_isDecimalDigit(KafUCS4 _ch) { // 111
	if (_kafUStr_toDecimalDigit(_ch) < 0)
		return 0;
	return 1;
}


KafIntT _kafUStr_toDigit(KafUCS4 _ch) { // 121
	const KafUStrTypeRecord* ctype = get_typeRecord(_ch);

	return (ctype->flags & DIGIT_MASK) ? ctype->digit : -1;
}


KafIntT _kafUStr_isDigit(KafUCS4 _ch) { // 128
	if (_kafUStr_toDigit(_ch) < 0)
		return 0;
	return 1;
}


KafIntT _kafUStr_isNumeric(KafUCS4 _ch) { // 138
	const KafUStrTypeRecord* ctype = get_typeRecord(_ch);

	return (ctype->flags & NUMERIC_MASK) != 0;
}


KafIntT _kafUStr_isPrintable(KafUCS4 _ch) { // 158
	const KafUStrTypeRecord* ctype = get_typeRecord(_ch);

	return (ctype->flags & PRINTABLE_MASK) != 0;
}





KafIntT _kafUStr_toLowerFull(KafUCS4 ch, KafUCS4* res) { // 209
	const KafUStrTypeRecord* ctype = get_typeRecord(ch);

	if (ctype->flags & EXTENDED_CASE_MASK) {
		KafIntT index = ctype->lower & 0xFFFF;
		KafIntT n = ctype->lower >> 24;
		KafIntT i{};
		for (i = 0; i < n; i++)
			res[i] = _kafUStrExtendedCase_[index + i];
		return n;
	}
	res[0] = ch + ctype->lower;
	return 1;
}



KafIntT _kafUStr_toUpperFull(KafUCS4 ch, KafUCS4* res) { // 241
	const KafUStrTypeRecord* ctype = get_typeRecord(ch);

	if (ctype->flags & EXTENDED_CASE_MASK) {
		int index = ctype->upper & 0xFFFF;
		int n = ctype->upper >> 24;
		int i;
		for (i = 0; i < n; i++)
			res[i] = _kafUStrExtendedCase_[index + i];
		return n;
	}
	res[0] = ch + ctype->upper;
	return 1;
}



KafIntT _kafUStr_isCased(KafUCS4 ch) { // 272
	const KafUStrTypeRecord* ctype = get_typeRecord(ch);

	return (ctype->flags & CASED_MASK) != 0;
}

KafIntT _kafUStr_isCaseIgnorable(KafUCS4 ch) { // 279
	const KafUStrTypeRecord* ctype = get_typeRecord(ch);

	return (ctype->flags & CASE_IGNORABLE_MASK) != 0;
}



KafIntT _kafUStr_isAlpha(KafUCS4 _ch) { // 289
	const KafUStrTypeRecord* ctype = get_typeRecord(_ch);

	return (ctype->flags & ALPHA_MASK) != 0;
}
