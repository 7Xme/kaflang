#pragma once






// مصفوفة خاصة بالمحلل اللغوي
class KafPArray {
public:
	void** data{};
	KafSizeT size{};
	KafSizeT capacity{};

	KafPArray();
	~KafPArray();

	bool push_back(void*& value);

	void* operator[](KafUSizeT _index) const {
		return data[_index];
	}
};
