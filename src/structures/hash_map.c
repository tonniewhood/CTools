
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "tools/core/common.h"
#include "tools/structures/hash_map.h"

struct map_node {
    struct map_node *next;
    size_t hash;
    struct map_entry entry;     // entry.key / entry.value point into data[]
    alignas(max_align_t) unsigned char data[];  // key bytes, padding, then value bytes
};

/**
 * @brief gets the offset of the value within a node's data, aligned for any type
 * 
 * @param key_size - the size of the keys in the map
 * 
 * @return the offset of the value from the start of the node's data
 */
static inline size_t node_value_offset(size_t key_size) {
    return align_up(key_size, alignof(max_align_t));
}

/**
 * @brief gets the number of bytes a key occupies inside a node
 *
 * @param m - the map the key belongs to
 * @param key - the key to measure
 *
 * @return the key's footprint, never smaller than the map's key_size
 */
static inline size_t key_footprint(const hash_map *m, const void *key) {
    size_t n = m->key_ops.size ? m->key_ops.size(key) : m->key_size;
    return n < m->key_size ? m->key_size : n;
}

/**
 * @brief gets the number of bytes a value occupies inside a node
 *
 * @param m - the map the value belongs to
 * @param value - the value to measure
 *
 * @return the value's footprint, never smaller than the map's value_size
 */
static inline size_t value_footprint(const hash_map *m, const void *value) {
    size_t n = m->value_ops.size ? m->value_ops.size(value) : m->value_size;
    return n < m->value_size ? m->value_size : n;
}

/**
 * @brief allocates a node, copying the key and value into it
 * 
 * @param m - the map the node belongs to
 * @param key - the key to copy into the node
 * @param value - the value to copy into the node
 * 
 * @return the node created, or NULL if allocation or a copy failed
 */
static struct map_node* new_node(hash_map *m, const void *key, const void *value) {

    size_t key_len = key_footprint(m, key);
    size_t val_len = value_footprint(m, value);
    size_t val_off = node_value_offset(key_len);

    struct map_node *node = malloc(sizeof(*node) + val_off + val_len);
    if (node == NULL) {
        return NULL;
    }

    node->next = NULL;
    node->hash = m->key_ops.hash(key);
    node->entry.key = node->data;
    node->entry.value = node->data + val_off;

    // copy gets the exact region size it may write into; NULL means a plain memcpy
    bool key_ok = m->key_ops.copy
        ? m->key_ops.copy(node->entry.key, key, key_len)
        : (memcpy(node->entry.key, key, m->key_size), true);
    bool value_ok = m->value_ops.copy
        ? m->value_ops.copy(node->entry.value, value, val_len)
        : (memcpy(node->entry.value, value, m->value_size), true);

    if (!key_ok || !value_ok) {
        free(node);
        return NULL;
    }

    return node;
}

/**
 * @brief creates a hash map with no elements
 *
 * @param size_hint - the number of buckets to start with
 * @param key_size - the size of the key type
 * @param value_size - the size of the value type
 * @param ko - the operations used to hash, compare, size, and copy keys
 * @param vo - the operations used to size and copy values
 *
 * @return the hash map created
 */
hash_map hash_map_pvt_new(size_t size_hint, size_t key_size, size_t value_size, key_ops ko, value_ops vo) {

    hash_map map = {
        .buckets = NULL,
        .key_size = key_size,
        .value_size = value_size,
        .capacity = size_hint,
        .length = 0,
        .max_capacity = __SIZE_MAX__,
        .key_ops = ko,
        .value_ops = vo
    };

    // calloc zeroes the array, so every bucket starts out empty (NULL)
    if (size_hint != 0) {
        map.buckets = calloc(size_hint, sizeof(*map.buckets));
        if (map.buckets == NULL) {
            map.capacity = 0;   // allocation failed: start empty, insert will grow it
        }
    }

    return map;
}

/**
 * @brief finds the node holding a key
 *
 * @param m - the map to search
 * @param key - the key to look for
 * @param prev - if not NULL, set to the node before the match (NULL if the match is first in its bucket)
 *
 * @return the node holding the key, or NULL if the key is not in the map
 */
static struct map_node* find_node(hash_map *m, const void *key, struct map_node **prev) {

    if (prev != NULL) *prev = NULL;
    if (m->capacity == 0) return NULL;

    int (*cmp)(const void*, const void*, size_t) = m->key_ops.cmp == NULL ? memcmp : m->key_ops.cmp;
    struct map_node *last = NULL;
    struct map_node *node = m->buckets[m->key_ops.hash(key) % m->capacity];

    while (node != NULL && cmp(node->entry.key, key, m->key_size) != 0) {
        last = node;
        node = node->next;
    }

    if (node != NULL && prev != NULL) *prev = last;
    return node;
}

/**
 * @brief gets the value stored under a key
 *
 * @param m - the map to retrieve the value from
 * @param key - the key to look up
 *
 * @return a pointer to the value stored under the key, or NULL if the key is not in the map
 */
void* hash_map_pvt_at(hash_map *m, const void *key) {

    struct map_node *node = find_node(m, key, NULL);
    return node == NULL ? NULL : node->entry.value;
}

/**
 * @brief inserts the value at the specified key, and rehashes if necessary
 * 
 * @param m - the map to insert into
 * @param key - the key to insert at
 * @param value - the value to insert
 * 
 * @return the result of the operation
 */
MAP_RESULT hash_map_pvt_insert(hash_map *m, const void *key, const void *value) {

    if (find_node(m, key, NULL) != NULL) {
        return ALREADY_IN_MAP;
    }

    // grow when the next element would push the load factor to 1 (also covers capacity == 0)
    if (m->length + 1 >= m->capacity) {
        size_t new_cap = m->capacity < 8 ? 8 : m->capacity * 3 / 2;

        if (new_cap > m->max_capacity) {
            return MAP_SIZE_EXCEEDS_MAX_CAPACITY;
        }

        MAP_RESULT result = hash_map_pvt_rehash(m, new_cap);
        if (result != MAP_GOOD) {
            return result;
        }
    }

    struct map_node *node = new_node(m, key, value);
    if (node == NULL) {
        return MAP_OUT_OF_MEMORY;
    }

    size_t bucket = node->hash % m->capacity;
    node->next = m->buckets[bucket];
    m->buckets[bucket] = node;
    m->length++;

    return MAP_GOOD;
}

/**
 * @brief resizes the map's bucket array and redistributes every node into it
 *
 * @param m - the map to rehash
 * @param new_capacity - the number of buckets to rehash into
 *
 * @return an enum indicating the result of the operation
 */
MAP_RESULT hash_map_pvt_rehash(hash_map *m, size_t new_capacity) {

    struct map_node **new_buckets = calloc(new_capacity, sizeof(struct map_node *));
    if (!new_buckets) return MAP_OUT_OF_MEMORY;

    for (size_t i = 0; i < m->capacity; i++) {
        struct map_node *node = m->buckets[i];
        while (node != NULL) {
            struct map_node *next = node->next;
            size_t new_bucket = node->hash % new_capacity;
            node->next = new_buckets[new_bucket];
            new_buckets[new_bucket] = node;
            node = next;
        }
    }

    free(m->buckets);
    m->buckets = new_buckets;
    m->capacity = new_capacity;
    return MAP_GOOD;
}

/**
 * @brief finds the next active bucket and modifies the iterator to fit
 * 
 * @param iter - the iterator to modify
 * @param bucket - the starting bucket to look at
 */
static void iter_seek_bucket(struct map_iter *iter, size_t bucket) {

    for (; bucket < iter->map->capacity; bucket++) {
        struct map_node *node = iter->map->buckets[bucket];
        if (node != NULL) {
            iter->node = node;
            iter->bucket = bucket;
            iter->entry = &node->entry;
            return;
        }
    }

    iter->bucket = iter->map->max_capacity;
    iter->node = NULL;
    iter->entry = NULL;
}

/**
 * @brief starts the iterator out at the beginning of the map
 *
 * @param m - the map to iterate over
 *
 * @return an iterator to the first entry, with entry == NULL if the map is empty
 */
struct map_iter hash_map_pvt_iter_begin(hash_map *m) {

    struct map_iter iter = { .map = m };
    iter_seek_bucket(&iter, 0);
    return iter;
}

/**
 * @brief gets the value at a specified position, for iterating over the map
 *
 * @param iter - the iterator being used
 */
void hash_map_pvt_iter_next(struct map_iter *iter) {

    if (iter == NULL || iter->node == NULL) return;

    if (iter->node->next == NULL) {
        iter_seek_bucket(iter, iter->bucket + 1);
    } else {
        iter->node = iter->node->next;
        iter->entry = &iter->node->entry;
    }
}

/**
 * @brief returns the number of elements in a map
 *
 * @param m - The map to check the size of
 *
 * @return the number of elements stored in the map
 */
size_t hash_map_pvt_size(hash_map *m) {
    return m->length;
}

/**
 * @brief removes an element from a map
 *
 * @param m - the map to remove the element from
 * @param key - the key of the element to remove
 *
 * @return an enum indicating the result of the operation
 */
MAP_RESULT hash_map_pvt_erase(hash_map *m, void *key) {

    struct map_node *last = NULL;
    struct map_node *node = find_node(m, key, &last);
    if (node == NULL) return NOT_IN_MAP;

    // Match was the first node in its bucket
    if (last == NULL) {
        m->buckets[node->hash % m->capacity] = node->next;
    } else {
        last->next = node->next;
    }
    
    m->length--;
    free(node);
    return MAP_GOOD;

}

/**
 * @brief gets the key operations of a map
 *
 * @param m - The map to get the key operations of
 *
 * @return the operations used to hash, compare, copy, and free keys
 */
key_ops hash_map_pvt_get_key_ops(hash_map *m) {
    return m->key_ops;
}

/**
 * @brief sets the key operations of a map
 *
 * @param m - The map to set the key operations of
 * @param ko - the new operations to use to hash, compare, copy, and free keys
 */
void hash_map_pvt_set_key_ops(hash_map *m, key_ops ko) {
    m->key_ops = ko;
}

/**
 * @brief gets the value operations of a map
 *
 * @param m - The map to get the value operations of
 *
 * @return the operations used to copy and free values
 */
value_ops hash_map_pvt_get_value_ops(hash_map *m) {
    return m->value_ops;
}

/**
 * @brief sets the value operations of a map
 *
 * @param m - The map to set the value operations of
 * @param vo - the new operations to use to copy and free values
 */
void hash_map_pvt_set_value_ops(hash_map *m, value_ops vo) {
    m->value_ops = vo;
}

/**
 * @brief gets the max capacity of a map
 *
 * @param m - The map to get the max capacity of
 *
 * @return the maximum number of elements the map can hold
 */
size_t hash_map_pvt_get_max_capacity(hash_map *m) {
    return m->max_capacity;
}

/**
 * @brief sets the max capacity of a map
 *
 * @param m - The map to set the max capacity of
 * @param max_capacity - the new maximum number of elements the map can hold
 */
void hash_map_pvt_set_max_capacity(hash_map *m, size_t max_capacity) {
    m->max_capacity = max_capacity;
}

/**
 * @brief frees every node and the bucket array of a map, leaving it empty
 *
 * @param m - the map to free
 */
void hash_map_pvt_free(hash_map *m) {

    for (size_t i = 0; i < m->capacity; i++) {
        struct map_node *node = m->buckets[i];
        while (node != NULL) {
            struct map_node *next = node->next;
            free(node);
            node = next;
        }
    }

    free(m->buckets);
    m->buckets = NULL;
    m->capacity = 0;
    m->length = 0;
}
