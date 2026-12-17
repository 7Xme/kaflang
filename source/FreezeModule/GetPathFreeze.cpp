/* Implements the GetPath API for compiling with no functionality */

#include "kaf.h"
#include "KafCore_PathConfig.h"

KafStatus _kafConfig_initPathConfig(KafConfig* _config,
	KafIntT _computePathConfig) {
	return kafStatus_error("تكوين المسار غير مدعوم هنا");
}
