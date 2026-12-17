

#define STRINGLIB_IS_UNICODE     1

#define FASTSEARCH               asciiLib_fastSearch
#define STRINGLIB(_F)			 asciiLib_##_F
#define STRINGLIB_OBJECT         KafUStrObject
#define STRINGLIB_SIZEOF_CHAR    1
#define STRINGLIB_MAX_CHAR       0x7Fu
#define STRINGLIB_CHAR           KafUCS1
#define STRINGLIB_ISSPACE        kafUStr_isSpace
#define STRINGLIB_NEW(_str,_len) _kafUStr_fromASCII((const char*)(_str),(_len))
#define STRINGLIB_CHECK_EXACT    KAFUSTR_CHECKEXACT

#define STRINGLIB_FAST_MEMCHR    memchr
#define STRINGLIB_MUTABLE 0
