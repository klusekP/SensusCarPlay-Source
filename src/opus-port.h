/* What libopus needs to know of the radio. In front of each of its files (build.py): whole numbers only, no memory of the system's, and its
   large arrays in one block of ours instead of the stack: the radio gives a thread its stack page by page, and only in order. */
#ifndef OPUS_PORT_H
#define OPUS_PORT_H
#include <stddef.h>
#define OPUS_BUILD 1
#define FIXED_POINT 1
#define DISABLE_FLOAT_API 1
#define NONTHREADSAFE_PSEUDOSTACK 1
#define OVERRIDE_OPUS_ALLOC 1
#define OVERRIDE_OPUS_FREE 1
#define OVERRIDE_OPUS_REALLOC 1
#define OVERRIDE_OPUS_ALLOC_SCRATCH 1
#ifdef _WIN32
#define abs __builtin_abs            /* the radio build has no stdlib */
#endif
#define PACKAGE_VERSION "1.5.2"
void *opus_alloc(size_t n);
void *opus_realloc(void *p, size_t n);
void *opus_alloc_scratch(size_t n);
void opus_free(void *p);
#endif
