#pragma once



class KafCellObject { // 10
public:
	KAFOBJECT_HEAD{};
	KafObject* ref{};
};

KAFAPI_DATA(KafTypeObject) _kafCellType_; // 16

#define KAFCELL_CHECK(_op) KAF_IS_TYPE(_op, &_kafCellType_) // 18

KAFAPI_FUNC(KafObject*) kafCell_new(KafObject*); // 20
//KafObject* kafCell_get(KafObject*);
KAFAPI_FUNC(KafIntT) kafCell_set(KafObject*, KafObject*); // 22

static inline KafObject* _kafCell_get(KafObject* _op) {
	KafCellObject* cell{};
	cell = KAF_CAST(KafCellObject*, _op);
	return cell->ref;
}
#define KAFCELL_GET(_op) _kafCell_get(KAFOBJECT_CAST(_op))
