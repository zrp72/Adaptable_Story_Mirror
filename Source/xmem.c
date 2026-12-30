#include "xmem.h"

#include <stdlib.h>
#include <stdio.h>

void*
xmalloc(size_t bytes){
	void* m = malloc(bytes);
	if(m == NULL){
		fprintf(stderr, "Out of memory!\n");
		exit(1);
	}
	return m;
}

void*
xcalloc(size_t amount, size_t size){
	void* m = calloc(amount, size);
	if(m == NULL){
		fprintf(stderr, "Out of memory!\n");
		exit(1);
	}
	return m;
}

void*
xrealloc(void* p, size_t new_size){
	void* n = realloc(p, new_size);
	if(n == NULL){
		fprintf(stderr, "Out of memory!\n");
		exit(1);
	}
	return n;
}

