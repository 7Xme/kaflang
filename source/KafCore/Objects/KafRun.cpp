#include "kaf.h"

#include "KafCore_AST.h"
#include "KafCore_Eval.h"
#include "KafCore_Compile.h"
#include "KafCore_Interpreter.h"
#include "KafCore_Object.h"
#include "KafCore_Parser.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_State.h"
#include "KafCore_Errors.h"
#include "KafCore_Run.h"
#include "KafCore_SysModule.h"
#include "KafCore_Traceback.h"


#ifdef _WINDOWS
#undef BYTE
#endif

static void flush_io(void); // 41
static KafObject* run_mod(ModuleTy, KafObject*, KafObject*,
	KafObject*, KafCompilerFlags*, KafASTMem*, KafObject*, KafIntT); // 42
static KafObject* kafRun_file(FILE*, KafObject*, KafIntT,
	KafObject*, KafObject*, KafIntT, KafCompilerFlags*); // 47


static KafObject* _kafRun_stringFlagsWithName(const char*, KafObject*, KafIntT,
	KafObject*, KafObject*, KafCompilerFlags*, KafIntT); // 50


KafIntT kafRun_fileObject(FILE* _fp, KafObject* _filename,
	KafIntT _closeIt, KafCompilerFlags* _flags) { // 55

	KafIntT decRefFileName = 0;
	if (_filename == nullptr) {
		_filename = kafUStr_fromString("???");
		if (_filename == nullptr) {
			//kafErr_print();
			return -1;
		}
		decRefFileName = 1;
	}

	KafIntT res{};
	//if (kaf_fdIsInteractive(_fp, _filename)) {
	//	res = kafRun_interactiveLoopObject(_fp, _filename, _flags);
	//	if (_closeIt) {
	//		fclose(_fp);
	//	}
	//}
	//else {
	res = kafRun_simpleFileObject(_fp, _filename, _closeIt, _flags);
	//}

	if (decRefFileName) {
		KAF_DECREF(_filename);
	}
	return res;
}

















KafIntT kafRun_simpleFileObject(FILE* _fp, KafObject* _filename,
	KafIntT _closeIt, KafCompilerFlags* _flags) { // 399
	KafIntT ret = -1;
	KafObject* v{};
	//KafIntT kafc{};

	KafObject* mainModule = kafImport_addModuleRef("__الرئيسية__");
	if (mainModule == nullptr)	return -1;
	KafObject* dict = kafModule_getDict(mainModule);  // borrowed ref

	KafIntT setFileName = 0;
	KafIntT hasFile = kafDict_containsString(dict, "__file__");
	if (hasFile < 0) {
		goto done;
	}
	if (!hasFile) {
		if (kafDict_setItemString(dict, "__file__", _filename) < 0) {
			goto done;
		}
		if (kafDict_setItemString(dict, "__cached__", KAF_NONE) < 0) {
			goto done;
		}
		setFileName = 1;
	}

	//kafc = maybe_kafcFile(_fp, _filename, _closeIt);
	//if (kafc < 0) {
	//	goto done;
	//}

	//if (kafc) {
	//	FILE* kafcFP{};
	//	if (_closeIt) {
	//		fclose(_fp);
	//	}

	//	kafcFP = _kaf_fOpenObj(_filename, "rb");
	//	if (kafcFP == nullptr) {
	//		fprintf(stderr, "kaf: Can't reopen .lkafc file\n");
	//		goto done;
	//	}

	//	if (set_mainLoader(dict, _filename, "SourcelessFileLoader") < 0) {
	//		fprintf(stderr, "kaf: failed to set __الرئيسية__.__محمل__\n");
	//		ret = -1;
	//		fclose(kafcFP);
	//		goto done;
	//	}
	//	v = run_kafcFile(kafcFP, dict, dict, _flags);
	//}
	//else {
		//if ((!KAFUSTR_CHECK(_filename)
		//	or !kafUStr_equalToUTF8(_filename, "<stdin>"))
		//	and set_mainLoader(dict, _filename, "SourceFileLoader") < 0) {
		//	fprintf(stderr, "kaf: failed to set __الرئيسية__.__محمل__\n");
		//	ret = -1;
		//	goto done;
		//}
	v = kafRun_file(_fp, _filename, KAF_FILE_INPUT, dict, dict,
		_closeIt, _flags);
	//}
	flush_io();
	if (v == nullptr) {
		KAF_CLEAR(mainModule);
		kafErr_print();
		goto done;
	}
	KAF_DECREF(v);
	ret = 0;
done:
	if (setFileName) {
		if (kafDict_popString(dict, "__file__", nullptr) < 0) {
			kafErr_print();
		}
		if (kafDict_popString(dict, "__cached__", nullptr) < 0) {
			kafErr_print();
		}
	}
	KAF_XDECREF(mainModule);
	return ret;
}



KafIntT _kafRun_simpleStringFlagsWithName(const char* _command,
	const char* _name, KafCompilerFlags* _flags) { // 530
	KafObject* mainModule = kafImport_addModuleRef("__الرئيسية__");
	if (mainModule == nullptr) {
		return -1;
	}
	KafObject* dict = kafModule_getDict(mainModule);  // borrowed ref

	KafObject* res = nullptr;
	if (_name == nullptr) {
		res = kafRun_stringFlags(_command, KAF_FILE_INPUT, dict, dict, _flags);
	}
	else {
		KafObject* theName = kafUStr_fromString(_name);
		if (!theName) {
			kafErr_print();
			return -1;
		}
		res = _kafRun_stringFlagsWithName(_command, theName,
			KAF_FILE_INPUT, dict, dict, _flags, 0);
		KAF_DECREF(theName);
	}
	KAF_DECREF(mainModule);
	if (res == nullptr) {
		kafErr_print();
		return -1;
	}

	KAF_DECREF(res);
	return 0;
}



static KafIntT parse_exitCode(KafObject* _code, KafIntT* _exitcodeP) { // 567
	if (KAFLONG_CHECK(_code)) {
		KafIntT exitcode = (KafIntT)kafLong_asLongLong(_code);
		if (exitcode == -1 and kafErr_occurred()) {
			kafErr_clear();
			*_exitcodeP = -1;
			return 1;
		}
		*_exitcodeP = exitcode;
		return 1;
	}
	else if (_code == KAF_NONE) {
		*_exitcodeP = 0;
		return 1;
	}
	return 0;
}

KafIntT _kaf_handleSystemExit(KafIntT* _exitcodeP) { // 591
	KafIntT inspect = _kaf_getConfig()->inspect;
	if (inspect) {
		return 0;
	}

	if (!kafErr_exceptionMatches(_kafExcSystemExit_)) {
		return 0;
	}

	fflush(stdout);

	KafObject* exc = kafErr_getRaisedException();

	KafObject* code; code = kafObject_getAttr(exc, &KAF_ID(Code));
	if (code == nullptr) {
		kafErr_clear();
	}
	else if (parse_exitCode(code, _exitcodeP)) {
		KAF_DECREF(code);
		KAF_CLEAR(exc);
		return 1;
	}
	else {
		KAF_SETREF(exc, code);
	}

	KafThread* thread = _kafThread_get();
	KafObject* sysStderr = _kafSys_getAttr(thread, &KAF_ID(Stderr));
	if (sysStderr != nullptr and sysStderr != KAF_NONE) {
		if (kafFile_writeObject(exc, sysStderr, KAF_PRINT_RAW) < 0) {
			kafErr_clear();
		}
	}
	else {
		if (kafObject_print(exc, stderr, KAF_PRINT_RAW) < 0) {
			kafErr_clear();
		}
		fflush(stderr);
	}
	//kafSys_writeStderr("\n");
	KAF_CLEAR(exc);
	*_exitcodeP = 1;
	return 1;
}





static void handle_systemExit(void) { // 630
	KafIntT exitcode;
	if (_kaf_handleSystemExit(&exitcode)) {
		kaf_exit(exitcode);
	}
}

static void _kafErr_printEx(KafThread* _thread, KafIntT _setSysLastVars) { // 640
	KafObject* typ{}, * tb{};
	handle_systemExit();

	KafObject* exc = _kafErr_getRaisedException(_thread);
	if (exc == nullptr) {
		goto done;
	}
	typ = KAF_NEWREF(KAF_TYPE(exc));
	tb = kafException_getTraceback(exc);
	if (tb == nullptr) {
		tb = KAF_NEWREF(KAF_NONE);
	}

	if (_setSysLastVars) {
		if (_kafSys_setAttr(&KAF_ID(LastExc), exc) < 0) {
			_kafErr_clear(_thread);
		}
		/* Legacy version: */
		if (_kafSys_setAttr(&KAF_ID(LastType), typ) < 0) {
			_kafErr_clear(_thread);
		}
		if (_kafSys_setAttr(&KAF_ID(LastValue), exc) < 0) {
			_kafErr_clear(_thread);
		}
		if (_kafSys_setAttr(&KAF_ID(LastTraceback), tb) < 0) {
			_kafErr_clear(_thread);
		}
	}
	KafObject* hook;
	hook = _kafSys_getAttr(_thread, &KAF_STR(Excepthook));
	//if (_kafSys_audit(_thread, "sys.excepthook", "OOOO", hook ? hook : KAF_NONE,
	//	typ, exc, tb) < 0) {
	//	if (kafErr_exceptionMatches(_kafExcRuntimeError_)) {
	//		kafErr_clear();
	//		goto done;
	//	}
	//	_kafErr_writeUnraisableMsg("in audit hook", nullptr);
	//}
	if (hook) {
		KafObject* args[3] = { typ, exc, tb };
		KafObject* result = kafObject_vectorCall(hook, args, 3, nullptr);
		if (result == nullptr) {
			//handle_systemExit();

			KafObject* exc2 = _kafErr_getRaisedException(_thread);
			fflush(stdout);
			//kafSys_writeStderr("Error in sys.excepthook:\n");
			kafErr_displayException(exc2);
			//kafSys_writeStderr("\nOriginal exception was:\n");
			kafErr_displayException(exc);
			KAF_DECREF(exc2);
		}
		else {
			KAF_DECREF(result);
		}
	}
	else {
		//kafSys_writeStderr("sys.excepthook is missing\n");
		kafErr_displayException(exc);
	}

done:
	KAF_XDECREF(typ);
	KAF_XDECREF(exc);
	KAF_XDECREF(tb);
}


void _kafErr_print(KafThread* _thread) { // 711
	_kafErr_printEx(_thread, 1);
}

void kafErr_printEx(KafIntT _setSysLastVars) { // 717
	KafThread* thread = _kafThread_get();
	_kafErr_printEx(thread, _setSysLastVars);
}

void kafErr_print(void) { // 724
	kafErr_printEx(1);
}

class ExceptionPrintContext { // 730
public:
	KafObject* file{};
	KafObject* seen{};            // Prevent cycles in recursion
};


static KafIntT printException_traceback(ExceptionPrintContext* ctx,
	KafObject* value) { // 755
	KafObject* f = ctx->file;
	KafIntT err = 0;

	KafObject* tb = kafException_getTraceback(value);
	if (tb and tb != KAF_NONE) {
		const char* header = EXCEPTION_TB_HEADER;
		err = _kafTraceBack_print(tb, header, f);
	}
	KAF_XDECREF(tb);
	return err;
}


static KafIntT printException_fileAndLine(ExceptionPrintContext* ctx,
	KafObject** value_p) { // 770
	KafObject* f = ctx->file;

	KafObject* tmp;
	KafIntT res = kafObject_getOptionalAttr(*value_p, &KAF_ID(PrintFileAndLine), &tmp);
	if (res <= 0) {
		if (res < 0) {
			kafErr_clear();
		}
		return 0;
	}
	KAF_DECREF(tmp);

	KafObject* filename = nullptr;
	KafSizeT lineno = 0;
	KafObject* v = kafObject_getAttr(*value_p, &KAF_ID(Filename));
	if (!v) {
		return -1;
	}
	if (v == KAF_NONE) {
		KAF_DECREF(v);
		KAF_DECLARE_STR(anon_string, "<نص>");
		filename = KAF_NEWREF(&KAF_STR(AnonString));
	}
	else {
		filename = v;
	}

	KafObject* line = kafUStr_fromFormat("  الملف \"%S\", السطر %zd\n",
		filename, lineno);
	KAF_DECREF(filename);
	if (line == nullptr) {
		goto error;
	}
	if (kafFile_writeObject(line, f, KAF_PRINT_RAW) < 0) {
		goto error;
	}
	KAF_CLEAR(line);

	return 0;

error:
	KAF_XDECREF(line);
	return -1;
}


static KafIntT printException_message(ExceptionPrintContext* ctx, KafObject* type,
	KafObject* value) { // 821
	KafObject* f = ctx->file;

	//if (kafErr_givenExceptionMatches(value, _kafExcMemoryError_)) {
	//	return -1;
	//}

	KafObject* modulename = kafObject_getAttr(type, &KAF_STR(__module__));
	if (modulename == nullptr or !KAFUSTR_CHECK(modulename)) {
		KAF_XDECREF(modulename);
		kafErr_clear();
		if (kafFile_writeString("<غير معروف>.", f) < 0) {
			return -1;
		}
	}
	else {
		if (!_kafUStr_equal(modulename, &KAF_STR(Builtins)) and
			!_kafUStr_equal(modulename, &KAF_STR(__main__)))
		{
			KafIntT res = kafFile_writeObject(modulename, f, KAF_PRINT_RAW);
			KAF_DECREF(modulename);
			if (res < 0) {
				return -1;
			}
			if (kafFile_writeString(".", f) < 0) {
				return -1;
			}
		}
		else {
			KAF_DECREF(modulename);
		}
	}

	KafObject* qualname = kafType_getQualName((KafTypeObject*)type);
	if (qualname == nullptr or !KAFUSTR_CHECK(qualname)) {
		KAF_XDECREF(qualname);
		kafErr_clear();
		if (kafFile_writeString("<غير معروف>", f) < 0) {
			return -1;
		}
	}
	else {
		KafIntT res = kafFile_writeObject(qualname, f, KAF_PRINT_RAW);
		KAF_DECREF(qualname);
		if (res < 0) {
			return -1;
		}
	}

	if (KAF_ISNONE(value)) {
		return 0;
	}

	KafObject* s = kafObject_str(value);
	if (s == nullptr) {
		kafErr_clear();
		if (kafFile_writeString(": <فشل الخلل نص()>", f) < 0) {
			return -1;
		}
	}
	else {
		if (!KAFUSTR_CHECK(s) or kafUStr_getLength(s) != 0) {
			if (kafFile_writeString(": ", f) < 0) {
				KAF_DECREF(s);
				return -1;
			}
		}
		KafIntT res = kafFile_writeObject(s, f, KAF_PRINT_RAW);
		KAF_DECREF(s);
		if (res < 0) {
			return -1;
		}
	}

	return 0;
}


static KafIntT print_exception(ExceptionPrintContext* ctx, KafObject* value) { // 908
	KafObject* f = ctx->file;

	if (!KAFEXCEPTIONINSTANCE_CHECK(value)) {
		//return printException_invalidType(ctx, value);
	}

	KAF_INCREF(value);
	fflush(stdout);

	if (printException_traceback(ctx, value) < 0) {
		goto error;
	}

	/* grab the type and notes now because value can change below */
	KafObject* type;
	type = (KafObject*)KAF_TYPE(value);

	if (printException_fileAndLine(ctx, &value) < 0) {
		goto error;
	}
	if (printException_message(ctx, type, value) < 0) {
		goto error;
	}
	if (kafFile_writeString("\n", f) < 0) {
		goto error;
	}
	KAF_DECREF(value);
	return 0;
error:
	KAF_DECREF(value);
	return -1;
}

// 959
static const char _causeMessage_[] =
"الخطأ في الأعلى يعتبر سبب مباشر "
"لهذا الخطأ:\n";

static const char _contextMessage_[] =
"بينما يتم التعامل مع الخطأ في الأعلى, "
"حدث خطأ آخر:\n";

static KafIntT printException_recursive(ExceptionPrintContext*, KafObject*); // 967

static KafIntT print_chained(ExceptionPrintContext* _ctx, KafObject* _value,
	const char* _message, const char* _tag) { // 970
	KafObject* f = _ctx->file;
	if (_kaf_enterRecursiveCall(" في print_chained")) {
		return -1;
	}
	KafIntT res = printException_recursive(_ctx, _value);
	_kaf_leaveRecursiveCall();
	if (res < 0) {
		return -1;
	}

	if (kafFile_writeString("\n", f) < 0) {
		return -1;
	}
	if (kafFile_writeString(_message, f) < 0) {
		return -1;
	}
	if (kafFile_writeString("\n", f) < 0) {
		return -1;
	}
	return 0;
}

static bool printException_seenLookup(ExceptionPrintContext* _ctx,
	KafObject* _value) { // 1002
	KafObject* checkID = kafLong_fromVoidPtr(_value);
	if (checkID == nullptr) {
		kafErr_clear();
		return true;
	}

	KafIntT inSeen = kafSet_contains(_ctx->seen, checkID);
	KAF_DECREF(checkID);
	if (inSeen == -1) {
		kafErr_clear();
		return true;
	}

	if (inSeen == 1) {
		/* value is in seen */
		return true;
	}
	return false;
}

static KafIntT printException_causeAndContext(ExceptionPrintContext* ctx,
	KafObject* value) { // 1011
	KafObject* value_id = kafLong_fromVoidPtr(value);
	if (value_id == nullptr or kafSet_add(ctx->seen, value_id) == -1) {
		kafErr_clear();
		KAF_XDECREF(value_id);
		return 0;
	}
	KAF_DECREF(value_id);

	if (!KAFEXCEPTIONINSTANCE_CHECK(value)) {
		return 0;
	}

	KafObject* cause = kafException_getCause(value);
	if (cause) {
		KafIntT err = 0;
		if (!printException_seenLookup(ctx, cause)) {
			err = print_chained(ctx, cause, _causeMessage_, "cause");
		}
		KAF_DECREF(cause);
		return err;
	}
	if (((KafBaseExceptionObject*)value)->suppressContext) {
		return 0;
	}
	KafObject* context = kafException_getContext(value);
	if (context) {
		KafIntT err = 0;
		if (!printException_seenLookup(ctx, context)) {
			err = print_chained(ctx, context, _contextMessage_, "context");
		}
		KAF_DECREF(context);
		return err;
	}
	return 0;
}

static KafIntT printException_recursive(ExceptionPrintContext* ctx,
	KafObject* value) { // 1051
	if (_kaf_enterRecursiveCall(" في دالة printException_recursive")) {
		return -1;
	}
	if (ctx->seen != nullptr) {
		/* Exception chaining */
		if (printException_causeAndContext(ctx, value) < 0) {
			goto error;
		}
	}
	if (print_exception(ctx, value) < 0) {
		goto error;
	}

	_kaf_leaveRecursiveCall();
	return 0;
error:
	_kaf_leaveRecursiveCall();
	return -1;
}

void _kafErr_display(KafObject* file, KafObject* unused,
	KafObject* value, KafObject* tb) { // 1075
	if (KAFEXCEPTIONINSTANCE_CHECK(value)
		and tb != nullptr and KAFTRACEBACK_CHECK(tb)) {
		KafObject* cur_tb = kafException_getTraceback(value);
		if (cur_tb == nullptr) {
			kafException_setTraceback(value, tb);
		}
		else {
			KAF_DECREF(cur_tb);
		}
	}

	//	KafIntT unhandled_keyboard_interrupt = _kafRuntime_.signals.unhandledKeyboardInterrupt;
	//
	//	// Try first with the stdlib traceback module
	//	KafObject* traceback_module = kafImport_importModule("traceback");
	//
	//	if (traceback_module == nullptr) {
	//		goto fallback;
	//	}
	//
	//	KafObject* print_exception_fn = kafObject_getAttrString(traceback_module, "_print_exception_bltin");
	//
	//	if (print_exception_fn == nullptr or !KAFCALLABLE_CHECK(print_exception_fn)) {
	//		KAF_DECREF(traceback_module);
	//		goto fallback;
	//	}
	//
	//	KafObject* result = kafObject_callOneArg(print_exception_fn, value);
	//
	//	KAF_DECREF(traceback_module);
	//	KAF_XDECREF(print_exception_fn);
	//	if (result) {
	//		KAF_DECREF(result);
	//		_kafRuntime_.signals.unhandledKeyboardInterrupt = unhandled_keyboard_interrupt;
	//		return;
	//	}
	//fallback:
	//	_kafRuntime_.signals.unhandledKeyboardInterrupt = unhandled_keyboard_interrupt;
	kafErr_clear();
	ExceptionPrintContext ctx{};
	ctx.file = file;

	ctx.seen = kafSet_new(nullptr);
	if (ctx.seen == nullptr) {
		kafErr_clear();
	}
	if (printException_recursive(&ctx, value) < 0) {
		kafErr_clear();
		//_kafObject_dump(value);
		fprintf(stderr, "النظام.إخراج_الخطأ مفقود\n");
	}
	KAF_XDECREF(ctx.seen);

	/* Call file.flush() */
	if (_kafFile_flush(file) < 0) {
		kafErr_clear();
	}
}

void kafErr_display(KafObject* unused, KafObject* value, KafObject* tb) { // 1151
	KafThread* tstate = _kafThread_get();
	KafObject* file = _kafSys_getAttr(tstate, &KAF_ID(Stderr));
	if (file == nullptr) {
		//_kafObject_dump(value);
		fprintf(stderr, "النظام.إخراج_الخطأ مفقود\n");
		return;
	}
	if (file == KAF_NONE) {
		return;
	}
	KAF_INCREF(file);
	_kafErr_display(file, nullptr, value, tb);
	KAF_DECREF(file);
}


void kafErr_displayException(KafObject* _exc) { // 1174
	kafErr_display(nullptr, _exc, nullptr);
}


static KafObject* _kafRun_stringFlagsWithName(const char* _str, KafObject* _name,
	KafIntT _start, KafObject* _globals, KafObject* _locals,
	KafCompilerFlags* _flags, KafIntT _generateNewSource) { // 1179
	KafObject* ret = nullptr;
	ModuleTy mod{};
	KafASTMem* astMem{};

	astMem = kafASTMem_new();
	if (astMem == nullptr)
		return nullptr;

	KafObject* source = nullptr;
	KAF_DECLARE_STR(AnonString, "<نص>");

	if (_name) {
		source = kafUStr_fromString(_str);
		if (!source) {
			kafErr_clear();
		}
	}
	else {
		_name = &KAF_STR(AnonString);
	}

	mod = _kafParser_astFromString(_str, _name, _start, _flags, astMem);

	if (mod != nullptr) {
		ret = run_mod(mod, _name, _globals, _locals, _flags, astMem, source, _generateNewSource);
	}
	KAF_XDECREF(source);
	kafASTMem_free(astMem);
	return ret;
}


static KafObject* kafRun_file(FILE* _fp, KafObject* _filename,
	KafIntT _start, KafObject* _globals, KafObject* _locals,
	KafIntT _closeIt, KafCompilerFlags* _flags) { // 1191
	KafASTMem* astMem = kafASTMem_new();
	if (astMem == nullptr) {
		return nullptr;
	}

	ModuleTy mod{};
	mod = kafParser_astFromFile(_fp, _start, _filename, nullptr, nullptr,
		nullptr, _flags, nullptr, nullptr, astMem);

	if (_closeIt) {
		fclose(_fp);
	}

	KafObject* ret{};
	if (mod != nullptr) {
		ret = run_mod(mod, _filename, _globals, _locals, _flags, astMem, nullptr, 0);
	}
	else {
		ret = nullptr;
	}
	kafASTMem_free(astMem);

	return ret;
}


KafObject* kafRun_stringFlags(const char* _str, KafIntT _start, KafObject* _globals,
	KafObject* _locals, KafCompilerFlags* _flags) { // 1215

	return _kafRun_stringFlagsWithName(_str, nullptr, _start, _globals, _locals, _flags, 0);
}


static KafObject* runEval_codeObj(KafThread* _thread, KafCodeObject* _co,
	KafObject* _globals, KafObject* _locals) { // 1258
	KafObject* v{};
	//_kafRuntime_.signals.unhandledKeyboardInterrupt = 0;

	if (!_globals or !KAFDICT_CHECK(_globals)) {
		kafErr_setString(_kafExcSystemError_, "متغير globals يجب أن يكون من نوع فهرس");
		return nullptr;
	}
	KafIntT hasBuiltins = kafDict_containsString(_globals, "__builtins__");
	if (hasBuiltins < 0) {
		return nullptr;
	}
	if (!hasBuiltins) {
		if (kafDict_setItemString(_globals, "__builtins__",
			_thread->interpreter->builtins) < 0) {
			return nullptr;
		}
	}

	v = kafEval_evalCode((KafObject*)_co, _globals, _locals);
	//if (!v and _kafErr_Occurred(_thread) == _kafExcKeyboardInterrupt_) {
	//	_kafRuntime_.signals.unhandledKeyboardInterrupt = 1;
	//}
	return v;
}

static void flush_ioStream(KafThread* _thread, KafObject* _name) { // 1268
	KafObject* f = _kafSys_getAttr(_thread, _name);
	if (f != nullptr) {
		if (_kafFile_flush(f) < 0) {
			kafErr_clear();
		}
	}
}

static void flush_io(void) { // 1279
	KafThread* thread = _kafThread_get();
	KafObject* exc = _kafErr_getRaisedException(thread);
	flush_ioStream(thread, &KAF_ID(Stderr));
	flush_ioStream(thread, &KAF_STR(Stdout));
	_kafErr_setRaisedException(thread, exc);
}

static KafObject* run_mod(ModuleTy _mod, KafObject* _filename,
	KafObject* _globals, KafObject* _locals, KafCompilerFlags* _flags,
	KafASTMem* _astMem, KafObject* _interactiveSrc, KafIntT _generateNewSource) { // 1299
	KafThread* thread = _kafThread_get();
	KafObject* interactiveFilename = _filename;
	if (_interactiveSrc) {
		KafInterpreter* interp = thread->interpreter;
		if (_generateNewSource) {
			//interactiveFilename = kafUStr_fromFormat(
			//	"%U-%d", _filename, interp->interactiveSrcCount++);
		}
		else {
			KAF_INCREF(interactiveFilename);
		}
		if (interactiveFilename == nullptr) {
			return nullptr;
		}
	}

	KafCodeObject* co = _kafAST_compile(_mod, interactiveFilename, _flags, -1, _astMem);
	if (co == nullptr) {
		if (_interactiveSrc) {
			KAF_DECREF(interactiveFilename);
		}
		return nullptr;
	}

	//if (_interactiveSrc) {
	//	KafObject* lineCacheModule = kafImport_importModule("linecache");

	//	if (lineCacheModule == nullptr) {
	//		KAF_DECREF(co);
	//		KAF_DECREF(interactiveFilename);
	//		return nullptr;
	//	}

	//	KafObject* printTBFunc = kafObject_getAttrString(lineCacheModule, "_register_code");

	//	if (printTBFunc == nullptr) {
	//		KAF_DECREF(co);
	//		KAF_DECREF(interactiveFilename);
	//		KAF_DECREF(lineCacheModule);
	//		return nullptr;
	//	}

	//	if (!kafCallable_check(printTBFunc)) {
	//		KAF_DECREF(co);
	//		KAF_DECREF(interactiveFilename);
	//		KAF_DECREF(lineCacheModule);
	//		KAF_DECREF(printTBFunc);
	//		kafErr_setString(_kafExcValueError_, "linecache._register_code is not callable");
	//		return nullptr;
	//	}

	//	KafObject* result = kafObject_callFunction(
	//		printTBFunc, "OOO",
	//		interactiveFilename,
	//		_interactiveSrc,
	//		_filename
	//	);

	//	KAF_DECREF(interactiveFilename);

	//	KAF_DECREF(lineCacheModule);
	//	KAF_XDECREF(printTBFunc);
	//	KAF_XDECREF(result);
	//	if (!result) {
	//		KAF_DECREF(co);
	//		return nullptr;
	//	}
	//}

	//if (_kafSys_audit(thread, "exec", "O", co) < 0) {
	//	KAF_DECREF(co);
	//	return nullptr;
	//}

	KafObject* v = runEval_codeObj(thread, co, _globals, _locals);
	KAF_DECREF(co);
	return v;
}




KafObject* kaf_compileStringObject(const char* _str, KafObject* _filename,
	KafIntT _start, KafCompilerFlags* _flags, KafIntT _optimize) { // 1456
	KafCodeObject* co{};
	ModuleTy mod{};
	KafASTMem* astMem = kafASTMem_new();
	if (astMem == nullptr)
		return nullptr;

	mod = _kafParser_astFromString(_str, _filename, _start, _flags, astMem);
	if (mod == nullptr) {
		kafASTMem_free(astMem);
		return nullptr;
	}
	if (_flags and (_flags->flags & KAFCF_ONLY_AST)) {
		if ((_flags->flags & KAFCF_OPTIMIZED_AST) == KAFCF_OPTIMIZED_AST) {
			if (_kafCompile_astOptimize(mod, _filename, _flags, _optimize, astMem) < 0) {
				return nullptr;
			}
		}
		KafObject* result = kafAST_mod2obj(mod);
		kafASTMem_free(astMem);
		return result;
	}
	co = _kafAST_compile(mod, _filename, _flags, _optimize, astMem);
	kafASTMem_free(astMem);
	return (KafObject*)co;
}

KafObject* kaf_compileStringExFlags(const char* _str, const char* _filenameStr,
	KafIntT _start, KafCompilerFlags* _flags, KafIntT _optimize) { // 1486
	KafObject* filename{}, * co{};
	filename = kafUStr_decodeFSDefault(_filenameStr);
	if (filename == nullptr)
		return nullptr;
	co = kaf_compileStringObject(_str, filename, _start, _flags, _optimize);
	KAF_DECREF(filename);
	return co;
}






const char* _kaf_sourceAsString(KafObject* _cmd, const char* _funcName,
	const char* _what, KafCompilerFlags* _cf,
	KafObject** _cmdCopy) {
	const char* str{};
	KafSizeT size{};
	KafBuffer view{};

	*_cmdCopy = nullptr;
	if (KAFUSTR_CHECK(_cmd)) {
		_cf->flags |= KAFCF_IGNORE_COOKIE;
		str = kafUStr_asUTF8AndSize(_cmd, &size);
		if (str == nullptr)
			return nullptr;
	}
	else if (KAFBYTES_CHECK(_cmd)) {
		str = KAFBYTES_AS_STRING(_cmd);
		size = KAFBYTES_GET_SIZE(_cmd);
	}
	else if (KAFBYTEARRAY_CHECK(_cmd)) {
		str = KAFBYTEARRAY_AS_STRING(_cmd);
		size = KAFBYTEARRAY_GET_SIZE(_cmd);
	}
	else if (kafObject_getBuffer(_cmd, &view, KAFBUF_SIMPLE) == 0) {
		*_cmdCopy = kafBytes_fromStringAndSize(
			(const char*)view.buf, view.len);
		kafBuffer_release(&view);
		if (*_cmdCopy == nullptr) {
			return nullptr;
		}
		str = KAFBYTES_AS_STRING(*_cmdCopy);
		size = KAFBYTES_GET_SIZE(*_cmdCopy);
	}
	else {
		kafErr_format(_kafExcTypeError_,
			"%s() المعامل الأول يجب أن يكون كائن %s",
			_funcName, _what);
		return nullptr;
	}

	if (strlen(str) != (size_t)size) {
		kafErr_setString(_kafExcSyntaxError_,
			"الشيفرة المصدرية لا يجب أن تحتوي على محارف فارغة");
		KAF_CLEAR(*_cmdCopy);
		return nullptr;
	}
	return str;
}
