#pragma once




















#define EXCEPTION_TB_HEADER "التتبع العكسي للخطأ (المعروض اولا مستدعى اخرا):\n"
#define EXCEPTION_GROUP_TB_HEADER "خلل مجموعة التتبع العكسي للخطأ (المعروض اولا مستدعى اخرا):\n"



extern KafIntT _kafTraceBack_print(KafObject*, const char*, KafObject*);
