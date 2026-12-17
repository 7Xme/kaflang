#pragma once




class PropertyObject {
public:
	KAFOBJECT_HEAD;
	KafObject* propGet{};
	KafObject* propSet{};
	KafObject* propDel{};
	KafObject* propDoc{};
	KafObject* propName{};
	KafIntT getterDoc{};
};
