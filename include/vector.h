
#ifndef VECTOR_H
#define VECTOR_H

#include <stddef.h>

typedef struct vector vector;
typedef enum {
    GOOD,
    OUT_OF_MEMORY,
    SIZE_EXCEEDS_MAX_CAPACITY,
} VEC_RESULT;

/** Internal functions: Access through macros below */
vector     vector_pvt_new(size_t element_size);
VEC_RESULT vector_pvt_reseve(vector *v, size_t size);
void*      vector_pvt_at(vector *v, size_t idx);
VEC_RESULT vector_pvt_push(vector *v, const void* element);

/* Public functions */

size_t vec_len(vector *v);
size_t vec_size(vector *v);
size_t vec_elem_size(vector *v);
void   vec_set_max_capacity(vector *v, size_t new_max);
void   vec_free(vector *v);

/* Public wrapper macros */

#define vec_new(T)           vector_pvt_new(sizeof(T));
#define vec_reserve(pv, size) vector_pvt_reseve(pv, size);
#define vec_at(pv, T, idx)    *(T *)vector_pvt_at(pv, idx);
#define vec_push(pv, T)       vector_pvt_push(pv, &(T){ sizeof(T) });

#endif // VECTOR_H