/* What faad2 needs to know of the radio. In front of each of its files (build.py): whole numbers only, plain AAC (LC) only, and its memory
   from one block of ours. Its large arrays were moved off the stack in third_party/faad2: the radio gives a thread its stack page by page. */
#ifndef MUSIC_PORT_H
#define MUSIC_PORT_H
#include <stddef.h>
#include <stdint.h>
#define HAVE_STDINT_H 1
#define HAVE_STRING_H 1
#define FIXED_POINT 1
#define LC_ONLY_DECODER 1
#define DISABLE_SBR 1
#if defined(_WIN32) && !defined(_WIN32_WCE)
#define _WIN32_WCE 0x700              /* or it takes the radio for a PC with an Intel processor */
#endif
#ifdef _WIN32
#define abs __builtin_abs               /* the radio build has no stdlib */
#endif
#define PACKAGE_VERSION "2.11.4"
void *music_take(size_t n);
void music_give(void *p);
#define malloc music_take
#define free music_give
#endif
