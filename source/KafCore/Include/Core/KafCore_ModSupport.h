#pragma once




extern KafIntT _kafArg_noKwnames(const char*, KafObject*); // 15
#define _KAFARG_NOKWNAMES(_funcname, _kwnames) \
    (_kwnames == nullptr or _kafArg_noKwnames(_funcname, _kwnames))


KAFAPI_FUNC(KafIntT) _kafArg_noKeywords(const char*, KafObject*); // 25
#define _KAFARG_NOKEYWORDS(_funcname, _kwargs) \
    (_kwargs == nullptr or _kafArg_noKeywords(_funcname, _kwargs))

KAFAPI_FUNC(KafIntT) _kafArg_checkPositional(const char*, KafSizeT,
	KafSizeT, KafSizeT); // 30
#define _KAF_ANY_VARARGS(_n) (_n == KAF_SIZET_MAX)
#define _KAFARG_CHECKPOSITIONAL(_funcname, _nargs, _min, _max) \
    ((!_KAF_ANY_VARARGS(_max) and (_min) <= (_nargs) and (_nargs) <= (_max)) \
     or _kafArg_checkPositional((_funcname), (_nargs), (_min), (_max)))


extern KafObject** _kaf_vaBuildStack(KafObject**, KafSizeT,
	const char*, va_list, KafSizeT*); // 37




extern KafObject* kafModule_createInitialized(KafModuleDef*); // 44

extern KafIntT _kafArg_unpackStack(KafObject* const*, KafSizeT,
	const char*, KafSizeT, KafSizeT, ...); // 53


KAFAPI_FUNC(KafIntT) _kafArg_parseStackAndKeywords(KafObject* const*,
	KafSizeT, KafObject*, KafArgParser*, ...); // 71

KAFAPI_FUNC(KafObject* const*) _kafArg_unpackKeywords(KafObject* const*, KafSizeT,
	KafObject*, KafObject*, KafArgParser*, KafIntT, KafIntT, KafIntT, KafIntT, KafObject**); // 79

// 90
#define _KAFARG_UNPACKKEYWORDS(args, nargs, kwargs, kwnames, parser, minpos, maxpos, minkw, varpos, buf) \
    (((minkw) == 0 and (kwargs) == nullptr and (kwnames) == nullptr and \
      (minpos) <= (nargs) and ((varpos) or (nargs) <= (maxpos)) and (args) != nullptr) ? \
      (args) : \
     _kafArg_unpackKeywords((args), (nargs), (kwargs), (kwnames), (parser), \
                           (minpos), (maxpos), (minkw), (varpos), (buf)))

