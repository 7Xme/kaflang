#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Eval.h"
#include "KafCore_Long.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Range.h"
#include "KafCore_Tuple.h"





class RangeObject { // 19
public:
	KAFOBJECT_HEAD{};
	KafObject* start{};
	KafObject* stop{};
	KafObject* step{};
	KafObject* length{};
};


static KafObject* validate_step(KafObject* _step) { // 30
	/* No step specified, use a step of 1. */
	if (!_step)
		return kafLong_fromLong(1);

	_step = kafNumber_index(_step);
	if (_step and _kafLong_isZero((KafLongObject*)_step)) {
		//kafErr_setString(_kafExcValueError_,
		//	"range() arg 3 must not be zero");
		KAF_CLEAR(_step);
	}

	return _step;
}



static KafObject* compute_rangeLength(KafObject*, KafObject*, KafObject*); // 47

static RangeObject* make_rangeObject(KafTypeObject* type, KafObject* start,
	KafObject* stop, KafObject* step) { // 50
	RangeObject* obj = nullptr;
	KafObject* length;
	length = compute_rangeLength(start, stop, step);
	if (length == nullptr) {
		return nullptr;
	}
	obj = (RangeObject*)kafObject_new(type); //* kaf
	if (obj == nullptr) {
		KAF_DECREF(length);
		return nullptr;
	}
	obj->start = start;
	obj->stop = stop;
	obj->step = step;
	obj->length = length;
	return obj;
}


static KafObject* range_fromArray(KafTypeObject* type,
	KafObject* const* args, KafSizeT num_args) { // 77
	RangeObject* obj{};
	KafObject* start = nullptr, * stop = nullptr, * step = nullptr;

	switch (num_args) {
	case 3:
		step = args[2];
		KAF_FALLTHROUGH;
	case 2:
		/* Convert borrowed refs to owned refs */
		start = kafNumber_index(args[0]);
		if (!start) {
			return nullptr;
		}
		stop = kafNumber_index(args[1]);
		if (!stop) {
			KAF_DECREF(start);
			return nullptr;
		}
		step = validate_step(step);  /* Caution, this can clear exceptions */
		if (!step) {
			KAF_DECREF(start);
			KAF_DECREF(stop);
			return nullptr;
		}
		break;
	case 1:
		stop = kafNumber_index(args[0]);
		if (!stop) {
			return nullptr;
		}
		start = _kafLong_getZero();
		step = _kafLong_getOne();
		break;
	case 0:
		kafErr_setString(_kafExcTypeError_,
			"مدى تحتاج على الأقل معامل واحد, ولكن لم يتم تمرير أي معامل");
		return nullptr;
	default:
		kafErr_format(_kafExcTypeError_,
			"مدى تتوقع تمرير 3 معاملات كحد أقصى , ولكن تم تمرير %zd",
			num_args);
		return nullptr;
	}
	obj = make_rangeObject(type, start, stop, step);
	if (obj != nullptr) {
		return (KafObject*)obj;
	}

	/* Failed to create object, release attributes */
	KAF_DECREF(start);
	KAF_DECREF(stop);
	KAF_DECREF(step);
	return nullptr;
}



static KafObject* range_vectorCall(KafObject* rangeType, KafObject* const* args,
	KafUSizeT nargsf, KafObject* kwnames) { // 145
	KafSizeT nargs = KAFVECTORCALL_NARGS(nargsf);
	if (!_KAFARG_NOKWNAMES("مدى", kwnames)) {
		return nullptr;
	}
	return range_fromArray((KafTypeObject*)rangeType, args, nargs);
}





static unsigned long get_lenOfRange(long, long, long); // 176

static long compute_rangeLengthLong(KafObject* start,
	KafObject* stop, KafObject* step) { // 183
	KafIntT overflow = 0;

	long long_start = kafLong_asLongAndOverflow(start, &overflow);
	if (overflow) {
		return -2;
	}
	if (long_start == -1 and kafErr_occurred()) {
		return -1;
	}
	long long_stop = kafLong_asLongAndOverflow(stop, &overflow);
	if (overflow) {
		return -2;
	}
	if (long_stop == -1 and kafErr_occurred()) {
		return -1;
	}
	long long_step = kafLong_asLongAndOverflow(step, &overflow);
	if (overflow) {
		return -2;
	}
	if (long_step == -1 and kafErr_occurred()) {
		return -1;
	}

	unsigned long ulen = get_lenOfRange(long_start, long_stop, long_step);
	if (ulen > (unsigned long)LONG_MAX) {
		/* length too large for a long */
		return -2;
	}
	else {
		return (long)ulen;
	}
}




static KafObject* compute_rangeLength(KafObject* _start,
	KafObject* _stop, KafObject* _step) { // 223

	KafIntT cmpResult{};
	KafObject* lo{}, * hi{};
	KafObject* diff = nullptr;
	KafObject* tmp1 = nullptr, * tmp2 = nullptr, * result;

	KafObject* zero = _kafLong_getZero();  // borrowed reference
	KafObject* one = _kafLong_getOne();  // borrowed reference


	long len = compute_rangeLengthLong(_start, _stop, _step);
	if (len >= 0) {
		return kafLong_fromLong(len);
	}
	else if (len == -1) {
		return nullptr;
	}

	cmpResult = kafObject_richCompareBool(_step, zero, KAF_GT);
	if (cmpResult == -1)
		return nullptr;

	if (cmpResult == 1) {
		lo = _start;
		hi = _stop;
		KAF_INCREF(_step);
	}
	else {
		lo = _stop;
		hi = _start;
		_step = kafNumber_negative(_step);
		if (!_step)
			return nullptr;
	}

	/* if (lo >= hi), return length of 0. */
	cmpResult = kafObject_richCompareBool(lo, hi, KAF_GE);
	if (cmpResult != 0) {
		KAF_DECREF(_step);
		if (cmpResult < 0)
			return nullptr;
		result = zero;
		return KAF_NEWREF(result);
	}

	if ((tmp1 = kafNumber_subtract(hi, lo)) == nullptr)
		goto Fail;

	if ((diff = kafNumber_subtract(tmp1, one)) == nullptr)
		goto Fail;

	if ((tmp2 = kafNumber_floorDivide(diff, _step)) == nullptr)
		goto Fail;

	if ((result = kafNumber_add(tmp2, one)) == nullptr)
		goto Fail;

	KAF_DECREF(tmp2);
	KAF_DECREF(diff);
	KAF_DECREF(_step);
	KAF_DECREF(tmp1);
	return result;

Fail:
	KAF_DECREF(_step);
	KAF_XDECREF(tmp2);
	KAF_XDECREF(diff);
	KAF_XDECREF(tmp1);
	return nullptr;
}









static KafObject* range_iter(KafObject*); // 739
static KafObject* range_reverse(KafObject*, KafObject*); // 740

static KafMethodDef _rangeMethods_[] = { // 752
	{"__معكوس__",    range_reverse, METHOD_NOARGS},
	{nullptr, nullptr}
};



KafTypeObject _kafRangeType_ = { // 767
		.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
		.name = "مدى",
		.basicSize = sizeof(RangeObject),
		//.dealloc = (Destructor)range_dealloc,
		//.repr = (ReprFunc)range_repr,
		//.asNumber = &_rangeAsNumber,
		//.asSequence = &_rangeAsSequence_,
		//.asMapping = &_rangeAsMapping,
		//.hash = (HashFunc)range_hash,
		.getAttro = kafObject_genericGetAttr,
		.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_SEQUENCE,
		//.richCompare = range_richCompare,
		.iter = range_iter,
		.methods = _rangeMethods_,
		//.members = range_members,
		//.new_ = range_new,
		.vectorCall = range_vectorCall
};



static KafObject* rangeIter_next(KafRangeIterObject* _r) { // 816
	if (_r->len > 0) {
		long result = _r->start;
		_r->start = result + _r->step;
		_r->len--;
		return kafLong_fromLong(result);
	}
	return nullptr;
}


KafTypeObject _kafRangeIterType_ = { // 896
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مكرر_مدى",                       /* tp_name */
	.basicSize = sizeof(KafRangeIterObject),             /* tp_basicsize */
	/* methods */
	.dealloc = (Destructor)kafMem_objFree,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT,
	.iter = kafObject_selfIter,
	.iterNext = (IterNextFunc)rangeIter_next,
	//.methods = rangeIter_methods,
};






static unsigned long get_lenOfRange(long _lo, long _hi, long _step) { // 932
	if (_step > 0 and _lo < _hi)
		return 1UL + (_hi - 1UL - _lo) / _step;
	else if (_step < 0 and _lo > _hi)
		return 1UL + (_lo - 1UL - _hi) / (0UL - _step);
	else
		return 0UL;
}


static KafObject* fast_rangeIter(long start, long stop, long step, long len) { // 960
	KafRangeIterObject* it = (KafRangeIterObject*)kafObject_new(&_kafRangeIterType_);
	if (it == nullptr)
		return nullptr;
	it->start = start;
	it->step = step;
	it->len = len;
	return (KafObject*)it;
}

class LongRangeIterObject { // 972
public:
	KAFOBJECT_HEAD{};
	KafObject* start{};
	KafObject* step{};
	KafObject* len{};
};


static KafObject* longRangeIter_next(LongRangeIterObject* r) { // 1072
	if (kafObject_richCompareBool(r->len, _kafLong_getZero(), KAF_GT) != 1)
		return nullptr;

	KafObject* newStart = kafNumber_add(r->start, r->step);
	if (newStart == nullptr) {
		return nullptr;
	}
	KafObject* newLen = kafNumber_subtract(r->len, _kafLong_getOne());
	if (newLen == nullptr) {
		KAF_DECREF(newStart);
		return nullptr;
	}
	KafObject* result = r->start;
	r->start = newStart;
	KAF_SETREF(r->len, newLen);
	return result;
}

KafTypeObject _kafLongRangeIterType_ = { // 1093
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "تكرار_مدى_عدد",
	.basicSize = sizeof(LongRangeIterObject),
	/* methods */
	//.dealloc = (Destructor)longRangeIter_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT,
	.iter = kafObject_selfIter,
	.iterNext = (IterNextFunc)longRangeIter_next,
	//.methods = longRangeIter_methods,
};


static KafObject* range_iter(KafObject* _seq) { // 1126
	RangeObject* r = (RangeObject*)_seq;
	LongRangeIterObject* it{};
	long lstart{}, lstop{}, lstep{};
	unsigned long ulen{};

	lstart = kafLong_asLong(r->start);
	if (lstart == -1 and kafErr_occurred()) {
		kafErr_clear();
		goto long_range;
	}
	lstop = kafLong_asLong(r->stop);
	if (lstop == -1 and kafErr_occurred()) {
		kafErr_clear();
		goto long_range;
	}
	lstep = kafLong_asLong(r->step);
	if (lstep == -1 and kafErr_occurred()) {
		kafErr_clear();
		goto long_range;
	}
	ulen = get_lenOfRange(lstart, lstop, lstep);
	if (ulen > (unsigned long)LONG_MAX) {
		goto long_range;
	}
	/* check for potential overflow of lstart + ulen * lstep */
	if (ulen) {
		if (lstep > 0) {
			if (lstop > LONG_MAX - (lstep - 1))
				goto long_range;
		}
		else {
			if (lstop < LONG_MIN + (-1 - lstep))
				goto long_range;
		}
	}
	return fast_rangeIter(lstart, lstop, lstep, (long)ulen);

long_range:
	it = (LongRangeIterObject*)kafObject_new(&_kafLongRangeIterType_);
	if (it == nullptr)
		return nullptr;

	it->start = KAF_NEWREF(r->start);
	it->step = KAF_NEWREF(r->step);
	it->len = KAF_NEWREF(r->length);
	return (KafObject*)it;
}



static KafObject* range_reverse(KafObject* _seq,
	KafObject* KAF_UNUSED(ignored)) { // 1181
	RangeObject* range = (RangeObject*)_seq;
	LongRangeIterObject* it{};
	KafObject* sum{}, * diff{}, * product{};
	long lstart, lstop, lstep, new_start, new_stop;
	unsigned long ulen;

	lstart = kafLong_asLong(range->start);
	if (lstart == -1 and kafErr_occurred()) {
		kafErr_clear();
		goto long_range;
	}
	lstop = kafLong_asLong(range->stop);
	if (lstop == -1 and kafErr_occurred()) {
		kafErr_clear();
		goto long_range;
	}
	lstep = kafLong_asLong(range->step);
	if (lstep == -1 and kafErr_occurred()) {
		kafErr_clear();
		goto long_range;
	}
	/* check for possible overflow of -lstep */
	if (lstep == LONG_MIN)
		goto long_range;

	if (lstep > 0) {
		if ((unsigned long)lstart - LONG_MIN < (unsigned long)lstep)
			goto long_range;
	}
	else {
		if (LONG_MAX - (unsigned long)lstart < 0UL - lstep)
			goto long_range;
	}

	ulen = get_lenOfRange(lstart, lstop, lstep);
	if (ulen > (unsigned long)LONG_MAX)
		goto long_range;

	new_stop = lstart - lstep;
	new_start = (long)(new_stop + ulen * lstep);
	return fast_rangeIter(new_start, new_stop, -lstep, (long)ulen);

long_range:
	it = KAFOBJECT_NEW(LongRangeIterObject, &_kafLongRangeIterType_);
	if (it == nullptr)
		return nullptr;
	it->start = it->step = nullptr;

	/* start + (len - 1) * step */
	it->len = KAF_NEWREF(range->length);

	diff = kafNumber_subtract(it->len, _kafLong_getOne());
	if (!diff)
		goto create_failure;

	product = kafNumber_multiply(diff, range->step);
	KAF_DECREF(diff);
	if (!product)
		goto create_failure;

	sum = kafNumber_add(range->start, product);
	KAF_DECREF(product);
	it->start = sum;
	if (!it->start)
		goto create_failure;

	it->step = kafNumber_negative(range->step);
	if (!it->step)
		goto create_failure;

	return (KafObject*)it;

create_failure:
	KAF_DECREF(it);
	return nullptr;
}
