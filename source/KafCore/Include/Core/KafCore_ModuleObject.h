#pragma once






extern KafIntT _kafModuleSpec_isInitializing(KafObject*); // 13
extern KafIntT _kafModuleSpec_getFileOrigin(KafObject*, KafObject**);
extern KafIntT _kafModule_isPossiblyShadowing(KafObject*); // 15



class KafModuleObject { // 17
public:
	KAFOBJECT_HEAD{};
	KafObject* dict{};
	KafModuleDef* def{};
	void* state{};
	KafObject* weaklist{};
	KafObject* name{};
	void* gil{};
};


static inline KafModuleDef* _kafModule_getDef(KafObject* mod) { // 30
	return ((KafModuleObject*)mod)->def;
}

static inline void* _kafModule_getState(KafObject* mod) { // 35
	return ((KafModuleObject*)mod)->state;
}

static inline KafObject* _kafModule_getDict(KafObject* mod) { // 40
	KafObject* dict = ((KafModuleObject*)mod)->dict;
	return dict;  // borrowed reference
}


KafObject* kafModule_getAttroImpl(KafModuleObject*, KafObject*, KafIntT); // 48
KafObject* kafModule_getAttro(KafObject*, KafObject*); // 49
