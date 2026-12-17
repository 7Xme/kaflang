#pragma once


typedef KafIntT(*KafAuditHookFunction)(const char*, KafObject*, void*);


//KAFAPI_FUNC(KafIntT) kafSys_addAuditHook(KafAuditHookFunction, void*);
