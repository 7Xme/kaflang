#include "kaf.h"

#include "KafCore_AST.h"
#include "KafCore_Call.h"
#include "KafCore_FileUtils.h"
#include "KafCore_Frame.h"
#include "KafCore_Interpreter.h"
#include "KafCore_Parser.h"
#include "KafCore_State.h"
#include "KafCore_SysModule.h"
#include "KafCore_Traceback.h"



#include "OSDefs.h"



#include "clinic/Traceback.cpp.h"



extern char* _kafTokenizer_findEncodingFilename(KafIntT, KafObject*); // 34


static KafObject* tb_createRaw(KafTracebackObject* next, KafFrameObject* frame,
	KafIntT lasti, KafIntT lineno) { // 43
	KafTracebackObject* tb{};
	if ((next != nullptr and !KAFTRACEBACK_CHECK(next)) or
		frame == nullptr or !KAFFRAME_CHECK(frame)) {
		//KAFERR_BADINTERNALCALL();
		return nullptr;
	}
	tb = KAFOBJECT_GC_NEW(KafTracebackObject, &_kafTraceBackType_);
	if (tb != nullptr) {
		tb->next = (KafTracebackObject*)KAF_XNEWREF(next);
		tb->frame = (KafFrameObject*)KAF_XNEWREF(frame);
		tb->lasti = lasti;
		tb->lineno = lineno;
		kafObject_gcTrack(tb);
	}
	return (KafObject*)tb;
}



static KafObject* tb_newImpl(KafTypeObject* _type, KafObject* _tbNext, KafFrameObject* _tbFrame,
	KafIntT _tbLasti, KafIntT _tbLineno) { // 76
	if (_tbNext == KAF_NONE) {
		_tbNext = nullptr;
	}
	else if (!KAFTRACEBACK_CHECK(_tbNext)) {
		return kafErr_format(_kafExcTypeError_,
			"expected traceback object or None, got '%s'",
			KAF_TYPE(_tbNext)->name);
	}

	return tb_createRaw((KafTracebackObject*)_tbNext, _tbFrame, _tbLasti,
		_tbLineno);
}




static KafIntT tb_getLineNo(KafTracebackObject* tb) { // 110
	KafInterpreterFrame* frame = tb->frame->frame;
	return kafCode_addr2Line(_kafFrame_getCode(frame), tb->lasti);
}



static void tb_dealloc(KafTracebackObject *_tb) { // 182
	kafObject_gcUnTrack(_tb);
	KAF_TRASHCAN_BEGIN(_tb, tb_dealloc)
	KAF_XDECREF(_tb->next);
	KAF_XDECREF(_tb->frame);
	kafObject_gcDel(_tb);
	KAF_TRASHCAN_END
}



KafTypeObject _kafTraceBackType_ = { // 209
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "تتبع_عكسي",
	.basicSize = sizeof(KafTracebackObject),
	.dealloc = (Destructor)tb_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = (TraverseProc)tb_traverse,
	//(Inquiry)tb_clear,
	//.methods = _tbMethods_,
	//.members = _tbMemberlist_,
	//.getSet = _tbGetSetters_,
	.new_ = tb_new,
};


KafObject* _kafTraceBack_fromFrame(KafObject* _tbNext, KafFrameObject* _frame) { // 251
	KafIntT addr = KAFINTERPRETERFRAME_LASTI(_frame->frame) * sizeof(KafCodeUnit);
	return tb_createRaw((KafTracebackObject*)_tbNext, _frame, addr, -1);
}

KafIntT kafTraceBack_here(KafFrameObject* _frame) { // 261
	KafObject* exc = kafErr_getRaisedException();
	KafObject* tb = kafException_getTraceback(exc);
	KafObject* newtb = _kafTraceBack_fromFrame(tb, _frame);
	KAF_XDECREF(tb);
	if (newtb == nullptr) {
		_kafErr_chainExceptions1(exc);
		return -1;
	}
	kafException_setTraceback(exc, newtb);
	KAF_XDECREF(newtb);
	kafErr_setRaisedException(exc);
	return 0;
}


KafIntT _kaf_writeIndent(KafIntT _indent, KafObject* _f) { // 400
	char buf[11] = "          ";
	while (_indent > 0) {
		if (_indent < 10) {
			buf[_indent] = '\0';
		}
		if (kafFile_writeString(buf, _f) < 0) {
			return -1;
		}
		_indent -= 10;
	}
	return 0;
}


static KafIntT display_sourceLine(KafObject* f, KafObject* filename, KafIntT lineno,
	KafIntT indent, KafIntT* truncation, KafObject** line) { // 417
	KafIntT fd{};
	KafIntT i{};
	char* found_encoding{};
	const char* encoding{};
	KafObject* io{};
	KafObject* binary{};
	KafObject* fob = nullptr;
	KafObject* lineobj = nullptr;
	KafObject* res;
	char buf[MAXPATHLEN + 1]{};
	KafIntT kind{};
	const void* data{};

	/* open the file */
	if (filename == nullptr)
		return 0;

	if (KAFUSTR_READ_CHAR(filename, 0) == '<') {
		KafSizeT len = KAFUSTR_GET_LENGTH(filename);
		if (len > 0 and KAFUSTR_READ_CHAR(filename, len - 1) == '>') {
			return 0;
		}
	}

	io = kafImport_importModule("التبادل");
	if (io == nullptr) {
		return -1;
	}

	binary = _kafObject_callMethod(io, &KAF_STR(Open), "Os", filename, "rb");
	if (binary == nullptr) {
		kafErr_clear();

		//binary = _kaf_findSourceFile(filename, buf, sizeof(buf), io);
		if (binary == nullptr) {
			KAF_DECREF(io);
			return -1;
		}
	}

	/* use the right encoding to decode the file as unicode */
	fd = kafObject_asFileDescriptor(binary);
	if (fd < 0) {
		KAF_DECREF(io);
		KAF_DECREF(binary);
		return 0;
	}
	found_encoding = _kafTokenizer_findEncodingFilename(fd, filename);
	if (found_encoding == nullptr)
		kafErr_clear();
	encoding = (found_encoding != nullptr) ? found_encoding : "utf-8";
	/* Reset position */
	if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {
		KAF_DECREF(io);
		KAF_DECREF(binary);
		kafMem_dataFree(found_encoding);
		return 0;
	}
	fob = _kafObject_callMethod(io, &KAF_STR(TextIOWrapper),
		"Os", binary, encoding);
	KAF_DECREF(io);
	kafMem_dataFree(found_encoding);

	if (fob == nullptr) {
		kafErr_clear();

		res = kafObject_callMethodNoArgs(binary, &KAF_STR(Close));
		KAF_DECREF(binary);
		if (res)
			KAF_DECREF(res);
		else
			kafErr_clear();
		return 0;
	}
	KAF_DECREF(binary);

	/* get the line number lineno */
	for (i = 0; i < lineno; i++) {
		KAF_XDECREF(lineobj);
		lineobj = kafFile_getLine(fob, -1);
		if (!lineobj) {
			kafErr_clear();
			break;
		}
	}
	res = kafObject_callMethodNoArgs(fob, &KAF_STR(Close));
	if (res) {
		KAF_DECREF(res);
	}
	else {
		kafErr_clear();
	}
	KAF_DECREF(fob);
	if (!lineobj or !KAFUSTR_CHECK(lineobj)) {
		KAF_XDECREF(lineobj);
		return -1;
	}

	if (line) {
		*line = KAF_NEWREF(lineobj);
	}

	/* remove the indentation of the line */
	kind = KAFUSTR_KIND(lineobj);
	data = KAFUSTR_DATA(lineobj);
	for (i = 0; i < KAFUSTR_GET_LENGTH(lineobj); i++) {
		KafUCS4 ch = KAFUSTR_READ(kind, data, i);
		if (ch != ' ' and ch != '\t' and ch != '\014')
			break;
	}
	if (i) {
		KafObject* truncated;
		truncated = kafUStr_subString(lineobj, i, KAFUSTR_GET_LENGTH(lineobj));
		if (truncated) {
			KAF_SETREF(lineobj, truncated);
		}
		else {
			kafErr_clear();
		}
	}

	if (truncation != nullptr) {
		*truncation = i - indent;
	}

	/* Write some spaces before the line */
	if (_kaf_writeIndent(indent, f) < 0) {
		goto error;
	}

	/* finally display the line */
	if (kafFile_writeObject(lineobj, f, KAF_PRINT_RAW) < 0) {
		goto error;
	}

	if (kafFile_writeString("\n", f) < 0) {
		goto error;
	}

	KAF_DECREF(lineobj);
	return 0;
error:
	KAF_DECREF(lineobj);
	return -1;
}





// 576
#define IS_WHITESPACE(c) (((c) == ' ') || ((c) == '\t') || ((c) == '\f'))
#define TRACEBACK_SOURCE_LINE_INDENT 4

static inline KafIntT ignore_sourceErrors(void) { // 579
	if (kafErr_occurred()) {
		//if (kafErr_exceptionMatches(_kafExcKeyboardInterrupt_)) {
		//	return -1;
		//}
		kafErr_clear();
	}
	return 0;
}

static KafIntT tb_displayLine(KafTracebackObject* tb,
	KafObject* f, KafObject* filename, KafIntT lineno,
	KafFrameObject* frame, KafObject* name) { // 590
	if (filename == nullptr or name == nullptr) {
		return -1;
	}

	KafObject* line = kafUStr_fromFormat("  الملف \"%U\", السطر %d, في %U\n",
		filename, lineno, name);
	if (line == nullptr) {
		return -1;
	}

	KafIntT res = kafFile_writeObject(line, f, KAF_PRINT_RAW);
	KAF_DECREF(line);
	if (res < 0) {
		return -1;
	}

	KafIntT err = 0;

	KafIntT truncation = TRACEBACK_SOURCE_LINE_INDENT;
	KafObject* source_line = nullptr;
	KafIntT rc = display_sourceLine(
		f, filename, lineno, TRACEBACK_SOURCE_LINE_INDENT,
		&truncation, &source_line);
	if (rc != 0 or !source_line) {
		/* ignore errors since we can't report them, can we? */
		err = ignore_sourceErrors();
	}
	KAF_XDECREF(source_line);
	return err;
}

static const KafIntT _tbRecursiveCutoff_ = 3; // 625

static KafIntT tb_printLineRepeated(KafObject* f, long cnt) { // 627
	cnt -= _tbRecursiveCutoff_;
	KafObject* line = kafUStr_fromFormat(
		(cnt > 1)
		? "  [Previous line repeated %ld more times]\n"
		: "  [Previous line repeated %ld more time]\n",
		cnt);
	if (line == nullptr) {
		return -1;
	}
	KafIntT err = kafFile_writeObject(line, f, KAF_PRINT_RAW);
	KAF_DECREF(line);
	return err;
}




static KafIntT tb_printInternal(KafTracebackObject* tb, KafObject* f, long limit) { // 644
	KafCodeObject* code = nullptr;
	KafSizeT depth = 0;
	KafObject* last_file = nullptr;
	KafIntT last_line = -1;
	KafObject* last_name = nullptr;
	long cnt = 0;
	KafTracebackObject* tb1 = tb;
	while (tb1 != nullptr) {
		depth++;
		tb1 = tb1->next;
	}
	while (tb != nullptr and depth > limit) {
		depth--;
		tb = tb->next;
	}
	while (tb != nullptr) {
		code = kafFrame_getCode(tb->frame);
		int tb_lineno = tb->lineno;
		if (tb_lineno == -1) {
			tb_lineno = tb_getLineNo(tb);
		}
		if (last_file == nullptr or
			code->filename != last_file or
			last_line == -1 or tb_lineno != last_line or
			last_name == nullptr or code->name != last_name) {
			if (cnt > _tbRecursiveCutoff_) {
				if (tb_printLineRepeated(f, cnt) < 0) {
					goto error;
				}
			}
			last_file = code->filename;
			last_line = tb_lineno;
			last_name = code->name;
			cnt = 0;
		}
		cnt++;
		if (cnt <= _tbRecursiveCutoff_) {
			if (tb_displayLine(tb, f, code->filename, tb_lineno,
				tb->frame, code->name) < 0) {
				goto error;
			}

			//if (kafErr_checkSignals() < 0) {
			//	goto error;
			//}
		}
		KAF_CLEAR(code);
		tb = tb->next;
	}
	if (cnt > _tbRecursiveCutoff_) {
		if (tb_printLineRepeated(f, cnt) < 0) {
			goto error;
		}
	}
	return 0;
error:
	KAF_XDECREF(code);
	return -1;
}


#define KAFTRACEBACK_LIMIT 1000 // 707


KafIntT _kafTraceBack_print(KafObject* _v, const char* header, KafObject* _f) { // 709
	KafObject* limitv{};
	long limit = KAFTRACEBACK_LIMIT;

	if (_v == nullptr) {
		return 0;
	}
	if (!KAFTRACEBACK_CHECK(_v)) {
		//KAFERR_BADINTERNALCALL();
		return -1;
	}
	limitv = kafSys_getObject("tracebacklimit");
	if (limitv and KAFLONG_CHECK(limitv)) {
		KafIntT overflow{};
		limit = kafLong_asLongAndOverflow(limitv, &overflow);
		if (overflow > 0) {
			limit = LONG_MAX;
		}
		else if (limit <= 0) {
			return 0;
		}
	}

	if (kafFile_writeString(header, _f) < 0) {
		return -1;
	}

	if (tb_printInternal((KafTracebackObject*)_v, _f, limit) < 0) {
		return -1;
	}

	return 0;
}
