
#include <stdlib.h>
#include <string.h>

#include "include/vector.h"

struct vector {
    void *data;
    size_t element_size;
    size_t capacity;
    size_t length;
    size_t max_capacity;
};


 /**
 * @brief creates a vector with a size of 0
 * 
 * @param T - the type to be used
 * 
 * @return the vector created
 */
vector  vector_pvt_new(size_t element_size) {
    return (vector){
        .data = NULL,
        .element_size = element_size,
        .capacity = 0,
        .length = 0,
        .max_capacity = __SIZE_MAX__ / element_size
    };
}

/**
 * @brief reserves memory to store a specified number of elements
 * 
 * @param v - The vector to reserve memory of
 * @param num_elements - The number of elments to allocate for
 * 
 * @return and enum indicating the result of the operation
 */
VEC_RESULT vector_pvt_reseve(vector *v, size_t size) {
    if (v->capacity >= size) {
        return GOOD;
    }

    if (size > v->max_capacity) {
        return SIZE_EXCEEDS_MAX_CAPACITY;
    }

    void *new_data = realloc(v->data, size * v->element_size);
    if (new_data == NULL) {
        return OUT_OF_MEMORY;
    }

    v->data = new_data;
    return GOOD;
}

/**
 * @brief pushes a new element onto the vector
 * 
 * @param T - the element to push
 * 
 * @return an enum indicating the result of the operation
 */
VEC_RESULT vector_pvt_push(vector *v, const void* element) {

    if (v->length + 1 > v->capacity) {
        size_t new_capacity = (v->capacity * 3) >> 1; // Multiply by 1.5 or 3/2
        if (new_capacity > v->max_capacity) {
            return SIZE_EXCEEDS_MAX_CAPACITY;
        }

        void *temp = realloc(v->data, new_capacity * v->element_size);
        if (temp == NULL) {
            return OUT_OF_MEMORY;
        }

        v->capacity = new_capacity;
        v->data = temp;
    }

    void *dst = v->data + v->length * v->element_size;
    memcpy(dst, element, v->element_size);
    return GOOD;
}

/**
 * @brief gets the element at a specified index
 * 
 * @param v - the vector to retrieve memory from
 * @param T - the type of element to retrieve
 * @param idx - the index to retrive the element at 
 * 
 * @return the specified element
 */
void* vector_pvt_at(vector *v, size_t idx) {
    return v->data + idx * v->element_size;
}

/**
 * @brief returns the length of a vector
 * 
 * @param v - The vector to check the length of
 * 
 * @return the length of active elements in the vector
 */
size_t vec_len(vector *v) {
    return v->length;
}

/**
 * @brief returns the size of a vector in bytes
 * 
 * @param v - The vector to check the size of
 * 
 * @return the size of active elements in the vector in bytes
 */
size_t vec_size(vector *v) {
    return v->length * v->element_size;
}

/**
 * @brief returns the size of elements in a vector
 * 
 * @param v - The vector to check the element size of
 * 
 * @return the size of elements in the vector
 */
size_t vec_elem_size(vector *v) {
    return v->element_size;
}

/**
 * @brief sets the max capacity of a vector
 * 
 * @param v - The vector to set the max capacity of
 */
void vec_set_max_capacity(vector *v, size_t new_max) {
    v->max_capacity = new_max;
}

/**
 * @brief frees the memory of some vector
 * 
 * @param v - The vector to check the length of
 */
void vec_free(vector *v) {
    free(v->data);
}