
#ifndef TOOLS_STRINGS_STRING_VIEW_H
#define TOOLS_STRINGS_STRING_VIEW_H

#include <stdbool.h>
#include <stddef.h>

typedef struct string_view {
    const char *str;
    size_t len;
} string_view;

string_view from_c_str(const char *c_str);
string_view copy_from_c_str(const char *c_str, const char* buf, size_t buf_len);
void        to_c_str(char* buf, string_view sv);
bool        sv_eql(string_view a, string_view b);
bool        sv_eql_generic(const void *a, const void *b);

#endif // TOOLS_STRINGS_STRING_VIEW_H
