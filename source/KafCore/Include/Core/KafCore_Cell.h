#pragma once









static inline KafObject* kafCell_swapTakeRef(KafCellObject* _cell, KafObject* _value) { // 16
	KafObject* oldValue{};
	KAF_BEGIN_CRITICAL_SECTION(_cell);
	oldValue = _cell->ref;
	_cell->ref = _value;
	KAF_END_CRITICAL_SECTION();
	return oldValue;
}


static inline void kafCell_setTakeRef(KafCellObject* _cell, KafObject* _value) { // 27
	KafObject* oldValue = kafCell_swapTakeRef(_cell, _value);
	KAF_XDECREF(oldValue);
}


// Gets the cell contents. Returns a new reference.
static inline KafObject* kafCell_getRef(KafCellObject* _cell) { // 34
	KafObject* res{};
	KAF_BEGIN_CRITICAL_SECTION(_cell);
	res = KAF_XNEWREF(_cell->ref);
	KAF_END_CRITICAL_SECTION();
	return res;
}
