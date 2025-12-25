#ifndef __SPEECH_MEMORY_H__
#define __SPEECH_MEMORY_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdlib.h>

void *speech_malloc(size_t size);
void speech_free(void *p);
void *speech_calloc(size_t nmemb, size_t size);
void *speech_realloc(void *ptr, size_t size);

#ifdef __cplusplus
}
#endif

#endif
