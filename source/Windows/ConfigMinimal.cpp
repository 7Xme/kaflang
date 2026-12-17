#include "kaf.h"

//* review
// هنا قمنا بإستخدام KAFMODINIT_FUNC
// لأن استخدام extern KafObject*
// يسبب خطأ في عملية الربط اثناء بناء اللغة
// لا تقم بإرجاعه إلى extern KafObject*
// إلا إذا كنت تعلم ماذا تفعل.

KAFMODINIT_FUNC kafInit_nt(void);

KAFMODINIT_FUNC kafInit__io(void);



class InitTable _kafImportInitTab_[] = { // 87

	{"واجهة_نظام_ويندوز", kafInit_nt}, /* Use the NT os functions, not posix */


	{"_ورد", kafInit__imp},

	/* These entries are here for النظام.اسماء_الوحدات_الضمنية */
	{"الضمنيات", nullptr},
	{"النظام", nullptr},


	{"تبادل", kafInit__io},

	/* Sentinel */
	{0, 0}
};
