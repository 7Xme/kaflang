#include "kaf.h"

#include "KafCore_Code.h"
#include "KafCore_Compile.h"
#include "KafCore_InstructionSequence.h"
#include "KafCore_OpcodeUtils.h"
#include "KafCore_OpcodeMetaData.h"
#include "KafCore_SymTable.h"


 // 12
#define DEFAULT_CODE_SIZE 128
#define DEFAULT_LNOTAB_SIZE 16
#define DEFAULT_CNOTAB_SIZE 32


 // 16
#undef SUCCESS
#undef ERROR
#define SUCCESS 0
#define ERROR -1

#define RETURN_IF_ERROR(X)  \
    if ((X) < 0) {          \
        return ERROR;       \
    }

 // 26
typedef KafSourceLocation Location;
typedef KafInstruction Instruction;
typedef KafInstructionSequence InstrSequence;


static inline bool same_location(Location _a, Location _b) { // 30
	return _a.lineNo == _b.lineNo and
		_a.endLineNo == _b.endLineNo and
		_a.colOffset == _b.colOffset and
		_a.endColOffset == _b.endColOffset;
}


static KafIntT instr_size(Instruction * _instr) { // 39
	KafIntT opcode = _instr->opcode;
	KafIntT oparg = _instr->oparg;
	KafIntT extended_args = (0xFFFFFF < oparg) + (0xFFFF < oparg) + (0xFF < oparg);
	KafIntT caches = _kafOpcodeCaches_[opcode];
	return extended_args + 1 + caches;
}

class KafAssembler { // 51
public:
	KafObject* bytecode{};
	KafIntT offset{};         
	KafObject* exceptTable{}; 
	KafIntT exceptTableOff{};
	/* Location Info */
	KafIntT lineno{};
	KafObject* lineTable{};
	KafIntT locationOff{};
};




static KafIntT assemble_init(KafAssembler* _a, KafIntT _firstLineno) { // 62
	memset(_a, 0, sizeof(KafAssembler));
	_a->lineno = _firstLineno;
	_a->lineTable = nullptr;
	_a->locationOff = 0;
	_a->exceptTable = nullptr;
	_a->bytecode = kafBytes_fromStringAndSize(nullptr, DEFAULT_CODE_SIZE);
	if (_a->bytecode == nullptr) {
		goto error;
	}
	_a->lineTable = kafBytes_fromStringAndSize(nullptr, DEFAULT_CNOTAB_SIZE);
	if (_a->lineTable == nullptr) {
		goto error;
	}
	_a->exceptTable = kafBytes_fromStringAndSize(nullptr, DEFAULT_LNOTAB_SIZE);
	if (_a->exceptTable == nullptr) {
		goto error;
	}
	return SUCCESS;
error:
	KAF_XDECREF(_a->bytecode);
	KAF_XDECREF(_a->lineTable);
	KAF_XDECREF(_a->exceptTable);
	return ERROR;
}




static void assemble_free(KafAssembler* _a) { // 90
	KAF_XDECREF(_a->bytecode);
	KAF_XDECREF(_a->lineTable);
	KAF_XDECREF(_a->exceptTable);
}


static inline void write_exceptByte(KafAssembler* _a, KafIntT _byte) { // 99
	unsigned char* p_ = (unsigned char*)KAFBYTES_AS_STRING(_a->exceptTable);
	p_[_a->exceptTableOff++] = _byte;
}

#define CONTINUATION_BIT 64 // 104

static void assemble_emitExceptionTableItem(KafAssembler* _a, KafIntT _value, KafIntT _msb) { // 107
	if (_value >= 1 << 24) {
		write_exceptByte(_a, (_value >> 24) | CONTINUATION_BIT | _msb);
		_msb = 0;
	}
	if (_value >= 1 << 18) {
		write_exceptByte(_a, ((_value >> 18) & 0x3f) | CONTINUATION_BIT | _msb);
		_msb = 0;
	}
	if (_value >= 1 << 12) {
		write_exceptByte(_a, ((_value >> 12) & 0x3f) | CONTINUATION_BIT | _msb);
		_msb = 0;
	}
	if (_value >= 1 << 6) {
		write_exceptByte(_a, ((_value >> 6) & 0x3f) | CONTINUATION_BIT | _msb);
		_msb = 0;
	}
	write_exceptByte(_a, (_value & 0x3f) | _msb);
}

#define MAX_SIZE_OF_ENTRY 20 // 131

static KafIntT assemble_emitExceptionTableEntry(KafAssembler* _a, KafIntT _start, KafIntT _end,
	KafIntT _handlerOffset,
	KafExceptHandlerInfo* _handler) { // 134
	KafSizeT len_ = KAFBYTES_GET_SIZE(_a->exceptTable);
	if (_a->exceptTableOff + MAX_SIZE_OF_ENTRY >= len_) {
		RETURN_IF_ERROR(_kafBytes_resize(&_a->exceptTable, len_ * 2));
	}
	KafIntT size = _end - _start;
	KafIntT target = _handlerOffset;
	KafIntT depth = _handler->startDepth - 1;
	if (_handler->preserveLastI > 0) {
		depth -= 1;
	}
	KafIntT depthLastI = (depth << 1) | _handler->preserveLastI;
	assemble_emitExceptionTableItem(_a, _start, (1 << 7));
	assemble_emitExceptionTableItem(_a, size, 0);
	assemble_emitExceptionTableItem(_a, target, 0);
	assemble_emitExceptionTableItem(_a, depthLastI, 0);
	return SUCCESS;
}

static KafIntT assemble_exceptionTable(KafAssembler* _a,
	InstrSequence* _instrs) { // 158
	KafIntT ioffset = 0;
	KafExceptHandlerInfo handler{};
	handler.label = -1;
	handler.startDepth = -1;
	handler.preserveLastI = -1;
	KafIntT start = -1;
	for (KafIntT i = 0; i < _instrs->used; i++) {
		Instruction* instr = &_instrs->instrs[i];
		if (instr->exceptHandlerInfo.label != handler.label) {
			if (handler.label >= 0) {
				KafIntT handlerOffset = _instrs->instrs[handler.label].offset;
				RETURN_IF_ERROR(
					assemble_emitExceptionTableEntry(_a, start, ioffset,
						handlerOffset,
						&handler));
			}
			start = ioffset;
			handler = instr->exceptHandlerInfo;
		}
		ioffset += instr_size(instr);
	}
	if (handler.label >= 0) {
		KafIntT handler_offset = _instrs->instrs[handler.label].offset;
		RETURN_IF_ERROR(assemble_emitExceptionTableEntry(_a, start, ioffset,
			handler_offset,
			&handler));
	}
	return SUCCESS;
}

#define MSB 0x80 // 194

static void write_locationByte(KafAssembler* _a, KafIntT _val) { // 197
	KAFBYTES_AS_STRING(_a->lineTable)[_a->locationOff] = _val & 255;
	_a->locationOff++;
}


static uint8_t* location_pointer(KafAssembler* _a) { // 205
	return (uint8_t*)KAFBYTES_AS_STRING(_a->lineTable) +
		_a->locationOff;
}

static void write_locationFirstByte(KafAssembler* _a, KafIntT _code, KafIntT _length) { // 212
	_a->locationOff += write_locationEntryStart(
		location_pointer(_a), _code, _length);
}

static void write_locationVarint(KafAssembler* _a, KafUIntT _val) { // 219
	uint8_t* ptr_ = location_pointer(_a);
	_a->locationOff += write_varint(ptr_, _val);
}


static void write_locationSignedVarint(KafAssembler* _a, KafIntT _val) { // 227
	uint8_t* ptr_ = location_pointer(_a);
	_a->locationOff += write_signedVarint(ptr_, _val);
}

static void write_locationInfoShortForm(KafAssembler* _a, KafIntT _length, KafIntT _column, KafIntT _endColumn) { // 234
	KafIntT columnLowBits = _column & 7;
	KafIntT columnGroup = _column >> 3;
	write_locationFirstByte(_a, KafCode_Location_Info_Short + columnGroup, _length);
	write_locationByte(_a, (columnLowBits << 4) | (_endColumn - _column));
}

static void
write_locationInfoOneLineForm(KafAssembler* _a, KafIntT _length, KafIntT _lineDelta, KafIntT _column, KafIntT _endColumn) { // 247
	write_locationFirstByte(_a, KafCode_Location_Info_One_Line0 + _lineDelta, _length);
	write_locationByte(_a, _column);
	write_locationByte(_a, _endColumn);
}

static void write_locationInfoLongForm(KafAssembler* _a, Location _loc, KafIntT _length) { // 259
	write_locationFirstByte(_a, KafCode_Location_Info_Long, _length);
	write_locationSignedVarint(_a, _loc.lineNo - _a->lineno);
	write_locationVarint(_a, _loc.endLineNo - _loc.lineNo);
	write_locationVarint(_a, _loc.colOffset + 1);
	write_locationVarint(_a, _loc.endColOffset + 1);
}

static void write_locationInfoNone(KafAssembler* _a, KafIntT _length) { // 271
	write_locationFirstByte(_a, KafCode_Location_Info_None, _length);
}

static void write_locationInfoNoColumn(KafAssembler* _a, KafIntT _length, KafIntT _lineDelta) { // 277
	write_locationFirstByte(_a, KafCode_Location_Info_No_Columns, _length);
	write_locationSignedVarint(_a, _lineDelta);
}

#define THEORETICAL_MAX_ENTRY_SIZE 25 // 283

static KafIntT write_locationInfoEntry(KafAssembler* _a, Location _loc, KafIntT _iSize) { // 287
	KafSizeT len_ = KAFBYTES_GET_SIZE(_a->lineTable);
	if (_a->locationOff + THEORETICAL_MAX_ENTRY_SIZE >= len_) {
		RETURN_IF_ERROR(_kafBytes_resize(&_a->lineTable, len_ * 2));
	}
	if (_loc.lineNo < 0) {
		write_locationInfoNone(_a, _iSize);
		return SUCCESS;
	}
	KafIntT lineDelta = _loc.lineNo - _a->lineno;
	KafIntT column = _loc.colOffset;
	KafIntT endColumn = _loc.endColOffset;
	if (column < 0 or endColumn < 0) {
		if (_loc.endLineNo == _loc.lineNo or _loc.endLineNo == -1) {
			write_locationInfoNoColumn(_a, _iSize, lineDelta);
			_a->lineno = _loc.lineNo;
			return SUCCESS;
		}
	}
	else if (_loc.endLineNo == _loc.lineNo) {
		if (lineDelta == 0 and column < 80 and endColumn - column < 16 and endColumn >= column) {
			write_locationInfoShortForm(_a, _iSize, column, endColumn);
			return SUCCESS;
		}
		if (lineDelta >= 0 and lineDelta < 3 and column < 128 and endColumn < 128) {
			write_locationInfoOneLineForm(_a, _iSize, lineDelta, column, endColumn);
			_a->lineno = _loc.lineNo;
			return SUCCESS;
		}
	}
	write_locationInfoLongForm(_a, _loc, _iSize);
	_a->lineno = _loc.lineNo;
	return SUCCESS;
}

static KafIntT assemble_emitLocation(KafAssembler* _a, Location _loc, KafIntT _isize) { // 326
	if (_isize == 0) {
		return SUCCESS;
	}
	while (_isize > 8) {
		RETURN_IF_ERROR(write_locationInfoEntry(_a, _loc, 8));
		_isize -= 8;
	}
	return write_locationInfoEntry(_a, _loc, _isize);
}


static KafIntT assemble_locationInfo(KafAssembler* _a, InstrSequence* _instrs,
	KafIntT _firstLineno) { // 339
	_a->lineno = _firstLineno;
	Location loc = _noLocation_;
	KafIntT size = 0;
	for (KafIntT i = 0; i < _instrs->used; i++) {
		Instruction* instr = &_instrs->instrs[i];
		if (!same_location(loc, instr->loc)) {
			RETURN_IF_ERROR(assemble_emitLocation(_a, loc, size));
			loc = instr->loc;
			size = 0;
		}
		size += instr_size(instr);
	}
	RETURN_IF_ERROR(assemble_emitLocation(_a, loc, size));
	return SUCCESS;
}





static void write_instr(KafCodeUnit* codestr,
	Instruction* instr, KafIntT ilen) { // 359

	KafIntT opcode = instr->opcode;
	KafIntT oparg = instr->oparg;
	KafIntT caches = _kafOpcodeCaches_[opcode];
	switch (ilen - caches) {
	case 4:
		codestr->op.code = EXTENDED_ARG;
		codestr->op.arg = (oparg >> 24) & 0xFF;
		codestr++;
		KAF_FALLTHROUGH;
	case 3:
		codestr->op.code = EXTENDED_ARG;
		codestr->op.arg = (oparg >> 16) & 0xFF;
		codestr++;
		KAF_FALLTHROUGH;
	case 2:
		codestr->op.code = EXTENDED_ARG;
		codestr->op.arg = (oparg >> 8) & 0xFF;
		codestr++;
		KAF_FALLTHROUGH;
	case 1:
		codestr->op.code = opcode;
		codestr->op.arg = oparg & 0xFF;
		codestr++;
		break;
	default:
		KAF_UNREACHABLE();
	}
	while (caches--) {
		codestr->op.code = CACHE;
		codestr->op.arg = 0;
		codestr++;
	}
}





static KafIntT assemble_emitInstr(KafAssembler* a, Instruction* instr) { // 403
	KafSizeT len = KAFBYTES_GET_SIZE(a->bytecode);
	KafCodeUnit* code{};

	KafIntT size = instr_size(instr);
	if (a->offset + size >= len / (KafIntT)sizeof(KafCodeUnit)) {
		if (len > KAF_SIZET_MAX / 2) {
			return ERROR;
		}
		RETURN_IF_ERROR(_kafBytes_resize(&a->bytecode, len * 2));
	}
	code = (KafCodeUnit*)KAFBYTES_AS_STRING(a->bytecode) + a->offset;
	a->offset += size;
	write_instr(code, instr, size);
	return SUCCESS;
}


static KafIntT assemble_emit(KafAssembler* _a, InstrSequence* _instrs,
	KafIntT _firstLineno, KafObject* _constCache) { // 422
	RETURN_IF_ERROR(assemble_init(_a, _firstLineno));

	for (KafIntT i = 0; i < _instrs->used; i++) {
		Instruction* instr = &_instrs->instrs[i];
		RETURN_IF_ERROR(assemble_emitInstr(_a, instr));
	}

	RETURN_IF_ERROR(assemble_locationInfo(_a, _instrs, _a->lineno));

	RETURN_IF_ERROR(assemble_exceptionTable(_a, _instrs));

	RETURN_IF_ERROR(_kafBytes_resize(&_a->exceptTable, _a->exceptTableOff));
	RETURN_IF_ERROR(_kafCompiler_constCacheMergeOne(_constCache, &_a->exceptTable));

	RETURN_IF_ERROR(_kafBytes_resize(&_a->lineTable, _a->locationOff));
	RETURN_IF_ERROR(_kafCompiler_constCacheMergeOne(_constCache, &_a->lineTable));

	RETURN_IF_ERROR(_kafBytes_resize(&_a->bytecode, _a->offset * sizeof(KafCodeUnit)));
	RETURN_IF_ERROR(_kafCompiler_constCacheMergeOne(_constCache, &_a->bytecode));
	return SUCCESS;
}

static KafObject* dict_keysInorder(KafObject* _dict, KafSizeT _offset) { // 448
	KafObject* tuple{}, * k{}, * v{};
	KafSizeT pos = 0, size = KAFDICT_GET_SIZE(_dict);

	tuple = kafTuple_new(size);
	if (tuple == nullptr)
		return nullptr;
	while (kafDict_next(_dict, &pos, &k, &v)) {
		KafSizeT i = kafLong_asSizeT(v);
		if (i == -1 and kafErr_occurred()) {
			KAF_DECREF(tuple);
			return nullptr;
		}
		KAFTUPLE_SET_ITEM(tuple, i - _offset, KAF_NEWREF(k));
	}
	return tuple;
}


extern void kafSet_localsPlusInfo(KafIntT, KafObject*,
	KafLocalsKind, KafObject*, KafObject*); // 471


static KafIntT compute_localsPlusInfo(KafCompileCodeUnitMetadata* _umd,
	KafIntT _nLocalsPlus, KafObject* _names, KafObject* _kinds) { // 474
	KafObject* k{}, * v{};
	KafSizeT pos = 0;
	while (kafDict_next(_umd->varnames, &pos, &k, &v)) {
		KafIntT offset = kafLong_asInt(v);
		if (offset == -1 and kafErr_occurred()) {
			return ERROR;
		}

		// For now we do not distinguish arg kinds.
		KafLocalsKind kind = CO_FAST_LOCAL;
		KafIntT has_key = kafDict_contains(_umd->fasthidden, k);
		RETURN_IF_ERROR(has_key);
		if (has_key) {
			kind |= CO_FAST_HIDDEN;
		}

		has_key = kafDict_contains(_umd->cellvars, k);
		RETURN_IF_ERROR(has_key);
		if (has_key) {
			kind |= CO_FAST_CELL;
		}

		kafSet_localsPlusInfo(offset, k, kind, _names, _kinds);
	}
	KafIntT nlocals = (KafIntT)KAFDICT_GET_SIZE(_umd->varnames);

	// This counter mirrors the fix done in fix_cell_offsets().
	KafIntT numdropped = 0;
	pos = 0;
	while (kafDict_next(_umd->cellvars, &pos, &k, &v)) {
		KafIntT hasName = kafDict_contains(_umd->varnames, k);
		RETURN_IF_ERROR(hasName);
		if (hasName) {
			// Skip cells that are already covered by locals.
			numdropped += 1;
			continue;
		}

		KafIntT offset = kafLong_asInt(v);
		if (offset == -1 and kafErr_occurred()) {
			return ERROR;
		}
		offset += nlocals - numdropped;
		kafSet_localsPlusInfo(offset, k, CO_FAST_CELL, _names, _kinds);
	}

	pos = 0;
	while (kafDict_next(_umd->freevars, &pos, &k, &v)) {
		KafIntT offset = kafLong_asInt(v);
		if (offset == -1 and kafErr_occurred()) {
			return ERROR;
		}
		offset += nlocals - numdropped;
		kafSet_localsPlusInfo(offset, k, CO_FAST_FREE, _names, _kinds);
	}
	return SUCCESS;
}











static KafCodeObject* makecode(KafCompileCodeUnitMetadata* _umd,
	KafAssembler* _a, KafObject* _constCache, KafObject* _constsList,
	KafIntT _maxDepth, KafIntT _nLocalsPlus, KafIntT _codeFlags,
	KafObject* _filename) { // 542
	KafCodeObject* co = nullptr;
	KafObject* names = nullptr;
	KafObject* consts = nullptr;
	KafObject* localsPlusNames = nullptr;
	KafObject* localsPlusKinds = nullptr;

	KafIntT posOnlyArgCount{}; //* kaf
	KafIntT posOrKwArgCount{}; //* kaf
	KafIntT kwOnlyArgCount{}; //* kaf

	class KafCodeConstructor con; //* kaf

	names = dict_keysInorder(_umd->names, 0);
	if (!names) {
		goto error;
	}
	if (_kafCompiler_constCacheMergeOne(_constCache, &names) < 0) {
		goto error;
	}

	consts = kafList_asTuple(_constsList); /* kafCode_new requires a tuple */
	if (consts == nullptr) {
		goto error;
	}
	if (_kafCompiler_constCacheMergeOne(_constCache, &consts) < 0) {
		goto error;
	}

	posOnlyArgCount = (KafIntT)_umd->posOnlyArgCount;
	posOrKwArgCount = (KafIntT)_umd->argCount;
	kwOnlyArgCount = (KafIntT)_umd->kwOnlyArgCount;

	localsPlusNames = kafTuple_new(_nLocalsPlus);
	if (localsPlusNames == nullptr) {
		goto error;
	}
	localsPlusKinds = kafBytes_fromStringAndSize(nullptr, _nLocalsPlus);
	if (localsPlusKinds == nullptr) {
		goto error;
	}
	if (compute_localsPlusInfo(_umd, _nLocalsPlus,
		localsPlusNames, localsPlusKinds) == ERROR) {
		goto error;
	}

	con = {
		.filename = _filename,
		.name = _umd->name,
		.qualname = _umd->qualname ? _umd->qualname : _umd->name,
		.flags = _codeFlags,

		.code = _a->bytecode,
		.firstLineno = _umd->firstLineno,
		.lineTable = _a->lineTable,

		.consts = consts,
		.names = names,

		.localsPlusNames = localsPlusNames,
		.localsPlusKinds = localsPlusKinds,

		.argCount = KAF_STATIC_CAST(KafIntT, posOnlyArgCount + posOrKwArgCount),
		.posOnlyArgCount = posOnlyArgCount,
		.kwOnlyArgCount = kwOnlyArgCount,

		.stackSize = _maxDepth,

		.exceptionTable = _a->exceptTable,
	};

	if (_kafCode_validate(&con) < 0) {
		goto error;
	}

	if (_kafCompiler_constCacheMergeOne(_constCache, &localsPlusNames) < 0) {
		goto error;
	}
	con.localsPlusNames = localsPlusNames;

	co = kafCode_new(&con);
	if (co == nullptr) {
		goto error;
	}

error:
	KAF_XDECREF(names);
	KAF_XDECREF(consts);
	KAF_XDECREF(localsPlusNames);
	KAF_XDECREF(localsPlusKinds);
	return co;
}


static KafIntT resolve_jumpOffsets(InstrSequence* _instrs) { // 636
	for (KafIntT i = 0; i < _instrs->used; i++) {
		Instruction* instr = &_instrs->instrs[i];
		if (OPCODE_HAS_JUMP(instr->opcode)) {
			instr->target = instr->oparg;
		}
	}

	KafIntT extendedArgRecompile{};

	do {
		KafIntT totsize = 0;
		for (KafIntT i = 0; i < _instrs->used; i++) {
			Instruction* instr = &_instrs->instrs[i];
			instr->offset = totsize;
			KafIntT isize = instr_size(instr);
			totsize += isize;
		}
		extendedArgRecompile = 0;

		KafIntT offset = 0;
		for (KafIntT i = 0; i < _instrs->used; i++) {
			Instruction* instr = &_instrs->instrs[i];
			KafIntT isize = instr_size(instr);

			offset += isize;
			if (OPCODE_HAS_JUMP(instr->opcode)) {
				Instruction* target = &_instrs->instrs[instr->target];
				instr->oparg = target->offset;
				if (instr->oparg < offset) {
					instr->oparg = offset - instr->oparg;
				}
				else {
					instr->oparg = instr->oparg - offset;
				}
				if (instr_size(instr) != isize) {
					extendedArgRecompile = 1;
				}
			}
		}

	} while (extendedArgRecompile);
	return SUCCESS;
}








static KafIntT resolve_unconditionalJumps(InstrSequence* _instrs) { // 705
	for (KafIntT i = 0; i < _instrs->used; i++) {
		Instruction* instr = &_instrs->instrs[i];
		bool isForward = (instr->oparg > i);
		switch (instr->opcode) {
		case JUMP:
			instr->opcode = isForward ? JUMP_FORWARD : JUMP_BACKWARD;
			break;
		case JUMP_NO_INTERRUPT:
			instr->opcode = isForward ?
				JUMP_FORWARD : JUMP_BACKWARD_NO_INTERRUPT;
			break;
		default:
			if (OPCODE_HAS_JUMP(instr->opcode) and
				IS_PSEUDO_INSTR(instr->opcode)) {
				KAF_UNREACHABLE();
			}
		}
	}
	return SUCCESS;
}

KafCodeObject* kafAssemble_makeCodeObject(KafCompileCodeUnitMetadata* _umd,
	KafObject* _constCache, KafObject* _consts, KafIntT _maxDepth, InstrSequence* _instrs,
	KafIntT _nLocalsPlus, KafIntT _codeFlags, KafObject* _filename) { // 735
	if (_kafInstructionSequence_applyLabelMap(_instrs) < 0) {
		return nullptr;
	}
	if (resolve_unconditionalJumps(_instrs) < 0) {
		return nullptr;
	}
	if (resolve_jumpOffsets(_instrs) < 0) {
		return nullptr;
	}
	KafCodeObject* co = nullptr;

	KafAssembler a{};
	KafIntT res = assemble_emit(&a, _instrs, _umd->firstLineno, _constCache);
	if (res == SUCCESS) {
		co = makecode(_umd, &a, _constCache, _consts, _maxDepth, _nLocalsPlus,
			_codeFlags, _filename);
	}
	assemble_free(&a);
	return co;
}
