#pragma once

#include "KafCore_EvalState.h"
#include "KafCore_Function.h"
#include "KafCore_Object.h"
#include "KafCore_Eval.h" // remove if include other hreader with KafCore_Eval.h inside it
#include "KafCore_Long.h" // remove if include other hreader with KafCore_Long.h inside it
//#include "KafCore_Import.h"
#include "KafCore_Parser.h"
#include "KafCore_Thread.h"


#define KAF_RUNTIMESTATE_INIT(_runtime)												\
	{																				\
        .selfInitialized = 0,														\
		.interpreters = {.nextID = -1},												\
		.mainThreadID = 0,															\
		.threads = KAFTHREAD_RUNTIME_INIT(_runtime.threads),						\
		.signals = SIGNALS_RUNTIME_INIT,											\
		.autoTSSKey = 0,															\
		.trashTSSKey = 0,															\
		.parser = PARSER_RUNTIME_STATE_INIT,										\
        .staticObjects = { \
            .singletons = { \
                .smallInts = KAF_SMALL_INTS_INIT, \
                .bytesEmpty = KAFBYTES_SIMPLE_INIT(0, 0), \
                .bytesCharacters = KAF_BYTES_CHARACTERS_INIT, \
                .strings = { \
                    .literals = KAF_STR_LITERALS_INIT, \
                    .identifiers = KAF_STR_IDENTIFIERS_INIT, \
                    .ascii = KAF_STR_ASCII_INIT, \
                    .latin1 = KAF_STR_LATIN1_INIT, \
                }, \
                .tupleEmpty = { \
                    .objBase = KAFVAROBJECT_HEAD_INIT(&_kafTupleType_, 0), \
                }, \
                /*.hamtBitmapNodeEmpty = { \
                    .objBase = KAFVAROBJECT_HEAD_INIT(&_kafHamtBitmapNodeType_, 0), \
                },*/ \
                /*.contextTokenMissing = { \
                    .objBase = KAFOBJECT_HEAD_INIT(&_kafContextTokenMissingType_), \
                },*/ \
            }, \
        }, \
        .mainInterpreter = KAF_INTERPRETERSTATE_INIT(_runtime.mainInterpreter),	\
	}


#define KAF_INTERPRETERSTATE_INIT(interpreter)						\
    {																\
		.eval = {.recursionLimit = KAF_DEFAULT_RECURSION_LIMIT},	\
		/*.imports = IMPORTS_INIT,*/                                \
		.qsbr = {													\
			.wrSeq = QSBR_INITIAL,									\
			.rdSeq = QSBR_INITIAL,									\
		},															\
		.funcState = {												\
			.nextVersion = FUNC_VERSION_FIRST_VALID,				\
		},															\
		.types = {													\
			.nextVersionTag = _KAF_TYPE_BASE_VERSION_TAG,			\
		},															\
    }



#define KAFBYTES_SIMPLE_INIT(_ch, _len) \
    { \
        .objBase = KAFVAROBJECT_HEAD_INIT(&_kafBytesType_, (_len)), \
        .hash = -1, \
        .val = { static_cast<char>(_ch) }, \
    }
#define KAFBYTES_CHAR_INIT(_ch) \
    { \
        KAFBYTES_SIMPLE_INIT((_ch), 1) \
    }

#define KAFUSTR_ASCII_BASE_INIT(_litr, ASCII) \
    { \
        .objBase = KAFOBJECT_HEAD_INIT(&_kafUStrType_), \
        .length = sizeof(_litr) - 1, \
        .hash = -1, \
        .state = { \
            .kind = 1, \
            .compact = 1, \
            .ascii = (ASCII), \
            .staticallyAllocated = 1, \
        }, \
    }
#define KAFASCIIOBJECT_INIT(_litr)									\
	{																\
		.ascii = KAFUSTR_ASCII_BASE_INIT(_litr, 1),				\
		.data = _litr												\
	}
#define INIT_STR(_name, _litr) \
    .kaf ## _name = KAFASCIIOBJECT_INIT(_litr)
#define INIT_ID(_name) \
    .kaf ## _name = KAFASCIIOBJECT_INIT(#_name)
#define KAFUSTR_LATIN1_INIT(_litr, UTF8) \
    { \
        .latin1 = { \
            .base = KAFUSTR_ASCII_BASE_INIT(_litr, 0), \
            .utf8Length = sizeof(UTF8) - 1, \
            .utf8 = (char*)(UTF8), /* <<--- casted to (char*) //* kaf */ \
        }, \
        .data = (_litr), \
    }









//* kaf //
// هذا القسم خاص بالنصوص ذات الترميز الحرفي الثنائي
// فقط "الاحرف العربية" والذي يحتاج الى عملية بحث عنه في القاموس
// ولكن يجب تحويله من 16 الى 8 قبل طباعته
// طول النص يساوي عدد احرف الكلمة
// النوع يجب ان يكون 2 لأنه يتم البحث عن الاحرف ك 2 ثمانية "بايت" لكل حرف بغض النظر عن النظام المستخدم
// هذا النظام يعطي كائن كاف مطابق لما ترجعه الدالة kafUStr_fromString("نص")
// جرب KafUStrObject* str = (KafUStrObject*)kafUStr_fromString("نص")
#define KAFUSTR_USTR_BASE_INIT(_litr) \
    { \
        .objBase = KAFOBJECT_HEAD_INIT(&_kafUStrType_), \
        .length = (sizeof(u ## _litr) / 2) - 1, \
        .hash = -1, \
        .state = { \
            .kind = 2, \
            .compact = 1, \
            .ascii = 0, \
            .staticallyAllocated = 1, \
        }, \
    }
#define KAFUSTROBJECT_INIT(_litr)								\
	{															\
		.ascii = KAFUSTR_USTR_BASE_INIT(_litr),				\
		.utf8Length = 0,										\
		.utf8 = nullptr,										\
		.data = u ## _litr										\
	}
#define INIT_USTR(_name, _litr) \
    .kaf ## _name = KAFUSTROBJECT_INIT(_litr)
//* kaf //








/* ------------------------------ KafCore_RuntimeInitGenerated.h ------------------------------ */


#define KAF_SMALL_INTS_INIT { \
    KAFLONG_DIGIT_INIT(-5), \
    KAFLONG_DIGIT_INIT(-4), \
    KAFLONG_DIGIT_INIT(-3), \
    KAFLONG_DIGIT_INIT(-2), \
    KAFLONG_DIGIT_INIT(-1), \
    KAFLONG_DIGIT_INIT(0), \
    KAFLONG_DIGIT_INIT(1), \
    KAFLONG_DIGIT_INIT(2), \
    KAFLONG_DIGIT_INIT(3), \
    KAFLONG_DIGIT_INIT(4), \
    KAFLONG_DIGIT_INIT(5), \
    KAFLONG_DIGIT_INIT(6), \
    KAFLONG_DIGIT_INIT(7), \
    KAFLONG_DIGIT_INIT(8), \
    KAFLONG_DIGIT_INIT(9), \
    KAFLONG_DIGIT_INIT(10), \
    KAFLONG_DIGIT_INIT(11), \
    KAFLONG_DIGIT_INIT(12), \
    KAFLONG_DIGIT_INIT(13), \
    KAFLONG_DIGIT_INIT(14), \
    KAFLONG_DIGIT_INIT(15), \
    KAFLONG_DIGIT_INIT(16), \
    KAFLONG_DIGIT_INIT(17), \
    KAFLONG_DIGIT_INIT(18), \
    KAFLONG_DIGIT_INIT(19), \
    KAFLONG_DIGIT_INIT(20), \
    KAFLONG_DIGIT_INIT(21), \
    KAFLONG_DIGIT_INIT(22), \
    KAFLONG_DIGIT_INIT(23), \
    KAFLONG_DIGIT_INIT(24), \
    KAFLONG_DIGIT_INIT(25), \
    KAFLONG_DIGIT_INIT(26), \
    KAFLONG_DIGIT_INIT(27), \
    KAFLONG_DIGIT_INIT(28), \
    KAFLONG_DIGIT_INIT(29), \
    KAFLONG_DIGIT_INIT(30), \
    KAFLONG_DIGIT_INIT(31), \
    KAFLONG_DIGIT_INIT(32), \
    KAFLONG_DIGIT_INIT(33), \
    KAFLONG_DIGIT_INIT(34), \
    KAFLONG_DIGIT_INIT(35), \
    KAFLONG_DIGIT_INIT(36), \
    KAFLONG_DIGIT_INIT(37), \
    KAFLONG_DIGIT_INIT(38), \
    KAFLONG_DIGIT_INIT(39), \
    KAFLONG_DIGIT_INIT(40), \
    KAFLONG_DIGIT_INIT(41), \
    KAFLONG_DIGIT_INIT(42), \
    KAFLONG_DIGIT_INIT(43), \
    KAFLONG_DIGIT_INIT(44), \
    KAFLONG_DIGIT_INIT(45), \
    KAFLONG_DIGIT_INIT(46), \
    KAFLONG_DIGIT_INIT(47), \
    KAFLONG_DIGIT_INIT(48), \
    KAFLONG_DIGIT_INIT(49), \
    KAFLONG_DIGIT_INIT(50), \
    KAFLONG_DIGIT_INIT(51), \
    KAFLONG_DIGIT_INIT(52), \
    KAFLONG_DIGIT_INIT(53), \
    KAFLONG_DIGIT_INIT(54), \
    KAFLONG_DIGIT_INIT(55), \
    KAFLONG_DIGIT_INIT(56), \
    KAFLONG_DIGIT_INIT(57), \
    KAFLONG_DIGIT_INIT(58), \
    KAFLONG_DIGIT_INIT(59), \
    KAFLONG_DIGIT_INIT(60), \
    KAFLONG_DIGIT_INIT(61), \
    KAFLONG_DIGIT_INIT(62), \
    KAFLONG_DIGIT_INIT(63), \
    KAFLONG_DIGIT_INIT(64), \
    KAFLONG_DIGIT_INIT(65), \
    KAFLONG_DIGIT_INIT(66), \
    KAFLONG_DIGIT_INIT(67), \
    KAFLONG_DIGIT_INIT(68), \
    KAFLONG_DIGIT_INIT(69), \
    KAFLONG_DIGIT_INIT(70), \
    KAFLONG_DIGIT_INIT(71), \
    KAFLONG_DIGIT_INIT(72), \
    KAFLONG_DIGIT_INIT(73), \
    KAFLONG_DIGIT_INIT(74), \
    KAFLONG_DIGIT_INIT(75), \
    KAFLONG_DIGIT_INIT(76), \
    KAFLONG_DIGIT_INIT(77), \
    KAFLONG_DIGIT_INIT(78), \
    KAFLONG_DIGIT_INIT(79), \
    KAFLONG_DIGIT_INIT(80), \
    KAFLONG_DIGIT_INIT(81), \
    KAFLONG_DIGIT_INIT(82), \
    KAFLONG_DIGIT_INIT(83), \
    KAFLONG_DIGIT_INIT(84), \
    KAFLONG_DIGIT_INIT(85), \
    KAFLONG_DIGIT_INIT(86), \
    KAFLONG_DIGIT_INIT(87), \
    KAFLONG_DIGIT_INIT(88), \
    KAFLONG_DIGIT_INIT(89), \
    KAFLONG_DIGIT_INIT(90), \
    KAFLONG_DIGIT_INIT(91), \
    KAFLONG_DIGIT_INIT(92), \
    KAFLONG_DIGIT_INIT(93), \
    KAFLONG_DIGIT_INIT(94), \
    KAFLONG_DIGIT_INIT(95), \
    KAFLONG_DIGIT_INIT(96), \
    KAFLONG_DIGIT_INIT(97), \
    KAFLONG_DIGIT_INIT(98), \
    KAFLONG_DIGIT_INIT(99), \
    KAFLONG_DIGIT_INIT(100), \
    KAFLONG_DIGIT_INIT(101), \
    KAFLONG_DIGIT_INIT(102), \
    KAFLONG_DIGIT_INIT(103), \
    KAFLONG_DIGIT_INIT(104), \
    KAFLONG_DIGIT_INIT(105), \
    KAFLONG_DIGIT_INIT(106), \
    KAFLONG_DIGIT_INIT(107), \
    KAFLONG_DIGIT_INIT(108), \
    KAFLONG_DIGIT_INIT(109), \
    KAFLONG_DIGIT_INIT(110), \
    KAFLONG_DIGIT_INIT(111), \
    KAFLONG_DIGIT_INIT(112), \
    KAFLONG_DIGIT_INIT(113), \
    KAFLONG_DIGIT_INIT(114), \
    KAFLONG_DIGIT_INIT(115), \
    KAFLONG_DIGIT_INIT(116), \
    KAFLONG_DIGIT_INIT(117), \
    KAFLONG_DIGIT_INIT(118), \
    KAFLONG_DIGIT_INIT(119), \
    KAFLONG_DIGIT_INIT(120), \
    KAFLONG_DIGIT_INIT(121), \
    KAFLONG_DIGIT_INIT(122), \
    KAFLONG_DIGIT_INIT(123), \
    KAFLONG_DIGIT_INIT(124), \
    KAFLONG_DIGIT_INIT(125), \
    KAFLONG_DIGIT_INIT(126), \
    KAFLONG_DIGIT_INIT(127), \
    KAFLONG_DIGIT_INIT(128), \
    KAFLONG_DIGIT_INIT(129), \
    KAFLONG_DIGIT_INIT(130), \
    KAFLONG_DIGIT_INIT(131), \
    KAFLONG_DIGIT_INIT(132), \
    KAFLONG_DIGIT_INIT(133), \
    KAFLONG_DIGIT_INIT(134), \
    KAFLONG_DIGIT_INIT(135), \
    KAFLONG_DIGIT_INIT(136), \
    KAFLONG_DIGIT_INIT(137), \
    KAFLONG_DIGIT_INIT(138), \
    KAFLONG_DIGIT_INIT(139), \
    KAFLONG_DIGIT_INIT(140), \
    KAFLONG_DIGIT_INIT(141), \
    KAFLONG_DIGIT_INIT(142), \
    KAFLONG_DIGIT_INIT(143), \
    KAFLONG_DIGIT_INIT(144), \
    KAFLONG_DIGIT_INIT(145), \
    KAFLONG_DIGIT_INIT(146), \
    KAFLONG_DIGIT_INIT(147), \
    KAFLONG_DIGIT_INIT(148), \
    KAFLONG_DIGIT_INIT(149), \
    KAFLONG_DIGIT_INIT(150), \
    KAFLONG_DIGIT_INIT(151), \
    KAFLONG_DIGIT_INIT(152), \
    KAFLONG_DIGIT_INIT(153), \
    KAFLONG_DIGIT_INIT(154), \
    KAFLONG_DIGIT_INIT(155), \
    KAFLONG_DIGIT_INIT(156), \
    KAFLONG_DIGIT_INIT(157), \
    KAFLONG_DIGIT_INIT(158), \
    KAFLONG_DIGIT_INIT(159), \
    KAFLONG_DIGIT_INIT(160), \
    KAFLONG_DIGIT_INIT(161), \
    KAFLONG_DIGIT_INIT(162), \
    KAFLONG_DIGIT_INIT(163), \
    KAFLONG_DIGIT_INIT(164), \
    KAFLONG_DIGIT_INIT(165), \
    KAFLONG_DIGIT_INIT(166), \
    KAFLONG_DIGIT_INIT(167), \
    KAFLONG_DIGIT_INIT(168), \
    KAFLONG_DIGIT_INIT(169), \
    KAFLONG_DIGIT_INIT(170), \
    KAFLONG_DIGIT_INIT(171), \
    KAFLONG_DIGIT_INIT(172), \
    KAFLONG_DIGIT_INIT(173), \
    KAFLONG_DIGIT_INIT(174), \
    KAFLONG_DIGIT_INIT(175), \
    KAFLONG_DIGIT_INIT(176), \
    KAFLONG_DIGIT_INIT(177), \
    KAFLONG_DIGIT_INIT(178), \
    KAFLONG_DIGIT_INIT(179), \
    KAFLONG_DIGIT_INIT(180), \
    KAFLONG_DIGIT_INIT(181), \
    KAFLONG_DIGIT_INIT(182), \
    KAFLONG_DIGIT_INIT(183), \
    KAFLONG_DIGIT_INIT(184), \
    KAFLONG_DIGIT_INIT(185), \
    KAFLONG_DIGIT_INIT(186), \
    KAFLONG_DIGIT_INIT(187), \
    KAFLONG_DIGIT_INIT(188), \
    KAFLONG_DIGIT_INIT(189), \
    KAFLONG_DIGIT_INIT(190), \
    KAFLONG_DIGIT_INIT(191), \
    KAFLONG_DIGIT_INIT(192), \
    KAFLONG_DIGIT_INIT(193), \
    KAFLONG_DIGIT_INIT(194), \
    KAFLONG_DIGIT_INIT(195), \
    KAFLONG_DIGIT_INIT(196), \
    KAFLONG_DIGIT_INIT(197), \
    KAFLONG_DIGIT_INIT(198), \
    KAFLONG_DIGIT_INIT(199), \
    KAFLONG_DIGIT_INIT(200), \
    KAFLONG_DIGIT_INIT(201), \
    KAFLONG_DIGIT_INIT(202), \
    KAFLONG_DIGIT_INIT(203), \
    KAFLONG_DIGIT_INIT(204), \
    KAFLONG_DIGIT_INIT(205), \
    KAFLONG_DIGIT_INIT(206), \
    KAFLONG_DIGIT_INIT(207), \
    KAFLONG_DIGIT_INIT(208), \
    KAFLONG_DIGIT_INIT(209), \
    KAFLONG_DIGIT_INIT(210), \
    KAFLONG_DIGIT_INIT(211), \
    KAFLONG_DIGIT_INIT(212), \
    KAFLONG_DIGIT_INIT(213), \
    KAFLONG_DIGIT_INIT(214), \
    KAFLONG_DIGIT_INIT(215), \
    KAFLONG_DIGIT_INIT(216), \
    KAFLONG_DIGIT_INIT(217), \
    KAFLONG_DIGIT_INIT(218), \
    KAFLONG_DIGIT_INIT(219), \
    KAFLONG_DIGIT_INIT(220), \
    KAFLONG_DIGIT_INIT(221), \
    KAFLONG_DIGIT_INIT(222), \
    KAFLONG_DIGIT_INIT(223), \
    KAFLONG_DIGIT_INIT(224), \
    KAFLONG_DIGIT_INIT(225), \
    KAFLONG_DIGIT_INIT(226), \
    KAFLONG_DIGIT_INIT(227), \
    KAFLONG_DIGIT_INIT(228), \
    KAFLONG_DIGIT_INIT(229), \
    KAFLONG_DIGIT_INIT(230), \
    KAFLONG_DIGIT_INIT(231), \
    KAFLONG_DIGIT_INIT(232), \
    KAFLONG_DIGIT_INIT(233), \
    KAFLONG_DIGIT_INIT(234), \
    KAFLONG_DIGIT_INIT(235), \
    KAFLONG_DIGIT_INIT(236), \
    KAFLONG_DIGIT_INIT(237), \
    KAFLONG_DIGIT_INIT(238), \
    KAFLONG_DIGIT_INIT(239), \
    KAFLONG_DIGIT_INIT(240), \
    KAFLONG_DIGIT_INIT(241), \
    KAFLONG_DIGIT_INIT(242), \
    KAFLONG_DIGIT_INIT(243), \
    KAFLONG_DIGIT_INIT(244), \
    KAFLONG_DIGIT_INIT(245), \
    KAFLONG_DIGIT_INIT(246), \
    KAFLONG_DIGIT_INIT(247), \
    KAFLONG_DIGIT_INIT(248), \
    KAFLONG_DIGIT_INIT(249), \
    KAFLONG_DIGIT_INIT(250), \
    KAFLONG_DIGIT_INIT(251), \
    KAFLONG_DIGIT_INIT(252), \
    KAFLONG_DIGIT_INIT(253), \
    KAFLONG_DIGIT_INIT(254), \
    KAFLONG_DIGIT_INIT(255), \
    KAFLONG_DIGIT_INIT(256), \
}



#define KAF_BYTES_CHARACTERS_INIT { \
    KAFBYTES_CHAR_INIT(0), \
    KAFBYTES_CHAR_INIT(1), \
    KAFBYTES_CHAR_INIT(2), \
    KAFBYTES_CHAR_INIT(3), \
    KAFBYTES_CHAR_INIT(4), \
    KAFBYTES_CHAR_INIT(5), \
    KAFBYTES_CHAR_INIT(6), \
    KAFBYTES_CHAR_INIT(7), \
    KAFBYTES_CHAR_INIT(8), \
    KAFBYTES_CHAR_INIT(9), \
    KAFBYTES_CHAR_INIT(10), \
    KAFBYTES_CHAR_INIT(11), \
    KAFBYTES_CHAR_INIT(12), \
    KAFBYTES_CHAR_INIT(13), \
    KAFBYTES_CHAR_INIT(14), \
    KAFBYTES_CHAR_INIT(15), \
    KAFBYTES_CHAR_INIT(16), \
    KAFBYTES_CHAR_INIT(17), \
    KAFBYTES_CHAR_INIT(18), \
    KAFBYTES_CHAR_INIT(19), \
    KAFBYTES_CHAR_INIT(20), \
    KAFBYTES_CHAR_INIT(21), \
    KAFBYTES_CHAR_INIT(22), \
    KAFBYTES_CHAR_INIT(23), \
    KAFBYTES_CHAR_INIT(24), \
    KAFBYTES_CHAR_INIT(25), \
    KAFBYTES_CHAR_INIT(26), \
    KAFBYTES_CHAR_INIT(27), \
    KAFBYTES_CHAR_INIT(28), \
    KAFBYTES_CHAR_INIT(29), \
    KAFBYTES_CHAR_INIT(30), \
    KAFBYTES_CHAR_INIT(31), \
    KAFBYTES_CHAR_INIT(32), \
    KAFBYTES_CHAR_INIT(33), \
    KAFBYTES_CHAR_INIT(34), \
    KAFBYTES_CHAR_INIT(35), \
    KAFBYTES_CHAR_INIT(36), \
    KAFBYTES_CHAR_INIT(37), \
    KAFBYTES_CHAR_INIT(38), \
    KAFBYTES_CHAR_INIT(39), \
    KAFBYTES_CHAR_INIT(40), \
    KAFBYTES_CHAR_INIT(41), \
    KAFBYTES_CHAR_INIT(42), \
    KAFBYTES_CHAR_INIT(43), \
    KAFBYTES_CHAR_INIT(44), \
    KAFBYTES_CHAR_INIT(45), \
    KAFBYTES_CHAR_INIT(46), \
    KAFBYTES_CHAR_INIT(47), \
    KAFBYTES_CHAR_INIT(48), \
    KAFBYTES_CHAR_INIT(49), \
    KAFBYTES_CHAR_INIT(50), \
    KAFBYTES_CHAR_INIT(51), \
    KAFBYTES_CHAR_INIT(52), \
    KAFBYTES_CHAR_INIT(53), \
    KAFBYTES_CHAR_INIT(54), \
    KAFBYTES_CHAR_INIT(55), \
    KAFBYTES_CHAR_INIT(56), \
    KAFBYTES_CHAR_INIT(57), \
    KAFBYTES_CHAR_INIT(58), \
    KAFBYTES_CHAR_INIT(59), \
    KAFBYTES_CHAR_INIT(60), \
    KAFBYTES_CHAR_INIT(61), \
    KAFBYTES_CHAR_INIT(62), \
    KAFBYTES_CHAR_INIT(63), \
    KAFBYTES_CHAR_INIT(64), \
    KAFBYTES_CHAR_INIT(65), \
    KAFBYTES_CHAR_INIT(66), \
    KAFBYTES_CHAR_INIT(67), \
    KAFBYTES_CHAR_INIT(68), \
    KAFBYTES_CHAR_INIT(69), \
    KAFBYTES_CHAR_INIT(70), \
    KAFBYTES_CHAR_INIT(71), \
    KAFBYTES_CHAR_INIT(72), \
    KAFBYTES_CHAR_INIT(73), \
    KAFBYTES_CHAR_INIT(74), \
    KAFBYTES_CHAR_INIT(75), \
    KAFBYTES_CHAR_INIT(76), \
    KAFBYTES_CHAR_INIT(77), \
    KAFBYTES_CHAR_INIT(78), \
    KAFBYTES_CHAR_INIT(79), \
    KAFBYTES_CHAR_INIT(80), \
    KAFBYTES_CHAR_INIT(81), \
    KAFBYTES_CHAR_INIT(82), \
    KAFBYTES_CHAR_INIT(83), \
    KAFBYTES_CHAR_INIT(84), \
    KAFBYTES_CHAR_INIT(85), \
    KAFBYTES_CHAR_INIT(86), \
    KAFBYTES_CHAR_INIT(87), \
    KAFBYTES_CHAR_INIT(88), \
    KAFBYTES_CHAR_INIT(89), \
    KAFBYTES_CHAR_INIT(90), \
    KAFBYTES_CHAR_INIT(91), \
    KAFBYTES_CHAR_INIT(92), \
    KAFBYTES_CHAR_INIT(93), \
    KAFBYTES_CHAR_INIT(94), \
    KAFBYTES_CHAR_INIT(95), \
    KAFBYTES_CHAR_INIT(96), \
    KAFBYTES_CHAR_INIT(97), \
    KAFBYTES_CHAR_INIT(98), \
    KAFBYTES_CHAR_INIT(99), \
    KAFBYTES_CHAR_INIT(100), \
    KAFBYTES_CHAR_INIT(101), \
    KAFBYTES_CHAR_INIT(102), \
    KAFBYTES_CHAR_INIT(103), \
    KAFBYTES_CHAR_INIT(104), \
    KAFBYTES_CHAR_INIT(105), \
    KAFBYTES_CHAR_INIT(106), \
    KAFBYTES_CHAR_INIT(107), \
    KAFBYTES_CHAR_INIT(108), \
    KAFBYTES_CHAR_INIT(109), \
    KAFBYTES_CHAR_INIT(110), \
    KAFBYTES_CHAR_INIT(111), \
    KAFBYTES_CHAR_INIT(112), \
    KAFBYTES_CHAR_INIT(113), \
    KAFBYTES_CHAR_INIT(114), \
    KAFBYTES_CHAR_INIT(115), \
    KAFBYTES_CHAR_INIT(116), \
    KAFBYTES_CHAR_INIT(117), \
    KAFBYTES_CHAR_INIT(118), \
    KAFBYTES_CHAR_INIT(119), \
    KAFBYTES_CHAR_INIT(120), \
    KAFBYTES_CHAR_INIT(121), \
    KAFBYTES_CHAR_INIT(122), \
    KAFBYTES_CHAR_INIT(123), \
    KAFBYTES_CHAR_INIT(124), \
    KAFBYTES_CHAR_INIT(125), \
    KAFBYTES_CHAR_INIT(126), \
    KAFBYTES_CHAR_INIT(127), \
    KAFBYTES_CHAR_INIT(128), \
    KAFBYTES_CHAR_INIT(129), \
    KAFBYTES_CHAR_INIT(130), \
    KAFBYTES_CHAR_INIT(131), \
    KAFBYTES_CHAR_INIT(132), \
    KAFBYTES_CHAR_INIT(133), \
    KAFBYTES_CHAR_INIT(134), \
    KAFBYTES_CHAR_INIT(135), \
    KAFBYTES_CHAR_INIT(136), \
    KAFBYTES_CHAR_INIT(137), \
    KAFBYTES_CHAR_INIT(138), \
    KAFBYTES_CHAR_INIT(139), \
    KAFBYTES_CHAR_INIT(140), \
    KAFBYTES_CHAR_INIT(141), \
    KAFBYTES_CHAR_INIT(142), \
    KAFBYTES_CHAR_INIT(143), \
    KAFBYTES_CHAR_INIT(144), \
    KAFBYTES_CHAR_INIT(145), \
    KAFBYTES_CHAR_INIT(146), \
    KAFBYTES_CHAR_INIT(147), \
    KAFBYTES_CHAR_INIT(148), \
    KAFBYTES_CHAR_INIT(149), \
    KAFBYTES_CHAR_INIT(150), \
    KAFBYTES_CHAR_INIT(151), \
    KAFBYTES_CHAR_INIT(152), \
    KAFBYTES_CHAR_INIT(153), \
    KAFBYTES_CHAR_INIT(154), \
    KAFBYTES_CHAR_INIT(155), \
    KAFBYTES_CHAR_INIT(156), \
    KAFBYTES_CHAR_INIT(157), \
    KAFBYTES_CHAR_INIT(158), \
    KAFBYTES_CHAR_INIT(159), \
    KAFBYTES_CHAR_INIT(160), \
    KAFBYTES_CHAR_INIT(161), \
    KAFBYTES_CHAR_INIT(162), \
    KAFBYTES_CHAR_INIT(163), \
    KAFBYTES_CHAR_INIT(164), \
    KAFBYTES_CHAR_INIT(165), \
    KAFBYTES_CHAR_INIT(166), \
    KAFBYTES_CHAR_INIT(167), \
    KAFBYTES_CHAR_INIT(168), \
    KAFBYTES_CHAR_INIT(169), \
    KAFBYTES_CHAR_INIT(170), \
    KAFBYTES_CHAR_INIT(171), \
    KAFBYTES_CHAR_INIT(172), \
    KAFBYTES_CHAR_INIT(173), \
    KAFBYTES_CHAR_INIT(174), \
    KAFBYTES_CHAR_INIT(175), \
    KAFBYTES_CHAR_INIT(176), \
    KAFBYTES_CHAR_INIT(177), \
    KAFBYTES_CHAR_INIT(178), \
    KAFBYTES_CHAR_INIT(179), \
    KAFBYTES_CHAR_INIT(180), \
    KAFBYTES_CHAR_INIT(181), \
    KAFBYTES_CHAR_INIT(182), \
    KAFBYTES_CHAR_INIT(183), \
    KAFBYTES_CHAR_INIT(184), \
    KAFBYTES_CHAR_INIT(185), \
    KAFBYTES_CHAR_INIT(186), \
    KAFBYTES_CHAR_INIT(187), \
    KAFBYTES_CHAR_INIT(188), \
    KAFBYTES_CHAR_INIT(189), \
    KAFBYTES_CHAR_INIT(190), \
    KAFBYTES_CHAR_INIT(191), \
    KAFBYTES_CHAR_INIT(192), \
    KAFBYTES_CHAR_INIT(193), \
    KAFBYTES_CHAR_INIT(194), \
    KAFBYTES_CHAR_INIT(195), \
    KAFBYTES_CHAR_INIT(196), \
    KAFBYTES_CHAR_INIT(197), \
    KAFBYTES_CHAR_INIT(198), \
    KAFBYTES_CHAR_INIT(199), \
    KAFBYTES_CHAR_INIT(200), \
    KAFBYTES_CHAR_INIT(201), \
    KAFBYTES_CHAR_INIT(202), \
    KAFBYTES_CHAR_INIT(203), \
    KAFBYTES_CHAR_INIT(204), \
    KAFBYTES_CHAR_INIT(205), \
    KAFBYTES_CHAR_INIT(206), \
    KAFBYTES_CHAR_INIT(207), \
    KAFBYTES_CHAR_INIT(208), \
    KAFBYTES_CHAR_INIT(209), \
    KAFBYTES_CHAR_INIT(210), \
    KAFBYTES_CHAR_INIT(211), \
    KAFBYTES_CHAR_INIT(212), \
    KAFBYTES_CHAR_INIT(213), \
    KAFBYTES_CHAR_INIT(214), \
    KAFBYTES_CHAR_INIT(215), \
    KAFBYTES_CHAR_INIT(216), \
    KAFBYTES_CHAR_INIT(217), \
    KAFBYTES_CHAR_INIT(218), \
    KAFBYTES_CHAR_INIT(219), \
    KAFBYTES_CHAR_INIT(220), \
    KAFBYTES_CHAR_INIT(221), \
    KAFBYTES_CHAR_INIT(222), \
    KAFBYTES_CHAR_INIT(223), \
    KAFBYTES_CHAR_INIT(224), \
    KAFBYTES_CHAR_INIT(225), \
    KAFBYTES_CHAR_INIT(226), \
    KAFBYTES_CHAR_INIT(227), \
    KAFBYTES_CHAR_INIT(228), \
    KAFBYTES_CHAR_INIT(229), \
    KAFBYTES_CHAR_INIT(230), \
    KAFBYTES_CHAR_INIT(231), \
    KAFBYTES_CHAR_INIT(232), \
    KAFBYTES_CHAR_INIT(233), \
    KAFBYTES_CHAR_INIT(234), \
    KAFBYTES_CHAR_INIT(235), \
    KAFBYTES_CHAR_INIT(236), \
    KAFBYTES_CHAR_INIT(237), \
    KAFBYTES_CHAR_INIT(238), \
    KAFBYTES_CHAR_INIT(239), \
    KAFBYTES_CHAR_INIT(240), \
    KAFBYTES_CHAR_INIT(241), \
    KAFBYTES_CHAR_INIT(242), \
    KAFBYTES_CHAR_INIT(243), \
    KAFBYTES_CHAR_INIT(244), \
    KAFBYTES_CHAR_INIT(245), \
    KAFBYTES_CHAR_INIT(246), \
    KAFBYTES_CHAR_INIT(247), \
    KAFBYTES_CHAR_INIT(248), \
    KAFBYTES_CHAR_INIT(249), \
    KAFBYTES_CHAR_INIT(250), \
    KAFBYTES_CHAR_INIT(251), \
    KAFBYTES_CHAR_INIT(252), \
    KAFBYTES_CHAR_INIT(253), \
    KAFBYTES_CHAR_INIT(254), \
    KAFBYTES_CHAR_INIT(255), \
}


#define KAF_STR_LITERALS_INIT { \
	INIT_USTR(_windowsConsoleIO, "طرفية_ويندوز"), \
	INIT_USTR(_findAndLoad, "_اوجد_وحمل"), \
	INIT_USTR(_initializing, "_تهيئة"), \
	INIT_USTR(_handleFromList, "_تعامل_من_القائمة"), \
	INIT_STR(AnonGenExpr, "<genexpr>"), \
	INIT_USTR(AnonLambda, "<خطية>"), \
	INIT_USTR(AnonListComp, "<مصفوفة_ضمنية>"), \
	INIT_USTR(AnonSetComp, "<مميزة_ضمنية>"), \
	INIT_USTR(AnonDictComp, "<فهرس_ضمني>"), \
	INIT_USTR(AnonModule, "<وحدة>"), /* //* kaf */ \
	INIT_USTR(AnonString, "<نص>"), \
	INIT_STR(Builtins, "الضمنيات"), \
    INIT_STR(DblPercent, "%%"), \
    INIT_STR(Defaults, ".defaults"), \
    INIT_STR(DotLocals, ".<locals>"), \
    INIT_STR(Empty, ""), \
    INIT_STR(utf_8, "utf-8"), \
    INIT_USTR(Excepthook, "خطاف_الخلل"), \
    INIT_STR(Format, ".format"), \
    INIT_STR(GenericBase, ".generic_base"),	\
    INIT_STR(IsAtty, "isatty"),	\
    INIT_STR(KWDefaults, ".kwdefaults"),	\
    INIT_STR(TypeParams, ".type_params"),	\
    INIT_USTR(True, "صح"), /* //* kaf */	\
    INIT_USTR(False, "خطأ"), /* //* kaf */	\
    INIT_USTR(Flush, "مباشر"), /* //* kaf */	\
	INIT_USTR(Globals, "اسماء_عامة"), \
	INIT_USTR(Locals, "اسماء_محلية"), \
    INIT_USTR(ListErr, "مؤشر المصفوفة خارج النطاق"), /* //* kaf */	\
    INIT_USTR(lambda, "خطية"), /* //* kaf */	\
    INIT_STR(Mode, "mode"), /* //* kaf */	\
    INIT_USTR(MaxSplit, "التكرار"), /* //* kaf */	\
    INIT_USTR(Name, "اسم"), /* //* kaf */	\
    INIT_STR(Obj, "obj"), /* //* kaf */	\
    INIT_USTR(Object, "كائن"), /* //* kaf */	\
	INIT_USTR(Open, "افتح"), /* //* kaf */	\
	INIT_USTR(ReadLine, "اقرا_سطر"), /* //* kaf */	\
	INIT_USTR(Read, "اقرا"), /* //* kaf */	\
	INIT_USTR(Close, "اغلق"), /* //* kaf */	\
	INIT_USTR(Replace, "استبدل"), /* //* kaf */	\
	INIT_STR(Raw, "raw"), /* //* kaf */	\
	INIT_USTR(End, "النهاية"), /* //* kaf */	\
	INIT_USTR(Sep, "الفاصل"), /* //* kaf */	\
	INIT_USTR(Sort, "رتب"), /* //* kaf */	\
	INIT_USTR(Stdout, "مخرجات"), /* //* kaf */	\
	INIT_USTR(TextIOWrapper, "غلاف_النص"), /* //* kaf */	\
	INIT_USTR(Write, "اكتب"), /* //* kaf */	\
	INIT_USTR(FromList, "من_مصفوفة"), /* //* kaf */	\
	INIT_USTR(Level, "مستوى"), /* //* kaf */	\
    INIT_USTR(__abs__, "__مطلق__"), /* //* kaf */	\
    INIT_USTR(__all__, "__كل__"), /* //* kaf */	\
    INIT_USTR(__add__, "__اجمع__"), /* //* kaf */	\
    INIT_USTR(__bytes__, "__ثمانيات__"), /* //* kaf */	\
    INIT_USTR(__call__, "__استدعاء__"), /* //* kaf */	\
    INIT_USTR(__format__, "__تنسيق__"), /* //* kaf */	\
    INIT_USTR(__fspath__, "__مسار_ملف_نظام__"), /* //* kaf */	\
    INIT_USTR(__getnewargs__, "__اجلب_وسيطات_جديدة__"), /* //* kaf */	\
    INIT_USTR(__init__, "__تهيئة__"), /* //* kaf */	\
    INIT_USTR(__import__, "__استورد__"), /* //* kaf */	\
    INIT_USTR(__loader__, "__محمل__"), /* //* kaf */	\
    INIT_USTR(__mul__, "__اضرب__"), /* //* kaf */	\
    INIT_USTR(__module__, "__وحدة__"), /* //* kaf */	\
    INIT_USTR(__new__, "__جديد__"), /* //* kaf */	\
    INIT_USTR(__neg__, "__سالب__"), /* //* kaf */	\
    INIT_USTR(__name__, "__اسم__"), /* //* kaf */	\
    INIT_USTR(__pow__, "__اس__"), /* //* kaf */	\
    INIT_USTR(__package__, "__حزمة__"), /* //* kaf */	\
    INIT_USTR(__qualname__, "__اسم_مميز__"), /* //* kaf */	\
    INIT_USTR(__rpow__, "__اس_ع__"), /* //* kaf */	\
    INIT_USTR(__radd__, "__اجمع_ع__"), /* //* kaf */	\
    INIT_USTR(__repr__, "__عرض__"), /* //* kaf */	\
    INIT_USTR(__reversed__, "__معكوس__"), /* //* kaf */	\
    INIT_USTR(__round__, "__قرب__"), /* //* kaf */	\
    INIT_USTR(__rmul__, "__اضرب_ع__"), /* //* kaf */	\
    INIT_USTR(__rsub__, "__اطرح_ع__"), /* //* kaf */	\
    INIT_USTR(__sub__, "__اطرح__"), /* //* kaf */	\
    INIT_USTR(__main__, "__الرئيسية__"), /* //* kaf */	\
    INIT_USTR(__dict__, "__فهرس__"), /* //* kaf */	\
    INIT_USTR(__spec__, "__خصائص__"), /* //* kaf */	\
    INIT_USTR(__enter__, "__ادخل__"), /* //* kaf */	\
    INIT_USTR(__exit__, "__اخرج__"), /* //* kaf */	\
    INIT_USTR(__path__, "__مسار__"), /* //* kaf */	\
    INIT_USTR(Path, "مسار"), /* //* kaf */	\
    INIT_USTR(Parent, "الوالد"), /* //* kaf */	\
    INIT_USTR(_io, "تبادل"), /* //* kaf */	\
    INIT_USTR(nt, "واجهة_نظام_ويندوز"), /* //* kaf */	\
    INIT_USTR(posix, "واجهة_نظام_يونكس"), /* //* kaf */	\
}

#define KAF_STR_IDENTIFIERS_INIT { \
    INIT_ID(CANCELLED), \
    INIT_ID(KafRepr), \
    INIT_ID(__abstractMethods__), \
    INIT_ID(__annotate__), \
    INIT_ID(__bases__), \
    INIT_ID(__buildClass__), \
    INIT_ID(__builtins__), \
    INIT_ID(__class__), \
    INIT_ID(__classCell__), \
    INIT_ID(__classDict__), \
    INIT_ID(__classDictCell__), \
    INIT_ID(__classGetItem__), \
    INIT_ID(__complex__), \
	INIT_ID(__dictOffset__), \
	INIT_ID(__doc__), \
	INIT_ID(__eq__), \
	INIT_ID(__file__), \
	INIT_ID(__firstLineno__), \
	INIT_ID(__getAttr__), \
	INIT_ID(__hash__), \
	INIT_ID(__initSubclass__), \
	INIT_ID(__instanceCheck__), \
	INIT_ID(__IOBaseClosed), \
	INIT_ID(__lengthHint__), \
	INIT_ID(__mroEntries__), \
    INIT_ID(__notes__), \
    INIT_ID(__origClass__), \
	INIT_ID(__prepare__), \
	INIT_ID(__setName__), \
	INIT_ID(__slots__), \
	INIT_ID(__staticAttributes__), \
	INIT_ID(__subClassCheck__), \
	INIT_ID(__typeParams__), \
	INIT_ID(__weakListOffset__), \
	INIT_ID(__weakRef__), \
	INIT_ID(_blksize), \
	INIT_ID(_deallocWarn), \
	INIT_ID(_fieldTypes), \
	INIT_ID(_isTextEncoding), \
	INIT_ID(_isAttyOpenOnly), \
	INIT_ID(_WindowsConsoleIO), \
	INIT_ID(Buffer), \
	INIT_ID(Buffering), \
	INIT_ID(BufferSize), \
	INIT_ID(Closed), \
	INIT_ID(CloseFD), \
	INIT_ID(Closure), \
	INIT_ID(Code), \
	INIT_ID(Count), \
	INIT_ID(Decode), \
	INIT_ID(Decoder), \
	INIT_ID(DictComp), \
	INIT_ID(Doc), \
	INIT_ID(Encode), \
	INIT_ID(Encoding), \
	INIT_ID(Errors), \
	INIT_ID(File), \
	INIT_ID(Filename), \
	INIT_ID(Fileno), \
	INIT_ID(GenExpr), \
	INIT_ID(GetState), \
	INIT_ID(HasLocation), \
	INIT_ID(Join), \
	INIT_ID(Key), \
	INIT_ID(keys), \
    INIT_ID(LastExc), \
	INIT_ID(LastTraceback), \
	INIT_ID(LastType), \
	INIT_ID(LastValue), \
	INIT_ID(LineBuffering), \
	INIT_ID(ListComp), \
	INIT_ID(MetaClass), \
	INIT_ID(Mode), \
	INIT_ID(Mro), \
	INIT_ID(Newline), \
	INIT_ID(NFields), \
	INIT_ID(NSequenceFields), \
	INIT_ID(Opener), \
	INIT_ID(Origin), \
	INIT_ID(Peek), \
	INIT_ID(PrintFileAndLine), \
	INIT_ID(Readable), \
	INIT_ID(Read), \
	INIT_ID(Read1), \
	INIT_ID(ReadAll), \
	INIT_ID(ReadInto), \
	INIT_ID(Reset), \
	INIT_ID(Reverse), \
	INIT_ID(Seekable), \
	INIT_ID(SetComp), \
	INIT_ID(Start), \
	INIT_ID(Stderr), \
	INIT_ID(Stdin), \
	INIT_ID(strict), \
	INIT_ID(TBFrame), \
	INIT_ID(TBLasti), \
	INIT_ID(TBLineno), \
	INIT_ID(TBNext), \
	INIT_ID(Text), \
	INIT_ID(Top), \
	INIT_ID(Translate), \
	INIT_ID(WithData), \
	INIT_ID(Writable), \
	INIT_ID(WriteThrough), \
}


#define KAF_STR_ASCII_INIT { \
    KAFASCIIOBJECT_INIT("\x00"), \
    KAFASCIIOBJECT_INIT("\x01"), \
    KAFASCIIOBJECT_INIT("\x02"), \
    KAFASCIIOBJECT_INIT("\x03"), \
    KAFASCIIOBJECT_INIT("\x04"), \
    KAFASCIIOBJECT_INIT("\x05"), \
    KAFASCIIOBJECT_INIT("\x06"), \
    KAFASCIIOBJECT_INIT("\x07"), \
    KAFASCIIOBJECT_INIT("\x08"), \
    KAFASCIIOBJECT_INIT("\x09"), \
    KAFASCIIOBJECT_INIT("\x0a"), \
    KAFASCIIOBJECT_INIT("\x0b"), \
    KAFASCIIOBJECT_INIT("\x0c"), \
    KAFASCIIOBJECT_INIT("\x0d"), \
    KAFASCIIOBJECT_INIT("\x0e"), \
    KAFASCIIOBJECT_INIT("\x0f"), \
    KAFASCIIOBJECT_INIT("\x10"), \
    KAFASCIIOBJECT_INIT("\x11"), \
    KAFASCIIOBJECT_INIT("\x12"), \
    KAFASCIIOBJECT_INIT("\x13"), \
    KAFASCIIOBJECT_INIT("\x14"), \
    KAFASCIIOBJECT_INIT("\x15"), \
    KAFASCIIOBJECT_INIT("\x16"), \
    KAFASCIIOBJECT_INIT("\x17"), \
    KAFASCIIOBJECT_INIT("\x18"), \
    KAFASCIIOBJECT_INIT("\x19"), \
    KAFASCIIOBJECT_INIT("\x1a"), \
    KAFASCIIOBJECT_INIT("\x1b"), \
    KAFASCIIOBJECT_INIT("\x1c"), \
    KAFASCIIOBJECT_INIT("\x1d"), \
    KAFASCIIOBJECT_INIT("\x1e"), \
    KAFASCIIOBJECT_INIT("\x1f"), \
    KAFASCIIOBJECT_INIT("\x20"), \
    KAFASCIIOBJECT_INIT("\x21"), \
    KAFASCIIOBJECT_INIT("\x22"), \
    KAFASCIIOBJECT_INIT("\x23"), \
    KAFASCIIOBJECT_INIT("\x24"), \
    KAFASCIIOBJECT_INIT("\x25"), \
    KAFASCIIOBJECT_INIT("\x26"), \
    KAFASCIIOBJECT_INIT("\x27"), \
    KAFASCIIOBJECT_INIT("\x28"), \
    KAFASCIIOBJECT_INIT("\x29"), \
    KAFASCIIOBJECT_INIT("\x2a"), \
    KAFASCIIOBJECT_INIT("\x2b"), \
    KAFASCIIOBJECT_INIT("\x2c"), \
    KAFASCIIOBJECT_INIT("\x2d"), \
    KAFASCIIOBJECT_INIT("\x2e"), \
    KAFASCIIOBJECT_INIT("\x2f"), \
    KAFASCIIOBJECT_INIT("\x30"), \
    KAFASCIIOBJECT_INIT("\x31"), \
    KAFASCIIOBJECT_INIT("\x32"), \
    KAFASCIIOBJECT_INIT("\x33"), \
    KAFASCIIOBJECT_INIT("\x34"), \
    KAFASCIIOBJECT_INIT("\x35"), \
    KAFASCIIOBJECT_INIT("\x36"), \
    KAFASCIIOBJECT_INIT("\x37"), \
    KAFASCIIOBJECT_INIT("\x38"), \
    KAFASCIIOBJECT_INIT("\x39"), \
    KAFASCIIOBJECT_INIT("\x3a"), \
    KAFASCIIOBJECT_INIT("\x3b"), \
    KAFASCIIOBJECT_INIT("\x3c"), \
    KAFASCIIOBJECT_INIT("\x3d"), \
    KAFASCIIOBJECT_INIT("\x3e"), \
    KAFASCIIOBJECT_INIT("\x3f"), \
    KAFASCIIOBJECT_INIT("\x40"), \
    KAFASCIIOBJECT_INIT("\x41"), \
    KAFASCIIOBJECT_INIT("\x42"), \
    KAFASCIIOBJECT_INIT("\x43"), \
    KAFASCIIOBJECT_INIT("\x44"), \
    KAFASCIIOBJECT_INIT("\x45"), \
    KAFASCIIOBJECT_INIT("\x46"), \
    KAFASCIIOBJECT_INIT("\x47"), \
    KAFASCIIOBJECT_INIT("\x48"), \
    KAFASCIIOBJECT_INIT("\x49"), \
    KAFASCIIOBJECT_INIT("\x4a"), \
    KAFASCIIOBJECT_INIT("\x4b"), \
    KAFASCIIOBJECT_INIT("\x4c"), \
    KAFASCIIOBJECT_INIT("\x4d"), \
    KAFASCIIOBJECT_INIT("\x4e"), \
    KAFASCIIOBJECT_INIT("\x4f"), \
    KAFASCIIOBJECT_INIT("\x50"), \
    KAFASCIIOBJECT_INIT("\x51"), \
    KAFASCIIOBJECT_INIT("\x52"), \
    KAFASCIIOBJECT_INIT("\x53"), \
    KAFASCIIOBJECT_INIT("\x54"), \
    KAFASCIIOBJECT_INIT("\x55"), \
    KAFASCIIOBJECT_INIT("\x56"), \
    KAFASCIIOBJECT_INIT("\x57"), \
    KAFASCIIOBJECT_INIT("\x58"), \
    KAFASCIIOBJECT_INIT("\x59"), \
    KAFASCIIOBJECT_INIT("\x5a"), \
    KAFASCIIOBJECT_INIT("\x5b"), \
    KAFASCIIOBJECT_INIT("\x5c"), \
    KAFASCIIOBJECT_INIT("\x5d"), \
    KAFASCIIOBJECT_INIT("\x5e"), \
    KAFASCIIOBJECT_INIT("\x5f"), \
    KAFASCIIOBJECT_INIT("\x60"), \
    KAFASCIIOBJECT_INIT("\x61"), \
    KAFASCIIOBJECT_INIT("\x62"), \
    KAFASCIIOBJECT_INIT("\x63"), \
    KAFASCIIOBJECT_INIT("\x64"), \
    KAFASCIIOBJECT_INIT("\x65"), \
    KAFASCIIOBJECT_INIT("\x66"), \
    KAFASCIIOBJECT_INIT("\x67"), \
    KAFASCIIOBJECT_INIT("\x68"), \
    KAFASCIIOBJECT_INIT("\x69"), \
    KAFASCIIOBJECT_INIT("\x6a"), \
    KAFASCIIOBJECT_INIT("\x6b"), \
    KAFASCIIOBJECT_INIT("\x6c"), \
    KAFASCIIOBJECT_INIT("\x6d"), \
    KAFASCIIOBJECT_INIT("\x6e"), \
    KAFASCIIOBJECT_INIT("\x6f"), \
    KAFASCIIOBJECT_INIT("\x70"), \
    KAFASCIIOBJECT_INIT("\x71"), \
    KAFASCIIOBJECT_INIT("\x72"), \
    KAFASCIIOBJECT_INIT("\x73"), \
    KAFASCIIOBJECT_INIT("\x74"), \
    KAFASCIIOBJECT_INIT("\x75"), \
    KAFASCIIOBJECT_INIT("\x76"), \
    KAFASCIIOBJECT_INIT("\x77"), \
    KAFASCIIOBJECT_INIT("\x78"), \
    KAFASCIIOBJECT_INIT("\x79"), \
    KAFASCIIOBJECT_INIT("\x7a"), \
    KAFASCIIOBJECT_INIT("\x7b"), \
    KAFASCIIOBJECT_INIT("\x7c"), \
    KAFASCIIOBJECT_INIT("\x7d"), \
    KAFASCIIOBJECT_INIT("\x7e"), \
    KAFASCIIOBJECT_INIT("\x7f"), \
}


#define KAF_STR_LATIN1_INIT { \
    KAFUSTR_LATIN1_INIT("\x80", "\xc2\x80"), \
    KAFUSTR_LATIN1_INIT("\x81", "\xc2\x81"), \
    KAFUSTR_LATIN1_INIT("\x82", "\xc2\x82"), \
    KAFUSTR_LATIN1_INIT("\x83", "\xc2\x83"), \
    KAFUSTR_LATIN1_INIT("\x84", "\xc2\x84"), \
    KAFUSTR_LATIN1_INIT("\x85", "\xc2\x85"), \
    KAFUSTR_LATIN1_INIT("\x86", "\xc2\x86"), \
    KAFUSTR_LATIN1_INIT("\x87", "\xc2\x87"), \
    KAFUSTR_LATIN1_INIT("\x88", "\xc2\x88"), \
    KAFUSTR_LATIN1_INIT("\x89", "\xc2\x89"), \
    KAFUSTR_LATIN1_INIT("\x8a", "\xc2\x8a"), \
    KAFUSTR_LATIN1_INIT("\x8b", "\xc2\x8b"), \
    KAFUSTR_LATIN1_INIT("\x8c", "\xc2\x8c"), \
    KAFUSTR_LATIN1_INIT("\x8d", "\xc2\x8d"), \
    KAFUSTR_LATIN1_INIT("\x8e", "\xc2\x8e"), \
    KAFUSTR_LATIN1_INIT("\x8f", "\xc2\x8f"), \
    KAFUSTR_LATIN1_INIT("\x90", "\xc2\x90"), \
    KAFUSTR_LATIN1_INIT("\x91", "\xc2\x91"), \
    KAFUSTR_LATIN1_INIT("\x92", "\xc2\x92"), \
    KAFUSTR_LATIN1_INIT("\x93", "\xc2\x93"), \
    KAFUSTR_LATIN1_INIT("\x94", "\xc2\x94"), \
    KAFUSTR_LATIN1_INIT("\x95", "\xc2\x95"), \
    KAFUSTR_LATIN1_INIT("\x96", "\xc2\x96"), \
    KAFUSTR_LATIN1_INIT("\x97", "\xc2\x97"), \
    KAFUSTR_LATIN1_INIT("\x98", "\xc2\x98"), \
    KAFUSTR_LATIN1_INIT("\x99", "\xc2\x99"), \
    KAFUSTR_LATIN1_INIT("\x9a", "\xc2\x9a"), \
    KAFUSTR_LATIN1_INIT("\x9b", "\xc2\x9b"), \
    KAFUSTR_LATIN1_INIT("\x9c", "\xc2\x9c"), \
    KAFUSTR_LATIN1_INIT("\x9d", "\xc2\x9d"), \
    KAFUSTR_LATIN1_INIT("\x9e", "\xc2\x9e"), \
    KAFUSTR_LATIN1_INIT("\x9f", "\xc2\x9f"), \
    KAFUSTR_LATIN1_INIT("\xa0", "\xc2\xa0"), \
    KAFUSTR_LATIN1_INIT("\xa1", "\xc2\xa1"), \
    KAFUSTR_LATIN1_INIT("\xa2", "\xc2\xa2"), \
    KAFUSTR_LATIN1_INIT("\xa3", "\xc2\xa3"), \
    KAFUSTR_LATIN1_INIT("\xa4", "\xc2\xa4"), \
    KAFUSTR_LATIN1_INIT("\xa5", "\xc2\xa5"), \
    KAFUSTR_LATIN1_INIT("\xa6", "\xc2\xa6"), \
    KAFUSTR_LATIN1_INIT("\xa7", "\xc2\xa7"), \
    KAFUSTR_LATIN1_INIT("\xa8", "\xc2\xa8"), \
    KAFUSTR_LATIN1_INIT("\xa9", "\xc2\xa9"), \
    KAFUSTR_LATIN1_INIT("\xaa", "\xc2\xaa"), \
    KAFUSTR_LATIN1_INIT("\xab", "\xc2\xab"), \
    KAFUSTR_LATIN1_INIT("\xac", "\xc2\xac"), \
    KAFUSTR_LATIN1_INIT("\xad", "\xc2\xad"), \
    KAFUSTR_LATIN1_INIT("\xae", "\xc2\xae"), \
    KAFUSTR_LATIN1_INIT("\xaf", "\xc2\xaf"), \
    KAFUSTR_LATIN1_INIT("\xb0", "\xc2\xb0"), \
    KAFUSTR_LATIN1_INIT("\xb1", "\xc2\xb1"), \
    KAFUSTR_LATIN1_INIT("\xb2", "\xc2\xb2"), \
    KAFUSTR_LATIN1_INIT("\xb3", "\xc2\xb3"), \
    KAFUSTR_LATIN1_INIT("\xb4", "\xc2\xb4"), \
    KAFUSTR_LATIN1_INIT("\xb5", "\xc2\xb5"), \
    KAFUSTR_LATIN1_INIT("\xb6", "\xc2\xb6"), \
    KAFUSTR_LATIN1_INIT("\xb7", "\xc2\xb7"), \
    KAFUSTR_LATIN1_INIT("\xb8", "\xc2\xb8"), \
    KAFUSTR_LATIN1_INIT("\xb9", "\xc2\xb9"), \
    KAFUSTR_LATIN1_INIT("\xba", "\xc2\xba"), \
    KAFUSTR_LATIN1_INIT("\xbb", "\xc2\xbb"), \
    KAFUSTR_LATIN1_INIT("\xbc", "\xc2\xbc"), \
    KAFUSTR_LATIN1_INIT("\xbd", "\xc2\xbd"), \
    KAFUSTR_LATIN1_INIT("\xbe", "\xc2\xbe"), \
    KAFUSTR_LATIN1_INIT("\xbf", "\xc2\xbf"), \
    KAFUSTR_LATIN1_INIT("\xc0", "\xc3\x80"), \
    KAFUSTR_LATIN1_INIT("\xc1", "\xc3\x81"), \
    KAFUSTR_LATIN1_INIT("\xc2", "\xc3\x82"), \
    KAFUSTR_LATIN1_INIT("\xc3", "\xc3\x83"), \
    KAFUSTR_LATIN1_INIT("\xc4", "\xc3\x84"), \
    KAFUSTR_LATIN1_INIT("\xc5", "\xc3\x85"), \
    KAFUSTR_LATIN1_INIT("\xc6", "\xc3\x86"), \
    KAFUSTR_LATIN1_INIT("\xc7", "\xc3\x87"), \
    KAFUSTR_LATIN1_INIT("\xc8", "\xc3\x88"), \
    KAFUSTR_LATIN1_INIT("\xc9", "\xc3\x89"), \
    KAFUSTR_LATIN1_INIT("\xca", "\xc3\x8a"), \
    KAFUSTR_LATIN1_INIT("\xcb", "\xc3\x8b"), \
    KAFUSTR_LATIN1_INIT("\xcc", "\xc3\x8c"), \
    KAFUSTR_LATIN1_INIT("\xcd", "\xc3\x8d"), \
    KAFUSTR_LATIN1_INIT("\xce", "\xc3\x8e"), \
    KAFUSTR_LATIN1_INIT("\xcf", "\xc3\x8f"), \
    KAFUSTR_LATIN1_INIT("\xd0", "\xc3\x90"), \
    KAFUSTR_LATIN1_INIT("\xd1", "\xc3\x91"), \
    KAFUSTR_LATIN1_INIT("\xd2", "\xc3\x92"), \
    KAFUSTR_LATIN1_INIT("\xd3", "\xc3\x93"), \
    KAFUSTR_LATIN1_INIT("\xd4", "\xc3\x94"), \
    KAFUSTR_LATIN1_INIT("\xd5", "\xc3\x95"), \
    KAFUSTR_LATIN1_INIT("\xd6", "\xc3\x96"), \
    KAFUSTR_LATIN1_INIT("\xd7", "\xc3\x97"), \
    KAFUSTR_LATIN1_INIT("\xd8", "\xc3\x98"), \
    KAFUSTR_LATIN1_INIT("\xd9", "\xc3\x99"), \
    KAFUSTR_LATIN1_INIT("\xda", "\xc3\x9a"), \
    KAFUSTR_LATIN1_INIT("\xdb", "\xc3\x9b"), \
    KAFUSTR_LATIN1_INIT("\xdc", "\xc3\x9c"), \
    KAFUSTR_LATIN1_INIT("\xdd", "\xc3\x9d"), \
    KAFUSTR_LATIN1_INIT("\xde", "\xc3\x9e"), \
    KAFUSTR_LATIN1_INIT("\xdf", "\xc3\x9f"), \
    KAFUSTR_LATIN1_INIT("\xe0", "\xc3\xa0"), \
    KAFUSTR_LATIN1_INIT("\xe1", "\xc3\xa1"), \
    KAFUSTR_LATIN1_INIT("\xe2", "\xc3\xa2"), \
    KAFUSTR_LATIN1_INIT("\xe3", "\xc3\xa3"), \
    KAFUSTR_LATIN1_INIT("\xe4", "\xc3\xa4"), \
    KAFUSTR_LATIN1_INIT("\xe5", "\xc3\xa5"), \
    KAFUSTR_LATIN1_INIT("\xe6", "\xc3\xa6"), \
    KAFUSTR_LATIN1_INIT("\xe7", "\xc3\xa7"), \
    KAFUSTR_LATIN1_INIT("\xe8", "\xc3\xa8"), \
    KAFUSTR_LATIN1_INIT("\xe9", "\xc3\xa9"), \
    KAFUSTR_LATIN1_INIT("\xea", "\xc3\xaa"), \
    KAFUSTR_LATIN1_INIT("\xeb", "\xc3\xab"), \
    KAFUSTR_LATIN1_INIT("\xec", "\xc3\xac"), \
    KAFUSTR_LATIN1_INIT("\xed", "\xc3\xad"), \
    KAFUSTR_LATIN1_INIT("\xee", "\xc3\xae"), \
    KAFUSTR_LATIN1_INIT("\xef", "\xc3\xaf"), \
    KAFUSTR_LATIN1_INIT("\xf0", "\xc3\xb0"), \
    KAFUSTR_LATIN1_INIT("\xf1", "\xc3\xb1"), \
    KAFUSTR_LATIN1_INIT("\xf2", "\xc3\xb2"), \
    KAFUSTR_LATIN1_INIT("\xf3", "\xc3\xb3"), \
    KAFUSTR_LATIN1_INIT("\xf4", "\xc3\xb4"), \
    KAFUSTR_LATIN1_INIT("\xf5", "\xc3\xb5"), \
    KAFUSTR_LATIN1_INIT("\xf6", "\xc3\xb6"), \
    KAFUSTR_LATIN1_INIT("\xf7", "\xc3\xb7"), \
    KAFUSTR_LATIN1_INIT("\xf8", "\xc3\xb8"), \
    KAFUSTR_LATIN1_INIT("\xf9", "\xc3\xb9"), \
    KAFUSTR_LATIN1_INIT("\xfa", "\xc3\xba"), \
    KAFUSTR_LATIN1_INIT("\xfb", "\xc3\xbb"), \
    KAFUSTR_LATIN1_INIT("\xfc", "\xc3\xbc"), \
    KAFUSTR_LATIN1_INIT("\xfd", "\xc3\xbd"), \
    KAFUSTR_LATIN1_INIT("\xfe", "\xc3\xbe"), \
    KAFUSTR_LATIN1_INIT("\xff", "\xc3\xbf"), \
}
