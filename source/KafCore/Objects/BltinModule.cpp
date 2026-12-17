#include "kaf.h"

#include "KafCore_Call.h"
#include "KafCore_Eval.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Object.h"
#include "KafCore_State.h"
#include "KafCore_Run.h"
#include "KafCore_SysModule.h"

#include "clinic/BltinModule.cpp.h"



static KafObject* update_bases(KafObject* _bases, KafObject* const* _args, KafSizeT _nargs) { // 25
	KafSizeT i{}, j{};
	KafObject* base{}, * meth{}, * new_base{}, * result{}, * new_bases = nullptr;

	for (i = 0; i < _nargs; i++) {
		base = _args[i];
		if (KAFTYPE_CHECK(base)) {
			if (new_bases) {
				/* If we already have made a replacement, then we append every normal base,
				   otherwise just skip it. */
				if (kafList_append(new_bases, base) < 0) {
					goto error;
				}
			}
			continue;
		}
		if (kafObject_getOptionalAttr(base, &KAF_ID(__mroEntries__), &meth) < 0) {
			goto error;
		}
		if (!meth) {
			if (new_bases) {
				if (kafList_append(new_bases, base) < 0) {
					goto error;
				}
			}
			continue;
		}
		new_base = kafObject_callOneArg(meth, _bases);
		KAF_DECREF(meth);
		if (!new_base) {
			goto error;
		}
		if (!KAFTUPLE_CHECK(new_base)) {
			kafErr_setString(_kafExcTypeError_,
				"__mroEntries__ يجب أن ترجع مترابطة");
			KAF_DECREF(new_base);
			goto error;
		}
		if (!new_bases) {
			/* If this is a first successful replacement, create new_bases list and
			   copy previously encountered bases. */
			if (!(new_bases = kafList_new(i))) {
				KAF_DECREF(new_base);
				goto error;
			}
			for (j = 0; j < i; j++) {
				base = _args[j];
				KAFLIST_SET_ITEM(new_bases, j, KAF_NEWREF(base));
			}
		}
		j = KAFLIST_GET_SIZE(new_bases);
		if (kafList_setSlice(new_bases, j, j, new_base) < 0) {
			KAF_DECREF(new_base);
			goto error;
		}
		KAF_DECREF(new_base);
	}
	if (!new_bases) {
		return _bases;
	}
	result = kafList_asTuple(new_bases);
	KAF_DECREF(new_bases);
	return result;

error:
	KAF_XDECREF(new_bases);
	return nullptr;
}

static KafObject* builtin___buildClass__(KafObject* _self,
	KafObject* const* _args, KafSizeT _nargs, KafObject* _kwnames) { // 97
	KafObject* func, * name, * winner, * prep;
	KafObject* cls = nullptr, * cell = nullptr, * ns = nullptr, * meta = nullptr, * orig_bases = nullptr;
	KafObject* mkw = nullptr, * bases = nullptr;
	KafIntT isclass = 0;   /* initialize to prevent gcc warning */

	KafThread* thread{}; //* kaf

	if (_nargs < 2) {
		kafErr_setString(_kafExcTypeError_,
			"__buildClass__: لم يتم تمرير معاملات كافية");
		return nullptr;
	}
	func = _args[0];   /* Better be callable */
	if (!KAFFUNCTION_CHECK(func)) {
		kafErr_setString(_kafExcTypeError_,
			"__buildClass__: متغير func يجب أن يكون دالة");
		return nullptr;
	}
	name = _args[1];
	if (!KAFUSTR_CHECK(name)) {
		kafErr_setString(_kafExcTypeError_,
			"__buildClass__: متغير name يجب أن يكون نص");
		return nullptr;
	}
	orig_bases = _kafTuple_fromArray(_args + 2, _nargs - 2);
	if (orig_bases == nullptr)
		return nullptr;

	bases = update_bases(orig_bases, _args + 2, _nargs - 2);
	if (bases == nullptr) {
		KAF_DECREF(orig_bases);
		return nullptr;
	}

	if (_kwnames == nullptr) {
		meta = nullptr;
		mkw = nullptr;
	}
	else {
		mkw = _kafStack_asDict(_args + _nargs, _kwnames);
		if (mkw == nullptr) {
			goto error;
		}

		if (kafDict_pop(mkw, &KAF_ID(MetaClass), &meta) < 0) {
			goto error;
		}
		if (meta != nullptr) {
			/* metaclass is explicitly given, check if it's indeed a class */
			isclass = KAFTYPE_CHECK(meta);
		}
	}
	if (meta == nullptr) {
		/* if there are no bases, use type: */
		if (KAFTUPLE_GET_SIZE(bases) == 0) {
			meta = (KafObject*)(&_kafTypeType_);
		}
		/* else get the type of the first base */
		else {
			KafObject* base0 = KAFTUPLE_GET_ITEM(bases, 0);
			meta = (KafObject*)KAF_TYPE(base0);
		}
		KAF_INCREF(meta);
		isclass = 1;  /* meta is really a class */
	}

	if (isclass) {
		/* meta is really a class, so check for a more derived
		   metaclass, or possible metaclass conflicts: */
		winner = (KafObject*)_kafType_calculateMetaclass((KafTypeObject*)meta,
			bases);
		if (winner == nullptr) {
			goto error;
		}
		if (winner != meta) {
			KAF_SETREF(meta, KAF_NEWREF(winner));
		}
	}
	/* else: meta is not a class, so we cannot do the metaclass
	   calculation, so we will use the explicitly given object as it is */
	if (kafObject_getOptionalAttr(meta, &KAF_ID(__prepare__), &prep) < 0) {
		ns = nullptr;
	}
	else if (prep == nullptr) {
		ns = kafDict_new();
	}
	else {
		KafObject* pargs[2] = { name, bases };
		ns = kafObject_vectorCallDict(prep, pargs, 2, mkw);
		KAF_DECREF(prep);
	}
	if (ns == nullptr) {
		goto error;
	}
	if (!kafMapping_check(ns)) {
		kafErr_format(_kafExcTypeError_,
			"%.200s.__prepare__() يجب أن ترجع فهرس, وليس %.200s",
			isclass ? ((KafTypeObject*)meta)->name : "<metaclass>",
			KAF_TYPE(ns)->name);
		goto error;
	}
	thread = _kafThread_get();
	cell = _kafEval_vector(thread, (KafFunctionObject*)func, ns, nullptr, 0, nullptr);
	if (cell != nullptr) {
		if (bases != orig_bases) {
			if (kafMapping_setItemString(ns, "__origBases__", orig_bases) < 0) {
				goto error;
			}
		}
		KafObject* margs[3] = { name, bases, ns };
		cls = kafObject_vectorCallDict(meta, margs, 3, mkw);
		if (cls != nullptr and KAFTYPE_CHECK(cls) and KAFCELL_CHECK(cell)) {
			KafObject* cell_cls = KAFCELL_GET(cell);
			if (cell_cls != cls) {
				if (cell_cls == nullptr) {
					const char* msg =
						"__صنف__ غير محدد تعريف %.200R كـ %.200R. "
						"هل تم نقل __خلية_صنف__ إلى نوع.__جديد__؟";
					kafErr_format(_kafExcRuntimeError_, msg, name, cls);
				}
				else {
					const char* msg =
						"__صنف__ مضبوط على %.200R مع تعريف %.200R على أنه %.200R";
					kafErr_format(_kafExcTypeError_, msg, cell_cls, name, cls);
				}
				KAF_SETREF(cls, nullptr);
				goto error;
			}
		}
	}
error:
	KAF_XDECREF(cell);
	KAF_XDECREF(ns);
	KAF_XDECREF(meta);
	KAF_XDECREF(mkw);
	if (bases != orig_bases) {
		KAF_DECREF(orig_bases);
	}
	KAF_DECREF(bases);
	return cls;
}





static KafObject* builtin___import__Impl(KafObject* module, KafObject* name, KafObject* globals,
	KafObject* locals, KafObject* fromlist, KafIntT level) { // 272
	return kafImport_importModuleLevelObject(name, globals, locals,
		fromlist, level);
}




static KafObject* builtin_all(KafObject* _module, KafObject* _iterable) { // 309
	KafObject* it{}, * item{};
	KafObject* (*iternext)(KafObject*);
	KafIntT cmp{};

	it = kafObject_getIter(_iterable);
	if (it == nullptr)
		return nullptr;
	iternext = *KAF_TYPE(it)->iterNext;

	for (;;) {
		item = iternext(it);
		if (item == nullptr)
			break;
		cmp = kafObject_isTrue(item);
		KAF_DECREF(item);
		if (cmp < 0) {
			KAF_DECREF(it);
			return nullptr;
		}
		if (cmp == 0) {
			KAF_DECREF(it);
			KAF_RETURN_FALSE;
		}
	}
	KAF_DECREF(it);
	if (kafErr_occurred()) {
		if (kafErr_exceptionMatches(_kafExcStopIteration_))
			kafErr_clear();
		else
			return nullptr;
	}
	KAF_RETURN_TRUE;
}

static KafObject* builtin_any(KafObject* _module, KafObject* _iterable) { // 358
	KafObject* it{}, * item{};
	KafObject* (*iternext)(KafObject*);
	KafIntT cmp{};

	it = kafObject_getIter(_iterable);
	if (it == nullptr)
		return nullptr;
	iternext = *KAF_TYPE(it)->iterNext;

	for (;;) {
		item = iternext(it);
		if (item == nullptr)
			break;
		cmp = kafObject_isTrue(item);
		KAF_DECREF(item);
		if (cmp < 0) {
			KAF_DECREF(it);
			return nullptr;
		}
		if (cmp > 0) {
			KAF_DECREF(it);
			KAF_RETURN_TRUE;
		}
	}
	KAF_DECREF(it);
	if (kafErr_occurred()) {
		if (kafErr_exceptionMatches(_kafExcStopIteration_))
			kafErr_clear();
		else
			return nullptr;
	}
	KAF_RETURN_FALSE;
}




static KafObject* builtin_binImpl(KafObject* _module,
	KafObject* _number, KafIntT isAscii) { // 430
	return kafNumber_toBase(_number, 2, isAscii);
}

static KafObject* builtin_octImpl(KafObject* _module,
	KafObject* _number, KafIntT isAscii) { // 2046
	return kafNumber_toBase(_number, 8, isAscii);
}

static KafObject* builtin_hexImpl(KafObject* _module,
	KafObject* _number, KafIntT _isAscii) { // 1743
	return kafNumber_toBase(_number, 16, _isAscii);
}



static KafObject* builtin_chr(KafObject* _module, KafObject* _i) { // 709
	KafIntT overflow{};
	long v = kafLong_asLongAndOverflow(_i, &overflow);
	if (v == -1 and kafErr_occurred()) {
		return nullptr;
	}
	if (overflow) {
		v = overflow < 0 ? INT_MIN : INT_MAX;
	}
#if SIZEOF_INT < SIZEOF_LONG
	else if (v < INT_MIN) {
		v = INT_MIN;
	}
	else if (v > INT_MAX) {
		v = INT_MAX;
	}
#endif
	return kafUStr_fromOrdinal(v);
}



static KafObject* builtin_compileImpl(KafObject* _module,
	KafObject* _source, KafObject* _filename, const char* _mode, KafIntT _flags,
	KafIntT _dontInherit, KafIntT _optimize, KafIntT _featureVersion) { // 760
	KafObject* sourceCopy{};
	const char* str{};
	KafIntT compileMode = -1;
	KafIntT isAst{};
	KafIntT start[] = { KAF_FILE_INPUT, KAF_EVAL_INPUT, KAF_SINGLE_INPUT, KAF_FUNC_TYPE_INPUT };
	KafObject* result{};

	KafCompilerFlags cf = KAFCOMPILERFLAGS_INIT;
	cf.flags = _flags | KAFCF_SOURCE_IS_UTF8;
	if (_featureVersion >= 0 and (_flags & KAFCF_ONLY_AST)) {
		cf.featureVersion = _featureVersion;
	}

	if (_flags &
		~(KAFCF_MASK | KAFCF_MASK_OBSOLETE | KAFCF_COMPILE_MASK)) {
		kafErr_setString(_kafExcValueError_,
			"ترجم(): أعلام غير معروفة");
		goto error;
	}

	if (_optimize < -1 or _optimize > 2) {
		kafErr_setString(_kafExcValueError_,
			"ترجم(): قيمة 'تحسين' غير صحيحة");
		goto error;
	}

	if (!_dontInherit) {
		kafEval_mergeCompilerFlags(&cf);
	}

	if (strcmp(_mode, "نفذ") == 0)
		compileMode = 0;
	else if (strcmp(_mode, "نفذ_تعبير") == 0)
		compileMode = 1;
	else if (strcmp(_mode, "نفذ_حالة") == 0)
		compileMode = 2;
	else if (strcmp(_mode, "نفذ_دالة") == 0) {
		if (!(_flags & KAFCF_ONLY_AST)) {
			kafErr_setString(_kafExcValueError_,
				"ترجم() وضع 'نفذ_دالة' يتطلب علم KAFCF_ONLY_AST");
			goto error;
		}
		compileMode = 3;
	}
	else {
		const char* msg{};
		if (_flags & KAFCF_ONLY_AST)
			msg = "ترجم() الوضع يجب أن يكون 'نفذ', 'نفذ_تعبير', 'نفذ_حالة' او 'نفذ_دالة'";
		else
			msg = "ترجم() الوضع يجب أن يكون 'نفذ', 'نفذ_تعبير' او 'نفذ_حالة'";
		kafErr_setString(_kafExcValueError_, msg);
		goto error;
	}

	isAst = kafAST_check(_source);
	if (isAst == -1)
		goto error;
	if (isAst) {
		printf("%s", "هذه الميزة تحت التطوير");
		goto error; 
	//	if ((_flags & KAFCF_OPTIMIZED_AST) == KAFCF_ONLY_AST) {
	//		// return an un-optimized AST
	//		result = KAF_NEWREF(_source);
	//	}
	//	else {
	//		// Return an optimized AST or code object

	//		KafASTMem* astMem = kafASTMem_new();
	//		if (astMem == nullptr) {
	//			goto error;
	//		}

	//		if (_flags & KAFCF_ONLY_AST) {
	//			ModuleTy mod = kafAST_obj2mod(_source, astMem, compileMode);
	//			if (mod == nullptr or !_kafAST_validate(mod)) {
	//				kafASTMem_free(astMem);
	//				goto error;
	//			}
	//			if (_kafCompile_astOptimize(mod, _filename, &cf, _optimize,
	//				astMem) < 0) {
	//				kafASTMem_free(astMem);
	//				goto error;
	//			}
	//			result = kafAST_mod2obj(mod);
	//		}
	//		else {
	//			ModuleTy mod = kafAST_obj2mod(_source, astMem, compileMode);
	//			if (mod == nullptr or !_kafAST_validate(mod)) {
	//				kafASTMem_free(astMem);
	//				goto error;
	//			}
	//			result = (KafObject*)_kafAST_compile(mod, _filename,
	//				&cf, _optimize, astMem);
	//		}
	//		kafASTMem_free(astMem);
	//	}
	//	goto finally;
	}

	str = _kaf_sourceAsString(_source, "ترجم", "نص او ثمانيات او شجرة_عقد", &cf, &sourceCopy);
	if (str == nullptr)
		goto error;


	KafThreadImpl* thread; thread = (KafThreadImpl*)_kafThread_get();
	thread->suppressCoConstImmortalization++;

	result = kaf_compileStringObject(str, _filename, start[compileMode], &cf, _optimize);

	thread->suppressCoConstImmortalization--;

	KAF_XDECREF(sourceCopy);
	goto finally;

error:
	result = nullptr;
finally:
	KAF_DECREF(_filename);
	return result;
}



static KafObject* builtin_execImpl(KafObject* _module,
	KafObject* _source, KafObject* _globals,
	KafObject* _locals, KafObject* _closure) { // 1065
	KafObject* v{};

	if (_globals == KAF_NONE) {
		_globals = kafEval_getGlobals();
		if (_locals == KAF_NONE) {
			_locals = _kafEval_getFrameLocals();
			if (_locals == nullptr)
				return nullptr;
		}
		else {
			KAF_INCREF(_locals);
		}
		if (!_globals || !_locals) {
			kafErr_setString(_kafExcSystemError_,
				"اسماء_عامة واسماء_محلية لا يمكن أن تكون فارغة");
			return nullptr;
		}
	}
	else if (_locals == KAF_NONE) {
		_locals = KAF_NEWREF(_globals);
	}
	else {
		KAF_INCREF(_locals);
	}

	if (!KAFDICT_CHECK(_globals)) {
		kafErr_format(_kafExcTypeError_, "اسماء_عامة لدالة نفذ() الضمنية يجب أن تكون من نوع فهرس, وليس %.100s",
			KAF_TYPE(_globals)->name);
		goto error;
	}
	if (!kafMapping_check(_locals)) {
		kafErr_format(_kafExcTypeError_,
			"اسماء_محلية يجب أن تكون من نوع خرائط او عدم, وليس %.100s",
			KAF_TYPE(_locals)->name);
		goto error;
	}
	KafIntT r; r = kafDict_contains(_globals, &KAF_ID(__builtins__));
	if (r == 0) {
		r = kafDict_setItem(_globals, &KAF_ID(__builtins__), kafEval_getBuiltins());
	}
	if (r < 0) {
		goto error;
	}

	if (_closure == KAF_NONE) {
		_closure = nullptr;
	}

	if (KAFCODE_CHECK(_source)) {
		KafSizeT num_free = kafCode_getNumFree((KafCodeObject*)_source);
		if (num_free == 0) {
			if (_closure) {
				kafErr_setString(_kafExcTypeError_,
					"لا يمكن إستخدام المغلق مع كائن الشيفرة هذا");
				goto error;
			}
		}
		else {
			int closure_is_ok =
				_closure
				and KAFTUPLE_CHECKEXACT(_closure)
				and (KAFTUPLE_GET_SIZE(_closure) == num_free);
			if (closure_is_ok) {
				for (KafSizeT i = 0; i < num_free; i++) {
					KafObject* cell = KAFTUPLE_GET_ITEM(_closure, i);
					if (!KAFCELL_CHECK(cell)) {
						closure_is_ok = 0;
						break;
					}
				}
			}
			if (!closure_is_ok) {
				kafErr_format(_kafExcTypeError_,
					"كائن الشيفرة يحتاج مغلق بطول يساوي %zd",
					num_free);
				goto error;
			}
		}

		//if (kafSys_audit("نفذ", "O", _source) < 0) {
		//	goto error;
		//}

		if (!_closure) {
			v = kafEval_evalCode(_source, _globals, _locals);
		}
		else {
			v = kafEval_evalCodeEx(_source, _globals, _locals,
				nullptr, 0,
				nullptr, 0,
				nullptr, 0,
				nullptr,
				_closure);
		}
	}
	else {
		if (_closure != nullptr) {
			kafErr_setString(_kafExcTypeError_,
				"يمكن إستخدام المغلق فقط عندما يكون المصدر كائن شيفرة");
		}
		KafObject* sourceCopy{};
		const char* str{};
		KafCompilerFlags cf = KAFCOMPILERFLAGS_INIT;
		cf.flags = KAFCF_SOURCE_IS_UTF8;
		str = _kaf_sourceAsString(_source, "نفذ",
			"نص او ثمانيات او شيفرة", &cf,
			&sourceCopy);
		if (str == nullptr)
			goto error;
		if (kafEval_mergeCompilerFlags(&cf))
			v = kafRun_stringFlags(str, KAF_FILE_INPUT, _globals,
				_locals, &cf);
		else
			v = KAFRUN_STRING(str, KAF_FILE_INPUT, _globals, _locals);
		KAF_XDECREF(sourceCopy);
	}
	if (v == nullptr)
		goto error;
	KAF_DECREF(_locals);
	KAF_DECREF(v);
	return KAF_NONE;

error:
	KAF_XDECREF(_locals);
	return nullptr;
}


static KafObject* builtin_getAttr(KafObject* self,
	KafObject* const* args, KafSizeT nargs) { // 1197
	KafObject* v{}, * name{}, * result{};

	if (!_KAFARG_CHECKPOSITIONAL("احضر_صفة", nargs, 2, 3))
		return nullptr;

	v = args[0];
	name = args[1];
	if (nargs > 2) {
		if (kafObject_getOptionalAttr(v, name, &result) == 0) {
			KafObject* dflt = args[2];
			return KAF_NEWREF(dflt);
		}
	}
	else {
		result = kafObject_getAttr(v, name);
	}
	return result;
}


static KafObject* builtin_globalsImpl(KafObject* _module) { // 1236
	KafObject* d{};

	d = kafEval_getGlobals();
	return KAF_XNEWREF(d);
}


static KafObject* builtin_hasAttrImpl(KafObject* _module,
	KafObject* _obj, KafObject* _name) { // 1259
	KafObject* v{};

	if (kafObject_getOptionalAttr(_obj, _name, &v) < 0) {
		return nullptr;
	}
	if (v == nullptr) {
		KAF_RETURN_FALSE;
	}
	KAF_DECREF(v);
	KAF_RETURN_TRUE;
}



/* map object ************************************************************/

class MapObject { // 1310
public:
	KAFOBJECT_HEAD{};
	KafObject* iters{};
	KafObject* func{};
	KafIntT strict{};
};

static KafObject* map_new(KafTypeObject* _type,
	KafObject* _args, KafObject* _kwds) { // 1317
	KafObject* it{}, * iters{}, * func{};
	MapObject* lz{};
	KafSizeT numargs{}, i{};
	KafIntT strict = 0;

	if (_kwds) {
		KafObject* empty = kafTuple_new(0);
		if (empty == nullptr) {
			return nullptr;
		}
		static char* kwlist[] = { (char*)"strict", nullptr };
		KafIntT parsed = kafArg_parseTupleAndKeywords(
			empty, _kwds, "|$p:طبق", kwlist, &strict);
		KAF_DECREF(empty);
		if (!parsed) {
			return nullptr;
		}
	}

	numargs = kafTuple_size(_args);
	if (numargs < 2) {
		kafErr_setString(_kafExcTypeError_,
			"طبق() يجب أن يمرر لها معاملين على الأقل.");
		return nullptr;
	}

	iters = kafTuple_new(numargs - 1);
	if (iters == nullptr)
		return nullptr;

	for (i = 1; i < numargs; i++) {
		/* Get iterator. */
		it = kafObject_getIter(KAFTUPLE_GET_ITEM(_args, i));
		if (it == nullptr) {
			KAF_DECREF(iters);
			return nullptr;
		}
		KAFTUPLE_SET_ITEM(iters, i - 1, it);
	}

	/* create mapobject structure */
	lz = (MapObject*)_type->alloc(_type, 0);
	if (lz == nullptr) {
		KAF_DECREF(iters);
		return nullptr;
	}
	lz->iters = iters;
	func = KAFTUPLE_GET_ITEM(_args, 0);
	lz->func = KAF_NEWREF(func);
	lz->strict = strict;

	return (KafObject*)lz;
}

static KafObject* map_vectorCall(KafObject* type, KafObject* const* args,
	KafUSizeT nargsf, KafObject* kwnames) { // 1374
	KafTypeObject* tp = KAFTYPE_CAST(type);

	KafSizeT nargs = KAFVECTORCALL_NARGS(nargsf);
	if (kwnames != nullptr and KAFTUPLE_GET_SIZE(kwnames) != 0) {
		// Fallback to map_new()
		KafThread* tstate = _kafThread_get();
		return kafObject_makeTpCall(tstate, type, args, nargs, kwnames);
	}

	if (nargs < 2) {
		kafErr_setString(_kafExcTypeError_,
			"طبق() يجب أن يمرر لها معاملين على الأقل.");
		return nullptr;
	}

	KafObject* iters = kafTuple_new(nargs - 1);
	if (iters == nullptr) {
		return nullptr;
	}

	for (int i = 1; i < nargs; i++) {
		KafObject* it = kafObject_getIter(args[i]);
		if (it == nullptr) {
			KAF_DECREF(iters);
			return nullptr;
		}
		KAFTUPLE_SET_ITEM(iters, i - 1, it);
	}

	MapObject* lz = (MapObject*)tp->alloc(tp, 0);
	if (lz == nullptr) {
		KAF_DECREF(iters);
		return nullptr;
	}
	lz->iters = iters;
	lz->func = KAF_NEWREF(args[0]);
	lz->strict = 0;

	return (KafObject*)lz;
}

static void map_dealloc(MapObject* lz) { // 1419
	kafObject_gcUnTrack(lz);
	KAF_XDECREF(lz->iters);
	KAF_XDECREF(lz->func);
	KAF_TYPE(lz)->free(lz);
}

static KafObject* map_next(MapObject* _lz) { // 1436
	KafSizeT i{};
	KafObject* smallStack[KAF_FASTCALL_SMALL_STACK]{};
	KafObject** stack{};
	KafObject* result = nullptr;
	KafThread* tstate = _kafThread_get();

	const KafSizeT niters = KAFTUPLE_GET_SIZE(_lz->iters);
	if (niters <= (KafSizeT)KAF_ARRAY_LENGTH(smallStack)) {
		stack = smallStack;
	}
	else {
		stack = (KafObject**)kafMem_dataAlloc(niters * sizeof(stack[0]));
		if (stack == nullptr) {
			//_kafErr_noMemory(tstate);
			return nullptr;
		}
	}

	KafSizeT nargs = 0;
	for (i = 0; i < niters; i++) {
		KafObject* it = KAFTUPLE_GET_ITEM(_lz->iters, i);
		KafObject* val = KAF_TYPE(it)->iterNext(it);
		if (val == nullptr) {
			if (_lz->strict) {
				goto check;
			}
			goto exit;
		}
		stack[i] = val;
		nargs++;
	}

	result = _kafObject_vectorCallThread(tstate, _lz->func, stack, nargs, nullptr);

exit:
	for (i = 0; i < nargs; i++) {
		KAF_DECREF(stack[i]);
	}
	if (stack != smallStack) {
		kafMem_dataFree(stack);
	}
	return result;
check:
	if (kafErr_occurred()) {
		if (!kafErr_exceptionMatches(_kafExcStopIteration_)) {
			return nullptr;
		}
		kafErr_clear();
	}
	if (i) {
		const char* plural = i == 1 ? " " : "ات 1-";
		return kafErr_format(_kafExcValueError_,
			"طبق() المعامل %d اقصر من المعامل%s%d",
			i + 1, plural, i);
	}
	for (i = 1; i < niters; i++) {
		KafObject* it = KAFTUPLE_GET_ITEM(_lz->iters, i);
		KafObject* val = (*KAF_TYPE(it)->iterNext)(it);
		if (val) {
			KAF_DECREF(val);
			const char* plural = i == 1 ? " " : "ات 1-";
			return kafErr_format(_kafExcValueError_,
				"طبق() المعامل %d اطول من المعامل%s%d",
				i + 1, plural, i);
		}
		if (kafErr_occurred()) {
			if (!kafErr_exceptionMatches(_kafExcStopIteration_)) {
				return nullptr;
			}
			kafErr_clear();
		}
	}
	goto exit;
}


KafTypeObject _kafMapType_ = { // 1570
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "طبق",
	.basicSize = sizeof(MapObject),
	/* methods */
	.dealloc = (Destructor)map_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	KAF_TPFLAGS_BASETYPE,
	//.traverse = (TraverseProc)map_traverse,
	.iter = kafObject_selfIter,
	.iterNext = (IterNextFunc)map_next,
	//.methods = _mapMethods_,
	.alloc = kafType_genericAlloc,
	.new_ = map_new,
	.free = kafObject_gcDel,
	.vectorCall = (VectorCallFunc)map_vectorCall
};




static KafObject* builtin_setAttrImpl(KafObject* _module,
	KafObject* _obj, KafObject* _name,
	KafObject* value) { // 1672
	if (kafObject_setAttr(_obj, _name, value) != 0)
		return nullptr;
	return KAF_NONE;
}



static KafObject* builtin_delAttrImpl(KafObject* _module,
	KafObject* _obj, KafObject* _name) { // 1695
	if (kafObject_delAttr(_obj, _name) < 0) {
		return nullptr;
	}
	return KAF_NONE;
}



static KafObject* builtin_len(KafObject* _module, KafObject* _obj) { // 1762
	KafSizeT res{};

	res = kafObject_size(_obj);
	if (res < 0) {
		return nullptr;
	}
	return kafLong_fromSizeT(res);
}



static KafObject* builtin_localsImpl(KafObject* _module) { // 1873
	return _kafEval_getFrameLocals();
}




static KafObject* min_max(KafObject* const* args, KafSizeT nargs,
	KafObject* kwnames, KafIntT op) { // 1795
	KafObject* it = nullptr, * item{}, * val{}, * maxitem{}, * maxval{}, * keyfunc = nullptr;
	KafObject* defaultval = nullptr;
	static const char* const keywords[] = { "مفتاح", "إفتراضي", nullptr };
	static KafArgParser parserMin = { "|$OO:min", keywords, 0 };
	static KafArgParser parserMax = { "|$OO:max", keywords, 0 };
	const char* name = (op == KAF_LT) ? "ادنى" : "اقصى";
	KafArgParser* parser_ = (op == KAF_LT) ? &parserMin : &parserMax;

	if (nargs == 0) {
		kafErr_format(_kafExcTypeError_, "%s يجب تمرير معامل واحد على الأقل, ولكن تم تمرير 0", name);
		return nullptr;
	}

	if (kwnames != nullptr and !_kafArg_parseStackAndKeywords(args + nargs, 0, kwnames, parser_,
		&keyfunc, &defaultval)) {
		return nullptr;
	}

	const KafIntT positional = nargs > 1;
	if (positional and defaultval != nullptr) {
		kafErr_format(_kafExcTypeError_,
			"لا يمكن تحديد قيمة إفتراضية لـ %s() مع "
			"معاملات مكانية متعددة", name);
		return nullptr;
	}

	if (!positional) {
		it = kafObject_getIter(args[0]);
		if (it == nullptr) {
			return nullptr;
		}
	}

	if (keyfunc == KAF_NONE) {
		keyfunc = nullptr;
	}

	maxitem = nullptr; /* the result */
	maxval = nullptr;  /* the value associated with the result */
	while (1) {
		if (it == nullptr) {
			if (nargs-- <= 0) {
				break;
			}
			item = *args++;
			KAF_INCREF(item);
		}
		else {
			item = kafIter_next(it);
			if (item == nullptr) {
				if (kafErr_occurred()) {
					goto Fail_it;
				}
				break;
			}
		}

		/* get the value from the key function */
		if (keyfunc != nullptr) {
			val = kafObject_callOneArg(keyfunc, item);
			if (val == nullptr)
				goto Fail_it_item;
		}
		/* no key function; the value is the item */
		else {
			val = KAF_NEWREF(item);
		}

		/* maximum value and item are unset; set them */
		if (maxval == nullptr) {
			maxitem = item;
			maxval = val;
		}
		/* maximum value and item are set; update them as necessary */
		else {
			KafIntT cmp = kafObject_richCompareBool(val, maxval, op);
			if (cmp < 0)
				goto Fail_it_item_and_val;
			else if (cmp > 0) {
				KAF_DECREF(maxval);
				KAF_DECREF(maxitem);
				maxval = val;
				maxitem = item;
			}
			else {
				KAF_DECREF(item);
				KAF_DECREF(val);
			}
		}
	}
	if (maxval == nullptr) {
		if (defaultval != nullptr) {
			maxitem = KAF_NEWREF(defaultval);
		}
		else {
			kafErr_format(_kafExcValueError_,
				"%s() معامل التكرار فارغ", name);
		}
	}
	else {
		KAF_DECREF(maxval);
	}

	KAF_XDECREF(it);
	return maxitem;

Fail_it_item_and_val:
	KAF_DECREF(val);
Fail_it_item:
	KAF_DECREF(item);
Fail_it:
	KAF_XDECREF(maxval);
	KAF_XDECREF(maxitem);
	KAF_XDECREF(it);
	return nullptr;
}



static KafObject* builtin_min(KafObject* _self, KafObject* const* _args,
	KafSizeT _nargs, KafObject* _kwnames) { // 1914
	return min_max(_args, _nargs, _kwnames, KAF_LT);
}

static KafObject* builtin_max(KafObject* _self, KafObject* const* _args,
	KafSizeT _nargs, KafObject* _kwnames) { // 1931
	return min_max(_args, _nargs, _kwnames, KAF_GT);
}


static KafObject* builtin_ord(KafObject* _module,
	KafObject* _c) { // 2062
	long ord{};
	KafSizeT size{};

	if (KAFBYTES_CHECK(_c)) {
		size = KAFBYTES_GET_SIZE(_c);
		if (size == 1) {
			ord = (long)((unsigned char)*KAFBYTES_AS_STRING(_c));
			return kafLong_fromLong(ord);
		}
	}
	else if (KAFUSTR_CHECK(_c)) {
		size = KAFUSTR_GET_LENGTH(_c);
		if (size == 1) {
			ord = (long)KAFUSTR_READ_CHAR(_c, 0);
			return kafLong_fromLong(ord);
		}
	}
	else if (KAFBYTEARRAY_CHECK(_c)) {
		/* XXX Hopefully this is temporary */
		size = KAFBYTEARRAY_GET_SIZE(_c);
		if (size == 1) {
			ord = (long)((unsigned char)*KAFBYTEARRAY_AS_STRING(_c));
			return kafLong_fromLong(ord);
		}
	}
	else {
		kafErr_format(_kafExcTypeError_,
			"رمز() يتوقع تمرير نص مكون من حرف واحد, ولكن " \
			"تم تمرير %.200s", KAF_TYPE(_c)->name);
		return nullptr;
	}

	kafErr_format(_kafExcTypeError_,
		"رمز() يتوقع تمرير حرف واحد, "
		"ولكن تم تمرير نص بطول %zd",
		size);
	return nullptr;
}



static KafObject* builtin_printImpl(KafObject* _module, KafObject* const* _args,
	KafSizeT _argsLength, KafObject* _sep, KafObject* _end,
	KafObject* _file, KafIntT _flush) { // 2144
	KafIntT i{}, err{};

	if (_file == KAF_NONE) {
		KafThread* thread = _kafThread_get();
		_file = _kafSys_getAttr(thread, &KAF_STR(Stdout));
		if (_file == nullptr) {
			kafErr_setString(_kafExcRuntimeError_, "مفقود النظام.مخرجات");
			return nullptr;
		}

		if (_file == KAF_NONE) {
			return KAF_NONE;
		}
	}

	if (_sep == KAF_NONE) {
		_sep = nullptr;
	}
	else if (_sep and !KAFUSTR_CHECK(_sep)) {
		kafErr_format(_kafExcTypeError_,
			"الفاصلة يجب أن تكون عدم او نص, وليس %.200s",
			KAF_TYPE(_sep)->name);
		return nullptr;
	}
	if (_end == KAF_NONE) {
		_end = nullptr;
	}
	else if (_end and !KAFUSTR_CHECK(_end)) {
		kafErr_format(_kafExcTypeError_,
			"النهاية يجب أن تكون عدم او نص, وليس %.200s",
			KAF_TYPE(_end)->name);
		return nullptr;
	}

	for (i = 0; i < _argsLength; i++) {
		if (i > 0) {
			if (_sep == nullptr) {
				err = kafFile_writeString(" ", _file);
			}
			else {
				err = kafFile_writeObject(_sep, _file, KAF_PRINT_RAW);
			}
			if (err) {
				return nullptr;
			}
		}
		err = kafFile_writeObject(_args[i], _file, KAF_PRINT_RAW);
		if (err) {
			return nullptr;
		}
	}

	if (_end == nullptr) {
		err = kafFile_writeString("\n", _file);
	}
	else {
		err = kafFile_writeObject(_end, _file, KAF_PRINT_RAW);
	}
	if (err) {
		return nullptr;
	}

	if (_flush) {
		if (_kafFile_flush(_file) < 0) {
			return nullptr;
		}
	}

	return KAF_NONE;
}



static KafObject* builtin_inputImpl(KafObject* module, KafObject* prompt) { // 2151
	KafThread* thread = _kafThread_get();
	KafObject* fin = _kafSys_getAttr(thread, &KAF_ID(Stdin));
	KafObject* fout = _kafSys_getAttr(thread, &KAF_STR(Stdout));
	KafObject* ferr = _kafSys_getAttr(thread, &KAF_ID(Stderr));
	KafObject* tmp{};
	long fd{};
	KafIntT tty{};

	/* Check that stdin/out/err are intact */
	if (fin == nullptr or fin == KAF_NONE) {
		kafErr_setString(_kafExcRuntimeError_,
			"ادخل(): مفقود النظام.الإدخال");
		return nullptr;
	}
	if (fout == nullptr or fout == KAF_NONE) {
		kafErr_setString(_kafExcRuntimeError_,
			"ادخل(): مفقود النظام.الإخراج");
		return nullptr;
	}
	if (ferr == nullptr or ferr == KAF_NONE) {
		kafErr_setString(_kafExcRuntimeError_,
			"ادخل(): مفقود النظام.الخطأ");
		return nullptr;
	}

	//if (kafSys_audit("builtins.input", "O", prompt ? prompt : KAF_NONE) < 0) {
	//	return nullptr;
	//}

	/* First of all, flush stderr */
	if (_kafFile_flush(ferr) < 0) {
		kafErr_clear();
	}

	/* We should only use (GNU) readline if Kaf's sys.stdin and
	   sys.stdout are the same as CPP's stdin and stdout, because we
	   need to pass it those. */
	tmp = kafObject_callMethodNoArgs(fin, &KAF_ID(Fileno));
	if (tmp == nullptr) {
		kafErr_clear();
		tty = 0;
	}
	else {
		fd = kafLong_asLong(tmp);
		KAF_DECREF(tmp);
		if (fd < 0 and kafErr_occurred())
			return nullptr;
		tty = fd == fileno(stdin) and isatty(fd);
	}
	if (tty) {
		tmp = kafObject_callMethodNoArgs(fout, &KAF_ID(Fileno));
		if (tmp == nullptr) {
			kafErr_clear();
			tty = 0;
		}
		else {
			fd = kafLong_asLong(tmp);
			KAF_DECREF(tmp);
			if (fd < 0 and kafErr_occurred())
				return nullptr;
			tty = fd == fileno(stdout) and isatty(fd);
		}
	}

	/* If we're interactive, use (GNU) readline */
	if (tty) {
		KafObject* po = nullptr;
		const char* promptstr{};
		char* s = nullptr;
		KafObject* stdinEncoding = nullptr, * stdinErrors = nullptr;
		KafObject* stdoutEncoding = nullptr, * stdoutErrors = nullptr;
		const char* stdinEncodingStr, * stdinErrorsStr;
		KafObject* result{};
		KafUSizeT len{};

		/* stdin is a text stream, so it must have an encoding. */
		stdinEncoding = kafObject_getAttr(fin, &KAF_ID(Encoding));
		if (stdinEncoding == nullptr) {
			tty = 0;
			goto _readline_errors;
		}
		stdinErrors = kafObject_getAttr(fin, &KAF_ID(Errors));
		if (stdinErrors == nullptr) {
			tty = 0;
			goto _readline_errors;
		}
		if (!KAFUSTR_CHECK(stdinEncoding) or
			!KAFUSTR_CHECK(stdinErrors)) {
			tty = 0;
			goto _readline_errors;
		}
		stdinEncodingStr = kafUStr_asUTF8(stdinEncoding);
		if (stdinEncodingStr == nullptr) {
			goto _readline_errors;
		}
		stdinErrorsStr = kafUStr_asUTF8(stdinErrors);
		if (stdinErrorsStr == nullptr) {
			goto _readline_errors;
		}
		if (_kafFile_flush(fout) < 0) {
			kafErr_clear();
		}
		if (prompt != nullptr) {
			/* We have a prompt, encode it as stdout would */
			const char* stdoutEncodingStr{}, * stdoutErrorsStr{};
			KafObject* stringpo{};
			stdoutEncoding = kafObject_getAttr(fout, &KAF_ID(Encoding));
			if (stdoutEncoding == nullptr) {
				tty = 0;
				goto _readline_errors;
			}
			stdoutErrors = kafObject_getAttr(fout, &KAF_ID(Errors));
			if (stdoutErrors == nullptr) {
				tty = 0;
				goto _readline_errors;
			}
			if (!KAFUSTR_CHECK(stdoutEncoding) ||
				!KAFUSTR_CHECK(stdoutErrors)) {
				tty = 0;
				goto _readline_errors;
			}
			stdoutEncodingStr = kafUStr_asUTF8(stdoutEncoding);
			if (stdoutEncodingStr == nullptr) {
				goto _readline_errors;
			}
			stdoutErrorsStr = kafUStr_asUTF8(stdoutErrors);
			if (stdoutErrorsStr == nullptr) {
				goto _readline_errors;
			}
			stringpo = kafObject_str(prompt);
			if (stringpo == nullptr)
				goto _readline_errors;
			po = kafUStr_asEncodedString(stringpo,
				stdoutEncodingStr, stdoutErrorsStr);
			KAF_CLEAR(stdoutEncoding);
			KAF_CLEAR(stdoutErrors);
			KAF_CLEAR(stringpo);
			if (po == nullptr)
				goto _readline_errors;
			promptstr = KAFBYTES_AS_STRING(po);
			if ((KafSizeT)strlen(promptstr) != KAFBYTES_GET_SIZE(po)) {
				kafErr_setString(_kafExcValueError_,
					"ادخل: النص المدخل لا يمكن أن يحتوي على حروف فارغة");
				goto _readline_errors;
			}
		}
		else {
			po = nullptr;
			promptstr = "";
		}
		s = kafOS_readline(stdin, stdout, promptstr);
		if (s == nullptr) {
			//kafErr_checkSignals();
			if (!kafErr_occurred())
				//kafErr_setNone(_kafExcKeyboardInterrupt_);
				goto _readline_errors;
		}

		len = strlen(s);
		if (len == 0) {
			//kafErr_setNone(_kafExcEOFError_);
			result = nullptr;
		}
		else {
			if (len > KAF_SIZET_MAX) {
				kafErr_setString(_kafExcOverflowError_,
					"ادخل: النص المدخل طويل جداً");
				result = nullptr;
			}
			else {
				len--;   /* strip trailing '\n' */
				if (len != 0 and s[len - 1] == '\r')
					len--;   /* strip trailing '\r' */
				result = kafUStr_decode(s, len, stdinEncodingStr,
					stdinErrorsStr);
			}
		}
		KAF_DECREF(stdinEncoding);
		KAF_DECREF(stdinErrors);
		KAF_XDECREF(po);
		kafMem_dataFree(s);

		if (result != nullptr) {
			//if (kafSys_audit("builtins.input/result", "O", result) < 0) {
			//	return nullptr;
			//}
		}

		return result;

_readline_errors:
		KAF_XDECREF(stdinEncoding);
		KAF_XDECREF(stdoutEncoding);
		KAF_XDECREF(stdinErrors);
		KAF_XDECREF(stdoutErrors);
		KAF_XDECREF(po);
		if (tty)
			return nullptr;

		kafErr_clear();
	}

	/* Fallback if we're not interactive */
	if (prompt != nullptr) {
		if (kafFile_writeObject(prompt, fout, KAF_PRINT_RAW) != 0)
			return nullptr;
	}
	if (_kafFile_flush(fout) < 0) {
		kafErr_clear();
	}
	return kafFile_getLine(fin, -1);
}



static KafObject* builtin_roundImpl(KafObject* _module,
	KafObject* _number, KafObject* _ndigits) { // 2493
	KafObject* round{}, * result{};

	round = _kafObject_lookupSpecial(_number, &KAF_STR(__round__));
	if (round == nullptr) {
		if (!kafErr_occurred())
			kafErr_format(_kafExcTypeError_,
				"النوع %.100s لا يعرف وظيفة __قرب__",
				KAF_TYPE(_number)->name);
		return nullptr;
	}

	if (_ndigits == KAF_NONE)
		result = _kafObject_callNoArgs(round);
	else
		result = kafObject_callOneArg(round, _ndigits);
	KAF_DECREF(round);
	return result;
}



// 2543
#define BUILTIN_SORTED_METHODDEF    \
    {"مرتب", KAF_CPPFUNCTION_CAST(builtin_sorted), METHOD_FASTCALL | METHOD_KEYWORDS}

static KafObject* builtin_sorted(KafObject* _self,
	KafObject* const* _args, KafSizeT _nargs, KafObject* _kwnames) { // 2546
	KafObject* newlist{}, * v{}, * seq{}, * callable{};

	/* Keyword arguments are passed through مصفوفة.رتب() which will check
	them. */
	if (!_kafArg_unpackStack(_args, _nargs, "مرتب", 1, 1, &seq))
		return nullptr;

	newlist = kafSequence_list(seq);
	if (newlist == nullptr)
		return nullptr;

	callable = kafObject_getAttr(newlist, &KAF_STR(Sort));
	if (callable == nullptr) {
		KAF_DECREF(newlist);
		return nullptr;
	}

	v = kafObject_vectorCall(callable, _args + 1, _nargs - 1, _kwnames);
	KAF_DECREF(callable);
	if (v == nullptr) {
		KAF_DECREF(newlist);
		return nullptr;
	}
	KAF_DECREF(v);
	return newlist;
}





class CompensatedSum { // 2534
public:
	double hi{};     /* high-order bits for a running sum */
	double lo{};     /* a running compensation for lost low-order bits */
};

static inline CompensatedSum cs_fromDouble(double _x) { // 2539
	return {_x};
}

static inline CompensatedSum cs_add(CompensatedSum _total,
	double _x) {
	double t = _total.hi + _x;
	if (fabs(_total.hi) >= fabs(_x)) {
		_total.lo += (_total.hi - t) + _x;
	}
	else {
		_total.lo += (_x - t) + _total.hi;
	}
	return {t, _total.lo};
}

static inline double cs_toDouble(CompensatedSum _total) {
	/* Avoid losing the sign on a negative result,
	and don't let adding the compensation convert
	an infinite or overflowed sum to a NaN (not a number). */
	if (_total.lo and isfinite(_total.lo)) {
		return _total.hi + _total.lo;
	}
	return _total.hi;
}

static KafObject* builtin_sumImpl(KafObject* module,
	KafObject* iterable, KafObject* start) { // 2584
	KafObject* result = start;
	KafObject* temp{}, * item{}, * iter{};

	iter = kafObject_getIter(iterable);
	if (iter == nullptr)
		return nullptr;

	if (result == nullptr) {
		result = kafLong_fromLong(0);
		if (result == nullptr) {
			KAF_DECREF(iter);
			return nullptr;
		}
	} else {
		/* reject string values for 'start' parameter */
		if (KAFUSTR_CHECK(result)) {
			kafErr_setString(_kafExcTypeError_,
				"اجمع() لا تستطيع جمع النصوص [بدل من ذلك استخدم ''.ضم(سلسلة)]");
			KAF_DECREF(iter);
			return nullptr;
		}
		if (KAFBYTES_CHECK(result)) {
			//kafErr_setString(_kafExcTypeError_,
			//	"اجمع() لا تستطيع جمع الثمانيات [بدل من ذلك استخدم ب''.ضم(سلسلة)]");
			KAF_DECREF(iter);
			return nullptr;
		}
		if (KAFBYTEARRAY_CHECK(result)) {
			//kafErr_setString(_kafExcTypeError_,
			//	"اجمع() لا تستطيع جمع مصفوفة الثمانيات [بدل من ذلك استخدم ب''.ضم(سلسلة)]");
			KAF_DECREF(iter);
			return nullptr;
		}
		KAF_INCREF(result);
	}

#ifndef SLOW_SUM
	/* Fast addition by keeping temporary sums in CPP instead of new Kaf objects.
	Assumes all inputs are the same type.  If the assumption fails, default
	to the more general routine.
	*/
	if (KAFLONG_CHECKEXACT(result)) {
		KafIntT overflow{};
		KafSizeT i_result = kafLong_asLongAndOverflow(result, &overflow);
		/* If this already overflowed, don't even enter the loop. */
		if (overflow == 0) {
			KAF_SETREF(result, nullptr);
		}
		while(result == nullptr) {
			item = kafIter_next(iter);
			if (item == nullptr) {
				KAF_DECREF(iter);
				if (kafErr_occurred())
					return nullptr;
				return kafLong_fromSizeT(i_result);
			}
			if (KAFLONG_CHECKEXACT(item) or KAFBOOL_CHECK(item)) {
				KafSizeT b{};
				overflow = 0;
				/* Single digits are common, fast, and cannot overflow on unpacking. */
				if (kafLong_isCompact((KafLongObject*)item)) {
					b = kafLong_compactValue((KafLongObject*)item);
				}
				else {
					b = kafLong_asLongAndOverflow(item, &overflow);
				}
				if (overflow == 0 and
					(i_result >= 0 ? (b <= KAF_SIZET_MAX - i_result)
						: (b >= KAF_SIZET_MIN - i_result)))
				{
					i_result += b;
					KAF_DECREF(item);
					continue;
				}
			}
			/* Either overflowed or is not an int. Restore real objects and process normally */
			result = kafLong_fromSizeT(i_result);
			if (result == nullptr) {
				KAF_DECREF(item);
				KAF_DECREF(iter);
				return nullptr;
			}
			temp = kafNumber_add(result, item);
			KAF_DECREF(result);
			KAF_DECREF(item);
			result = temp;
			if (result == nullptr) {
				KAF_DECREF(iter);
				return nullptr;
			}
		}
	}

	if (KAFFLOAT_CHECKEXACT(result)) {
		CompensatedSum re_sum = cs_fromDouble(KAFFLOAT_AS_DOUBLE(result));
		KAF_SETREF(result, nullptr);
		while(result == nullptr) {
			item = kafIter_next(iter);
			if (item == nullptr) {
				KAF_DECREF(iter);
				if (kafErr_occurred())
					return nullptr;
				return kafFloat_fromDouble(cs_toDouble(re_sum));
			}
			if (KAFFLOAT_CHECKEXACT(item)) {
				re_sum = cs_add(re_sum, KAFFLOAT_AS_DOUBLE(item));
				_kaf_decrefSpecialized(item, _kafFloat_exactDealloc);
				continue;
			}
			if (KAFLONG_CHECK(item)) {
				double value = kafLong_asDouble(item);
				if (value != -1.0 or !kafErr_occurred()) {
					re_sum = cs_add(re_sum, value);
					KAF_DECREF(item);
					continue;
				}
				else {
					KAF_DECREF(item);
					KAF_DECREF(iter);
					return nullptr;
				}
			}
			result = kafFloat_fromDouble(cs_toDouble(re_sum));
			if (result == nullptr) {
				KAF_DECREF(item);
				KAF_DECREF(iter);
				return nullptr;
			}
			temp = kafNumber_add(result, item);
			KAF_DECREF(result);
			KAF_DECREF(item);
			result = temp;
			if (result == nullptr) {
				KAF_DECREF(iter);
				return nullptr;
			}
		}
	}

	/*if (KAFCOMPLEX_CHECKEXACT(result)) {
		KafComplex z = kafComplex_asCComplex(result);
		CompensatedSum re_sum = cs_fromDouble(z.real);
		CompensatedSum im_sum = cs_fromDouble(z.imag);
		KAF_SETREF(result, nullptr);
		while (result == nullptr) {
			item = kafIter_next(iter);
			if (item == nullptr) {
				KAF_DECREF(iter);
				if (kafErr_occurred()) {
					return nullptr;
				}
				return kafComplex_fromDoubles(cs_toDouble(re_sum),
					cs_toDouble(im_sum));
			}
			if (KAFCOMPLEX_CHECKEXACT(item)) {
				z = kafComplex_asCComplex(item);
				re_sum = cs_add(re_sum, z.real);
				im_sum = cs_add(im_sum, z.imag);
				KAF_DECREF(item);
				continue;
			}
			if (KAFLONG_CHECK(item)) {
				double value = kafLong_asDouble(item);
				if (value != -1.0 or !kafErr_occurred()) {
					re_sum = cs_add(re_sum, value);
					im_sum.hi += 0.0;
					KAF_DECREF(item);
					continue;
				}
				else {
					KAF_DECREF(item);
					KAF_DECREF(iter);
					return nullptr;
				}
			}
			if (KAFFLOAT_CHECK(item)) {
				double value = kafFLOAT_AS_DOUBLE(item);
				re_sum = cs_add(re_sum, value);
				im_sum.hi += 0.0;
				_kaf_decRefSpecialized(item, _kafFloat_exactDealloc);
				continue;
			}
			result = kafComplex_fromDoubles(cs_toDouble(re_sum),
				cs_toDouble(im_sum));
			if (result == nullptr) {
				KAF_DECREF(item);
				KAF_DECREF(iter);
				return nullptr;
			}
			temp = kafNumber_add(result, item);
			KAF_DECREF(result);
			KAF_DECREF(item);
			result = temp;
			if (result == nullptr) {
				KAF_DECREF(iter);
				return nullptr;
			}
		}
	}*/
#endif

	for(;;) {
		item = kafIter_next(iter);
		if (item == nullptr) {
			/* error, or end-of-sequence */
			if (kafErr_occurred()) {
				KAF_SETREF(result, nullptr);
			}
			break;
		}
		/* It's tempting to use kafNumber_inPlaceAdd instead of
		kafNumber_add here, to avoid quadratic running time
		when doing 'sum(list_of_lists, [])'.  However, this
		would produce a change in behaviour: a snippet like

		empty = []
		sum([[x] for x in range(10)], empty)

		would change the value of empty. In fact, using
		in-place addition rather that binary addition for
		any of the steps introduces subtle behavior changes: */
		temp = kafNumber_add(result, item);
		KAF_DECREF(result);
		KAF_DECREF(item);
		result = temp;
		if (result == nullptr)
			break;
	}
	KAF_DECREF(iter);
	return result;
}


static KafObject * builtin_isInstanceImpl(KafObject *_module, KafObject *_obj,
	KafObject *_classOrTuple) { // 2837
	KafIntT retval{};

	retval = kafObject_isInstance(_obj, _classOrTuple);
	if (retval < 0)
		return nullptr;
	return kafBool_fromLong(retval);
}


class ZipObject { // 2878
public:
	KAFOBJECT_HEAD{};
	KafSizeT tupleSize{};
	KafObject* itTuple{};     /* tuple of iterators */
	KafObject* result;
	KafIntT strict{};
};

static KafObject* zip_new(KafTypeObject* type,
	KafObject* args, KafObject* kwds) { // 2886
	ZipObject* lz{};
	KafSizeT i{};
	KafObject* ittuple{};  /* tuple of iterators */
	KafObject* result{};
	KafSizeT tupleSize{};
	KafIntT strict = 0;

	if (kwds) {
		KafObject* empty = kafTuple_new(0);
		if (empty == nullptr) {
			return nullptr;
		}
		static char* kwlist[] = { (char*)"دقيق", nullptr };
		KafIntT parsed = kafArg_parseTupleAndKeywords(
			empty, kwds, "|$p:مقرون", kwlist, &strict);
		KAF_DECREF(empty);
		if (!parsed) {
			return nullptr;
		}
	}

	/* args must be a tuple */
	tupleSize = KAFTUPLE_GET_SIZE(args);

	/* obtain iterators */
	ittuple = kafTuple_new(tupleSize);
	if (ittuple == nullptr)
		return nullptr;
	for (i=0; i < tupleSize; ++i) {
		KafObject* item = KAFTUPLE_GET_ITEM(args, i);
		KafObject* it = kafObject_getIter(item);
		if (it == nullptr) {
			KAF_DECREF(ittuple);
			return nullptr;
		}
		KAFTUPLE_SET_ITEM(ittuple, i, it);
	}

	/* create a result holder */
	result = kafTuple_new(tupleSize);
	if (result == nullptr) {
		KAF_DECREF(ittuple);
		return nullptr;
	}
	for (i=0 ; i < tupleSize ; i++) {
		KAFTUPLE_SET_ITEM(result, i, KAF_NEWREF(KAF_NONE));
	}

	/* create zipobject structure */
	lz = (ZipObject*)type->alloc(type, 0);
	if (lz == nullptr) {
		KAF_DECREF(ittuple);
		KAF_DECREF(result);
		return nullptr;
	}
	lz->itTuple = ittuple;
	lz->tupleSize = tupleSize;
	lz->result = result;
	lz->strict = strict;

	return (KafObject*)lz;
}

static void zip_dealloc(ZipObject* lz) { // 2953
	kafObject_gcUnTrack(lz);
	KAF_XDECREF(lz->itTuple);
	KAF_XDECREF(lz->result);
	KAF_TYPE(lz)->free(lz);
}


static KafObject* zip_next(ZipObject* lz) { // 2970
	KafSizeT i{};
	KafSizeT tuplesize = lz->tupleSize;
	KafObject *result = lz->result;
	KafObject *it{};
	KafObject *item{};
	KafObject *olditem{};

	if (tuplesize == 0)
		return nullptr;

	if (_kafObject_isUniquelyReferenced(result)) {
		KAF_INCREF(result);
		for (i=0 ; i < tuplesize ; i++) {
			it = KAFTUPLE_GET_ITEM(lz->itTuple, i);
			item = (*KAF_TYPE(it)->iterNext)(it);
			if (item == nullptr) {
				KAF_DECREF(result);
				if (lz->strict) {
					goto check;
				}
				return nullptr;
			}
			olditem = KAFTUPLE_GET_ITEM(result, i);
			KAFTUPLE_SET_ITEM(result, i, item);
			KAF_DECREF(olditem);
		}
		if (!KAFOBJECT_GC_IS_TRACKED(result)) {
			KAFOBJECT_GC_TRACK(result);
		}
	} else {
		result = kafTuple_new(tuplesize);
		if (result == nullptr)
			return nullptr;
		for (i=0 ; i < tuplesize ; i++) {
			it = KAFTUPLE_GET_ITEM(lz->itTuple, i);
			item = (*KAF_TYPE(it)->iterNext)(it);
			if (item == nullptr) {
				KAF_DECREF(result);
				if (lz->strict) {
					goto check;
				}
				return nullptr;
			}
			KAFTUPLE_SET_ITEM(result, i, item);
		}
	}
	return result;
check:
	if (kafErr_occurred()) {
		if (!kafErr_exceptionMatches(_kafExcStopIteration_)) {
			// next() on argument i raised an exception (not StopIteration)
			return nullptr;
		}
		kafErr_clear();
	}
	if (i) {
		// خطأ_قيمة: zip() argument 2 is shorter than argument 1
		// خطأ_قيمة: zip() argument 3 is shorter than arguments 1-2
		const char* plural = i == 1 ? " " : "ات 1-";
		return kafErr_format(_kafExcValueError_,
			"مقرون() المعامل %d اقصر من المعامل%s%d",
			i + 1, plural, i);
	}
	for (i = 1; i < tuplesize; i++) {
		it = KAFTUPLE_GET_ITEM(lz->itTuple, i);
		item = (*KAF_TYPE(it)->iterNext)(it);
		if (item) {
			KAF_DECREF(item);
			const char* plural = i == 1 ? " " : "ات 1-";
			return kafErr_format(_kafExcValueError_,
				"مقرون() المعامل %d اطول من المعامل%s%d",
				i + 1, plural, i);
		}
		if (kafErr_occurred()) {
			if (!kafErr_exceptionMatches(_kafExcStopIteration_)) {
				// next() on argument i raised an exception (not StopIteration)
				return nullptr;
			}
			kafErr_clear();
		}
		// Argument i is exhausted. So far so good...
	}
	// All arguments are exhausted. Success!
	return nullptr;
}

KafTypeObject _kafZipType_ = { // 3105
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مقرون",
	.basicSize = sizeof(ZipObject),
	/* methods */
	.dealloc = (Destructor)zip_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	KAF_TPFLAGS_BASETYPE,
	//.traverse = (TraverseProc)zip_traverse,
	.iter = kafObject_selfIter,
	.iterNext = (IterNextFunc)zip_next,
	//.methods = _zipMethods_,
	.alloc = kafType_genericAlloc,
	.new_ = zip_new,
	.free = kafObject_gcDel,
};

static KafMethodDef _builtinMethods_[] = { // 3141
	{"__buildClass__", KAF_CPPFUNCTION_CAST(builtin___buildClass__),
	 METHOD_FASTCALL | METHOD_KEYWORDS},
	BUILTIN___IMPORT___METHODDEF,
	BUILTIN_ALL_METHODDEF,
	BUILTIN_ANY_METHODDEF,
	BUILTIN_BIN_METHODDEF,
	BUILTIN_HEX_METHODDEF,
	BUILTIN_OCT_METHODDEF,
	BUILTIN_CHR_METHODDEF,
	BUILTIN_COMPILE_METHODDEF,
	BUILTIN_EXEC_METHODDEF,
	BUILTIN_DELATTR_METHODDEF,
	{"احضر_صفة", KAF_CPPFUNCTION_CAST(builtin_getAttr), METHOD_FASTCALL},
	BUILTIN_HASATTR_METHODDEF,
	BUILTIN_SETATTR_METHODDEF,
	BUILTIN_GLOBALS_METHODDEF,
	BUILTIN_LOCALS_METHODDEF,
	BUILTIN_INPUT_METHODDEF,
	BUILTIN_ISINSTANCE_METHODDEF,
	BUILTIN_LEN_METHODDEF,
	{"اقصى", KAF_CPPFUNCTION_CAST(builtin_max), METHOD_FASTCALL | METHOD_KEYWORDS},
	{"ادنى", KAF_CPPFUNCTION_CAST(builtin_min), METHOD_FASTCALL | METHOD_KEYWORDS},
	BUILTIN_ORD_METHODDEF,
	BUILTIN_PRINT_METHODDEF,
	BUILTIN_SORTED_METHODDEF,
	BUILTIN_SUM_METHODDEF,
	BUILTIN_ROUND_METHODDEF,
	{nullptr, nullptr},
};


static KafModuleDef _kafBuiltinsModule_ = { // 3202
	KAFMODULEDEF_HEAD_INIT,
	"الضمنيات",
	nullptr,
	-1,
	_builtinMethods_,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
};


KafObject* kafBuiltin_init(KafInterpreter* _interpreter) { // 3215
	KafObject* mod{}, * dict{}, * debug{};

	const KafConfig* config = _kafInterpreterState_getConfig(_interpreter);

	mod = kafModule_createInitialized(&_kafBuiltinsModule_);
	if (mod == nullptr) return nullptr;

	kafUnstable_moduleSetGIL(mod, KAF_MOD_GIL_NOT_USED);
	dict = kafModule_getDict(mod);

#define SETBUILTIN(_name, _object) \
    if (kafDict_setItemString(dict, _name, (KafObject *)_object) < 0)       \
        return nullptr;                                                    \

	SETBUILTIN("عدم", KAF_NONE);
	SETBUILTIN("Ellipsis", KAF_ELLIPSIS);
	SETBUILTIN("غير_منتهي", KAF_NOTIMPLEMENTED);
	SETBUILTIN("خطأ", KAF_FALSE);
	SETBUILTIN("صح", KAF_TRUE);
	SETBUILTIN("منطق", &_kafBoolType_);
	//SETBUILTIN("memoryview", &_kafMemoryViewType_);
	SETBUILTIN("مصفوفة_ثمانية", &_kafByteArrayType_);
	SETBUILTIN("ثمانيات", &_kafBytesType_);
	SETBUILTIN("وظيفة_صنف", &_kafClassMethodType_);
	SETBUILTIN("complex", &_kafComplexType_);
	SETBUILTIN("قاموس", &_kafDictType_);
	SETBUILTIN("تعداد", &_kafEnumType_);
	//SETBUILTIN("filter", &_kafFilterType_);
	SETBUILTIN("عشري", &_kafFloatType_);
	SETBUILTIN("frozenset", &_kafFrozenSetType_);
	SETBUILTIN("خاصية", &_kafPropertyType_);
	SETBUILTIN("صحيح", &_kafLongType_);
	SETBUILTIN("مصفوفة", &_kafListType_);
	SETBUILTIN("طبق", &_kafMapType_);
	SETBUILTIN("كائن", &_kafBaseObjectType_);
	SETBUILTIN("مدى", &_kafRangeType_);
	SETBUILTIN("معكوس", &_kafReversedType_);
	SETBUILTIN("مميزة", &_kafSetType_);
	SETBUILTIN("قطع", &_kafSliceType_);
	SETBUILTIN("وظيفة_ساكنة", &_kafStaticMethodType_);
	SETBUILTIN("نص", &_kafUStrType_);
	SETBUILTIN("اصل", &_kafSuperType_);
	SETBUILTIN("مترابطة", &_kafTupleType_);
	SETBUILTIN("نوع", &_kafTypeType_);
	SETBUILTIN("مقرون", &_kafZipType_);
	debug = kafBool_fromLong(config->optimizationLevel == 0);
	if (kafDict_setItemString(dict, "__debug__", debug) < 0) {
		KAF_DECREF(debug);
		return nullptr;
	}
	KAF_DECREF(debug);

	return mod;
#undef ADD_TO_ALL
#undef SETBUILTIN
}
