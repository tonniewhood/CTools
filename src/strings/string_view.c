
#include <string.h>
#include <stdint.h>

#include "tools/strings/string_view.h"


/**
 * @brief creates a string view over a C string
 *
 * @param c_str - the null-terminated string to view
 * @return the string view created
 */
string_view from_c_str(const char *c_str) {
    return (string_view){
        .str = c_str,
        .len = strlen(c_str)
    };
}

/**
 * @brief creates a string view over a C string by copying to a destination buffer
 *
 * @param c_str - the null-terminated string to view
 * @param buf - the buffer to copy into
 * @param buf_len - the size of the buffer
 * @return the string view created
 */
string_view copy_from_c_str(const char *c_str, const char* buf, size_t buf_len) {

    size_t string_len = strlen(c_str);
    size_t len = string_len < buf_len ? string_len : buf_len;
    memcpy(buf, c_str, len);
    return (string_view){
        .str = buf,
        .len = len
    };
}


/**
 * @brief copies a string view into a buffer as a null-terminated C string
 *
 * @param buf - the buffer to copy into; must hold at least sv.len + 1 bytes
 * @param sv - the string view to copy
 */
void to_c_str(char* buf, string_view sv) {
    memcpy(buf, sv.str, sv.len + 1);
    buf[sv.len] = '\0';
}

/**
 * @brief compares two string views for equality
 * 
 * @param a - the first string view
 * @param b - the second string view
 * 
 * @return whether they're equal or not
 */
bool sv_eql(string_view a, string_view b) {
    int same_bytes = memcmp(a.str, b.str, a.len);
    return same_bytes && a.len == b.len;
}

/**
 * @brief compares two string views for equality, but with void* arguments for abstraction
 * 
 * @param a - the first string view
 * @param b - the second string view
 * 
 * @return whether they're equal or not
 */
bool sv_eql(const void *a, const void *b) {
    if (a == NULL || b == NULL) {
        return false;
    }

    return sv_eql(*(string_view *)a, *(string_view *)b);
}
