#pragma once



/* Runtime audit hook state */

class KafAuditHookEntry {
public:
	class KafAuditHookEntry* next{};
	KafAuditHookFunction hookCFunction{};
	void* userData{};
};


//extern KafIntT _kafSys_audit(KafThread*, const char*, const char*, ...);

//extern void _kafSys_clearAuditHooks(KafThread*);
