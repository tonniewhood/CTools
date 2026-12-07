
#ifndef TOOLS_STRUCTURES_VECTOR_H
#define TOOLS_STRUCTURES_VECTOR_H

#include <stddef.h>

typedef struct {
    void*  data;
    size_t element_size;
    size_t capacity;
    size_t length;
    size_t max_capacity;
} vector;

typedef enum {
    VEC_GOOD,
    VEC_OUT_OF_MEMORY,
    VEC_SIZE_EXCEEDS_MAX_CAPACITY,
} VEC_RESULT;

/* Internal functions: Access through macros below */
vector     vector_pvt_new(size_t element_size);
VEC_RESULT vector_pvt_reseve(vector *v, size_t size);
void*      vector_pvt_at(vector *v, size_t idx);
VEC_RESULT vector_pvt_push(vector *v, const void* element);
VEC_RESULT vector_pvt_block_set(vector *v, const void* value);
size_t     vector_pvt_len(vector *v);
size_t     vector_pvt_size(vector *v);
size_t     vector_pvt_elem_size(vector *v);
void       vector_pvt_set_max_capacity(vector *v, size_t new_max);
void       vector_pvt_free(vector *v);

/* Public wrapper macros */

#define vec_new(T)                  vector_pvt_new(sizeof(T))
#define vec_new_with_size(s)        vector_pvt_new(s)
#define vec_reserve(v, s)           vector_pvt_reseve(&(v), (s))
#define vec_get(v, T, i)            ((T *)vector_pvt_at(&(v), (i)))
#define vec_push(v, T)              vector_pvt_push(&(v), &(T){ sizeof(T) })
#define vec_block_set(v, val)       memset((v).data, (val), (v).element_size * (v).capacity)
#define vec_len(v)                  vector_pvt_len(&(v))
#define vec_size(v)                 vector_pvt_size(&(v))
#define vec_elem_size(v)            vector_pvt_elem_size(&(v))
#define vec_set_max_capacity(v, nm) vector_pvt_set_max_capacity(&(v), (nm))
#define vec_free(v)                 vector_pvt_free(&(v))

#endif // TOOLS_STRUCTURES_VECTOR_H