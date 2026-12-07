
#include <stdint.h>

#include "tools/hash/hash.h"
#include "tools/strings/string_view.h"

/**
 * @brief hashes a null-terminated string
 *
 * @param str - the string to hash
 *
 * @return the hash of the string
 * 
 * @cite See: https://github.com/aappleby/smhasher/blob/master/src/Hashes.cpp
 */
size_t hash_str_FNV(const void* str) {

    // seed the hash
    size_t hash = 0xDEADBEEFUL;
    hash ^= 2166136261UL;
    const uint8_t *data = (const uint8_t *)str;
    for (size_t i = 0; data[i] != '\0'; i++) {
        hash ^= data[i];
        hash *= 16777619;
    }

    return hash;
}

/**
 * @brief hashes a string view
 *
 * @param sv - the string view to hash
 * 
 * @return the hash of the string view
 * 
 * @cite See: https://github.com/aappleby/smhasher/blob/master/src/Hashes.cpp
 */
size_t hash_string_view_FNV(const void *psv) {
    
    const string_view *sv = psv;

    // seed the hash
    size_t hash = 0xDEADBEEFUL;
    hash ^= 2166136261UL;
    const uint8_t *data = (const uint8_t *)sv->str;
    for (size_t i = 0; i < sv->len; i++) {
        hash ^= data[i];
        hash *= 16777619;
    }

    return hash;
}
