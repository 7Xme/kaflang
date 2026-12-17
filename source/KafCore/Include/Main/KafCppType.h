#pragma once






#define KAF_CPPTF_LOWER  0x01
#define KAF_CPPTF_UPPER  0x02
#define KAF_CPPTF_ALPHA  (KAF_CPPTF_LOWER|KAF_CPPTF_UPPER)
#define KAF_CPPTF_DIGIT  0x04
#define KAF_CPPTF_ALNUM  (KAF_CPPTF_ALPHA|KAF_CPPTF_DIGIT)
#define KAF_CPPTF_SPACE  0x08
#define KAF_CPPTF_XDIGIT 0x10

extern const unsigned int _kafCppTypeTable_[256];



#define KAF_ISLOWER(_c)  (_kafCppTypeTable_[KAF_CHARMASK(_c)] & KAF_CPPTF_LOWER)
#define KAF_ISUPPER(_c)  (_kafCppTypeTable_[KAF_CHARMASK(_c)] & KAF_CPPTF_UPPER)
#define KAF_ISALPHA(_c)  (_kafCppTypeTable_[KAF_CHARMASK(_c)] & KAF_CPPTF_ALPHA)
#define KAF_ISDIGIT(_c) (_kafCppTypeTable_[KAF_CHARMASK(_c)] & KAF_CPPTF_DIGIT)
#define KAF_ISXDIGIT(_c) (_kafCppTypeTable_[KAF_CHARMASK(_c)] & KAF_CPPTF_XDIGIT)
#define KAF_ISALNUM(_c)  (_kafCppTypeTable_[KAF_CHARMASK(_c)] & KAF_CPPTF_ALNUM)
#define KAF_ISSPACE(_c)  (_kafCppTypeTable_[KAF_CHARMASK(_c)] & KAF_CPPTF_SPACE)


extern const unsigned char _kafCppTypeToLower_[256];
extern const unsigned char _kafCppTypeToUpper_[256];

#define KAF_TOLOWER(_c) (_kafCppTypeToLower_[KAF_CHARMASK(_c)])
#define KAF_TOUPPER(_c) (_kafCppTypeToUpper_[KAF_CHARMASK(_c)])

