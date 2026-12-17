#pragma once

#include <iostream>
#include <algorithm>
#include <limits.h>
#include <stdint.h> // uint64_t
#include <stdarg.h>
#include <math.h>
#include <string.h>

#include "KafVersion.h"
#include "KafConfig.h"

#ifdef _WINDOWS
#include <io.h>
#include <windows.h>
#pragma warning(disable : 4996) // for disable unsafe functions error
#endif

#ifndef _WINDOWS
#include <unistd.h>
#endif

#include "KafPort.h"
#include "KafMacro.h"
#include "KafMath.h"
#include "InitConfig.h"
#include "KafTypeDefs.h"
#include "KafAtomic.h"
#include "KafBuffer.h"
#include "Lock.h"
#include "KafObject.h"
#include "KafMemory.h"
#include "RefCount.h"
#include "TypeSlots.h"
#include "ObjImpl.h"
#include "KafHash.h"
#include "KafDebug.h"
#include "ByteArrayObject.h"
#include "LongObject.h"
#include "BoolObject.h"
#include "FloatObject.h"
#include "ComplexObject.h"
#include "RangeObject.h"
#include "UStrObject.h"
#include "KafErrors.h"
#include "LongIntRepr.h"
#include "ListObject.h"
#include "TupleObject.h"
#include "DictObject.h"
#include "MethodObject.h"
#include "ModuleObject.h"
#include "ClassObject.h"
#include "FuncObject.h"
#include "FileObject.h"
#include "BytesObject.h"
#include "SliceObject.h"
#include "CellObject.h"
#include "DescrObject.h"
#include "EnumObject.h"
#include "SetObject.h"
#include "Code.h"
#include "KafCapsule.h"
#include "KafFrame.h"
#include "Traceback.h"
#include "KafTime.h"
#include "IterObject.h"
#include "KafState.h"
#include "GenObject.h"
#include "WeakRefObject.h"
#include "StructSeq.h"
#include "GenericAliasObject.h"
#include "Codecs.h"
#include "KafThread.h"
#include "ModSupport.h"
#include "KafCompile.h"
#include "Abstract.h"
#include "KafCppType.h"
#include "SysModule.h"
#include "Audit.h"
#include "OSModule.h"
#include "Import.h"
#include "BltinModule.h"
#include "CriticalSection.h"
#include "KafStrToDouble.h"
#include "FileUtils.h"
#include "KafRun.h"
#include "KafLifeCycle.h"
#include "KafEval.h"

