#ifndef xmem_header
#define xmem_header 1

#include <inttypes.h>

void* xmalloc(size_t bytes);
void* xcalloc(size_t amount, size_t size);
void* xrealloc(void* pointer, size_t new_size);

#endif
