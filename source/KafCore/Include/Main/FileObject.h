#pragma once


KAFAPI_FUNC(KafObject*) kafFile_getLine(KafObject*, KafIntT); // 14
KAFAPI_FUNC(KafIntT) kafFile_writeObject(KafObject*, KafObject*, KafIntT); // 15
KAFAPI_FUNC(KafIntT) kafFile_writeString(const char*, KafObject*); // 16
KAFAPI_FUNC(KafIntT) kafObject_asFileDescriptor(KafObject*); // 17







KAFAPI_DATA(KafIntT) _kafUTF8Mode_;



/* ------------------------------------------------------------------------------------------------ */


KAFAPI_FUNC(KafObject*) kafFile_newStdPrinter(int);
KAFAPI_DATA(KafTypeObject) _kafStdPrinterType_;

typedef KafObject* (*KafOpenCodeHookFunction)(KafObject*, void*);


KAFAPI_FUNC(KafObject*) kafFile_openCodeObject(KafObject*);
