#include "kaf.h"

#include "KafCore_Memory.h"
#include "KafCore_Call.h"
#include "KafCore_Dict.h"
#include "KafCore_State.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Tuple.h"
#include "KafCore_Object.h"
#include "KafCore_Eval.h"
#include "KafCore_Errors.h"



static KafObject* null_error(KafThread* _tstate) { // 13
	if (!_kafErr_occurred(_tstate)) {
		_kafErr_setString(_tstate, _kafExcSystemError_,
			"معامل عدم ضمن إجراء داخلي");
	}
	return nullptr;
}

KafObject* _kaf_checkFunctionResult(KafThread* _thread,
	KafObject* _callable, KafObject* _result, const wchar_t* _where) { // 24

	if (_result == nullptr) {
		if (!_kafErr_occurred(_thread)) {
			if (_callable)
				_kafErr_format(_thread, _kafExcSystemError_,
					"%R قام بالإرجاع بدون ضبط خطأ", _callable);
			else
				_kafErr_format(_thread, _kafExcSystemError_,
					"%s قام بالإرجاع بدون ضبط خطأ", _where);
			return nullptr;
		}
	}
	else {
		if (_kafErr_occurred(_thread)) {
			KAF_DECREF(_result);

			//if (_callable) {
			//	kafErr_formatFromCauseThread(
			//		_thread, _kafExcSystemError_,
			//		"%R returned a result with an exception set", _callable);
			//}
			//else {
			//	kafErr_formatFromCauseThread(
			//		_thread, _kafExcSystemError_,
			//		"%s returned a result with an exception set", _where);
			//}
			return nullptr;
		}
	}
	return _result;
}

/* --- Core KafObject call functions ------------------------------- */

/* Call a callable Kaf object without any arguments */
KafObject* kafObject_callNoArgs(KafObject* func) { // 101
	//EVAL_CALL_STAT_INC_IF_FUNCTION(EVAL_CALL_API, func);
	KafThread* thread = _kafThread_get();
	return _kafObject_vectorCallThread(thread, func, nullptr, 0, nullptr);
}

KafObject* _kafObject_vectorCallDictThread(KafThread* _thread, KafObject* _callable,
	KafObject* const* _args, KafUSizeT _nargsf, KafObject* _kwargs) { // 110
	KafSizeT nargs = KAFVECTORCALL_NARGS(_nargsf);

	VectorCallFunc func = kafVectorCall_function(_callable);
	if (func == nullptr) {
		/* Use call instead */
		return kafObject_makeTpCall(_thread, _callable, _args, nargs, _kwargs);
	}

	KafObject* res{};
	if (_kwargs == nullptr or KAFDICT_GET_SIZE(_kwargs) == 0) {
		res = func(_callable, _args, _nargsf, nullptr);
	}
	else {
		KafObject* kwnames{};
		KafObject* const* newargs{};
		newargs = _kafStack_unpackDict(_thread,
			_args, nargs,
			_kwargs, &kwnames);
		if (newargs == nullptr) {
			return nullptr;
		}
		res = func(_callable, newargs,
			nargs | KAF_VECTORCALL_ARGUMENTS_OFFSET, kwnames);
		_kafStack_unpackDictFree(newargs, nargs, kwnames);
	}
	return _kaf_checkFunctionResult(_thread, _callable, res, nullptr);
}

KafObject* kafObject_vectorCallDict(KafObject* _callable, KafObject* const* _args,
	KafUSizeT _nargsf, KafObject* _kwargs) { // 154
	KafThread* tstate = _kafThread_get();
	return _kafObject_vectorCallDictThread(tstate, _callable, _args, _nargsf, _kwargs);
}

static void object_isNotCallable(KafThread* _thread, KafObject* _callable) { // 163
	if (KAF_IS_TYPE(_callable, &_kafModuleType_)) {
		KafObject* name = kafModule_getNameObject(_callable);
		if (name == nullptr) {
			_kafErr_clear(_thread);
			goto basic_type_error;
		}
		KafObject* attr{};
		KafIntT res = kafObject_getOptionalAttr(_callable, name, &attr);
		if (res < 0) {
			_kafErr_clear(_thread);
		}
		else if (res > 0 and kafCallable_check(attr)) {
			_kafErr_format(_thread, _kafExcTypeError_,
				"الكائن '%.200s' غير قابل للإستدعاء. "
				"هل تقصد: '%U.%U(...)'?",
				KAF_TYPE(_callable)->name, name, name);
			KAF_DECREF(attr);
			KAF_DECREF(name);
			return;
		}
		KAF_XDECREF(attr);
		KAF_DECREF(name);
	}
basic_type_error:
	_kafErr_format(_thread, _kafExcTypeError_, "الكائن '%.200s' غير قابل للإستدعاء", KAF_TYPE(_callable)->name);
}

KafObject* kafObject_makeTpCall(KafThread* _thread, KafObject* _callable,
	KafObject* const* _args, KafSizeT _nargs, KafObject* _keywords) { // 200

	TernaryFunc call = KAF_TYPE(_callable)->call;
	if (call == nullptr) {
		object_isNotCallable(_thread, _callable);
		return nullptr;
	}

	KafObject* argsTuple = _kafTuple_fromArray(_args, _nargs);
	if (argsTuple == nullptr) {
		return nullptr;
	}

	KafObject* kWDict{};
	if (_keywords == nullptr or KAFDICT_CHECK(_keywords)) {
		kWDict = _keywords;
	}
	else {
		if (KAFTUPLE_GET_SIZE(_keywords)) {
			kWDict = _kafStack_asDict(_args + _nargs, _keywords);
			if (kWDict == nullptr) {
				KAF_DECREF(argsTuple);
				return nullptr;
			}
		}
		else {
			_keywords = kWDict = nullptr;
		}
	}

	KafObject* result = nullptr;
	if (_kaf_enterRecursiveCallThread(_thread, " while calling a Kaf object") == 0) {
		result = KAFCPPFUNCTIONWITHKEYWORDS_TRAMPOLINECALL((KafCPPFunctionWithKeywords)call, _callable, argsTuple, kWDict);
		_kaf_leaveRecursiveCallThread(_thread);
	}

	KAF_DECREF(argsTuple);
	if (kWDict != _keywords) {
		KAF_DECREF(kWDict);
	}

	return _kaf_checkFunctionResult(_thread, _callable, result, nullptr);
}



VectorCallFunc kafVectorCall_function(KafObject* _callable) { // 256
	return _kafVectorCall_functionInline(_callable);
}

static KafObject* _kafVectorCall_call(KafThread* tstate, VectorCallFunc func,
	KafObject* callable, KafObject* tuple, KafObject* kwargs) { // 263

	KafSizeT nargs = KAFTUPLE_GET_SIZE(tuple);

	/* Fast path for no keywords */
	if (kwargs == nullptr or KAFDICT_GET_SIZE(kwargs) == 0) {
		return func(callable, KAFTUPLE_ITEMS(tuple), nargs, nullptr);
	}

	/* Convert arguments & call */
	KafObject* const* args;
	KafObject* kwnames{};
	args = _kafStack_unpackDict(tstate,
		KAFTUPLE_ITEMS(tuple), nargs,
		kwargs, &kwnames);
	if (args == nullptr) {
		return nullptr;
	}
	KafObject* result = func(callable, args,
		nargs | KAF_VECTORCALL_ARGUMENTS_OFFSET, kwnames);
	_kafStack_unpackDictFree(args, nargs, kwnames);

	return _kaf_checkFunctionResult(tstate, callable, result, nullptr);
}

KafObject* kafVectorCall_call(KafObject* _callable,
	KafObject* _tuple, KafObject* _kwargs) { // 293
	KafThread* tstate = _kafThread_get();

	KafSizeT offset = KAF_TYPE(_callable)->vectorCallOffset;
	if (offset <= 0) {
		_kafErr_format(tstate, _kafExcTypeError_,
			"الكائن '%.200s' لا يدعم vectorCall",
			KAF_TYPE(_callable)->name);
		return nullptr;
	}

	VectorCallFunc func{};
	memcpy(&func, (char*)_callable + offset, sizeof(func));
	if (func == nullptr) {
		_kafErr_format(tstate, _kafExcTypeError_,
			"الكائن '%.200s' لا يدعم vectorCall",
			KAF_TYPE(_callable)->name);
		return nullptr;
	}

	return _kafVectorCall_call(tstate, func, _callable, _tuple, _kwargs);
}

KafObject* kafObject_vectorCall(KafObject* _callable, KafObject* const* _args,
	KafUSizeT _nArgsF, KafObject* _kwNames) { // 322
	KafThread* thread = _kafThread_get();
	return _kafObject_vectorCallThread(thread, _callable,
		_args, _nArgsF, _kwNames);
}

KafObject* _kafObject_call(KafThread* _thread, KafObject* _callable,
	KafObject* _args, KafObject* _kwargs) { // 332
	TernaryFunc call{};
	KafObject* result{};

	VectorCallFunc vector_func = kafVectorCall_function(_callable);
	if (vector_func != nullptr) {
		return _kafVectorCall_call(_thread, vector_func, _callable, _args, _kwargs);
	}
	else {
		call = KAF_TYPE(_callable)->call;
		if (call == nullptr) {
			object_isNotCallable(_thread, _callable);
			return nullptr;
		}

		if (_kaf_enterRecursiveCallThread(_thread, " عند إستدعاء كائن كاف")) {
			return nullptr;
		}

		result = (*call)(_callable, _args, _kwargs);

		_kaf_leaveRecursiveCallThread(_thread);

		return _kaf_checkFunctionResult(_thread, _callable, result, nullptr);
	}
}

KafObject* kafObject_call(KafObject* callable,
	KafObject* args, KafObject* kwargs) { // 369
	KafThread* thread = _kafThread_get();
	return _kafObject_call(thread, callable, args, kwargs);
}

KafObject* kafObject_callOneArg(KafObject* _func, KafObject* _arg) { // 386

	KafObject* _args[2]{};
	KafObject** args = _args + 1;
	args[0] = _arg;
	KafThread* thread = _kafThread_get();
	KafUSizeT nArgsF = 1 | KAF_VECTORCALL_ARGUMENTS_OFFSET;
	return _kafObject_vectorCallThread(thread, _func, args, nArgsF, nullptr);
}


KafObject* kafFunction_vectorCall(KafObject* _func, KafObject* const* _stack,
	KafUSizeT _nArgsF, KafObject* _kwNames) { // 402

	KafFunctionObject* f_ = (KafFunctionObject*)_func;
	KafSizeT nArgs = KAFVECTORCALL_NARGS(_nArgsF);
	KafThread* tstate = _kafThread_get();
	if (((KafCodeObject*)f_->code)->flags & CO_OPTIMIZED) {
		return _kafEval_vector(tstate, f_, nullptr, _stack, nArgs, _kwNames);
	}
	else {
		return _kafEval_vector(tstate, f_, f_->globals, _stack, nArgs, _kwNames);
	}
}

KafObject* kafObject_callObject(KafObject* _callable, KafObject* _args) { // 459
	KafThread* thread = _kafThread_get();
	if (_args == nullptr) {
		return _kafObject_callNoArgsThread(thread, _callable);
	}
	if (!KAFTUPLE_CHECK(_args)) {
		_kafErr_setString(thread, _kafExcTypeError_,
			"مصفوفة المعاملات يجب أن تكون مترابطة");
		return nullptr;
	}
	return _kafObject_call(thread, _callable, _args, nullptr);
}

KafObject* _kafObject_callPrepend(KafThread* _thread, KafObject* _callable,
	KafObject* _obj, KafObject* _args, KafObject* _kwargs) { // 477

	KafObject* small_stack[KAF_FASTCALL_SMALL_STACK]{};
	KafObject** stack{};

	KafSizeT argcount = KAFTUPLE_GET_SIZE(_args);
	if (argcount + 1 <= (KafSizeT)KAF_ARRAY_LENGTH(small_stack)) {
		stack = small_stack;
	}
	else {
		stack = (KafObject**)kafMem_dataAlloc((argcount + 1) * sizeof(KafObject*));
		if (stack == nullptr) {
			//kafErr_noMemory();
			return nullptr;
		}
	}

	/* use borrowed references */
	stack[0] = _obj;
	memcpy(&stack[1],
		KAFTUPLE_ITEMS(_args),
		argcount * sizeof(KafObject*));

	KafObject* result = _kafObject_vectorCallDictThread(_thread, _callable,
		stack, argcount + 1,
		_kwargs);
	if (stack != small_stack) {
		kafMem_dataFree(stack);
	}
	return result;
}


static KafObject* kafObject_callFunctionVa(KafThread* _thread, KafObject* _callable,
	const char* _format, va_list _va) { // 517
	KafObject* smallStack[KAF_FASTCALL_SMALL_STACK]{};
	const KafSizeT smallStackLen = KAF_ARRAY_LENGTH(smallStack);
	KafObject** stack{};
	KafSizeT nargs{}, i{};
	KafObject* result{};

	if (_callable == nullptr) {
		return null_error(_thread);
	}

	if (!_format or !*_format) {
		return _kafObject_callNoArgsThread(_thread, _callable);
	}

	stack = _kaf_vaBuildStack(smallStack, smallStackLen,
		_format, _va, &nargs);
	if (stack == nullptr) {
		return nullptr;
	}
	if (nargs == 1 and KAFTUPLE_CHECK(stack[0])) {
		KafObject* args = stack[0];
		result = _kafObject_vectorCallThread(_thread, _callable,
			KAFTUPLE_ITEMS(args),
			KAFTUPLE_GET_SIZE(args),
			nullptr);
	}
	else {
		result = _kafObject_vectorCallThread(_thread, _callable,
			stack, nargs, nullptr);
	}

	for (i = 0; i < nargs; ++i) {
		KAF_DECREF(stack[i]);
	}
	if (stack != smallStack) {
		kafMem_dataFree(stack);
	}
	return result;
}



KafObject* kafObject_callFunction(KafObject* _callable, const char* _format, ...) { // 566
	va_list va{};
	KafObject* result{};
	KafThread* thread = _kafThread_get();

	va_start(va, _format);
	result = kafObject_callFunctionVa(thread, _callable, _format, va);
	va_end(va);

	return result;
}









static KafObject* call_method(KafThread* _tstate, KafObject* _callable, const char* _format, va_list _va) { // 616
	if (!kafCallable_check(_callable)) {
		_kafErr_format(_tstate, _kafExcTypeError_,
			"الصفة من نوع '%.200s' غير قابلة للإستدعاء",
			KAF_TYPE(_callable)->name);
		return nullptr;
	}

	return kafObject_callFunctionVa(_tstate, _callable, _format, _va);
}

KafObject* kafObject_callMethod(KafObject* _obj,
	const char* _name, const char* _format, ...) { // 630
	KafThread* thread = _kafThread_get();

	if (_obj == nullptr or _name == nullptr) {
		return null_error(thread);
	}

	KafObject* callable = kafObject_getAttrString(_obj, _name);
	if (callable == nullptr) {
		return nullptr;
	}

	va_list va_{};
	va_start(va_, _format);
	KafObject* retval = call_method(thread, callable, _format, va_);
	va_end(va_);

	KAF_DECREF(callable);
	return retval;
}


KafObject* _kafObject_callMethod(KafObject* obj, KafObject* name,
	const char* format, ...) { // 678
	KafThread* tstate = _kafThread_get();
	if (obj == nullptr or name == nullptr) {
		return null_error(tstate);
	}

	KafObject* callable = kafObject_getAttr(obj, name);
	if (callable == nullptr) {
		return nullptr;
	}

	va_list va{};
	va_start(va, format);
	KafObject* retval = call_method(tstate, callable, format, va);
	va_end(va);

	KAF_DECREF(callable);
	return retval;
}



static KafObject* object_vacall(KafThread* _thread, KafObject* _base,
	KafObject* _callable, va_list _vargs) { // 765
	KafObject* small_stack[KAF_FASTCALL_SMALL_STACK];
	KafObject** stack{};
	KafSizeT nargs{};
	KafObject* result{};
	KafSizeT i{};
	va_list countva{};

	if (_callable == nullptr) {
		return null_error(_thread);
	}

	/* Count the number of arguments */
	va_copy(countva, _vargs);
	nargs = _base ? 1 : 0;
	while (1) {
		KafObject* arg = va_arg(countva, KafObject*);
		if (arg == nullptr) {
			break;
		}
		nargs++;
	}
	va_end(countva);

	/* Copy arguments */
	if (nargs <= (KafSizeT)KAF_ARRAY_LENGTH(small_stack)) {
		stack = small_stack;
	}
	else {
		stack = (KafObject**)kafMem_dataAlloc(nargs * sizeof(stack[0]));
		if (stack == nullptr) {
			//kafErr_noMemory();
			return nullptr;
		}
	}

	i = 0;
	if (_base) {
		stack[i++] = _base;
	}

	for (; i < nargs; ++i) {
		stack[i] = va_arg(_vargs, KafObject*);
	}

	/* Call the function */
	result = _kafObject_vectorCallThread(_thread, _callable, stack, nargs, nullptr);

	if (stack != small_stack) {
		kafMem_dataFree(stack);
	}
	return result;
}



KafObject* kafObject_vectorCallMethod(KafObject* _name, KafObject* const* _args,
	KafUSizeT _nargsf, KafObject* _kwnames) { // 828

	KafThread* thread = _kafThread_get();
	KafObject* callable = nullptr;

	KafIntT unbound = _kafObject_getMethod(_args[0], _name, &callable);
	if (callable == nullptr) {
		return nullptr;
	}

	if (unbound) {
		_nargsf &= ~KAF_VECTORCALL_ARGUMENTS_OFFSET;
	}
	else {
		_args++;
		_nargsf--;
	}
	KafObject* result = _kafObject_vectorCallThread(thread, callable,
		_args, _nargsf, _kwnames);
	KAF_DECREF(callable);
	return result;
}


KafObject* kafObject_callMethodObjArgs(KafObject* _obj, KafObject* _name, ...) { // 863
	KafThread* tstate = _kafThread_get();
	if (_obj == nullptr or _name == nullptr) {
		return null_error(tstate);
	}

	KafObject* callable = nullptr;
	KafIntT isMethod = _kafObject_getMethod(_obj, _name, &callable);
	if (callable == nullptr) {
		return nullptr;
	}
	_obj = isMethod ? _obj : nullptr;

	va_list vargs;
	va_start(vargs, _name);
	KafObject* result = object_vacall(tstate, _obj, callable, vargs);
	va_end(vargs);

	KAF_DECREF(callable);
	return result;
}


KafObject* kafObject_callFunctionObjArgs(KafObject* _callable, ...) { // 918
	KafThread* thread = _kafThread_get();
	va_list vargs{};
	KafObject* result{};

	va_start(vargs, _callable);
	result = object_vacall(thread, nullptr, _callable, vargs);
	va_end(vargs);

	return result;
}



KafObject* _kafStack_asDict(KafObject* const* _values, KafObject* _kwNames) {  // 936
	KafSizeT nkwargs{};

	nkwargs = KAFTUPLE_GET_SIZE(_kwNames);
	return _kafDict_fromItems(&KAFTUPLE_GET_ITEM(_kwNames, 0), 1, _values, 1, nkwargs);
}


KafObject* const* _kafStack_unpackDict(KafThread* _thread,
	KafObject* const* _args, KafSizeT _nargs,
	KafObject* _kwargs, KafObject** _pKwnames) { // 959

	KafSizeT nkwargs = KAFDICT_GET_SIZE(_kwargs);
	KafSizeT maxnargs = KAF_SIZET_MAX / sizeof(_args[0]) - 1;
	if (_nargs > maxnargs - nkwargs) {
		//_kafErr_noMemory(_thread);
		return nullptr;
	}

	KafObject** stack = (KafObject**)kafMem_dataAlloc((1 + _nargs + nkwargs) * sizeof(_args[0]));
	if (stack == nullptr) {
		//_kafErr_noMemory(_thread);
		return nullptr;
	}

	KafObject* kwnames = kafTuple_new(nkwargs);
	if (kwnames == nullptr) {
		kafMem_dataFree(stack);
		return nullptr;
	}

	stack++;  /* For KAF_VECTORCALL_ARGUMENTS_OFFSET */

	/* Copy positional arguments */
	for (KafSizeT i = 0; i < _nargs; i++) {
		stack[i] = KAF_NEWREF(_args[i]);
	}

	KafObject** kwstack = stack + _nargs;
	KafSizeT pos = 0, i = 0;
	KafObject* key{}, * value{};
	unsigned long keysAreStrings = KAF_TPFLAGS_UNICODE_SUBCLASS;
	while (kafDict_next(_kwargs, &pos, &key, &value)) {
		keysAreStrings &= KAF_TYPE(key)->flags;
		KAFTUPLE_SET_ITEM(kwnames, i, KAF_NEWREF(key));
		kwstack[i] = KAF_NEWREF(value);
		i++;
	}

	if (!keysAreStrings) {
		_kafErr_setString(_thread, _kafExcTypeError_,
			"الكلمات المفتاحية يجب أن تكون من نوع نص");
		_kafStack_unpackDictFree(stack, _nargs, kwnames);
		return nullptr;
	}

	*_pKwnames = kwnames;
	return stack;
}

void _kafStack_unpackDictFree(KafObject* const* _stack,
	KafSizeT _nArgs, KafObject* _kwNames) { // 1028
	KafSizeT n = KAFTUPLE_GET_SIZE(_kwNames) + _nArgs;
	for (KafSizeT i = 0; i < n; i++) {
		KAF_DECREF(_stack[i]);
	}
	_kafStack_unpackDictFreeNoDecRef(_stack, _kwNames);
}

void _kafStack_unpackDictFreeNoDecRef(KafObject* const* _stack,
	KafObject* _kwnames) { // 1039
	kafMem_dataFree((KafObject**)_stack - 1);
	KAF_DECREF(_kwnames);
}
