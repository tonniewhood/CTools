
#ifndef TOOLS_HASH_HASH_H
#define TOOLS_HASH_HASH_H

#include <stddef.h>

/* Basic hashing functions, usable as key_ops.hash */
size_t hash_str_FNV(const void *str);
size_t hash_string_view_FNV(const void *psv);

#endif // TOOLS_HASH_HASH_H
