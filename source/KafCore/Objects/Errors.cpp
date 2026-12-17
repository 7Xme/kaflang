#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_InitConfig.h"
#include "KafCore_Errors.h"
#include "KafCore_State.h"
#include "KafCore_StructSeq.h"
#include "KafCore_SysModule.h"
#include "KafCore_Traceback.h"





void _kafErr_setRaisedException(KafThread* _thread, KafObject* _exc) { // 24
	KafObject* old_exc = _thread->currentException;
	_thread->currentException = _exc;
	KAF_XDECREF(old_exc);
}


static KafObject* _kafErr_createException(KafObject* _exceptionType,
	KafObject* _value) { // 32
	KafObject* exc{};

	if (_value == nullptr or _value == KAF_NONE) {
		exc = _kafObject_callNoArgs(_exceptionType);
	}
	else if (KAFTUPLE_CHECK(_value)) {
		exc = kafObject_call(_exceptionType, _value, nullptr);
	}
	else {
		exc = kafObject_callOneArg(_exceptionType, _value);
	}

	if (exc != nullptr and !KAFEXCEPTIONINSTANCE_CHECK(exc)) {
		kafErr_format(_kafExcTypeError_,
			"calling %R should have returned an instance of "
			"BaseException, not %s",
			_exceptionType, KAF_TYPE(exc)->name);
		KAF_CLEAR(exc);
	}

	return exc;
}


void _kafErr_restore(KafThread* _thread, KafObject* _type, KafObject* _value,
	KafObject* _traceback) { // 58
	if (_type == nullptr) {
		_kafErr_setRaisedException(_thread, nullptr);
		return;
	}
	if (_value != nullptr and _type == (KafObject*)KAF_TYPE(_value)) {
		/* Already normalized */
	}
	else {
		KafObject* exc = _kafErr_createException(_type, _value);
		KAF_XDECREF(_value);
		if (exc == nullptr) {
			KAF_DECREF(_type);
			KAF_XDECREF(_traceback);
			return;
		}
		_value = exc;
	}

	if (_traceback != nullptr and !KAFTRACEBACK_CHECK(_traceback)) {
		if (_traceback == KAF_NONE) {
			KAF_DECREF(KAF_NONE);
			_traceback = nullptr;
		}
		else {
			kafErr_setString(_kafExcTypeError_, "نظام التتبع العكسي يجب أن يكون من نوع تتبع_عكسي او عدم");
			KAF_XDECREF(_value);
			KAF_DECREF(_type);
			KAF_XDECREF(_traceback);
			return;
		}
	}
	KafObject* old_traceback = ((KafBaseExceptionObject*)_value)->traceback;
	((KafBaseExceptionObject*)_value)->traceback = _traceback;
	KAF_XDECREF(old_traceback);
	_kafErr_setRaisedException(_thread, _value);
	KAF_DECREF(_type);
}






void kafErr_restore(KafObject* _type,
	KafObject* _value, KafObject* _traceback) { // 104
	KafThread* tstate = _kafThread_get();
	_kafErr_restore(tstate, _type, _value, _traceback);
}


void kafErr_setRaisedException(KafObject* _exc) { // 111
	KafThread* thread = _kafThread_get();
	_kafErr_setRaisedException(thread, _exc);
}


KafErrStackItem* _kafErr_getTopMostException(KafThread* _thread) { // 118
	KafErrStackItem* excInfo = _thread->excInfo;

	while (excInfo->excValue == nullptr
		and excInfo->previousItem != nullptr) {
		excInfo = excInfo->previousItem;
	}
	return excInfo;
}



static KafObject* getNormalization_failureNote(KafThread* tstate,
	KafObject* exception, KafObject* value) { // 132
	KafObject* args = kafObject_repr(value);
	if (args == nullptr) {
		_kafErr_clear(tstate);
		args = kafUStr_fromFormat("<unknown>");
	}
	KafObject* note{};
	const char* tpname = ((KafTypeObject*)exception)->name;
	if (args == nullptr) {
		_kafErr_clear(tstate);
		note = kafUStr_fromFormat("Normalization failed: type=%s", tpname);
	}
	else {
		note = kafUStr_fromFormat("Normalization failed: type=%s args=%S",
			tpname, args);
		KAF_DECREF(args);
	}
	return note;
}




void _kafErr_setObject(KafThread* _thread,
	KafObject* _exception, KafObject* _value) { // 154
	KafObject* excValue{};
	KafObject* tb = nullptr;

	if (_exception != nullptr and
		not KAFEXCEPTIONCLASS_CHECK(_exception)) {
		_kafErr_format(_thread, _kafExcSystemError_,
			"_kafErr_setObject: "
			"الخطأ %R ليس صنف فرعي من خطأ_اساس",
			_exception);
		return;
	}
	/* Normalize the exception */
	KafIntT isSubclass = 0;
	if (_value != nullptr and KAFEXCEPTIONINSTANCE_CHECK(_value)) {
		isSubclass = kafObject_isSubclass((KafObject*)KAF_TYPE(_value), _exception);
		if (isSubclass < 0) {
			return;
		}
	}
	KAF_XINCREF(_value);
	if (!isSubclass) {
		_kafErr_clear(_thread);

		KafObject* fixedValue = _kafErr_createException(_exception, _value);
		if (fixedValue == nullptr) {
			KafObject* exc = _kafErr_getRaisedException(_thread);

			KafObject* note = getNormalization_failureNote(_thread, _exception, _value);
			KAF_XDECREF(_value);
			if (note != nullptr) {
				_kafException_addNote(exc, note);
				KAF_DECREF(note);
			}
			_kafErr_setRaisedException(_thread, exc);
			return;
		}
		KAF_XSETREF(_value, fixedValue);
	}

	excValue = _kafErr_getTopMostException(_thread)->excValue;
	if (excValue != nullptr and excValue != KAF_NONE) {
		KAF_INCREF(excValue);
		if (excValue != _value) {
			KafObject* o_ = excValue, * context{};
			KafObject* slowObj = o_;
			KafIntT slowUpdateToggle = 0;
			while ((context = kafException_getContext(o_))) {
				KAF_DECREF(context);
				if (context == _value) {
					kafException_setContext(o_, nullptr);
					break;
				}
				o_ = context;
				if (o_ == slowObj) {
					break;
				}
				if (slowUpdateToggle) {
					slowObj = kafException_getContext(slowObj);
					KAF_DECREF(slowObj);
				}
				slowUpdateToggle = not slowUpdateToggle;
			}
			kafException_setContext(_value, excValue);
		}
		else {
			KAF_DECREF(excValue);
		}
	}
	if (KAFEXCEPTIONINSTANCE_CHECK(_value)) {
		tb = kafException_getTraceback(_value);
	}
	_kafErr_restore(_thread, KAF_NEWREF(KAF_TYPE(_value)), _value, tb);
}







void kafErr_setObject(KafObject* _exception, KafObject* _value) { // 246
	KafThread* thread = _kafThread_get();
	_kafErr_setObject(thread, _exception, _value);
}

void _kafErr_setKeyError(KafObject* _arg) { // 257
	KafThread* thread = _kafThread_get();
	KafObject* exc = kafObject_callOneArg(_kafExcKeyError_, _arg);
	if (!exc) {
		/* caller will expect error to be set anyway */
		return;
	}

	_kafErr_setObject(thread, (KafObject*)KAF_TYPE(exc), exc);
	KAF_DECREF(exc);
}

void _kafErr_setString(KafThread* _thread, KafObject* _exception,
	const char* _string) { // 285
	KafObject* value = kafUStr_fromString(_string);
	if (value != nullptr) {
		_kafErr_setObject(_thread, _exception, value);
		KAF_DECREF(value);
	}
}


void kafErr_setString(KafObject* _exception, const char* _string) { // 296
	KafThread* thread = _kafThread_get();
	_kafErr_setString(thread, _exception, _string);
}


KafObject* KAF_HOT_FUNCTION kafErr_occurred(void) { // 304
	KafThread* thread = _kafThread_get();
	return _kafErr_occurred(thread);
}


KafIntT kafErr_givenExceptionMatches(KafObject* _err, KafObject* _exc) { // 315
	if (_err == nullptr or _exc == nullptr) {
		return 0;
	}
	if (KAFTUPLE_CHECK(_exc)) {
		KafSizeT i{}, n{};
		n = kafTuple_size(_exc);
		for (i = 0; i < n; i++) {
			/* Test recursively */
			if (kafErr_givenExceptionMatches(
				_err, KAFTUPLE_GET_ITEM(_exc, i))) {
				return 1;
			}
		}
		return 0;
	}
	/* err might be an instance, so check its class. */
	if (KAFEXCEPTIONINSTANCE_CHECK(_err))
		_err = KAFEXCEPTIONINSTANCE_CLASS(_err);

	if (KAFEXCEPTIONCLASS_CHECK(_err) and KAFEXCEPTIONCLASS_CHECK(_exc)) {
		return kafType_isSubType((KafTypeObject*)_err, (KafTypeObject*)_exc);
	}

	return _err == _exc;
}

KafIntT _kafErr_exceptionMatches(KafThread* _thread, KafObject* _exc) { // 347
	return kafErr_givenExceptionMatches(_kafErr_occurred(_thread), _exc);
}


KafIntT kafErr_exceptionMatches(KafObject* _exc) { // 354
	KafThread* thread = _kafThread_get();
	return _kafErr_exceptionMatches(thread, _exc);
}


KafObject* _kafErr_getRaisedException(KafThread* _thread) { // 483
	KafObject* exc = _thread->currentException;
	_thread->currentException = nullptr;
	return exc;
}

KafObject* kafErr_getRaisedException(void) { // 490
	KafThread* tstate = _kafThread_get();
	return _kafErr_getRaisedException(tstate);
}


void _kafErr_fetch(KafThread* tstate, KafObject** p_type, KafObject** p_value,
	KafObject** p_traceback) { // 497
	KafObject* exc = _kafErr_getRaisedException(tstate);
	*p_value = exc;
	if (exc == nullptr) {
		*p_type = nullptr;
		*p_traceback = nullptr;
	}
	else {
		*p_type = KAF_NEWREF(KAF_TYPE(exc));
		*p_traceback = KAF_XNEWREF(((KafBaseExceptionObject*)exc)->traceback);
	}
}

void kafErr_fetch(KafObject** _pType, KafObject** _pValue,
	KafObject** _pTraceback) { // 514
	KafThread* tstate = _kafThread_get();
	_kafErr_fetch(tstate, _pType, _pValue, _pTraceback);
}


void _kafErr_clear(KafThread* _thread) { // 522
	_kafErr_restore(_thread, nullptr, nullptr, nullptr);
}


void kafErr_clear(void) { // 529
	KafThread* tstate = _kafThread_get();
	_kafErr_clear(tstate);
}


void _kafErr_setHandledException(KafThread* _thread, KafObject* _exc) { // 593
	KAF_XSETREF(_thread->excInfo->excValue, KAF_XNEWREF(_exc == KAF_NONE ? nullptr : _exc));
}

void kafErr_setHandledException(KafObject* _exc) { // 599
	KafThread* thread = _kafThread_get();
	_kafErr_setHandledException(thread, _exc);
}


void _kafErr_chainExceptions1(KafObject* _exc) { // 686
	if (_exc == nullptr) {
		return;
	}
	KafThread* thread = _kafThread_get();
	if (_kafErr_occurred(thread)) {
		KafObject* exc2 = _kafErr_getRaisedException(thread);
		kafException_setContext(exc2, _exc);
		_kafErr_setRaisedException(thread, exc2);
	}
	else {
		_kafErr_setRaisedException(thread, _exc);
	}
}



void _kafErr_chainStackItem(void) { // 710
	KafThread* tstate = _kafThread_get();

	KafErrStackItem* exc_info = tstate->excInfo;
	if (exc_info->excValue == nullptr or exc_info->excValue == KAF_NONE) {
		return;
	}

	KafObject* exc = _kafErr_getRaisedException(tstate);

	_kafErr_setObject(tstate, (KafObject*)KAF_TYPE(exc), exc);
	KAF_DECREF(exc);
}


KafObject* kafErr_setFromErrnoWithFilenameObject(KafObject* _exc,
	KafObject* _fileNameObject) { // 783
	return kafErr_setFromErrnoWithFilenameObjects(_exc, _fileNameObject, nullptr);
}

KafObject* kafErr_setFromErrnoWithFilenameObjects(KafObject* exc,
	KafObject* filenameObject, KafObject* filenameObject2) { // 789
	KafThread* tstate = _kafThread_get();
	KafObject* message{};
	KafObject* v{}, * args{};
	KafIntT i = errno;
#ifdef _WINDOWS
	WCHAR* s_buf = nullptr;
#endif /* Unix/Windows */

#ifdef EINTR
	//if (i == EINTR and kafErr_checkSignals())
	//	return nullptr;
#endif

#ifndef _WINDOWS
	if (i != 0) {
		const char* s = strerror(i);
		message = kafUStr_decodeLocale(s, "surrogateescape");
	}
	else {
		/* Sometimes errno didn't get set */
		message = kafUStr_fromString("Error");
	}
#else
	if (i == 0)
		message = kafUStr_fromString("Error"); /* Sometimes errno didn't get set */
	else {
		if (i > 0 and i < _sys_nerr) {
			message = kafUStr_fromString(_sys_errlist[i]);
		}
		else {
			int len = FormatMessageW(
				FORMAT_MESSAGE_ALLOCATE_BUFFER |
				FORMAT_MESSAGE_FROM_SYSTEM |
				FORMAT_MESSAGE_IGNORE_INSERTS,
				nullptr,                   /* no message source */
				i,
				MAKELANGID(LANG_NEUTRAL,
					SUBLANG_DEFAULT),
				/* Default language */
				(LPWSTR)&s_buf,
				0,                      /* size not used */
				nullptr);                  /* no args */
			if (len == 0) {
				/* Only ever seen this in out-of-mem
				   situations */
				s_buf = nullptr;
				message = kafUStr_fromFormat("Windows Error 0x%x", i);
			}
			else {
				/* remove trailing cr/lf and dots */
				while (len > 0 and (s_buf[len - 1] <= L' ' or s_buf[len - 1] == L'.'))
					s_buf[--len] = L'\0';
				message = kafUStr_fromWideChar(s_buf, len);
			}
		}
	}
#endif /* Unix/Windows */

	if (message == nullptr) {
	#ifdef _WINDOWS
		LocalFree(s_buf);
	#endif
		return nullptr;
	}

	if (filenameObject != nullptr) {
		if (filenameObject2 != nullptr)
			args = kaf_buildValue("(iOOiO)", i, message, filenameObject, 0, filenameObject2);
		else
			args = kaf_buildValue("(iOO)", i, message, filenameObject);
	}
	else {
		args = kaf_buildValue("(iO)", i, message);
	}
	KAF_DECREF(message);

	if (args != nullptr) {
		v = kafObject_call(exc, args, nullptr);
		KAF_DECREF(args);
		if (v != nullptr) {
			_kafErr_setObject(tstate, (KafObject*)KAF_TYPE(v), v);
			KAF_DECREF(v);
		}
	}
#ifdef _WINDOWS
	LocalFree(s_buf);
#endif
	return nullptr;
}


#ifdef _WINDOWS // 911

KafObject* kafErr_setExcFromWindowsErrWithFilenameObject(
	KafObject* exc, KafIntT ierr, KafObject* filenameObject) { // 913
	return kafErr_setExcFromWindowsErrWithFilenameObjects(exc, ierr,
		filenameObject, nullptr);
}

KafObject* kafErr_setExcFromWindowsErrWithFilenameObjects(
	KafObject* exc, KafIntT ierr, KafObject* filenameObject, KafObject* filenameObject2) { // 922
	KafThread* tstate = _kafThread_get();
	KafIntT len{};
	WCHAR* s_buf = nullptr; /* Free via LocalFree */
	KafObject* message{};
	KafObject* args{}, * v{};

	DWORD err = (DWORD)ierr;
	if (err == 0) {
		err = GetLastError();
	}

	len = FormatMessageW(
		/* Error API error */
		FORMAT_MESSAGE_ALLOCATE_BUFFER |
		FORMAT_MESSAGE_FROM_SYSTEM |
		FORMAT_MESSAGE_IGNORE_INSERTS,
		nullptr,           /* no message source */
		err,
		MAKELANGID(LANG_NEUTRAL,
			SUBLANG_DEFAULT), /* Default language */
		(LPWSTR)&s_buf,
		0,              /* size not used */
		nullptr);          /* no args */
	if (len == 0) {
		/* Only seen this in out of mem situations */
		message = kafUStr_fromFormat("Windows Error 0x%x", err);
		s_buf = nullptr;
	}
	else {
		/* remove trailing cr/lf and dots */
		while (len > 0 and (s_buf[len - 1] <= L' ' || s_buf[len - 1] == L'.'))
			s_buf[--len] = L'\0';
		message = kafUStr_fromWideChar(s_buf, len);
	}

	if (message == nullptr) {
		LocalFree(s_buf);
		return nullptr;
	}

	if (filenameObject == nullptr) {
		filenameObject = filenameObject2 = KAF_NONE;
	}
	else if (filenameObject2 == nullptr)
		filenameObject2 = KAF_NONE;
	args = kaf_buildValue("(iOOiO)", 0, message, filenameObject, err, filenameObject2);
	KAF_DECREF(message);

	if (args != nullptr) {
		v = kafObject_call(exc, args, nullptr);
		KAF_DECREF(args);
		if (v != nullptr) {
			_kafErr_setObject(tstate, (KafObject*)KAF_TYPE(v), v);
			KAF_DECREF(v);
		}
	}
	LocalFree(s_buf);
	return nullptr;
}

#endif /* _WINDOWS */ // 1046

static KafObject* _kafErr_setImportErrorSubclassWithNameFrom(
	KafObject* exception, KafObject* msg,
	KafObject* name, KafObject* path, KafObject* from_name) { // 1049
	KafThread* tstate = _kafThread_get();
	KafIntT issubclass{};
	KafObject* kwargs{}, * error{};

	issubclass = kafObject_isSubclass(exception, _kafExcImportError_);
	if (issubclass < 0) {
		return nullptr;
	}
	else if (!issubclass) {
		_kafErr_setString(tstate, _kafExcTypeError_,
			"تجاوز الاصناف الفرعية ل خطأ_استيراد");
		return nullptr;
	}

	if (msg == nullptr) {
		_kafErr_setString(tstate, _kafExcTypeError_,
			"يتوقع وجود رسالة خطأ");
		return nullptr;
	}

	if (name == nullptr) {
		name = KAF_NONE;
	}
	if (path == nullptr) {
		path = KAF_NONE;
	}
	if (from_name == nullptr) {
		from_name = KAF_NONE;
	}


	kwargs = kafDict_new();
	if (kwargs == nullptr) {
		return nullptr;
	}
	if (kafDict_setItemString(kwargs, "اسم", name) < 0) {
		goto done;
	}
	if (kafDict_setItemString(kwargs, "مسار", path) < 0) {
		goto done;
	}
	if (kafDict_setItemString(kwargs, "اسم_من", from_name) < 0) {
		goto done;
	}

	error = kafObject_vectorCallDict(exception, &msg, 1, kwargs);
	if (error != nullptr) {
		_kafErr_setObject(tstate, (KafObject*)KAF_TYPE(error), error);
		KAF_DECREF(error);
	}

done:
	KAF_DECREF(kwargs);
	return nullptr;
}

KafObject* kafErr_setImportErrorSubclass(KafObject* _exception, KafObject* _msg,
	KafObject* _name, KafObject* _path) { // 1111
	return _kafErr_setImportErrorSubclassWithNameFrom(_exception, _msg, _name, _path, nullptr);
}


KafObject* kafErr_setImportError(KafObject* _msg,
	KafObject* _name, KafObject* _path) { // 1124
	return kafErr_setImportErrorSubclass(_kafExcImportError_, _msg, _name, _path);
}


static KafObject* _kafErr_formatV(KafThread* _thread, KafObject* _exception,
	const char* _format, va_list _vargs) { // 1152
	KafObject* string{};

	_kafErr_clear(_thread);

	string = kafUStr_fromFormatV(_format, _vargs);
	if (string != nullptr) {
		_kafErr_setObject(_thread, _exception, string);
		KAF_DECREF(string);
	}
	return nullptr;
}



KafObject* _kafErr_format(KafThread* _thread, KafObject* _exception,
	const char* _format, ...) { // 1179
	va_list vargs{};
	va_start(vargs, _format);
	_kafErr_formatV(_thread, _exception, _format, vargs);
	va_end(vargs);
	return nullptr;
}


KafObject* kafErr_format(KafObject* _exception,
	const char* _format, ...) { // 1191
	KafThread* thread = _kafThread_get();
	va_list vargs{};
	va_start(vargs, _format);
	_kafErr_formatV(thread, _exception, _format, vargs);
	va_end(vargs);
	return nullptr;
}



KafObject* kafErr_newException(const char* _name, KafObject* _base,
	KafObject* _dict) { // 1231
	KafThread* thread = _kafThread_get();
	KafObject* moduleName = nullptr;
	KafObject* myDict = nullptr;
	KafObject* bases = nullptr;
	KafObject* result = nullptr;

	const char *dot = strrchr(_name, '.');
	if (dot == nullptr) {
		_kafErr_setString(thread, _kafExcSystemError_,
			"kafErr_newException: متغير الاسم يجب أن يكون وحدة.صنف");
		return nullptr;
	}
	if (_base == nullptr) {
		_base = _kafExcException_;
	}
	if (_dict == nullptr) {
		_dict = myDict = kafDict_new();
		if (_dict == nullptr)
			goto failure;
	}

	KafIntT r; r = kafDict_contains(_dict, &KAF_STR(__module__));
	if (r < 0) {
		goto failure;
	}
	if (r == 0) {
		moduleName = kafUStr_fromStringAndSize(_name,
			(KafSizeT)(dot-_name));
		if (moduleName == nullptr)
			goto failure;
		if (kafDict_setItem(_dict, &KAF_STR(__module__), moduleName) != 0)
			goto failure;
	}
	if (KAFTUPLE_CHECK(_base)) {
		bases = KAF_NEWREF(_base);
	} else {
		bases = kafTuple_pack(1, _base);
		if (bases == nullptr)
			goto failure;
	}
	/* Create a real class. */
	result = kafObject_callFunction((KafObject*)&_kafTypeType_, "sOO",
		dot+1, bases, _dict);
failure:
	KAF_XDECREF(bases);
	KAF_XDECREF(myDict);
	KAF_XDECREF(moduleName);
	return result;
}









static void kafErr_syntaxLocationObjectEx(KafObject* _filename,
	KafIntT _lineno, KafIntT _colOffset, KafIntT _endLineno, KafIntT _endColOffset) { // 1721
	KafThread* thread = _kafThread_get();

	/* add attributes for the line number and filename for the error */
	KafObject *exc = _kafErr_getRaisedException(thread);
	/* XXX check that it is, indeed, a syntax error. It might not
	* be, though. */
	KafObject *tmp = kafLong_fromLong(_lineno);
	if (tmp == nullptr) {
		_kafErr_clear(thread);
	}
	else {
		if (kafObject_setAttr(exc, &KAF_ID(Lineno), tmp)) {
			_kafErr_clear(thread);
		}
		KAF_DECREF(tmp);
	}
	tmp = nullptr;
	if (_colOffset >= 0) {
		tmp = kafLong_fromLong(_colOffset);
		if (tmp == nullptr) {
			_kafErr_clear(thread);
		}
	}
	if (kafObject_setAttr(exc, &KAF_ID(Offset), tmp ? tmp : KAF_NONE)) {
		_kafErr_clear(thread);
	}
	KAF_XDECREF(tmp);

	tmp = nullptr;
	if (_endLineno >= 0) {
		tmp = kafLong_fromLong(_endLineno);
		if (tmp == nullptr) {
			_kafErr_clear(thread);
		}
	}
	if (kafObject_setAttr(exc, &KAF_ID(EndLineno), tmp ? tmp : KAF_NONE)) {
		_kafErr_clear(thread);
	}
	KAF_XDECREF(tmp);

	tmp = nullptr;
	if (_endColOffset >= 0) {
		tmp = kafLong_fromLong(_endColOffset);
		if (tmp == nullptr) {
			_kafErr_clear(thread);
		}
	}
	if (kafObject_setAttr(exc, &KAF_ID(EndOffset), tmp ? tmp : KAF_NONE)) {
		_kafErr_clear(thread);
	}
	KAF_XDECREF(tmp);

	tmp = nullptr;
	if (_filename != nullptr) {
		if (kafObject_setAttr(exc, &KAF_ID(Filename), _filename)) {
			_kafErr_clear(thread);
		}

		tmp = kafErr_programTextObject(_filename, _lineno);
		if (tmp) {
			if (kafObject_setAttr(exc, &KAF_ID(Text), tmp)) {
				_kafErr_clear(thread);
			}
			KAF_DECREF(tmp);
		}
		else {
			_kafErr_clear(thread);
		}
	}
	if ((KafObject *)KAF_TYPE(exc) != _kafExcSyntaxError_) {
		KafIntT rc = kafObject_hasAttrWithError(exc, &KAF_ID(Msg));
		if (rc < 0) {
			_kafErr_clear(thread);
		}
		else if (!rc) {
			tmp = kafObject_str(exc);
			if (tmp) {
				if (kafObject_setAttr(exc, &KAF_ID(Msg), tmp)) {
					_kafErr_clear(thread);
				}
				KAF_DECREF(tmp);
			}
			else {
				_kafErr_clear(thread);
			}
		}

		rc = kafObject_hasAttrWithError(exc, &KAF_ID(PrintFileAndLine));
		if (rc < 0) {
			_kafErr_clear(thread);
		}
		else if (!rc) {
			if (kafObject_setAttr(exc, &KAF_ID(PrintFileAndLine), KAF_NONE)) {
				_kafErr_clear(thread);
			}
		}
	}
	_kafErr_setRaisedException(thread, exc);
}









void kafErr_rangedSyntaxLocationObject(KafObject* _filename, KafIntT _lineno,
	KafIntT _colOffset, KafIntT _endLineno, KafIntT _endColOffset) { // 1830
	kafErr_syntaxLocationObjectEx(_filename, _lineno, _colOffset, _endLineno, _endColOffset);
}


void _kafErr_raiseSyntaxError(KafObject* _msg, KafObject* _filename, KafIntT _lineno, KafIntT _colOffset,
	KafIntT _endLineno, KafIntT _endColOffset) { // 1856
	KafObject* text = kafErr_programTextObject(_filename, _lineno);
	if (text == nullptr) {
		text = KAF_NEWREF(KAF_NONE);
	}
	KafObject* args = kaf_buildValue("O(OiiOii)", _msg, _filename,
		_lineno, _colOffset, text,
		_endLineno, _endColOffset);
	if (args == nullptr) {
		goto exit;
	}
	kafErr_setObject(_kafExcSyntaxError_, args);
exit:
	KAF_DECREF(text);
	KAF_XDECREF(args);
}


static KafObject* err_programText(FILE* _fp, KafIntT _lineno, const char* _encoding) { // 1905
	char linebuf[1000]{};
	KafUSizeT line_size = 0;

	for (KafIntT i = 0; i < _lineno; ) {
		line_size = 0;
		if (_kafUniversal_newLineFGetsWithSize(linebuf, sizeof(linebuf),
			_fp, nullptr, &line_size) == nullptr) {
			/* Error or EOF. */
			return nullptr;
		}
		if (i + 1 < _lineno
			and line_size == sizeof(linebuf) - 1
			and linebuf[sizeof(linebuf) - 2] != '\n') {
			continue;
		}
		i++;
	}

	const char* line = linebuf;
	/* Skip BOM. */
	if (_lineno == 1 and line_size >= 3 and memcmp(line, "\xef\xbb\xbf", 3) == 0) {
		line += 3;
		line_size -= 3;
	}
	KafObject* res = kafUStr_decode(line, line_size, _encoding, "replace");
	if (res == nullptr) {
		kafErr_clear();
	}
	return res;
}

extern char* _kafTokenizer_findEncodingFilename(KafIntT, KafObject*); // 1964

KafObject* _kafErr_programDecodedTextObject(KafObject* filename, KafIntT lineno,
	const char* encoding) { // 1966
	char* found_encoding = nullptr;
	if (filename == nullptr or lineno <= 0) {
		return nullptr;
	}

	FILE* fp = _kaf_fOpenObj(filename, "r");
	if (fp == nullptr) {
		kafErr_clear();
		return nullptr;
	}
	if (encoding == nullptr) {
		KafIntT fd = fileno(fp);
		found_encoding = _kafTokenizer_findEncodingFilename(fd, filename);
		encoding = found_encoding;
		if (encoding == nullptr) {
			kafErr_clear();
			encoding = "utf-8";
		}
		/* Reset position */
		if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {
			fclose(fp);
			kafMem_dataFree(found_encoding);
			return nullptr;
		}
	}
	KafObject* res = err_programText(fp, lineno, encoding);
	fclose(fp);
	kafMem_dataFree(found_encoding);
	return res;
}




KafObject* kafErr_programTextObject(KafObject* _filename, KafIntT _lineno) { // 2000
	return _kafErr_programDecodedTextObject(_filename, _lineno, nullptr);
}
