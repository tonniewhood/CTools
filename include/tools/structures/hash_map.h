
#ifndef TOOLS_STRUCTURES_HASH_MAP_H
#define TOOLS_STRUCTURES_HASH_MAP_H

#include <stdbool.h>
#include <stddef.h>

/*
 * Key/value operations. Any function except hash may be NULL to use the default.
 *
 *   size - total bytes the key/value occupies inside a node, INCLUDING sizeof(K)/sizeof(V)
 *          plus any extra inline data (e.g. a string_view's characters).
 *          NULL (or anything smaller) means sizeof(K)/sizeof(V).
 *   cmp  - returns 0 when equal. NULL means memcmp over sizeof(K).
 *   copy - writes the key/value into dst, which has exactly region_size bytes
 *          (the footprint from size). Return false on failure.
 *          NULL means a plain memcpy of sizeof(K)/sizeof(V).
 */
typedef struct {
    size_t (*hash)(const void *key);
    size_t (*size)(const void *key);
    int    (*cmp)(const void *a, const void *b, size_t key_size);   // memcmp-compatible
    bool   (*copy)(void *dst, const void *src, size_t region_size);
} key_ops;

typedef struct {
    size_t (*size)(const void *value);
    bool   (*copy)(void *dst, const void *src, size_t region_size);
} value_ops;

typedef struct {
    struct map_node **buckets;
    size_t            key_size;
    size_t            value_size;
    size_t            capacity;
    size_t            length;
    size_t            max_capacity;
    key_ops           key_ops;
    value_ops         value_ops;
} hash_map;

struct map_entry {
    void *key;
    void *value;
};

struct map_node;

struct map_iter {
    hash_map         *map;
    size_t            bucket;
    struct map_node  *node;
    struct map_entry *entry;
};

typedef enum {
    MAP_GOOD,
    NOT_IN_MAP,
    ALREADY_IN_MAP,
    MAP_OUT_OF_MEMORY,
    MAP_SIZE_EXCEEDS_MAX_CAPACITY,
} MAP_RESULT;

/* Internal functions: Access through macros below */
hash_map        hash_map_pvt_new(size_t size_hint, size_t key_size, size_t value_size, key_ops ko, value_ops vo);
void*           hash_map_pvt_at(hash_map *m, const void *key);
MAP_RESULT      hash_map_pvt_insert(hash_map *m, const void* key, const void* value);
MAP_RESULT      hash_map_pvt_rehash(hash_map *m, size_t new_capacity);
struct map_iter hash_map_pvt_iter_begin(hash_map *m);
void            hash_map_pvt_iter_next(struct map_iter *it);
size_t          hash_map_pvt_size(hash_map *m);
MAP_RESULT      hash_map_pvt_erase(hash_map *m, void *element);
key_ops         hash_map_pvt_get_key_ops(hash_map *m);
void            hash_map_pvt_set_key_ops(hash_map *m, key_ops ko);
value_ops       hash_map_pvt_get_value_ops(hash_map *m);
void            hash_map_pvt_set_value_ops(hash_map *m, value_ops vo);
size_t          hash_map_pvt_get_max_capacity(hash_map *m);
void            hash_map_pvt_set_max_capacity(hash_map *m, size_t max_capacity);
void            hash_map_pvt_free(hash_map *m);

/* Public wrapper macros */
#define map_new(s, K, V, ko, vo) hash_map_pvt_new((s), sizeof(K), sizeof(V), (ko), (vo))
#define map_get(m, T, k)        ((T *)hash_map_pvt_at(&(m), &(k)))   // NULL if k is not in the map
#define map_insert(m, k, v)     hash_map_pvt_insert(&(m), (k), (v))
#define map_iter_begin(m)       hash_map_pvt_iter_begin(&(m))
#define map_iter_next(it)       hash_map_pvt_iter_next(&(it))
#define map_iter_key(it, K)     (*(K *)(it).entry->key)
#define map_iter_value(it, V)   (*(V *)(it).entry->value)
#define map_erase(m, k)         hash_map_pvt_erase(&(m), &(k))
#define map_get_key_ops(m)      hash_map_pvt_get_key_ops(&(m))
#define map_set_key_ops(m, ko)  hash_map_pvt_set_key_ops(&(m), (ko))
#define map_get_value_ops(m)    hash_map_pvt_get_value_ops(&(m))
#define map_set_value_ops(m, vo) hash_map_pvt_set_value_ops(&(m), (vo))
#define map_get_max_cap(m)      hash_map_pvt_get_max_capacity(&(m))
#define map_set_max_cap(m, s)   hash_map_pvt_set_max_capacity(&(m), (s))
#define map_free(m)             hash_map_pvt_free(&(m))

#endif // TOOLS_STRUCTURES_HASH_MAP_H
