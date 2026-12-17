#pragma once



typedef KafObject* (*Getter)(KafObject*, void*); // 8
typedef KafIntT (*Setter)(KafObject*, KafObject*, void*);

class KafGetSetDef { // 11
public:
	const char* name{};
	Getter get{};
	Setter set{};
	const char* doc{};
	void* closure{};
};


KAFAPI_DATA(KafTypeObject) _kafClassMethodDescrType_; // 19
KAFAPI_DATA(KafTypeObject) _kafGetSetDescrType_;
KAFAPI_DATA(KafTypeObject) _kafMemberDescrType_; // 21
KAFAPI_DATA(KafTypeObject) _kafWrapperDescrType_; // 23

KAFAPI_DATA(KafTypeObject) _kafPropertyType_; // 25

KAFAPI_FUNC(KafObject*) kafDescr_newMethod(KafTypeObject*, KafMethodDef*); // 27
KAFAPI_FUNC(KafObject*) kafDescr_newClassMethod(KafTypeObject*, KafMethodDef*); // 28
KAFAPI_FUNC(KafObject*) kafDescr_newMember(KafTypeObject*, KafMemberDef*); // 29
KAFAPI_FUNC(KafObject*) kafDescr_newGetSet(KafTypeObject*, KafGetSetDef*); // 30

class KafMemberDef { // 41
public:
	const char* name{};
	KafIntT type{};
	KafSizeT offset{};
	KafIntT flags{};
};

// 52
/* Types */
#define KAF_T_SHORT     0
#define KAF_T_INT       1
#define KAF_T_LONG      2
#define KAF_T_FLOAT     3
#define KAF_T_DOUBLE    4
#define KAF_T_STRING    5
#define KAF_T_OBJECT   6  // Deprecated, use KAF_T_OBJECT_EX instead
/* the ordering here is weird for binary compatibility */
#define KAF_T_CHAR      7   /* 1-character string */
#define KAF_T_BYTE      8   /* 8-bit signed int */
/* unsigned variants: */
#define KAF_T_UBYTE     9
#define KAF_T_USHORT    10
#define KAF_T_UINT      11
#define KAF_T_ULONG     12

#define KAF_T_STRING_INPLACE    13

/* bools contained in the structure (assumed char) */
#define KAF_T_BOOL      14

#define KAF_T_OBJECT_EX 16
#define KAF_T_LONGLONG  17
#define KAF_T_ULONGLONG 18

#define KAF_T_KAFSIZET  19      /* KafSizeT */
#define _KAF_T_NONE     20 // Deprecated. Value is always None.


#define KAF_READONLY	1 // 83
#define KAF_AUDIT_READ   2 // 84

#define KAF_RELATIVE_OFFSET  8 //86


KAFAPI_FUNC(KafObject*) kafMember_getOne(const char*, KafMemberDef*); // 88
KAFAPI_FUNC(KafIntT) kafMember_setOne(char*, KafMemberDef*, KafObject*); //89



/* ------------------------------------------------------------------------------------ */


typedef KafObject* (*WrapperFunc)(KafObject*, KafObject*, void*); // 5


class WrapperBase { // 11
public:
	const char* name{};
	KafIntT offset{};
	void* function{};
	WrapperFunc wrapper{};
	const char* doc{};
	KafIntT flags{};
	KafObject* nameStrObj{};
};

 // 21
/* Flags for above struct */
#define KAFWRAPPERFLAG_KEYWORDS 1 /* wrapper function takes keyword args */


class KafDescrObject { // 26
public:
	KAFOBJECT_HEAD{};
	KafTypeObject* type{};
	KafObject* name{};
	KafObject* qualname{};
};


#define KAFDESCR_COMMON KafDescrObject common // 33

#define KAFDESCR_TYPE(_x) (((KafDescrObject *)(_x))->type)
#define KAFDESCR_NAME(_x) (((KafDescrObject *)(_x))->name)

class KafMethodDescrObject { // 38
public:
	KAFDESCR_COMMON{};
	KafMethodDef* method{};
	VectorCallFunc vectorCall{};
};

class KafMemberDescrObject {
public:
	KAFDESCR_COMMON;
	KafMemberDef* member{};
};

class KafGetSetDescrObject {
public:
	KAFDESCR_COMMON;
	KafGetSetDef* getSet{};
};


class KafWrapperDescrObject { // 54
public:
	KAFDESCR_COMMON;
	WrapperBase* base{};
	void* wrapped{}; /* This can be any function pointer */
};

KAFAPI_FUNC(KafObject*) kafDescr_newWrapper(KafTypeObject*, WrapperBase*, void*); // 60

KAFAPI_FUNC(KafIntT) kafDescr_isData(KafObject*); // 62
