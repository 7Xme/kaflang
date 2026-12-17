#pragma once

/*
	نسخة كاف
*/

/* قيم */
#define KAF_RELEASE_LEVEL_KAF   0xA
#define KAF_RELEASE_LEVEL_BAA    0xB
#define KAF_RELEASE_LEVEL_FINAL  0xF

/* النسخة كقيمة رقمية */
#define KAF_MAJOR_VERSION        5
#define KAF_MINOR_VERSION        4
#define KAF_EXTRA_VERSION        0
#define KAF_RELEASE_LEVEL        KAF_RELEASE_LEVEL_FINAL

/* النسخة كقيمة نصية */
#define KAF_VERSION              "5.4.0"

/*
	نسخة كاف ك 4-ثمانيات "بايت" رقم ست عشري, مثال: 5.1.0 أ.
	تستخدم هذه للمقارنات العددية, مثال if KAF_VERSION_HEX >= ...:
*/
#define KAF_VERSION_HEX ((KAF_MAJOR_VERSION << 16) |  \
                          (KAF_MINOR_VERSION << 8)  |  \
                          (KAF_EXTRA_VERSION << 4)  |  \
                          (KAF_RELEASE_LEVEL << 0))


