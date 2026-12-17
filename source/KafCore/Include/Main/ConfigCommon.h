#pragma once


static inline KafIntT _config_dictGet(KafObject* _dict,
	const char* _name, KafObject** _pItem) {
	KafObject* item{};
	if (kafDict_getItemStringRef(_dict, _name, &item) < 0) {
		return -1;
	}
	if (item == nullptr) {
		return -1;
	}
	*_pItem = item;
	return 0;
}

static KafObject* config_dictGet(KafObject* _dict, const char* _name) {
	KafObject* item{};
	if (_config_dictGet(_dict, _name, &item) < 0) {
		if (!kafErr_occurred()) {
			kafErr_format(_kafExcValueError_, "مفتاح التكوين مفقود: %s", _name);
		}
		return nullptr;
	}
	return item;
}

static void config_dictInvalidType(const char* _name) {
	kafErr_format(_kafExcTypeError_, "نوع التكوين غير صالح: %s", _name);
}
