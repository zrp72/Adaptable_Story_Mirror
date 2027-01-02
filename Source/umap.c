#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "xmem.h"

typedef struct umn {
	void* key;
	void* value;
} umn;

struct umap {
	umn** nodes;
	int cap;
	int hash_count;
	float grow_threshold;

	size_t(*hashfunc)(void*, size_t);
	void(*free_key)(void*);
	void(*free_data)(void*);
	int(*key_comp)(const void*, const void*);
};

void
rehash_node(umn* node, size_t(*hashfunc)(void*, size_t),
	umn** nodes, int size
){
	int index = hashfunc(node->key, size);
	while(nodes[index] != NULL){
		index += 1;
	}
	nodes[index] = node;
}

void
free_node(struct umap* umap, umn* n){
	umap->free_key(n->key);
	umap->free_data(n->value);
	free(n);
	n = NULL;
}

void
grow_umap(struct umap* umap){
	int new_size = umap->cap*2;
	umn** new_nodes = xcalloc(new_size, sizeof(umn*));

	for(int b = 0; b < umap->cap; b++){
		if( NULL != umap->nodes[b] ){
			rehash_node(umap->nodes[b], umap->hashfunc, new_nodes, new_size);
		}
	}
			
	free(umap->nodes);
	umap->nodes = new_nodes;
	umap->cap = new_size;
}

void
rehash_col_sequence(struct umap* umap, void* key, int i){
	int hash = umap->hashfunc(key, umap->cap);
	int a = i;
	while(++i < umap->cap){
		if(umap->nodes[i] == NULL){
			return;
		} else if ( hash != umap->hashfunc(umap->nodes[i]->key, umap->cap) ){
			continue;
		}
		umap->nodes[a] = umap->nodes[i];
		umap->nodes[i] = NULL;
		a = i;
	}
}

void
umap_insert(struct umap* umap, void* key, void* data){

	int i = umap->hashfunc(key, umap->cap);
	while(umap->nodes[i] != NULL){
		if( 0 == umap->key_comp(key, umap->nodes[i]->key) ){
			fprintf(stderr, "Key already used in umap.\n");
		}
		i += 1;
	}
	
	umn* new_node = xmalloc(sizeof(*new_node));

	new_node->key = key;
	new_node->value = data;

	umap->nodes[i] = new_node;
}

void
umap_remove(struct umap* umap, void* key){
	int i = umap->hashfunc(key, umap->cap);
	while( 0 != umap->key_comp(key, umap->nodes[i]->key) ){
		if( ++i >= umap->cap || umap->nodes[i] == NULL ){
			return;
		}
	}
	free_node(umap, umap->nodes[i]);
	rehash_col_sequence(umap, key, i);
}		

void*
umap_find(struct umap* umap, void* key){
	int i = umap->hashfunc(key, umap->cap);
	if(umap->nodes[i] == NULL){
		return NULL;
	}
	while( 0 != umap->key_comp(key, umap->nodes[i]->key) ){
		if(++i >= umap->cap || umap->nodes[i] == NULL){
			return NULL;
		}
	}
	return umap->nodes[i]->value;
}

void*
umap_at(struct umap* umap, int i){
	return umap->nodes[i]->value;
}

struct umap*
baselevel_crt_umap(
	int cap,
	float threshold,
	size_t(*hash)(void*, size_t),
	void(*key_free)(void*),
	void(*data_free)(void*),
	int(*key_cmp)(const void*, const void*)
){
	struct umap* umap = xcalloc(1, sizeof(umap));
	umap->cap = cap;
	umap->grow_threshold = threshold;

	umap->hashfunc = hash;
	umap->free_key = key_free;
	umap->free_data = data_free;
	umap->key_comp = key_cmp;

	umap->nodes = xcalloc(cap, sizeof(umn*));

	return umap;
}

int
umap_size(struct umap* um){
	return um->hash_count;
}

int
default_cmp(const void* p1, const void* p2){
	return memcmp(p1, p2, sizeof(*p1));
}

struct umap*
create_umap_default(
	int cap,
	float threshold,
	size_t(*hash)(void*, size_t)
){
	return baselevel_crt_umap(
		cap,
		threshold,
		hash,
		free,
		free,
		default_cmp
	);
}

void
destroy_umap(struct umap* umap){
	for(int b = 0; b < umap->cap; b++){
		if(umap->nodes[b] != NULL){
			free_node(umap, umap->nodes[b]);
		}
	}
	free(umap->nodes);
	free(umap);
}

