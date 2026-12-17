#include "kaf.h"
#include "Opcode.h"

#include "KafCore_Code.h"
#include "KafCore_Frame.h"
#include "KafCore_IndexPool.h"
#include "KafCore_InitConfig.h"
#include "KafCore_Object.h"
#include "KafCore_ObjectStack.h"
#include "KafCore_OpcodeUtils.h"
#include "KafCore_OpcodeMetaData.h"
#include "KafCore_Memory.h"
#include "KafCore_State.h"
#include "KafCore_SetObject.h"
#include "KafCore_Tuple.h"
#include "KafCore_UniqueID.h"


#define INITIAL_SPECIALIZED_CODE_SIZE 16 // 23


static const char* code_eventName(KafCodeEvent _event) { // 20
	switch (_event) {
	#define CASE(_op)                \
        case Kaf_Code_Event_##_op:         \
            return "Kaf_Code_Event_" #_op;
		KAF_FOREACH_CODE_EVENT(CASE)
		#undef CASE
	}
	KAF_UNREACHABLE();
}

static void notify_codeWatchers(KafCodeEvent _event, KafCodeObject* _co) { // 32
	KafInterpreter* interp = _kafInterpreter_get();
	uint8_t bits = interp->activeCodeWatchers;
	KafIntT i = 0;
	while (bits) {
		if (bits & 1) {
			KafCodeWatchCallback cb = interp->codeWatchers[i];
			if (cb(_event, _co) < 0) {
				//kafErr_formatUnraisable(
					//"Exception ignored in %s watcher callback for %R",
					//code_eventName(event), co);
			}
		}
		i++;
		bits >>= 1;
	}
}

//static KafIntT should_internString(KafObject* _o) { // 106
//	// The free-threaded build interns (and immortalizes) all string constants
//	return 1;
//}

static KafObject* intern_oneConstant(KafObject*); // 133

static KafIntT intern_strings(KafObject* _tuple) { // 137
	KafInterpreter* interp = _kafInterpreter_get();
	KafSizeT i{};

	for (i = KAFTUPLE_GET_SIZE(_tuple); --i >= 0; ) {
		KafObject* v = KAFTUPLE_GET_ITEM(_tuple, i);
		if (v == nullptr or !KAFUSTR_CHECKEXACT(v)) {
			kafErr_setString(_kafExcSystemError_,
				"تم العثور على نوع غير-نصي في خانة الشيفرة");
			return -1;
		}
		_kafUStr_internImmortal(interp, &KAFTUPLE_ITEMS(_tuple)[i]);
	}
	return 0;
}


static KafIntT intern_constants(KafObject* _tuple, KafIntT* _modified) { // 158
	KafInterpreter* interp = _kafInterpreter_get();
	for (KafSizeT i = KAFTUPLE_GET_SIZE(_tuple); --i >= 0; ) {
		KafObject* v = KAFTUPLE_GET_ITEM(_tuple, i);
		if (KAFUSTR_CHECKEXACT(v)) {
			//if (should_internString(v)) { //* kaf
			// The free-threaded build interns (and immortalizes) all string constants
			KafObject* w = v;
			_kafUStr_internMortal(interp, &v);
			if (w != v) {
				KAFTUPLE_SET_ITEM(_tuple, i, v);
				if (_modified) {
					*_modified = 1;
				}
			}
			//}
		}
		else if (KAFTUPLE_CHECKEXACT(v)) {
			if (intern_constants(v, nullptr) < 0) {
				return -1;
			}
		}
		else if (KAFFROZENSET_CHECKEXACT(v)) {
			KafObject* w = v;
			KafObject* tmp = kafSequence_tuple(v);
			if (tmp == nullptr) {
				return -1;
			}
			KafIntT tmpModified = 0;
			if (intern_constants(tmp, &tmpModified) < 0) {
				KAF_DECREF(tmp);
				return -1;
			}
			if (tmpModified) {
				v = kafFrozenSet_new(tmp);
				if (v == nullptr) {
					KAF_DECREF(tmp);
					return -1;
				}

				KAFTUPLE_SET_ITEM(_tuple, i, v);
				KAF_DECREF(w);
				if (_modified) {
					*_modified = 1;
				}
			}
			KAF_DECREF(tmp);
		}
		else if (KAFSLICE_CHECK(v)) {
			KafSliceObject* slice = (KafSliceObject*)v;
			KafObject* tmp = kafTuple_new(3);
			if (tmp == nullptr) {
				return -1;
			}
			KAFTUPLE_SET_ITEM(tmp, 0, KAF_NEWREF(slice->start));
			KAFTUPLE_SET_ITEM(tmp, 1, KAF_NEWREF(slice->stop));
			KAFTUPLE_SET_ITEM(tmp, 2, KAF_NEWREF(slice->step));
			KafIntT tmpModified = 0;
			if (intern_constants(tmp, &tmpModified) < 0) {
				KAF_DECREF(tmp);
				return -1;
			}
			if (tmpModified) {
				v = kafSlice_new(KAFTUPLE_GET_ITEM(tmp, 0),
					KAFTUPLE_GET_ITEM(tmp, 1),
					KAFTUPLE_GET_ITEM(tmp, 2));
				if (v == nullptr) {
					KAF_DECREF(tmp);
					return -1;
				}
				KAFTUPLE_SET_ITEM(_tuple, i, v);
				KAF_DECREF(slice);
				if (_modified) {
					*_modified = 1;
				}
			}
			KAF_DECREF(tmp);
		}

		// Intern non-string constants in the free-threaded build
		KafThreadImpl* thread = (KafThreadImpl*)_kafThread_get();
		if (!kaf_isImmortal(v) and !KAFCODE_CHECK(v) and
			!KAFUSTR_CHECKEXACT(v) and !thread->suppressCoConstImmortalization) {
			KafObject* interned = intern_oneConstant(v);
			if (interned == nullptr) {
				return -1;
			}
			else if (interned != v) {
				KAFTUPLE_SET_ITEM(_tuple, i, interned);
				KAF_SETREF(v, interned);
				if (_modified) {
					*_modified = 1;
				}
			}
		}
	}
	return 0;
}



static KafIntT init_coCached(KafCodeObject* _self) { // 307
	if (_self->cached == nullptr) {
		_self->cached = ((KafCoCached*)kafMem_dataAlloc(sizeof(KafCoCached))); //* kaf
		if (_self->cached == nullptr) {
			//kafErr_noMemory();
			return -1;
		}
		_self->cached->code = nullptr;
		_self->cached->cellVars = nullptr;
		_self->cached->freeVars = nullptr;
		_self->cached->varNames = nullptr;
	}
	return 0;

}


void kafSet_localsPlusInfo(KafIntT _offset, KafObject* _name,
	KafLocalsKind _kind, KafObject* _names, KafObject* _kinds) { // 327
	KAFTUPLE_SET_ITEM(_names, _offset, KAF_NEWREF(_name));
	_kafLocals_setKind(_kinds, _offset, _kind);
}

static void get_localsPlusCounts(KafObject* _names, KafObject* _kinds,
	KafIntT* pnlocals, KafIntT* pncellvars,
	KafIntT* pnfreevars) { // 335
	KafIntT nlocals = 0;
	KafIntT ncellvars = 0;
	KafIntT nfreevars = 0;
	KafSizeT nlocalsplus = KAFTUPLE_GET_SIZE(_names);
	for (KafIntT i = 0; i < nlocalsplus; i++) {
		KafLocalsKind kind = _kafLocals_getKind(_kinds, i);
		if (kind & CO_FAST_LOCAL) {
			nlocals += 1;
			if (kind & CO_FAST_CELL) {
				ncellvars += 1;
			}
		}
		else if (kind & CO_FAST_CELL) {
			ncellvars += 1;
		}
		else if (kind & CO_FAST_FREE) {
			nfreevars += 1;
		}
	}
	if (pnlocals != nullptr) {
		*pnlocals = nlocals;
	}
	if (pncellvars != nullptr) {
		*pncellvars = ncellvars;
	}
	if (pnfreevars != nullptr) {
		*pnfreevars = nfreevars;
	}
}






KafIntT _kafCode_validate(KafCodeConstructor* _con) { // 392
	/* Check argument types */
	if (_con->argCount < _con->posOnlyArgCount or _con->posOnlyArgCount < 0 or
		_con->kwOnlyArgCount < 0 or
		_con->stackSize < 0 or _con->flags < 0 or
		_con->code == nullptr or !KAFBYTES_CHECK(_con->code) or
		_con->consts == nullptr or !KAFTUPLE_CHECK(_con->consts) or
		_con->names == nullptr or !KAFTUPLE_CHECK(_con->names) or
		_con->localsPlusNames == nullptr or !KAFTUPLE_CHECK(_con->localsPlusNames) or
		_con->localsPlusKinds == nullptr or !KAFBYTES_CHECK(_con->localsPlusKinds) or
		KAFTUPLE_GET_SIZE(_con->localsPlusNames)
		!= KAFBYTES_GET_SIZE(_con->localsPlusKinds) or
		_con->name == nullptr or !KAFUSTR_CHECK(_con->name) or
		_con->qualname == nullptr or !KAFUSTR_CHECK(_con->qualname) or
		_con->filename == nullptr or !KAFUSTR_CHECK(_con->filename) or
		_con->lineTable == nullptr or !KAFBYTES_CHECK(_con->lineTable) or
		_con->exceptionTable == nullptr or !KAFBYTES_CHECK(_con->exceptionTable)
		) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}

	if (KAFBYTES_GET_SIZE(_con->code) > INT_MAX) {
		kafErr_setString(_kafExcOverflowError_,
			"شيفرة: حجم الشيفرة أكبر من قيمة INT_MAX");
		return -1;
	}
	if (KAFBYTES_GET_SIZE(_con->code) % sizeof(KafCodeUnit) != 0 or
		!KAF_IS_ALIGNED(KAFBYTES_AS_STRING(_con->code), sizeof(KafCodeUnit))
		) {
		//kafErr_setString(_kafExcValueError_, "code: co_code is malformed");
		return -1;
	}

	KafIntT nlocals{};
	get_localsPlusCounts(_con->localsPlusNames, _con->localsPlusKinds,
		&nlocals, nullptr, nullptr);
	KafIntT nplainlocals = nlocals -
		_con->argCount -
		_con->kwOnlyArgCount -
		((_con->flags & CO_VARARGS) != 0) -
		((_con->flags & CO_VARKEYWORDS) != 0);
	if (nplainlocals < 0) {
		//kafErr_setString(_kafExcValueError_, "code: varnames is too small");
		return -1;
	}

	return 0;
}

extern void _kafCode_quicken(KafCodeUnit*, KafSizeT, KafObject*, KafIntT); // 449
static KafCodeArray* _kafCodeArray_new(KafSizeT); // 453


static KafIntT init_code(KafCodeObject* _co, KafCodeConstructor* _con) { // 452
	KafIntT nlocalsplus = (KafIntT)KAFTUPLE_GET_SIZE(_con->localsPlusNames);
	KafIntT nlocals, ncellvars, nfreevars;
	get_localsPlusCounts(_con->localsPlusNames, _con->localsPlusKinds,
		&nlocals, &ncellvars, &nfreevars);
	if (_con->stackSize == 0) {
		_con->stackSize = 1;
	}

	KafInterpreter* interp = _kafInterpreter_get();
	_co->filename = KAF_NEWREF(_con->filename);
	_co->name = KAF_NEWREF(_con->name);
	_co->qualname = KAF_NEWREF(_con->qualname);
	_kafUStr_internMortal(interp, &_co->filename);
	_kafUStr_internMortal(interp, &_co->name);
	_kafUStr_internMortal(interp, &_co->qualname);
	_co->flags = _con->flags;

	_co->firstLineno = _con->firstLineno;
	_co->lineTable = KAF_NEWREF(_con->lineTable);

	_co->consts = KAF_NEWREF(_con->consts);
	_co->names = KAF_NEWREF(_con->names);

	_co->localsPlusNames = KAF_NEWREF(_con->localsPlusNames);
	_co->localsPlusKinds = KAF_NEWREF(_con->localsPlusKinds);

	_co->argCount = _con->argCount;
	_co->posOnlyArgCount = _con->posOnlyArgCount;
	_co->kwOnlyArgCount = _con->kwOnlyArgCount;

	_co->stackSize = _con->stackSize;

	_co->exceptiontable = KAF_NEWREF(_con->exceptionTable);

	/* derived values */
	_co->nLocalsPlus = nlocalsplus;
	_co->nLocals = nlocals;
	_co->frameSize = nlocalsplus + _con->stackSize + FRAME_SPECIALS_SIZE;
	_co->nCellVars = ncellvars;
	_co->nFreeVars = nfreevars;
	KAFMUTEX_LOCK(&interp->funcState.mutex);
	_co->version = interp->funcState.nextVersion;
	if (interp->funcState.nextVersion != 0) {
		interp->funcState.nextVersion++;
	}
	KAFMUTEX_UNLOCK(&interp->funcState.mutex);
	//_co->monitoring = nullptr;
	//_co->instrumentationVersion = 0;
	/* not set */
	_co->weakRefList = nullptr;
	_co->extra = nullptr;
	_co->cached = nullptr;
	_co->executors = nullptr;

	memcpy(KAFCODE_CODE(_co), KAFBYTES_AS_STRING(_con->code),
		KAFBYTES_GET_SIZE(_con->code));
	_co->coTlbc = _kafCodeArray_new(INITIAL_SPECIALIZED_CODE_SIZE);
	if (_co->coTlbc == nullptr) {
		return -1;
	}
	_co->coTlbc->entries[0] = _co->codeAdaptive;
	KafIntT entryPoint = 0;
	while (entryPoint < KAF_SIZE(_co) and
		KAFCODE_CODE(_co)[entryPoint].op.code != RESUME) {
		entryPoint++;
	}
	_co->firstTraceable = entryPoint;
	_kafCode_quicken(KAFCODE_CODE(_co), KAF_SIZE(_co), _co->consts,
		interp->config.tlbcEnabled);
	notify_codeWatchers(KafCodeEvent::Kaf_Code_Event_Create, _co);

	return 0;
}


static KafIntT scan_varint(const uint8_t* ptr) { // 525
	unsigned int read = *ptr++;
	unsigned int val = read & 63;
	unsigned int shift = 0;
	while (read & 64) {
		read = *ptr++;
		shift += 6;
		val |= (read & 63) << shift;
	}
	return val;
}

static KafIntT scan_signedVarint(const uint8_t* ptr) { // 539
	unsigned int uval = scan_varint(ptr);
	if (uval & 1) {
		return -(int)(uval >> 1);
	}
	else {
		return uval >> 1;
	}
}

static KafIntT get_lineDelta(const uint8_t* _ptr) { // 551
	KafIntT code = ((*_ptr) >> 3) & 15;
	switch (code) {
	case KafCodeLocationInfoKind::KafCode_Location_Info_None:
		return 0;
	case KafCodeLocationInfoKind::KafCode_Location_Info_No_Columns:
	case KafCodeLocationInfoKind::KafCode_Location_Info_Long:
		return scan_signedVarint(_ptr + 1);
	case KafCodeLocationInfoKind::KafCode_Location_Info_One_Line0:
		return 0;
	case KafCodeLocationInfoKind::KafCode_Location_Info_One_Line1:
		return 1;
	case KafCodeLocationInfoKind::KafCode_Location_Info_One_Line2:
		return 2;
	default:
		/* Same line */
		return 0;
	}
}



static KafIntT intern_codeConstants(KafCodeConstructor* _con) { // 616
	KafInterpreter* interp = _kafInterpreter_get();
	KafCodeState* state = &interp->codeState;
	KAFMUTEX_LOCK(&state->mutex);
	if (intern_strings(_con->names) < 0) {
		goto error;
	}
	if (intern_constants(_con->consts, nullptr) < 0) {
		goto error;
	}
	if (intern_strings(_con->localsPlusNames) < 0) {
		goto error;
	}
	KAFMUTEX_UNLOCK(&state->mutex);
	return 0;

error:
	KAFMUTEX_UNLOCK(&state->mutex);
	return -1;
}


KafCodeObject* kafCode_new(KafCodeConstructor* _con) { // 647
	if (intern_codeConstants(_con) < 0) {
		return nullptr;
	}

	KafObject* replacementLocations = nullptr;

	//if (!_kaf_getConfig()->codeDebugRanges) {
	//	replacementLocations = remove_columnInfo(_con->lineTable);
	//	if (replacementLocations == nullptr) {
	//		return nullptr;
	//	}
	//	_con->lineTable = replacementLocations;
	//}

	KafSizeT size = KAFBYTES_GET_SIZE(_con->code) / sizeof(KafCodeUnit);
	KafCodeObject* co{};
	co = KAFOBJECT_GC_NEWVAR(KafCodeObject, &_kafCodeType_, size);
	if (co == nullptr) {
		KAF_XDECREF(replacementLocations);
		//kafErr_noMemory();
		return nullptr;
	}

	if (init_code(co, _con) < 0) {
		KAF_DECREF(co);
		return nullptr;
	}

	co->uniqueID = _kafObject_assignUniqueId((KafObject*)co);	KAFOBJECT_GC_TRACK(co);
	KAF_XDECREF(replacementLocations);
	return co;
}









KafIntT kafCode_addr2Line(KafCodeObject* co, KafIntT addrq) { // 941
	if (addrq < 0) {
		return co->firstLineno;
	}
	KafCodeAddressRange bounds{};
	_kafCode_initAddressRange(co, &bounds);
	return _kafCode_checkLineNumber(addrq, &bounds);
}

void _kafLineTable_initAddressRange(const char* linetable, KafSizeT length,
	KafIntT firstlineno, KafCodeAddressRange* range) { // 953
	range->opaque.loNext = (const uint8_t*)linetable;
	range->opaque.limit = range->opaque.loNext + length;
	range->start = -1;
	range->end = 0;
	range->opaque.computedLine = firstlineno;
	range->line = -1;
}

KafIntT _kafCode_initAddressRange(KafCodeObject* co,
	KafCodeAddressRange* bounds) { // 964
	const char* linetable = KAFBYTES_AS_STRING(co->lineTable);
	KafSizeT length = KAFBYTES_GET_SIZE(co->lineTable);
	_kafLineTable_initAddressRange(linetable, length, co->firstLineno, bounds);
	return bounds->line;
}


KafIntT _kafCode_checkLineNumber(KafIntT lasti,
	KafCodeAddressRange* bounds) { // 976
	while (bounds->end <= lasti) {
		if (!_kafLineTable_nextAddressRange(bounds)) {
			return -1;
		}
	}
	while (bounds->start > lasti) {
		if (!_kafLineTable_previousAddressRange(bounds)) {
			return -1;
		}
	}
	return bounds->line;
}


static KafIntT is_noLineMarker(uint8_t b) { // 992
	return (b >> 3) == 0x1f;
}

static KafIntT next_codeDelta(KafCodeAddressRange* bounds) { // 1005
	return (((*bounds->opaque.loNext) & 7) + 1) * sizeof(KafCodeUnit);
}


static KafIntT previous_codeDelta(KafCodeAddressRange* bounds) { // 1012
	if (bounds->start == 0) {
		return 1;
	}
	const uint8_t* ptr = bounds->opaque.loNext - 1;
	while (((*ptr) & 128) == 0) {
		ptr--;
	}
	return (((*ptr) & 7) + 1) * sizeof(KafCodeUnit);
}

static void retreat(KafCodeAddressRange* bounds) { // 1059
	do {
		bounds->opaque.loNext--;
	}
	while (((*bounds->opaque.loNext) & 128) == 0);
	bounds->opaque.computedLine -= get_lineDelta(bounds->opaque.loNext);
	bounds->end = bounds->start;
	bounds->start -= previous_codeDelta(bounds);
	if (is_noLineMarker(bounds->opaque.loNext[-1])) {
		bounds->line = -1;
	}
	else {
		bounds->line = bounds->opaque.computedLine;
	}
}

static void advance(KafCodeAddressRange* bounds) { // 1079
	bounds->opaque.computedLine += get_lineDelta(bounds->opaque.loNext);
	if (is_noLineMarker(*bounds->opaque.loNext)) {
		bounds->line = -1;
	}
	else {
		bounds->line = bounds->opaque.computedLine;
	}
	bounds->start = bounds->end;
	bounds->end += next_codeDelta(bounds);
	do {
		bounds->opaque.loNext++;
	}
	while (bounds->opaque.loNext < bounds->opaque.limit &&
		((*bounds->opaque.loNext) & 128) == 0);
}

static inline KafIntT at_end(KafCodeAddressRange* bounds) { // 1174
	return bounds->opaque.loNext >= bounds->opaque.limit;
}

KafIntT _kafLineTable_previousAddressRange(KafCodeAddressRange* range) { // 1179
	if (range->start <= 0) {
		return 0;
	}
	retreat(range);
	return 1;
}

KafIntT _kafLineTable_nextAddressRange(KafCodeAddressRange* range) { // 1190
	if (at_end(range)) {
		return 0;
	}
	advance(range);
	return 1;
}







static void deopt_code(KafCodeObject* _code, KafCodeUnit* _instructions) { // 1634
	KafSizeT len = KAF_SIZE(_code);
	for (KafIntT i = 0; i < len; i++) {
		KafCodeUnit inst = _kaf_getBaseCodeUnit(_code, i);
		KafIntT caches = _kafOpcodeCaches_[inst.op.code];
		_instructions[i] = inst;
		for (KafIntT j = 1; j <= caches; j++) {
			_instructions[i + j].cache = 0;
		}
		i += caches;
	}
}

KafObject* _kafCode_getCode(KafCodeObject* _co) { // 1650
	if (init_coCached(_co)) {
		return nullptr;
	}
	if (_co->cached->code != nullptr) {
		return KAF_NEWREF(_co->cached->code);
	}
	KafObject* code = kafBytes_fromStringAndSize((const char*)KAFCODE_CODE(_co),
		KAFCODE_NBYTES(_co));
	if (code == nullptr) {
		return nullptr;
	}
	deopt_code(_co, (KafCodeUnit*)KAFBYTES_AS_STRING(code));
	_co->cached->code = KAF_NEWREF(code);
	return code;
}









KafTypeObject _kafCodeType_ = { // 2292
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "شفرة",
	.basicSize = offsetof(KafCodeObject, codeAdaptive),
	.itemSize = sizeof(KafCodeUnit),


	.getAttro = kafObject_genericGetAttr,

	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
};


KafObject* _kafCode_constantKey(KafObject* _op) { // 2331
	KafObject* key_{};

	if (_op == KAF_NONE or _op == KAF_ELLIPSIS
		or KAFLONG_CHECKEXACT(_op)
		or KAFUSTR_CHECKEXACT(_op)
		or KAFCODE_CHECK(_op)) {
		key_ = KAF_NEWREF(_op);
	}
	else if (KAFBOOL_CHECK(_op) or KAFBYTES_CHECKEXACT(_op)) {
		key_ = kafTuple_pack(2, KAF_TYPE(_op), _op);
	}
	else if (KAFFLOAT_CHECKEXACT(_op)) {
		double d_ = KAFFLOAT_AS_DOUBLE(_op);
		if (d_ == 0.0 and copysign(1.0, d_) < 0.0)
			key_ = kafTuple_pack(3, KAF_TYPE(_op), _op, KAF_NONE);
		else
			key_ = kafTuple_pack(2, KAF_TYPE(_op), _op);
	}
	else if (KAFCOMPLEX_CHECKEXACT(_op)) {
		KafComplex z_{};
		KafIntT realNegZero{}, imagNegZero{};
		z_ = kafComplex_asCComplex(_op);
		realNegZero = z_.real == 0.0 and copysign(1.0, z_.real) < 0.0;
		imagNegZero = z_.imag == 0.0 and copysign(1.0, z_.imag) < 0.0;
		if (realNegZero and imagNegZero) {
			key_ = kafTuple_pack(3, KAF_TYPE(_op), _op, KAF_TRUE);
		}
		else if (imagNegZero) {
			key_ = kafTuple_pack(3, KAF_TYPE(_op), _op, KAF_FALSE);
		}
		else if (realNegZero) {
			key_ = kafTuple_pack(3, KAF_TYPE(_op), _op, KAF_NONE);
		}
		else {
			key_ = kafTuple_pack(2, KAF_TYPE(_op), _op);
		}
	}
	else if (KAFTUPLE_CHECKEXACT(_op)) {
		KafSizeT i_{}, len_{};
		KafObject* tuple{};

		len_ = KAFTUPLE_GET_SIZE(_op);
		tuple = kafTuple_new(len_);
		if (tuple == nullptr)
			return nullptr;

		for (i_ = 0; i_ < len_; i_++) {
			KafObject* item{}, * itemKey{};

			item = KAFTUPLE_GET_ITEM(_op, i_);
			itemKey = _kafCode_constantKey(item);
			if (itemKey == nullptr) {
				KAF_DECREF(tuple);
				return nullptr;
			}

			KAFTUPLE_SET_ITEM(tuple, i_, itemKey);
		}

		key_ = kafTuple_pack(2, tuple, _op);
		KAF_DECREF(tuple);
	}
	else if (KAFFROZENSET_CHECKEXACT(_op)) {
		KafSizeT pos_ = 0;
		KafObject* item{};
		KafHashT hash{};
		KafSizeT i_{}, len_{};
		KafObject* tuple{}, * set_{};

		len_ = KAFSET_GET_SIZE(_op);
		tuple = kafTuple_new(len_);
		if (tuple == nullptr)
			return nullptr;

		i_ = 0;
		while (_kafSet_nextEntry(_op, &pos_, &item, &hash)) {
			KafObject* itemKey{};

			itemKey = _kafCode_constantKey(item);
			if (itemKey == nullptr) {
				KAF_DECREF(tuple);
				return nullptr;
			}
			KAFTUPLE_SET_ITEM(tuple, i_, itemKey);
			i_++;
		}
		set_ = kafFrozenSet_new(tuple);
		KAF_DECREF(tuple);
		if (set_ == nullptr)
			return nullptr;

		key_ = kafTuple_pack(2, set_, _op);
		KAF_DECREF(set_);
		return key_;
	}
	else if (KAFSLICE_CHECK(_op)) {
		KafSliceObject *slice = (KafSliceObject*)_op;
		KafObject *start_key = nullptr;
		KafObject *stop_key = nullptr;
		KafObject *step_key = nullptr;
		key_ = nullptr;

		start_key = _kafCode_constantKey(slice->start);
		if (start_key == nullptr) {
			goto slice_exit;
		}

		stop_key = _kafCode_constantKey(slice->stop);
		if (stop_key == nullptr) {
			goto slice_exit;
		}

		step_key = _kafCode_constantKey(slice->step);
		if (step_key == nullptr) {
			goto slice_exit;
		}

		KafObject* sliceKey; sliceKey = kafSlice_new(start_key, stop_key, step_key);
		if (sliceKey == nullptr) {
			goto slice_exit;
		}

		key_ = kafTuple_pack(2, sliceKey, _op);
		KAF_DECREF(sliceKey);
slice_exit:
		KAF_XDECREF(start_key);
		KAF_XDECREF(stop_key);
		KAF_XDECREF(step_key);
	}
	else {
		KafObject* objID = kafLong_fromVoidPtr(_op);
		if (objID == nullptr)
			return nullptr;

		key_ = kafTuple_pack(2, objID, _op);
		KAF_DECREF(objID);
	}
	return key_;
}




static KafObject* intern_oneConstant(KafObject* _op) { // 2461
	KafInterpreter* interp = _kafInterpreter_get();
	KafHashTableT* consts = interp->codeState.constants;
	KafHashTableEntryT* entry = _kafHashTable_getEntry(consts, _op);
	if (entry == nullptr) {
		if (_kafHashTable_set(consts, _op, _op) != 0) {
			return nullptr;
		}


		_kaf_setImmortal(_op);
		return _op;
	}
	return (KafObject*)entry->value;
}

static KafIntT compare_constants(const void* _key1, const void* _key2) { // 2491
	KafObject* op1 = (KafObject*)_key1;
	KafObject* op2 = (KafObject*)_key2;
	if (op1 == op2) {
		return 1;
	}
	if (KAF_TYPE(op1) != KAF_TYPE(op2)) {
		return 0;
	}

	if (KAFTUPLE_CHECKEXACT(op1)) {
		KafSizeT size = KAFTUPLE_GET_SIZE(op1);
		if (size != KAFTUPLE_GET_SIZE(op2)) {
			return 0;
		}
		for (KafSizeT i = 0; i < size; i++) {
			if (KAFTUPLE_GET_ITEM(op1, i) != KAFTUPLE_GET_ITEM(op2, i)) {
				return 0;
			}
		}
		return 1;
	}
	else if (KAFFROZENSET_CHECKEXACT(op1)) {
		if (KAFSET_GET_SIZE(op1) != KAFSET_GET_SIZE(op2)) {
			return 0;
		}
		KafSizeT pos1 = 0, pos2 = 0;
		KafObject* obj1{}, * obj2{};
		KafHashT hash1{}, hash2{};
		while ((_kafSet_nextEntry(op1, &pos1, &obj1, &hash1)) and
			(_kafSet_nextEntry(op2, &pos2, &obj2, &hash2))) {
			if (obj1 != obj2) {
				return 0;
			}
		}
		return 1;
	}
	else if (KAFSLICE_CHECK(op1)) {
		KafSliceObject* s1 = (KafSliceObject*)op1;
		KafSliceObject* s2 = (KafSliceObject*)op2;
		return (s1->start == s2->start and
			s1->stop == s2->stop and
			s1->step == s2->step);
	}
	else if (KAFBYTES_CHECKEXACT(op1) or KAFLONG_CHECKEXACT(op1)) {
		return kafObject_richCompareBool(op1, op2, KAF_EQ);
	}
	else if (KAFFLOAT_CHECKEXACT(op1)) {
		// Ensure that, for example, +0.0 and -0.0 are distinct
		double f1 = KAFFLOAT_AS_DOUBLE(op1);
		double f2 = KAFFLOAT_AS_DOUBLE(op2);
		return memcmp(&f1, &f2, sizeof(double)) == 0;
	}
	else if (KAFCOMPLEX_CHECKEXACT(op1)) {
		KafComplex c1 = ((KafComplexObject*)op1)->cVal;
		KafComplex c2 = ((KafComplexObject*)op2)->cVal;
		return memcmp(&c1, &c2, sizeof(KafComplex)) == 0;
	}
	//kaf_fatalErrorFormat("unexpected type in compare_constants: %s",
	//	KAF_TYPE(op1)->name);
	return 0;
}

static KafUHashT hash_const(const void* _key) { // 2557
	KafObject* op = (KafObject*)_key;
	if (KAFSLICE_CHECK(op)) {
		KafSliceObject* s = (KafSliceObject*)op;
		KafObject* data[3] = { s->start, s->stop, s->step };
		return kaf_hashBuffer(&data, sizeof(data));
	}
	else if (KAFTUPLE_CHECKEXACT(op)) {
		KafSizeT size = KAFTUPLE_GET_SIZE(op);
		KafObject** data = KAFTUPLE_ITEMS(op);
		return kaf_hashBuffer(data, sizeof(KafObject*) * size);
	}
	KafHashT h = kafObject_hash(op);
	if (h == -1) {
		//kaf_fatalError("code: hash failed");
	}
	return (KafUHashT)h;
}



static void destroy_key(void* _key) { // 2604
	KAF_CLEARIMMORTAL(_key);
}



KafStatus kafCode_init(KafInterpreter* _interp) { // 2611
	KafCodeState* state = &_interp->codeState;
	state->constants = _kafHashTable_newFull(&hash_const, &compare_constants,
		&destroy_key, nullptr, nullptr);
	if (state->constants == nullptr) {
		return KAFSTATUS_NO_MEMORY();
	}
	return KAFSTATUS_OK();
}




// Thread-local bytecode (TLBC)
//
// Each thread specializes a thread-local copy of the bytecode, created on the
// first RESUME, in free-threaded builds. All copies of the bytecode for a code
// object are stored in the `coTlbc` array. Threads reserve a globally unique
// index identifying its copy of the bytecode in all `coTlbc` arrays at thread
// creation and release the index at thread destruction. The first entry in
// every `coTlbc` array always points to the "main" copy of the bytecode that
// is stored at the end of the code object. This ensures that no bytecode is
// copied for programs that do not use threads.
//
// Concurrent modifications to the bytecode made by the specializing
// interpreter and instrumentation use atomics, with specialization taking care
// not to overwrite an instruction that was instrumented concurrently.

int32_t _kaf_reserveTLBCIndex(KafInterpreter* _interp) { // 2715
	if (_interp->config.tlbcEnabled) {
		return _kafIndexPool_allocIndex(&_interp->tlbcIndices);
	}
	// All threads share the main copy of the bytecode when TLBC is disabled
	return 0;
}

void _kaf_clearTLBCIndex(KafThreadImpl* _thread) {
	KafInterpreter* interp = ((KafThread*)_thread)->interpreter;
	if (interp->config.tlbcEnabled) {
		_kafIndexPool_freeIndex(&interp->tlbcIndices, _thread->tlbcIndex);
	}
}

static KafCodeArray* _kafCodeArray_new(KafSizeT _size) {
	KafCodeArray* arr = (KafCodeArray*)kafMem_dataAlloc(offsetof(KafCodeArray, entries) + sizeof(void *) * _size);
	if (arr == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	arr->size = _size;
	return arr;
}

static void copy_code(KafCodeUnit* _dst, KafCodeObject* _co) { // 2747
	KafIntT code_len = (KafIntT)KAF_SIZE(_co);
	for (KafIntT i = 0; i < code_len; i += _kafInstruction_getLength(_co, i)) {
		_dst[i] = _kaf_getBaseCodeUnit(_co, i);
	}
	_kafCode_quicken(_dst, code_len, _co->consts, 1);
}

static KafSizeT getPow2_greater(KafSizeT _initial,
	KafSizeT _limit) {
	// initial must be a power of two
	KafSizeT res = _initial;
	while (res and res < _limit) {
		res <<= 1;
	}
	return res;
}

static KafCodeUnit* createTlbc_lockHeld(KafCodeObject* co,
	KafSizeT idx) {
	KafCodeArray *tlbc = co->coTlbc;
	if (idx >= tlbc->size) {
		KafSizeT new_size = getPow2_greater(tlbc->size, idx + 1);
		if (!new_size) {
			//kafErr_noMemory();
			return nullptr;
		}
		KafCodeArray* newTlbc = _kafCodeArray_new(new_size);
		if (newTlbc == nullptr) {
			return nullptr;
		}
		memcpy(newTlbc->entries, tlbc->entries, tlbc->size * sizeof(void *));
		kafAtomic_storePtrRelease(&co->coTlbc, newTlbc);
		_kafMem_freeDelayed(tlbc);
		tlbc = newTlbc;
	}
	char* bc = (char*)kafMem_dataAlloc(KAFCODE_NBYTES(co));
	if (bc == nullptr) {
		//kafErr_noMemory();
		return nullptr;
	}
	copy_code((KafCodeUnit *) bc, co);
	tlbc->entries[idx] = bc;
	return (KafCodeUnit *) bc;
}

static KafCodeUnit* getTlbc_lockHeld(KafCodeObject* _co) {
	KafCodeArray *tlbc = _co->coTlbc;
	KafThreadImpl* tstate = (KafThreadImpl*)kafThread_get();
	int32_t idx = tstate->tlbcIndex;
	if (idx < tlbc->size and tlbc->entries[idx] != nullptr) {
		return (KafCodeUnit *)tlbc->entries[idx];
	}
	return createTlbc_lockHeld(_co, idx);
}

KafCodeUnit* _kafCode_getTLBC(KafCodeObject* _co) {
	KafCodeUnit* result{};
	KAF_BEGIN_CRITICAL_SECTION(_co);
	result = getTlbc_lockHeld(_co);
	KAF_END_CRITICAL_SECTION();
	return result;
}

class FlagSet {
public:
	uint8_t* flags{};
	KafSizeT size{};
};

static inline KafIntT flag_isSet(FlagSet* flags, KafSizeT idx) {
	return (idx < flags->size) and flags->flags[idx];
}

// Set the flag for each tlbc index in use
static KafIntT getIndices_inUse(KafInterpreter* interp,
	FlagSet* _inUse) {
	int32_t max_index = 0;
	for (KafThread* p = interp->threads.head; p != nullptr; p = p->next) {
		int32_t idx = ((KafThreadImpl*) p)->tlbcIndex;
		if (idx > max_index) {
			max_index = idx;
		}
	}
	_inUse->size = (size_t) max_index + 1;
	_inUse->flags = (uint8_t*)kafMem_dataAlloc(_inUse->size * sizeof(*_inUse->flags));
	if (_inUse->flags == nullptr) {
		return -1;
	}
	for (KafThread* p = interp->threads.head; p != nullptr; p = p->next) {
		_inUse->flags[((KafThreadImpl*)p)->tlbcIndex] = 1;
	}
	return 0;
}

class GetCodeArgs {
public:
	KafObjectStack codeObjs{};
	FlagSet indicesInUse{};
	KafIntT err{};
};

static void clear_getCodeArgs(GetCodeArgs* args) {
	if (args->indicesInUse.flags != nullptr) {
		kafMem_dataFree(args->indicesInUse.flags);
		args->indicesInUse.flags = nullptr;
	}
	_kafObjectStack_clear(&args->codeObjs);
}

static inline KafIntT is_bytecodeUnused(KafCodeArray* _tlbc, KafSizeT _idx,
	FlagSet* _indicesInUse) {
	return _tlbc->entries[_idx] != nullptr and !flag_isSet(_indicesInUse, _idx);
}

static KafIntT getCode_withUnusedTlbc(KafObject* obj,
	GetCodeArgs *args) {
	if (!KAFCODE_CHECK(obj)) {
		return 1;
	}
	KafCodeObject* co = (KafCodeObject*) obj;
	KafCodeArray *tlbc = co->coTlbc;
	// The first index always points at the main copy of the bytecode embedded
	// in the code object.
	for (KafSizeT i = 1; i < tlbc->size; i++) {
		if (is_bytecodeUnused(tlbc, i, &args->indicesInUse)) {
			if (_kafObjectStack_push(&args->codeObjs, obj) < 0) {
				args->err = -1;
				return 0;
			}
			return 1;
		}
	}
	return 1;
}

static void free_unusedBytecode(KafCodeObject* _co,
	FlagSet* _indicesInUse) {
	KafCodeArray *tlbc = _co->coTlbc;
	// The first index always points at the main copy of the bytecode embedded
	// in the code object.
	for (KafSizeT i = 1; i < tlbc->size; i++) {
		if (is_bytecodeUnused(tlbc, i, _indicesInUse)) {
			kafMem_dataFree(tlbc->entries[i]);
			tlbc->entries[i] = nullptr;
		}
	}
}

KafIntT _kaf_clearUnusedTLBC(KafInterpreter* _interp) {
	GetCodeArgs args = {
		.codeObjs = {nullptr},
		.indicesInUse = {nullptr, 0},
		.err = 0,
	};
	_kafEval_stopTheWorld(_interp);
	// Collect in-use tlbc indices
	if (getIndices_inUse(_interp, &args.indicesInUse) < 0) {
		goto err;
	}
	// Collect code objects that have bytecode not in use by any thread
	//_kafGC_visitObjectsWorldStopped(
	//	_interp, (GCVisitObjectsT)getCode_withUnusedTlbc, &args);
	if (args.err < 0) {
		goto err;
	}
	// Free unused bytecode. This must happen outside of gc_visitHeaps; it is
	// unsafe to allocate or free any mimalloc managed memory when it's
	// running.
	KafObject* obj; obj = nullptr;
	while ((obj = _kafObjectStack_pop(&args.codeObjs)) != nullptr) {
		free_unusedBytecode((KafCodeObject*)obj, &args.indicesInUse);
	}
	_kafEval_startTheWorld(_interp);
	clear_getCodeArgs(&args);
	return 0;

err:
	_kafEval_startTheWorld(_interp);
	clear_getCodeArgs(&args);
	//kafErr_noMemory();
	return -1;
}










