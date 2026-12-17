#pragma once



class KafRangeIterObject {
public:
	KAFOBJECT_HEAD{};
	long start{};
	long step{};
	long len{};
};
