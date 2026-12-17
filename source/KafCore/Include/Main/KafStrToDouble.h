#pragma once



KAFAPI_FUNC(double) kafOS_stringToDouble(const char*, char**, KafObject*); // 9





KAFAPI_FUNC(char*) kafOS_doubleToString(double, char, KafIntT, KafIntT, KafIntT*); // 15




 // 22
#define KAF_DTSF_SIGN      0x01 /* always add the sign */
#define KAF_DTSF_ADD_DOT_0 0x02 /* if the result is an integer add ".0" */
#define KAF_DTSF_ALT       0x04 /* "alternate" formatting. it's format_code
								  specific */
#define KAF_DTSF_NO_NEG_0  0x08 /* negative zero result is coerced to 0 */

								  /* kafOS_doubleToString's "type", if non-NULL, will be set to one of: */
#define KAF_DTST_FINITE 0
#define KAF_DTST_INFINITE 1
#define KAF_DTST_NAN 2
