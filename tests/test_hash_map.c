
#include <stdio.h>
#include <string.h>

#include "tools/hash/hash.h"
#include "tools/strings/string_view.h"
#include "tools/structures/hash_map.h"

/* Minimal test harness: CHECK prints the failing line and returns 1 from the test */
#define CHECK(cond)                                                         \
    do {                                                                    \
        if (!(cond)) {                                                      \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            return 1;                                                       \
        }                                                                   \
    } while (0)

/* ---- int keys/values, every op except hash left NULL (defaults) ---- */

static size_t hash_int(const void *k) { return (size_t)(*(const int *)k) * 2654435761u; }

static int test_int_defaults(void) {
    key_ops ko = { .hash = hash_int };
    hash_map m = map_new(0, int, int, ko, (value_ops){0});

    for (int i = 0; i < 1000; i++) {
        int v = i * 10;
        CHECK(map_insert(m, &i, &v) == MAP_GOOD);
    }

    int dup = 5, dup_val = 0;
    CHECK(map_insert(m, &dup, &dup_val) == ALREADY_IN_MAP);

    for (int i = 0; i < 1000; i++) {
        int *v = map_get(m, int, i);
        CHECK(v != NULL && *v == i * 10);
    }

    int missing = 5000;
    CHECK(map_get(m, int, missing) == NULL);

    for (int i = 0; i < 1000; i += 2) CHECK(map_erase(m, i) == MAP_GOOD);
    CHECK(map_erase(m, missing) == NOT_IN_MAP);

    size_t seen = 0;
    for (struct map_iter it = map_iter_begin(m); it.entry != NULL; map_iter_next(it)) seen++;
    CHECK(hash_map_pvt_size(&m) == 500);
    CHECK(seen == 500);

    map_free(m);
    return 0;
}

/* ---- string_view keys stored inline, long double values (16-byte alignment) ---- */

static size_t sv_size(const void *k) { return sizeof(string_view) + ((const string_view *)k)->len; }

static int sv_cmp(const void *a, const void *b, size_t _size) {
    (void)_size;
    const string_view *x = a, *y = b;
    return x->len != y->len ? 1 : memcmp(x->str, y->str, x->len);
}

static bool sv_copy(void *dst, const void *src, size_t region) {
    const string_view *s = src;
    if (region < sizeof(string_view) + s->len) return false;
    char *chars = (char *)dst + sizeof(string_view);
    memcpy(chars, s->str, s->len);
    *(string_view *)dst = (string_view){ .str = chars, .len = s->len };
    return true;
}

static int test_string_view_inline_keys(void) {
    key_ops ko = { .hash = hash_string_view_FNV, .size = sv_size, .cmp = sv_cmp, .copy = sv_copy };
    hash_map m = map_new(0, string_view, long double, ko, (value_ops){0});

    char buf[64];
    for (int i = 0; i < 200; i++) {
        int n = snprintf(buf, sizeof buf, "key-number-%d-with-some-padding", i);
        string_view k = { buf, (size_t)n };
        long double v = i;
        CHECK(map_insert(m, &k, &v) == MAP_GOOD);
    }

    memset(buf, 'X', sizeof buf);   // caller's buffer is gone; the map must own its copies

    for (int i = 0; i < 200; i++) {
        char q[64];
        int n = snprintf(q, sizeof q, "key-number-%d-with-some-padding", i);
        string_view k = { q, (size_t)n };
        long double *v = map_get(m, long double, k);
        CHECK(v != NULL && *v == i);
    }

    map_free(m);
    return 0;
}

int main(void) {
    int failures = 0;
    failures += test_int_defaults();
    failures += test_string_view_inline_keys();

    if (failures == 0) puts("hash_map: all tests passed");
    return failures == 0 ? 0 : 1;
}
