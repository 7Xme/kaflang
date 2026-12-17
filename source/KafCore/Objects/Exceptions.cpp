#include "kaf.h"

#include "KafCore_Abstract.h"
#include "KafCore_Eval.h"
#include "KafCore_Exceptions.h"
#include "KafCore_ModSupport.h"
#include "KafCore_Errors.h"

#include "OSDefs.h"



/* Compatibility aliases */
KafObject *_kafExcEnvironmentError_ = nullptr;  // borrowed ref
KafObject *_kafExcIOError_ = nullptr;  // borrowed ref
#ifdef _WINDOWS
KafObject *_kafExcWindowsError_ = nullptr;  // borrowed ref
#endif

static KafExcState* get_excState(void) { // 28
	KafInterpreter* interp = _kafInterpreter_get();
	return &interp->excState;
}


/*
 *    BaseException
 */
static KafObject* baseException_new(KafTypeObject* type,
	KafObject* args, KafObject* kwds) { // 40
	KafBaseExceptionObject* self{};

	self = (KafBaseExceptionObject*)type->alloc(type, 0);
	if (!self)
		return nullptr;
	self->dict = nullptr;
	self->notes = nullptr;
	self->traceback = self->cause = self->context = nullptr;
	self->suppressContext = 0;

	if (args) {
		self->args = KAF_NEWREF(args);
		return (KafObject*)self;
	}

	self->args = kafTuple_new(0);
	if (!self->args) {
		KAF_DECREF(self);
		return nullptr;
	}

	return (KafObject*)self;
}

static KafIntT baseException_init(KafBaseExceptionObject* self,
	KafObject* args, KafObject* kwds) { // 71
	if (!_KAFARG_NOKEYWORDS(KAF_TYPE(self)->name, kwds))
		return -1;

	KAF_XSETREF(self->args, KAF_NEWREF(args));
	return 0;
}


static KafObject* baseException_vectorCall(KafObject* type_obj, KafObject* const* args,
	KafUSizeT nargsf, KafObject* kwnames) { // 82
	KafTypeObject* type = KAFTYPE_CAST(type_obj);
	if (!_KAFARG_NOKWNAMES(type->name, kwnames)) {
		return nullptr;
	}

	KafBaseExceptionObject* self{};
	self = (KafBaseExceptionObject*)type->alloc(type, 0);
	if (!self) {
		return nullptr;
	}

	self->dict = nullptr;
	self->notes = nullptr;
	self->traceback = nullptr;
	self->cause = nullptr;
	self->context = nullptr;
	self->suppressContext = 0;

	self->args = _kafTuple_fromArray(args, KAFVECTORCALL_NARGS(nargsf));
	if (!self->args) {
		KAF_DECREF(self);
		return nullptr;
	}

	return (KafObject*)self;
}

static KafIntT baseException_clear(KafBaseExceptionObject* _self) { // 115
	KAF_CLEAR(_self->dict);
	KAF_CLEAR(_self->args);
	KAF_CLEAR(_self->notes);
	KAF_CLEAR(_self->traceback);
	KAF_CLEAR(_self->cause);
	KAF_CLEAR(_self->context);
	return 0;
}


static void baseException_dealloc(KafBaseExceptionObject* _self) { // 127
	kafObject_gcUnTrack(_self);
	KAF_TRASHCAN_BEGIN(_self, baseException_dealloc)
		baseException_clear(_self);
	KAF_TYPE(_self)->free((KafObject*)_self);
	KAF_TRASHCAN_END
}

static KafObject* baseException_str(KafBaseExceptionObject* _self) { // 152
	switch (KAFTUPLE_GET_SIZE(_self->args)) {
	case 0:
		return kaf_getConstant(KAF_CONSTANT_EMPTY_STR);
	case 1:
		return kafObject_str(KAFTUPLE_GET_ITEM(_self->args, 0));
	default:
		return kafObject_str(_self->args);
	}
}



static inline KafBaseExceptionObject* _kafBaseExceptionObject_cast(KafObject* _exc) { // 228
	return (KafBaseExceptionObject*)_exc;
}


static KafObject* baseException_addNote(KafObject* self, KafObject* note) { // 235
	if (!KAFUSTR_CHECK(note)) {
		kafErr_format(_kafExcTypeError_,
			"note must be a str, not '%s'",
			KAF_TYPE(note)->name);
		return nullptr;
	}

	KafObject* notes{};
	if (kafObject_getOptionalAttr(self, &KAF_ID(__notes__), &notes) < 0) {
		return nullptr;
	}
	if (notes == nullptr) {
		notes = kafList_new(0);
		if (notes == nullptr) {
			return nullptr;
		}
		if (kafObject_setAttr(self, &KAF_ID(__notes__), notes) < 0) {
			KAF_DECREF(notes);
			return nullptr;
		}
	}
	else if (!KAFLIST_CHECK(notes)) {
		KAF_DECREF(notes);
		kafErr_setString(_kafExcTypeError_, "Cannot add note: __notes__ is not a list");
		return nullptr;
	}
	if (kafList_append(notes, note) < 0) {
		KAF_DECREF(notes);
		return nullptr;
	}
	KAF_DECREF(notes);
	return KAF_NONE;
}


static KafIntT baseException_setTB(KafBaseExceptionObject* self,
	KafObject* tb, void* KAF_UNUSED(ignored)) { // 319
	if (tb == nullptr) {
		kafErr_setString(_kafExcTypeError_, "__traceback__ may not be deleted");
		return -1;
	}
	if (KAFTRACEBACK_CHECK(tb)) {
		KAF_XSETREF(self->traceback, KAF_NEWREF(tb));
	}
	else if (tb == KAF_NONE) {
		KAF_CLEAR(self->traceback);
	}
	else {
		kafErr_setString(_kafExcTypeError_,
			"__traceback__ must be a traceback or None");
		return -1;
	}
	return 0;
}


KafObject* kafException_getTraceback(KafObject* _self) { // 411
	KafBaseExceptionObject* baseSelf = _kafBaseExceptionObject_cast(_self);
	return KAF_XNEWREF(baseSelf->traceback);
}

KafIntT kafException_setTraceback(KafObject* self, KafObject* tb) { // 419
	return baseException_setTB(_kafBaseExceptionObject_cast(self), tb, nullptr);
}

KafObject* kafException_getCause(KafObject* _self) { // 425
	KafObject* cause = _kafBaseExceptionObject_cast(_self)->cause;
	return KAF_XNEWREF(cause);
}

/* Steals a reference to cause */
void kafException_setCause(KafObject* _self, KafObject* _cause) { // 433
	KafBaseExceptionObject* base_self = _kafBaseExceptionObject_cast(_self);
	base_self->suppressContext = 1;
	KAF_XSETREF(base_self->cause, _cause);
}

KafObject* kafException_getContext(KafObject* _self) { // 441
	KafObject* context = _kafBaseExceptionObject_cast(_self)->context;
	return KAF_XNEWREF(context);
}


void kafException_setContext(KafObject* _self, KafObject* _context) { // 449
	KAF_XSETREF(_kafBaseExceptionObject_cast(_self)->context, _context);
}



// 548
#define MIDDLINGEXTENDSEXCEPTIONEX(EXCBASE, EXCNAME, KAFEXCNAME, EXCSTORE, EXCDOC) \
KafTypeObject _exc ## EXCNAME ## _ = { \
    .objBase = KAFVAROBJECT_HEAD_INIT(nullptr, 0), \
    .name = #KAFEXCNAME, \
    .basicSize = sizeof(Kaf ## EXCSTORE ## Object), \
    /*.dealloc = (destructor)EXCSTORE ## _dealloc,*/ \
    .flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC, \
    /*.traverse = (traverseproc)EXCSTORE ## _traverse,*/ \
    /*(Inquiry)EXCSTORE ## _clear,*/		\
	.base = &EXCBASE, \
    .dictOffset = offsetof(Kaf ## EXCSTORE ## Object, dict), \
    /*.init = (InitProc)EXCSTORE ## _init,*/ \
};

#define MIDDLINGEXTENDSEXCEPTION(EXCBASE, EXCNAME, KAFEXCNAME, EXCSTORE, EXCDOC) \
    static MIDDLINGEXTENDSEXCEPTIONEX( \
        EXCBASE, EXCNAME, KAFEXCNAME, EXCSTORE, EXCDOC); \
    KafObject *_kafExc ## EXCNAME ## _ = (KafObject *)&_exc ## EXCNAME ## _








KafIntT _kafException_addNote(KafObject* _exc, KafObject* _note) { // 3866
	if (!KAFEXCEPTIONINSTANCE_CHECK(_exc)) {
		kafErr_format(_kafExcTypeError_,
			"exc must be an exception, not '%s'",
			KAF_TYPE(_exc)->name);
		return -1;
	}
	KafObject* r = baseException_addNote(_exc, _note);
	KafIntT res{};
	r == nullptr ? res = -1 : res = 0;
	KAF_XDECREF(r);
	return res;
}




static KafObject* baseException_getArgs(KafBaseExceptionObject* self,
	void* KAF_UNUSED(ignored)) { // 286
	if (self->args == nullptr) {
		return KAF_NONE;
	}
	return KAF_NEWREF(self->args);
}

static KafIntT baseException_setArgs(KafBaseExceptionObject* self,
	KafObject* val, void* KAF_UNUSED(ignored)) { // 295
	KafObject* seq{};
	if (val == nullptr) {
		kafErr_setString(_kafExcTypeError_, "args may not be deleted");
		return -1;
	}
	seq = kafSequence_tuple(val);
	if (!seq)
		return -1;
	KAF_XSETREF(self->args, seq);
	return 0;
}


static KafGetSetDef _baseExceptionGetSet_[] = { // 399
	{"args", (Getter)baseException_getArgs, (Setter)baseException_setArgs},
	{nullptr},
};


static KafTypeObject _excBaseException_ = { // 483
	.objBase = KAFVAROBJECT_HEAD_INIT(nullptr, 0),
	.name = "خطأ_اساس",
	.basicSize = sizeof(KafBaseExceptionObject),
	.dealloc = (Destructor)baseException_dealloc,
	//.repr = (ReprFunc)baseException_repr,
	.str = (ReprFunc)baseException_str,
	.getAttro = kafObject_genericGetAttr,
	.setAttro = kafObject_genericSetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC |
		KAF_TPFLAGS_BASE_EXC_SUBCLASS,
	//.traverse = (TraverseProc)baseException_traverse,
	.clear = (Inquiry)baseException_clear,
	//.methods = baseException_methods,
	//.members = baseException_members,
	.getSet = _baseExceptionGetSet_,
	.dictOffset = offsetof(KafBaseExceptionObject, dict),
	.init = (InitProc)baseException_init,
	.new_ = baseException_new,
	.vectorCall = baseException_vectorCall,
};

KafObject* _kafExcBaseException_ = (KafObject*)&_excBaseException_; // 528

// 533
#define SIMPLEEXTENDSEXCEPTION(EXCBASE, EXCNAME, KAFNAME, EXCDOC) \
static KafTypeObject _exc ## EXCNAME ## _ = { \
    .objBase = KAFVAROBJECT_HEAD_INIT(nullptr, 0), \
    .name = # KAFNAME, \
    .basicSize = sizeof(KafBaseExceptionObject), \
    .dealloc = (Destructor)baseException_dealloc, \
    .flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC, \
    /*.traverse = (TraverseProc)baseException_traverse,*/ \
    .clear = (Inquiry)baseException_clear,	\
	.base = &EXCBASE, \
    .dictOffset = offsetof(KafBaseExceptionObject, dict), \
    .init = (InitProc)baseException_init,	\
	.new_ = baseException_new,	\
}; \
KafObject* _kafExc ## EXCNAME ## _ = (KafObject *)&_exc ## EXCNAME ## _


 // 567
#define COMPLEXEXTENDSEXCEPTION(EXCBASE, EXCNAME, OBJNAME, KAFNAME, EXCSTORE, EXCNEW, \
                                EXCMETHODS, EXCMEMBERS, EXCGETSET, \
                                EXCSTR, EXCDOC) \
static KafTypeObject _exc ## EXCNAME ## _ = { \
    .objBase = KAFVAROBJECT_HEAD_INIT(nullptr, 0), \
    .name = # KAFNAME, \
    .basicSize = sizeof(Kaf ## OBJNAME ## Object), \
    /*.dealloc = (Destructor)EXCSTORE ## _dealloc,*/ \
    .repr = (ReprFunc)EXCSTR, \
    .flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC, \
    /*.traverse = (TraverseProc)EXCSTORE ## _traverse,*/ \
    /*.clear = (Inquiry)EXCSTORE ## _clear,*/	\
	.methods = EXCMETHODS, \
    .members = EXCMEMBERS,	\
	.getSet = EXCGETSET,	\
	.base = &EXCBASE, \
    .dictOffset = offsetof(Kaf ## OBJNAME ## Object, dict), \
    .init = (InitProc)EXCSTORE ## _init,	\
	.new_ = EXCNEW,	\
}; \
KafObject* _kafExc ## EXCNAME ## _ = (KafObject*)&_exc ## EXCNAME ## _



 // 586
SIMPLEEXTENDSEXCEPTION(_excBaseException_, Exception, الخطأ,
	"Common base class for all non-exit exceptions.");

// 596
SIMPLEEXTENDSEXCEPTION(_excException_, TypeError, خطأ_نوع,
	"Inappropriate argument type.");


// 603
SIMPLEEXTENDSEXCEPTION(_excException_, StopAsyncIteration, خطأ_توقف_التكرار_المتزامن,
	"Signal the end from iterator.__anext__().");




static KafIntT stopIteration_init(KafStopIterationObject* self,
	KafObject* args, KafObject* kwds) { // 617
	KafSizeT size = KAFTUPLE_GET_SIZE(args);
	KafObject* value{};

	if (baseException_init((KafBaseExceptionObject*)self, args, kwds) == -1)
		return -1;
	KAF_CLEAR(self->value);
	if (size > 0)
		value = KAFTUPLE_GET_ITEM(args, 0);
	else
		value = KAF_NONE;
	self->value = KAF_NEWREF(value);
	return 0;
}

// 656
COMPLEXEXTENDSEXCEPTION(_excException_, StopIteration, StopIteration, خطأ_توقف_التكرار,
	stopIteration, 0, 0, nullptr/*_stopIterationMembers_*/, 0, 0,
	"Signal the end from iterator.__next__().");




static KafIntT systemExit_init(KafSystemExitObject* self,
	KafObject* args, KafObject* kwds) { // 672
	KafSizeT size = KAFTUPLE_GET_SIZE(args);

	if (baseException_init((KafBaseExceptionObject*)self, args, kwds) == -1)
		return -1;

	if (size == 0)
		return 0;
	if (size == 1) {
		KAF_XSETREF(self->code, KAF_NEWREF(KAFTUPLE_GET_ITEM(args, 0)));
	}
	else { /* size > 1 */
		KAF_XSETREF(self->code, KAF_NEWREF(args));
	}
	return 0;
}

// 719
COMPLEXEXTENDSEXCEPTION(_excBaseException_, SystemExit, SystemExit, خروج_نظام,
	systemExit, 0, 0, nullptr/*_systemExitMembers_*/, 0, 0,
	"Request to exit from the interpreter.");



static inline KafBaseExceptionGroupObject* _kafBaseExceptionGroupObject_cast(KafObject* _exc) { // 729
	return (KafBaseExceptionGroupObject*)_exc;
}



static KafIntT baseExceptionGroup_init(KafBaseExceptionGroupObject* self,
	KafObject* args, KafObject* kwds) { // 866
	if (!_KAFARG_NOKEYWORDS(KAF_TYPE(self)->name, kwds)) {
		return -1;
	}
	if (baseException_init((KafBaseExceptionObject*)self, args, kwds) == -1) {
		return -1;
	}
	return 0;
}


COMPLEXEXTENDSEXCEPTION(_excBaseException_, BaseExceptionGroup, BaseExceptionGroup, خطأ_اساس_مجموعة,
	baseExceptionGroup, nullptr/*baseExceptionGroup_new*/ /* new */,
	nullptr/*_baseExceptionGroupMethods_*/, nullptr/*_baseExceptionGroupMembers_*/,
	0 /* getset */, nullptr/*baseExceptionGroup_str*/,
	"A combination of multiple unrelated exceptions.");


static KafObject* createException_groupClass(void) { // 1531
	KafExcState *state = get_excState();

	KafObject *bases = kafTuple_pack(
		2, _kafExcBaseExceptionGroup_, _kafExcException_);
	if (bases == nullptr) {
		return nullptr;
	}

	state->kafExcExceptionGroup = kafErr_newException(
		"الضمنيات.ExceptionGroup", bases, nullptr);

	KAF_DECREF(bases);
	return state->kafExcExceptionGroup;
}


KafObject* _kafExc_createExceptionGroup(const char* _msgStr,
	KafObject* _excs) { // 849
	KafObject* msg = kafUStr_fromString(_msgStr);
	if (!msg) {
		return nullptr;
	}
	KafObject* args = kafTuple_pack(2, msg, _excs);
	KAF_DECREF(msg);
	if (!args) {
		return nullptr;
	}
	KafObject* result = kafObject_callObject(_kafExcBaseExceptionGroup_, args);
	KAF_DECREF(args);
	return result;
}


static KafIntT importError_init(KafImportErrorObject* self,
	KafObject* args, KafObject* kwds) { // 1560
	static const char* kwlist[] = {"اسم", "مسار", "اسم_من", 0};
	KafObject* emptyTuple{};
	KafObject* msg = nullptr;
	KafObject* name = nullptr;
	KafObject* path = nullptr;
	KafObject* nameFrom = nullptr;

	if (baseException_init((KafBaseExceptionObject*)self, args, nullptr) == -1)
		return -1;

	emptyTuple = kafTuple_new(0);
	if (!emptyTuple)
		return -1;
	if (!kafArg_parseTupleAndKeywords(emptyTuple, kwds, "|$OOO:خطأ_استيراد", kwlist,
		&name, &path, &nameFrom)) {
		KAF_DECREF(emptyTuple);
		return -1;
	}
	KAF_DECREF(emptyTuple);

	KAF_XSETREF(self->name, KAF_XNEWREF(name));
	KAF_XSETREF(self->path, KAF_XNEWREF(path));
	KAF_XSETREF(self->nameFrom, KAF_XNEWREF(nameFrom));

	if (KAFTUPLE_GET_SIZE(args) == 1) {
		msg = KAF_NEWREF(KAFTUPLE_GET_ITEM(args, 0));
	}
	KAF_XSETREF(self->msg, msg);

	return 0;
}


static KafObject* importError_str(KafImportErrorObject* _self) { // 1623
	if (_self->msg and KAFUSTR_CHECKEXACT(_self->msg)) {
		return KAF_NEWREF(_self->msg);
	}
	else {
		return baseException_str((KafBaseExceptionObject*)_self);
	}
}

// 1699
COMPLEXEXTENDSEXCEPTION(_excException_, ImportError, ImportError,
	خطأ_استيراد, importError, 0 /* new */,
	nullptr /*_importErrorMethods_*/, nullptr /*_importErrorMembers_*/,
	0 /* getset */, importError_str,
	"لا يمكن إيجاد وحدة الاستيراد, او لا يمكن إيجاد الاسم في الوحدة ");

// 1710
MIDDLINGEXTENDSEXCEPTION(_excImportError_, ModuleNotFoundError, خطأ_مكتبة_غير_موجودة, ImportError,
	"Module not found.");


// 1717
#ifdef _WINDOWS
#include "errmap.h"
#endif






static KafIntT osError_parseArgs(KafObject** p_args,
	KafObject** myerrno, KafObject** strerror,
	KafObject** filename, KafObject** filename2
#ifdef _WINDOWS
	, KafObject** winerror
#endif
) { // 1738
	KafSizeT nargs{};
	KafObject* args = *p_args;
#ifndef _WINDOWS
	/*
	 * ignored on non-Windows platforms,
	 * but parsed so OSError has a consistent signature
	 */
	KafObject* _winerror = NULL;
	KafObject** winerror = &_winerror;
#endif /* _WINDOWS */

	nargs = KAFTUPLE_GET_SIZE(args);

	if (nargs >= 2 && nargs <= 5) {
		if (!kafArg_unpackTuple(args, "OSError", 2, 5,
			myerrno, strerror,
			filename, winerror, filename2))
			return -1;
	#ifdef _WINDOWS
		if (*winerror and KAFLONG_CHECK(*winerror)) {
			long errcode{}, winerrcode{};
			KafObject* newargs{};
			KafSizeT i{};

			winerrcode = kafLong_asLong(*winerror);
			if (winerrcode == -1 and kafErr_occurred())
				return -1;
			errcode = winerror_to_errno(winerrcode);
			*myerrno = kafLong_fromLong(errcode);
			if (!*myerrno)
				return -1;
			newargs = kafTuple_new(nargs);
			if (!newargs)
				return -1;
			KAFTUPLE_SET_ITEM(newargs, 0, *myerrno);
			for (i = 1; i < nargs; i++) {
				KafObject* val = KAFTUPLE_GET_ITEM(args, i);
				KAFTUPLE_SET_ITEM(newargs, i, KAF_NEWREF(val));
			}
			KAF_DECREF(args);
			args = *p_args = newargs;
		}
	#endif /* _WINDOWS */
	}

	return 0;
}


static KafIntT oserror_init(KafOSErrorObject* self, KafObject** p_args,
	KafObject* myerrno, KafObject* strerror,
	KafObject* filename, KafObject* filename2
#ifdef _WINDOWS
	, KafObject* winerror
#endif
) { // 1795
	KafObject* args = *p_args;
	KafSizeT nargs = KAFTUPLE_GET_SIZE(args);

	if (filename and filename != KAF_NONE) {
		if (KAF_IS_TYPE(self, (KafTypeObject*)_kafExcBlockingIOError_) and
			kafNumber_check(filename)) {
			/* BlockingIOError's 3rd argument can be the number of
			 * characters written.
			 */
			self->written = kafNumber_asSizeT(filename, _kafExcValueError_);
			if (self->written == -1 and kafErr_occurred())
				return -1;
		}
		else {
			self->fileName = KAF_NEWREF(filename);

			if (filename2 and filename2 != KAF_NONE) {
				self->fileName2 = KAF_NEWREF(filename2);
			}

			if (nargs >= 2 and nargs <= 5) {
				KafObject* subslice = kafTuple_getSlice(args, 0, 2);
				if (!subslice)
					return -1;

				KAF_DECREF(args);  /* replacing args */
				*p_args = args = subslice;
			}
		}
	}
	self->myErrno = KAF_XNEWREF(myerrno);
	self->strError = KAF_XNEWREF(strerror);
#ifdef _WINDOWS
	self->winError = KAF_XNEWREF(winerror);
#endif

	/* Steals the reference to args */
	KAF_XSETREF(self->args, args);
	*p_args = args = nullptr;

	return 0;
}


static KafObject* osError_new(KafTypeObject*, KafObject*, KafObject*);
static KafIntT osError_init(KafOSErrorObject*, KafObject*, KafObject*);

static KafIntT osError_useInit(KafTypeObject* type) { // 1855
	if (type->init != (InitProc)osError_init and
		type->new_ == (NewFunc)osError_new) {
		return 1;
	}
	return 0;
}


static KafObject* osError_new(KafTypeObject* type, KafObject* args, KafObject* kwds) { // 1876
	KafOSErrorObject* self = nullptr;
	KafObject* myerrno = nullptr, * strerror = nullptr;
	KafObject* filename = NULL, * filename2 = nullptr;
#ifdef _WINDOWS
	KafObject* winerror = nullptr;
#endif

	KAF_INCREF(args);

	if (!osError_useInit(type)) {
		if (!_KAFARG_NOKEYWORDS(type->name, kwds))
			goto error;

		if (osError_parseArgs(&args, &myerrno, &strerror,
			&filename, &filename2
		#ifdef _WINDOWS
			, &winerror
		#endif
		))
			goto error;

		KafExcState* state = get_excState();
		if (myerrno and KAFLONG_CHECK(myerrno) and
			state->errNoMap and (KafObject*)type == _kafExcOSError_) {
			KafObject* newtype{};
			newtype = kafDict_getItemWithError(state->errNoMap, myerrno);
			if (newtype) {
				type = KAFTYPE_CAST(newtype);
			}
			else if (kafErr_occurred())
				goto error;
		}
	}

	self = (KafOSErrorObject*)type->alloc(type, 0);
	if (!self)
		goto error;

	self->dict = nullptr;
	self->traceback = self->cause = self->context = nullptr;
	self->written = -1;

	if (!osError_useInit(type)) {
		if (oserror_init(self, &args, myerrno, strerror, filename, filename2
		#ifdef _WINDOWS
			, winerror
		#endif
		))
			goto error;
	}
	else {
		self->args = kafTuple_new(0);
		if (self->args == nullptr)
			goto error;
	}

	KAF_XDECREF(args);
	return (KafObject*)self;

error:
	KAF_XDECREF(args);
	KAF_XDECREF(self);
	return NULL;
}


static KafIntT osError_init(KafOSErrorObject* self, KafObject* args, KafObject* kwds) { // 1944
	KafObject* myerrno = nullptr, * strerror = nullptr;
	KafObject* filename = nullptr, * filename2 = nullptr;
#ifdef _WINDOWS
	KafObject* winerror = nullptr;
#endif

	if (!osError_useInit(KAF_TYPE(self)))
		return 0;

	if (!_KAFARG_NOKEYWORDS(KAF_TYPE(self)->name, kwds))
		return -1;

	KAF_INCREF(args);
	if (osError_parseArgs(&args, &myerrno, &strerror, &filename, &filename2
	#ifdef _WINDOWS
		, &winerror
	#endif
	))
		goto error;

	if (oserror_init(self, &args, myerrno, strerror, filename, filename2
	#ifdef _WINDOWS
		, winerror
	#endif
	))
		goto error;

	return 0;

error:
	KAF_DECREF(args);
	return -1;
}



// 2131
static KafMemberDef _osErrorMembers_[] = {
	{"errno", KAF_T_OBJECT, offsetof(KafOSErrorObject, myErrno), 0,
	/*KAFDOC_STR("POSIX exception code")*/},
{"strerror", KAF_T_OBJECT, offsetof(KafOSErrorObject, strError), 0,
/*KAFDOC_STR("exception strerror")*/},
{"filename", KAF_T_OBJECT, offsetof(KafOSErrorObject, fileName), 0,
/*KAFDOC_STR("exception filename")*/},
{"filename2", KAF_T_OBJECT, offsetof(KafOSErrorObject, fileName2), 0,
/*KAFDOC_STR("second exception filename")*/},
#ifdef _WINDOWS
	{"winerror", KAF_T_OBJECT, offsetof(KafOSErrorObject, winError), 0,
	/*KAFDOC_STR("Win32 exception code")*/},
#endif
	{nullptr}  /* Sentinel */
};

static KafMethodDef _osErrorMethods_[] = {

	{nullptr}
};

static KafGetSetDef _osErrorGetSet_[] = {

	{nullptr}
};

// 2159
COMPLEXEXTENDSEXCEPTION(_excException_, OSError, OSError, خطأ_نظام_تشغيل,
	osError, osError_new,
	_osErrorMethods_, _osErrorMembers_, _osErrorGetSet_,
	nullptr/*osError_str*/,
	"Base class for I/O related errors.");


MIDDLINGEXTENDSEXCEPTION(_excOSError_, BlockingIOError, خطأ_منع_التبادل, OSError,
	"I/O operation would block."); // 2169



MIDDLINGEXTENDSEXCEPTION(_excOSError_, FileNotFoundError, خطأ_ملف_غير_موجود, OSError,
	"لم يتم العثور على الملف.");

MIDDLINGEXTENDSEXCEPTION(_excOSError_, NotADirectoryError, خطأ_ليس_مجلد, OSError,
	"العمليات تعمل فقط على المجلدات.");

MIDDLINGEXTENDSEXCEPTION(_excOSError_, PermissionError, خطأ_صلاحيات, OSError,
	"لا يوجد صلاحيات.");




/*
*    RuntimeError extends Exception
*/
SIMPLEEXTENDSEXCEPTION(_excException_, RuntimeError, خطأ_اثناء_التشغيل,
	"خطأ غير محدد أثناء التشغيل."); // 2210


/*
*    NotImplementedError extends RuntimeError
*/
SIMPLEEXTENDSEXCEPTION(_excRuntimeError_, NotImplementedError, خطأ_غير_منتهي,
	"دالة او وظيفة لم يتم الإنتهاء من العمل عليها بعد."); // 2226



/*
*    NameError extends Exception
*/

static KafIntT nameError_init(KafNameErrorObject* _self,
	KafObject* _args, KafObject* _kwds) {
	static char* kwlist[] = { (char*)"اسم", nullptr };
	KafObject* name = nullptr;

	if (baseException_init((KafBaseExceptionObject*)_self, _args, nullptr) == -1) {
		return -1;
	}

	KafObject* emptyTuple = kafTuple_new(0);
	if (!emptyTuple) {
		return -1;
	}
	if (!kafArg_parseTupleAndKeywords(emptyTuple, _kwds, "|$O:خطأ_اسم", kwlist,
		&name)) {
		KAF_DECREF(emptyTuple);
		return -1;
	}
	KAF_DECREF(emptyTuple);

	KAF_XSETREF(_self->name, KAF_XNEWREF(name));

	return 0;
}

static KafMemberDef _nameErrorMembers_[] = {
	{"اسم", KAF_T_OBJECT, offsetof(KafNameErrorObject, name), 0},
	{nullptr}  /* Sentinel */
};

static KafMethodDef _nameErrorMethods_[] = {
	{nullptr}  /* Sentinel */
};

COMPLEXEXTENDSEXCEPTION(_excException_, NameError, NameError, خطأ_اسم,
	nameError, 0,
	_nameErrorMethods_, _nameErrorMembers_,
	0, baseException_str, "لم يتم العثور على الاسم في اسماء_عامة.");






static KafIntT attributeError_init(KafAttributeErrorObject* _self,
	KafObject* _args, KafObject* _kwds) { // 2306
	static const char* kwlist[] = { "اسم", "كائن", nullptr };
	KafObject* name = nullptr;
	KafObject* obj = nullptr;

	if (baseException_init((KafBaseExceptionObject*)_self, _args, nullptr) == -1) {
		return -1;
	}

	KafObject* emptyTuple = kafTuple_new(0);
	if (!emptyTuple) {
		return -1;
	}
	if (!kafArg_parseTupleAndKeywords(emptyTuple, _kwds, "|$OO:خطأ_صفة", kwlist,
		&name, &obj)) {
		KAF_DECREF(emptyTuple);
		return -1;
	}
	KAF_DECREF(emptyTuple);

	KAF_XSETREF(_self->name, KAF_XNEWREF(name));
	KAF_XSETREF(_self->obj, KAF_XNEWREF(obj));

	return 0;
}

static KafMemberDef _attributeErrorMembers_[] = { // 2400
	{"اسم", KAF_T_OBJECT, offsetof(KafAttributeErrorObject, name), 0/*, KAFDOC_STR("attribute name")*/},
	{"كائن", KAF_T_OBJECT, offsetof(KafAttributeErrorObject, obj), 0/*, KAFDOC_STR("object")*/},
	{nullptr}  /* Sentinel */
};

// 2412
COMPLEXEXTENDSEXCEPTION(_excException_, AttributeError, AttributeError,
	خطأ_صفة, attributeError, 0,
	/*_attributeErrorMethods_*/ nullptr, _attributeErrorMembers_,
	0, baseException_str, "لم يتم العثور على الصفة 'المتغير'.");


static KafIntT syntaxError_init(KafSyntaxErrorObject* self,
	KafObject* args, KafObject* kwds) { // 2421
	KafObject* info = nullptr;
	KafSizeT lenargs = KAFTUPLE_GET_SIZE(args);

	if (baseException_init((KafBaseExceptionObject*)self, args, kwds) == -1)
		return -1;

	if (lenargs >= 1) {
		KAF_XSETREF(self->msg, KAF_NEWREF(KAFTUPLE_GET_ITEM(args, 0)));
	}
	if (lenargs == 2) {
		info = KAFTUPLE_GET_ITEM(args, 1);
		info = kafSequence_tuple(info);
		if (!info) {
			return -1;
		}

		self->endLineno = nullptr;
		self->endOffset = nullptr;
		if (!kafArg_parseTuple(info, "OOOO|OO",
			&self->filename, &self->lineno,
			&self->offset, &self->text,
			&self->endLineno, &self->endOffset)) {
			KAF_DECREF(info);
			return -1;
		}

		KAF_INCREF(self->filename);
		KAF_INCREF(self->lineno);
		KAF_INCREF(self->offset);
		KAF_INCREF(self->text);
		KAF_XINCREF(self->endLineno);
		KAF_XINCREF(self->endOffset);
		KAF_DECREF(info);

		if (self->endLineno != nullptr and self->endOffset == nullptr) {
			kafErr_setString(_kafExcTypeError_, "endOffset must be provided when endLineno is provided");
			return -1;
		}
	}
	return 0;
}


static KafObject* my_basename(KafObject* name) { // 2505
	KafSizeT i{}, size{}, offset{};
	KafIntT kind{};
	const void* data{};

	kind = KAFUSTR_KIND(name);
	data = KAFUSTR_DATA(name);
	size = KAFUSTR_GET_LENGTH(name);
	offset = 0;
	for (i = 0; i < size; i++) {
		if (KAFUSTR_READ(kind, data, i) == SEP) {
			offset = i + 1;
		}
	}
	if (offset != 0) {
		return kafUStr_subString(name, offset, size);
	}
	else {
		return KAF_NEWREF(name);
	}
}

static KafObject* syntaxError_str(KafSyntaxErrorObject* self) { // 2530
	KafIntT have_lineno = 0;
	KafObject* filename{};
	KafObject* result{};
	KafIntT overflow{};

	if (self->filename and KAFUSTR_CHECK(self->filename)) {
		filename = my_basename(self->filename);
		if (filename == nullptr)
			return nullptr;
	}
	else {
		filename = nullptr;
	}
	have_lineno = (self->lineno != nullptr) and KAFLONG_CHECKEXACT(self->lineno);

	if (!filename and !have_lineno)
		return kafObject_str(self->msg ? self->msg : KAF_NONE);

	if (filename and have_lineno)
		result = kafUStr_fromFormat("%S (%U, السطر %ld)",
			self->msg ? self->msg : KAF_NONE,
			filename,
			kafLong_asLongAndOverflow(self->lineno, &overflow));
	else if (filename)
		result = kafUStr_fromFormat("%S (%U)",
			self->msg ? self->msg : KAF_NONE,
			filename);
	else /* only have_lineno */
		result = kafUStr_fromFormat("%S (السطر %ld)",
			self->msg ? self->msg : KAF_NONE,
			kafLong_asLongAndOverflow(self->lineno, &overflow));
	KAF_XDECREF(filename);
	return result;
}

static KafMemberDef _syntaxErrorMembers_[] = { // 2573
	{"msg", KAF_T_OBJECT, offsetof(KafSyntaxErrorObject, msg), 0},
	{"Filename", KAF_T_OBJECT, offsetof(KafSyntaxErrorObject, filename), 0},
	{"lineno", KAF_T_OBJECT, offsetof(KafSyntaxErrorObject, lineno), 0},
	{"offset", KAF_T_OBJECT, offsetof(KafSyntaxErrorObject, offset), 0},
	{"text", KAF_T_OBJECT, offsetof(KafSyntaxErrorObject, text), 0},
	{"endLineno", KAF_T_OBJECT, offsetof(KafSyntaxErrorObject, endLineno), 0},
	{"endOffset", KAF_T_OBJECT, offsetof(KafSyntaxErrorObject, endOffset), 0},
	{"PrintFileAndLine", KAF_T_OBJECT,
		offsetof(KafSyntaxErrorObject, printFileAndLine), 0},
	{nullptr}  /* Sentinel */
};

COMPLEXEXTENDSEXCEPTION(_excException_, SyntaxError, SyntaxError, خطأ_نسق,
	syntaxError, 0, 0, _syntaxErrorMembers_, 0,
	syntaxError_str, "خطأ في النسق"); // 2594



MIDDLINGEXTENDSEXCEPTION(_excSyntaxError_, IndentationError, خطأ_مسافة_بادئة, SyntaxError,
	"مسافة طويلة 'tab' غير صحيحة"); // 2602

MIDDLINGEXTENDSEXCEPTION(_excIndentationError_, TabError, خطأ_مسافة_طويلة, SyntaxError,
	"Improper mixture of spaces and tabs."); // 2609


SIMPLEEXTENDSEXCEPTION(_excException_, LookupError, خطأ_بحث,
	"Base class for lookup errors."); // 2621

SIMPLEEXTENDSEXCEPTION(_excLookupError_, IndexError, خطأ_مؤشر,
	"Sequence index out of range."); // 2628



/*
*    KeyError extends LookupError
*/
static KafObject* keyError_str(KafBaseExceptionObject* _self) {
	if (KAFTUPLE_GET_SIZE(_self->args) == 1) {
		return kafObject_repr(KAFTUPLE_GET_ITEM(_self->args, 0));
	}
	return baseException_str(_self);
}

COMPLEXEXTENDSEXCEPTION(_excLookupError_, KeyError, BaseException, خطأ_مفتاح, baseException,
	0, 0, 0, 0, keyError_str, "مفتاح الفهرسة غير موجود.");




SIMPLEEXTENDSEXCEPTION(_excException_, ValueError, خطأ_قيمة,
	"Inappropriate argument value (of correct type)."); // 2660


SIMPLEEXTENDSEXCEPTION(_excException_, ArithmeticError, خطأ_حسابي,
	"Base class for arithmetic errors.");

// 3310
SIMPLEEXTENDSEXCEPTION(_excException_, SystemError, خطأ_نظام,
	"Internal error in the Kaf interpreter.\n");



SIMPLEEXTENDSEXCEPTION(_excArithmeticError_, OverflowError, خطأ_فائض,
	"Result too large to be represented.");



/*
*    UnicodeError extends ValueError
*/

SIMPLEEXTENDSEXCEPTION(_excValueError_, UnicodeError, خطأ_ترميز,
	"Unicode related error."); // 2663


static KafIntT set_unicodeFromString(KafObject** _attr,
	const char* _value) { // 2701
	KafObject* obj = kafUStr_fromString(_value);
	if (!obj)
		return -1;
	KAF_XSETREF(*_attr, obj);
	return 0;
}


KafIntT kafUnicodeEncodeError_setStart(KafObject* _exc,
	KafSizeT _start) { // 2785
	((KafUnicodeErrorObject*)_exc)->start = _start;
	return 0;
}


KafIntT kafUnicodeEncodeError_setEnd(KafObject* _exc,
	KafSizeT _end) { // 2853
	((KafUnicodeErrorObject*)_exc)->end = _end;
	return 0;
}


KafIntT kafUnicodeEncodeError_setReason(KafObject* _exc,
	const char* _reason) { // 2897
	return set_unicodeFromString(&((KafUnicodeErrorObject*)_exc)->reason,
		_reason);
}



static KafIntT unicodeEncodeError_init(KafObject* _self,
	KafObject* _args, KafObject* _kwds) { // 2966
	KafUnicodeErrorObject* err{};

	if (baseException_init((KafBaseExceptionObject*)_self, _args, _kwds) == -1)
		return -1;

	err = (KafUnicodeErrorObject*)_self;

	KAF_CLEAR(err->encoding);
	KAF_CLEAR(err->object);
	KAF_CLEAR(err->reason);

	if (!kafArg_parseTuple(_args, "UUnnU",
		&err->encoding, &err->object,
		&err->start, &err->end, &err->reason)) {
		err->encoding = err->object = err->reason = NULL;
		return -1;
	}

	KAF_INCREF(err->encoding);
	KAF_INCREF(err->object);
	KAF_INCREF(err->reason);

	return 0;
}

static KafTypeObject _excUnicodeEncodeError_ = { // 3054
	.objBase = KAFVAROBJECT_HEAD_INIT(nullptr, 0),
	.name = "خطأ_ترميز_نص",
	.basicSize = sizeof(KafUnicodeErrorObject),
	//.dealloc = (Destructor)unicodeError_dealloc,
	//.repr = (ReprFunc)unicodeEncodeError_str,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_BASETYPE | KAF_TPFLAGS_HAVE_GC,
	//.traverse = (TraverseProc)unicodeError_traverse,
	//.clear = (Inquiry)unicodeError_clear,
	//.members = _unicodeErrorMembers_,
	.base = &_excUnicodeError_,
	.dictOffset = offsetof(KafUnicodeErrorObject, dict),
	.init = (InitProc)unicodeEncodeError_init,
	.new_ = baseException_new,
};
KafObject* _kafExcUnicodeEncodeError_ = (KafObject*)&_excUnicodeEncodeError_;





class StaticException { // 3610
public:
	KafTypeObject* exc{};
	const char* name{};
};

static StaticException _staticExceptions_[] = { // 3615
#define ITEM(_name, _kafName) {&_exc##_name##_, #_kafName}
	// Level 1
	ITEM(BaseException, خطأ_اساس),

	// Level 2: BaseException subclasses
	ITEM(BaseExceptionGroup, خطأ_اساس_مجموعة),
	ITEM(Exception, الخطأ),
	//ITEM(GeneratorExit),
	//ITEM(KeyboardInterrupt),
	ITEM(SystemExit, خروج_نظام),

	// Level 3: Exception(BaseException) subclasses
	ITEM(ArithmeticError, خطأ_حسابي),
	//ITEM(AssertionError),
	ITEM(AttributeError, خطأ_صفة),
	//ITEM(BufferError),
	//ITEM(EOFError),
	//ITEM(ExceptionGroup),
	ITEM(ImportError, خطأ_استيراد),
	ITEM(LookupError, خطأ_بحث),
	//ITEM(MemoryError),
	ITEM(NameError, خطأ_اسم),
	ITEM(OSError, خطأ_نظام_تشغيل),
	//ITEM(ReferenceError),
	ITEM(RuntimeError, خطأ_اثناء_التشغيل),
	ITEM(StopAsyncIteration, خطأ_توقف_التكرار_المتزامن),
	ITEM(StopIteration, خطأ_توقف_التكرار),
	ITEM(SyntaxError, خطأ_نسق),
	ITEM(SystemError, خطأ_نظام),
	ITEM(TypeError, خطأ_نوع),
	ITEM(ValueError, خطأ_قيمة),
	//ITEM(Warning),

	// Level 4: ArithmeticError(Exception) subclasses
	//ITEM(FloatingPointError),
	ITEM(OverflowError, خطأ_فائض),
	//ITEM(ZeroDivisionError),

	// Level 4: Warning(Exception) subclasses
	//ITEM(BytesWarning),
	//ITEM(DeprecationWarning),
	//ITEM(EncodingWarning),
	//ITEM(FutureWarning),
	//ITEM(ImportWarning),
	//ITEM(PendingDeprecationWarning),
	//ITEM(ResourceWarning),
	//ITEM(RuntimeWarning),
	//ITEM(SyntaxWarning),
	//ITEM(UnicodeWarning),
	//ITEM(UserWarning),

	// Level 4: OSError(Exception) subclasses
	ITEM(BlockingIOError, خطأ_منع_التبادل),
	//ITEM(ChildProcessError),
	//ITEM(ConnectionError),
	//ITEM(FileExistsError),
	ITEM(FileNotFoundError, خطأ_ملف_غير_موجود),
	//ITEM(InterruptedError),
	//ITEM(IsADirectoryError),
	ITEM(NotADirectoryError, خطأ_ليس_مجلد),
	ITEM(PermissionError, خطأ_صلاحيات),
	//ITEM(ProcessLookupError),
	//ITEM(TimeoutError),

	// Level 4: Other subclasses
	ITEM(IndentationError, خطأ_مسافة_بادئة), // base: SyntaxError(Exception)
	//{&_kafExcIncompleteInputError_, "_IncompleteInputError"}, // base: SyntaxError(Exception)
	ITEM(IndexError, خطأ_مؤشر),  // base: LookupError(Exception)
	ITEM(KeyError, خطأ_مفتاح),  // base: LookupError(Exception)
	ITEM(ModuleNotFoundError, خطأ_مكتبة_غير_موجودة), // base: ImportError(Exception)
	ITEM(NotImplementedError, خطأ_غير_منتهي),  // base: RuntimeError(Exception)
	//ITEM(KafFinalizationError),  // base: RuntimeError(Exception)
	//ITEM(RecursionError),  // base: RuntimeError(Exception)
	//ITEM(UnboundLocalError), // base: NameError(Exception)
	ITEM(UnicodeError, خطأ_ترميز),  // base: ValueError(Exception)

	// Level 5: ConnectionError(OSError) subclasses
	//ITEM(BrokenPipeError),
	//ITEM(ConnectionAbortedError),
	//ITEM(ConnectionRefusedError),
	//ITEM(ConnectionResetError),

	// Level 5: IndentationError(SyntaxError) subclasses
	ITEM(TabError, خطأ_مسافة_طويلة),  // base: IndentationError

	// Level 5: UnicodeError(ValueError) subclasses
	//ITEM(UnicodeDecodeError),
	ITEM(UnicodeEncodeError, خطأ_ترميز_نص),
	//ITEM(UnicodeTranslateError),
#undef ITEM
};



KafIntT _kafExc_initTypes(KafInterpreter* _interp) { // 3709
	for (KafUSizeT i = 0; i < KAF_ARRAY_LENGTH(_staticExceptions_); i++) {
		KafTypeObject* exc = _staticExceptions_[i].exc;
		if (kafStaticType_initBuiltin(_interp, exc) < 0) {
			return -1;
		}
		if (exc->new_ == baseException_new
			and exc->init == (InitProc)baseException_init) {
			exc->vectorCall = baseException_vectorCall;
		}
	}
	return 0;
}



/* Add exception types to the builtins module */
KafIntT _kafBuiltins_addExceptions(KafObject *_bltinMod) { // 3828
	KafObject *mod_dict = kafModule_getDict(_bltinMod);
	if (mod_dict == nullptr) {
		return -1;
	}

	for (size_t i=0; i < KAF_ARRAY_LENGTH(_staticExceptions_); i++) {
		StaticException item = _staticExceptions_[i];

		if (kafDict_setItemString(mod_dict, item.name, (KafObject*)item.exc)) {
			return -1;
		}
	}

	KafObject* kafExcExceptionGroup = createException_groupClass();
	if (!kafExcExceptionGroup) {
		return -1;
	}
	if (kafDict_setItemString(mod_dict, "ExceptionGroup", kafExcExceptionGroup)) {
		return -1;
	}

#define INIT_ALIAS(_name, _type) \
    do { \
        _kafExc ## _name ## _ = _kafExc ## _type ## _; \
        if (kafDict_setItemString(mod_dict, # _name, _kafExc ## _type ## _)) { \
            return -1; \
        } \
    } while (0)

	INIT_ALIAS(EnvironmentError, OSError);
	INIT_ALIAS(IOError, OSError);
#ifdef _WINDOWS
	INIT_ALIAS(WindowsError, OSError);
#endif

#undef INIT_ALIAS

	return 0;
}
