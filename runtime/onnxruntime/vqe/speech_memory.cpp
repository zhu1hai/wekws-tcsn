#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <vqe/inc/speech_memory.h>


void *speech_malloc(size_t size)
{
	return malloc(size);
}

void speech_free(void *p)
{
	if (p) {
        free(p);
        p = NULL;
    }
}

void *speech_calloc(size_t nmemb, size_t size)
{
	void *ptr = malloc(nmemb * size);

	if (ptr) {
		memset(ptr, 0, nmemb * size);
	}

	return ptr;
}

void *speech_realloc(void *ptr, size_t size)
{
	return realloc(ptr, size);
}
