#include "kaf.h"

//* review
// هنا قمنا بإستخدام KAFMODINIT_FUNC
// لأن استخدام extern KafObject*
// يسبب خطأ في عملية الربط اثناء بناء اللغة
// لا تقم بإرجاعه إلى extern KafObject*
// إلا إذا كنت تعلم ماذا تفعل.

//extern KafObject* kafInit__abc(void); // 8
KAFMODINIT_FUNC kafInit_math(void); // 16
#ifdef _WINDOWS
KAFMODINIT_FUNC kafInit_nt(void); // 18
#else
KAFMODINIT_FUNC kafInit_posix(void); // 18
#endif
KAFMODINIT_FUNC kafInit_time(void); // 28

KAFMODINIT_FUNC kafInit__codecs(void);

KAFMODINIT_FUNC kafInit__random(void); // 41

KAFMODINIT_FUNC kafInit__io(void);

KAFMODINIT_FUNC kafInit_gui(void);



class InitTable _kafImportInitTab_[] = { // 87
	//{"صنف_اساس_مجرد", kafInit__abc},

	{"الرياضيات", kafInit_math}, // 96

#ifdef _WINDOWS
	{"واجهة_نظام_ويندوز", kafInit_nt}, /* Use the NT os functions, not posix */
#else
	{"واجهة_نظام_يونكس", kafInit_posix},
#endif

	{"الوقت", kafInit_time},


	{"برمجيات_ترميز", kafInit__codecs},
	{"عشوائي", kafInit__random},

	{"_ورد", kafInit__imp}, // _imp *import support system

	/* These entries are here for النظام.اسماء_الوحدات_الضمنية */
	{"الضمنيات", nullptr},
	{"النظام", nullptr},


	{"تبادل", kafInit__io},

	{"الواجهة", kafInit_gui},

	/* Sentinel */
	{0, 0}
};
