#ifndef umap_header
#define umap_header 1

//Any lines commented out are functions not intended for frontend
//use, and are only placed here for organizational purposes

/*
typedef struct umn;
*/
struct umap;

/*
void rehash_node(umn*, umn** nodes, int size);
void free_node(umap*, umn*);
void grow_umap(umap*);
void rehash_col_sequence(umap*, void* key, int index);
*/

void umap_insert(umap*, void* key, void* data);
void umap_remove(umap*, void* key);
void* umap_find(umap*, void* key);
void* umap_at(umap*, int index);
int umap_size(umap*);

struct umap* baselevel_crt_umap(
	int cap,
	float threshold,
	size_t(*hash)(void*, size_t),
	void(*key_free)(void*),
	void(*data_free)(void*),
	int(*key_cmp)(const void*, const void*)
);

/*
int default_cmp(const void*, const void*);
*/

//Relies on base free() for key and data freeing
//As well as standard memcmp for key comparison.
//To override these functions, create a umap with
//baselevel_crt_umap()
umap* create_umap_default(
	int cap,
	float threshold,
	size_t(*hash)(void*)
);

void destroy_umap(umap*);

#endif
