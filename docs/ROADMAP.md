# tools — Roadmap

A personal C toolkit, built up while working through Protohackers and meant to be
reused in other projects. This roadmap lists what each module should contain, what to
fix in what already exists, and the order that keeps each step unblocked.

Tick boxes as you go. "Gotchas" are the things that are easy to get wrong.

---

## Conventions

- **Layout:** headers in `include/tools/<module>/`, sources in `src/<module>/`, tests in `tests/`.
- **Includes:** always `#include "tools/<module>/<header>.h"`. The `tools/` prefix keeps
  your headers from clashing with system ones (`math.h`, `string.h`, ...).
- **Header guards:** `TOOLS_<MODULE>_<HEADER>_H`.
- **API style:** real functions are `<type>_pvt_<op>`; the public API is the macro layer
  (`vec_*`, `map_*`, ...). Result enums are prefixed per module (`VEC_GOOD`, `MAP_GOOD`, ...).
- **Docs:** doxygen comment on every function (`@brief`, `@param name - ...`, `@return`).
- **Tests:** every module gets `tests/test_<module>.c`, registered with
  `tools_add_test(<module>)` in `tests/CMakeLists.txt`. Run them with `ctest --output-on-failure`
  from the build directory.
- **Done means:** implemented, documented, tested, and the test passes under
  `-fsanitize=address,undefined`.

---

## Status

| Module | Contents | Status |
|---|---|---|
| `core` | `common.h` | Started: `align_up`, `ARRAY_LEN` |
| `hash` | `hash.h` | FNV for C strings and string views (see notes) |
| `structures` | `vector.h`, `hash_map.h` | hash_map working and tested; vector has known bugs |
| `strings` | `string_view.h` | Written but doesn't compile; not in the build yet |
| `alloc` | allocator interface, arena, pool | Not started |
| `parsers` | number, JSON | Not started |
| `io` | line reader, send helpers | Not started |
| `math` | primes, checked arithmetic, bits | Not started |

## Suggested order

1. Fix `strings/string_view` and `structures/vector` (everything else builds on them)
2. `alloc/arena`
3. `strings/strbuf`
4. `parsers/number`
5. `parsers/json` (decoder, then encoder)
6. `io/line_reader`
7. `math/primes`
8. **Milestone:** Protohackers Prime Time (problem 1) uses all of the above
9. `alloc/allocator` interface, then retrofit `vector` and `hash_map` to use it

---

## core — `tools/core/`

Small, dependency-free pieces every other module may use.

- [x] `align_up(n, align)`
- [x] `ARRAY_LEN(a)`
- [ ] `MIN` / `MAX` (or `static inline` functions per type, to avoid double evaluation)
- [ ] Decide on a shared result/error convention (keep per-module enums, or a common `tools_result`)
- [ ] `TOOLS_ASSERT(cond, msg)`: an assert that prints a message, and optionally stays on in release builds
- [ ] `static_assert` the assumptions you rely on (e.g. `alignof(max_align_t)` is a power of two)

---

## hash — `tools/hash/`

- [x] `hash_str_FNV`, `hash_string_view_FNV`
- [ ] Use the 64-bit FNV-1a constants. `size_t` is 64-bit, but the current code uses the
      32-bit offset/prime: offset basis `14695981039346656037`, prime `1099511628211`.
      The extra `0xDEADBEEF` seed isn't part of FNV. Fine to keep, but know it's nonstandard.
- [ ] `hash_bytes(ptr, len)` as the general primitive; the others call it
- [ ] `hash_combine(h1, h2)` for hashing struct keys made of several fields
- [ ] Tests: known-answer vectors for FNV-1a ("", "a", "foobar")

---

## structures — `tools/structures/`

### vector

Known bugs (fix these first):

- [ ] `vector_pvt_push` never increments `length`
- [ ] Growth gets stuck at capacity 0 (`0 * 3 / 2 == 0`) and 1 (`1 * 3 / 2 == 1`). Use a minimum (e.g. 8)
- [ ] `v->data + ...` is arithmetic on `void *` (a GNU extension). Cast to `char *` first
- [ ] `vec_push(v, T)` pushes a new `T` holding `sizeof(T)`. It should be `vec_push(v, T, val)` → `&(T){ (val) }`
- [ ] `vector_pvt_block_set` is declared but never defined (the macro uses `memset` directly)
- [ ] `vector_pvt_reseve` is misspelled. Rename it to `reserve` (and update the macro)

Then:

- [ ] `vec_pop`, `vec_clear`, `vec_insert(i)`, `vec_remove(i)` / `vec_swap_remove(i)`
- [ ] `vec_get_checked` returning NULL out of range (alongside the asserting `vec_get`)
- [ ] `vec_free` leaves the vector reusable (data = NULL, length = capacity = 0)
- [ ] Tests, including growth from capacity 0 and alignment of the returned elements

### hash_map

- [x] Separate chaining, nodes with inline key/value data, rehash, iterator, erase, free
- [x] `key_ops` / `value_ops` with NULL defaults; `map_get` returns NULL on a miss
- [ ] Ship ready-made ops: `SV_KEY_OPS` (move `sv_size`/`sv_cmp`/`sv_copy` out of the test)
      and `CSTR_KEY_OPS`
- [ ] `map_insert_or_assign` (Python-dict `d[k] = v` semantics)
- [ ] `free` hooks in `key_ops` / `value_ops`, called on erase and `map_free` (only needed
      for keys or values that own memory outside the node)
- [ ] Gotcha: the `cmp` default (`memcmp`) is unreliable for struct keys with padding bytes.
      Document it, or zero struct keys before use
- [ ] Later: allocator support (see `alloc/allocator`)

---

## strings — `tools/strings/`

### string_view

Known bugs (it doesn't compile, so it's commented out of `CMakeLists.txt`):

- [ ] `sv_eql` is defined twice. The `const void *` version should be `sv_eql_generic`
- [ ] `sv_eql` logic: `memcmp` returns **0** when equal, so `same_bytes && ...` is inverted
- [ ] `sv_eql` calls `memcmp` over `a.len` before checking lengths, which reads past the
      shorter string. Compare lengths first
- [ ] `copy_from_c_str` writes into `const char *buf`. Make it `char *`
- [ ] `to_c_str` copies `sv.len + 1` bytes from the view, which reads one byte past it.
      Copy `sv.len`, then write the `'\0'`
- [ ] Re-add `src/strings/string_view.c` to `tools/CMakeLists.txt`, plus a test

Then the parsing helpers:

- [ ] `sv_from_buf(ptr, len)`, `sv_slice(sv, start, len)`
- [ ] `sv_trim`, `sv_trim_left`, `sv_trim_right`
- [ ] `sv_starts_with`, `sv_ends_with`, `sv_find_char`, `sv_find`
- [ ] `sv_split_once(sv, delim, &head, &tail)`: the workhorse for line and token parsing
- [ ] `SV_FMT` / `SV_ARG(sv)` macros for printing: `printf("%.*s", (int)sv.len, sv.str)`

### strbuf (growable byte buffer / string builder)

Needed by the JSON decoder (to decode escapes) and the encoder (to build output).

- [ ] `strbuf_append(sb, ptr, len)`, `strbuf_append_sv`, `strbuf_append_char`
- [ ] `strbuf_appendf(sb, fmt, ...)` using `vsnprintf` (call it once to measure, then grow, then write)
- [ ] `strbuf_view(sb)` returns a `string_view` of the contents
- [ ] Optional: allocate from an arena

### utf8

- [ ] `utf8_encode(codepoint, out[4])` returns the number of bytes (JSON `\uXXXX` needs it)
- [ ] `utf8_validate(sv)`
- [ ] Gotcha: reject surrogate code points (U+D800–U+DFFF) and overlong encodings

---

## alloc — `tools/alloc/`

### arena (bump allocator)

- [ ] `arena_new(block_size)`, `arena_alloc(a, size, align)`, `arena_reset(a)`, `arena_free(a)`
- [ ] Blocks are a header plus a flexible array member (same trick as `map_node`), chained
      as a linked list
- [ ] When a block is full, chain a **new** block. Never `realloc` one, because that moves it and
      invalidates every pointer already handed out
- [ ] Requests bigger than `block_size` get their own block
- [ ] `arena_new_obj(a, T)` and `arena_new_array(a, T, n)` macros using `alignof(T)`
- [ ] `arena_reset` keeps the blocks for reuse: one arena per connection, reset after each message
- [ ] Gotcha: check `size * n` for overflow in `arena_new_array`
- [ ] Tests: alignment of every returned pointer, large allocations, reset then reuse

### pool (fixed-size slots)

- [ ] Slots of one size; the free list is threaded through the free slots themselves
- [ ] `pool_alloc` and `pool_free` are both O(1)
- [ ] Good fit: connection slots, list/tree nodes

### allocator interface

- [ ] `allocator { alloc, free, ctx }`, plus wrappers for `malloc` and for an arena
- [ ] Retrofit `vector` and `hash_map` to take an `allocator *` (NULL = malloc)

---

## parsers — `tools/parsers/`

### number

- [ ] `parse_i64(sv, &out)` and `parse_u64(sv, &out)`, with overflow detection
- [ ] `parse_f64(sv, &out)`. Gotcha: `strtod` needs a NUL-terminated string. Copy the number
      into a small stack buffer first, or write your own parser
- [ ] Report the number's form: integer vs. has a fraction/exponent (`7` vs `7.0` vs `7e0`)
- [ ] Reject what JSON rejects: leading `+`, leading zeros (`01`), `.5`, `5.`, `NaN`, `Infinity`

### json

Representation: tagged union `json_value`; objects are arrays of `{ key, value }` pairs;
all memory comes from one arena.

- [ ] `json_value` / `json_member` types:
      ```c
      typedef enum { JSON_NULL, JSON_BOOL, JSON_NUMBER, JSON_STRING, JSON_ARRAY, JSON_OBJECT } json_type;
      typedef struct json_value json_value;
      typedef struct json_member json_member;
      struct json_value {
          json_type type;
          union {
              bool boolean;
              struct { double value; string_view text; } number;
              string_view string;
              struct { json_value  *items;   size_t len; } array;
              struct { json_member *members; size_t len; } object;
          };
      };
      struct json_member { string_view key; json_value value; };
      ```
- [ ] Recursive-descent decoder over `string_view` input; no separate lexer needed
- [ ] **Depth limit** (64–256). The input comes from the network: `[[[[...` must not overflow the stack
- [ ] Errors: a status code plus the byte offset of the failure
- [ ] Strings: escapes `\" \\ \/ \b \f \n \r \t \uXXXX`, including **surrogate pairs**,
      decoded to UTF-8 in the arena. A string without escapes can stay a view into the input
- [ ] Reject: trailing commas, control characters inside strings, trailing data after the top-level value
- [ ] Numbers: keep both the `double` and the raw text (Prime Time needs to tell integers apart)
- [ ] Accessors: `json_get(obj, "key")`, `json_at(arr, i)`, typed getters that check the tag
- [ ] Encoder: `json_write(strbuf *, const json_value *)` with proper string escaping
- [ ] Tests: the JSONTestSuite cases (y_/n_ files) are a good source of valid and invalid inputs

---

## io — `tools/io/`

### line_reader (framing for newline-delimited protocols)

- [ ] A per-connection buffer: append each `recv` result, hand out complete lines as
      `string_view`s, keep any partial line for the next read
- [ ] Handle the 0-, 1-, and many-lines-per-`recv` cases, and a line split across reads
- [ ] **Maximum line length.** A client that never sends `\n` must not use unbounded memory
- [ ] Compact the buffer (move leftover bytes to the front) instead of growing it forever
- [ ] Tests: feed it data in randomly sized chunks and check the lines come out identical

### send helpers

- [ ] `send_all(fd, ptr, len)`: loops on partial sends, uses `MSG_NOSIGNAL`
- [ ] `send_sv`, `send_strbuf`

---

## math — `tools/math/`

- [ ] `primes.h`: `is_prime_u64` using deterministic Miller–Rabin
      (bases 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37 cover all 64-bit numbers).
      Gotcha: use `unsigned __int128` for the modular multiply to avoid overflow
- [ ] `checked.h`: wrap C23 `<stdckdint.h>` (`ckd_add`, `ckd_mul`, ...) or
      `__builtin_*_overflow`
- [ ] `bits.h`: `is_pow2`, `next_pow2`, `popcount`, `clz` / `ctz` wrappers
- [ ] Later: endian helpers (`read_be16/32/64`, `write_be*`). Most Protohackers problems
      after Prime Time are binary protocols

---

## Future work

Ideas that make the library useful beyond this project. None are needed for Protohackers
problems 0–1; pick them up as projects need them.

### Structures
- [ ] Ring buffer / deque: ideal for network receive and send queues
- [ ] Binary heap / priority queue: timers, scheduling, Dijkstra
- [ ] Intrusive doubly linked list (`container_of` style): no allocation per node
- [ ] Bitset: flags, allocation maps, sieves
- [ ] Ordered map (red-black tree or B-tree): sorted iteration and range queries
- [ ] String interning table: deduplicate strings, compare by pointer
- [ ] LRU cache (hash map + intrusive list)
- [ ] Small-buffer-optimized vector: first N elements inline, no allocation

### Allocators
- [ ] Scratch/stack allocator with save/restore markers
- [ ] `mmap`-backed arena: reserve a large virtual range, commit pages as needed; never moves
- [ ] Your own free-list `malloc` (chunk headers, bins, coalescing) as a learning exercise
- [ ] Debug allocator: leak tracking, guard bytes, poison-on-free

### IO and networking
- [ ] TCP helpers: `tcp_listen(port)`, `tcp_connect(host, port)` that handle the
      `getaddrinfo` boilerplate and dual-stack IPv4/IPv6
- [ ] `epoll` event loop with non-blocking sockets (the alternative to thread-per-connection)
- [ ] Buffered reader/writer over any fd
- [ ] Binary protocol reader/writer: bounds-checked `read_u8/u16/u32` (big-endian), length-prefixed strings
- [ ] File helpers: `read_entire_file` into an arena, `mmap` a file as a `string_view`
- [ ] Path helpers: join, basename, extension

### Concurrency
- [ ] Thread pool with a work queue
- [ ] Single-producer/single-consumer lock-free ring buffer
- [ ] Channel (blocking queue built on mutex + condvar)

### Parsers and encoders
- [ ] Command-line argument parser
- [ ] INI / simple config files
- [ ] CSV with quoting
- [ ] base64 and hex encode/decode
- [ ] Varint / LEB128

### Utilities
- [ ] Logging with levels, timestamps and thread IDs; compiled out below a set level
- [ ] Monotonic clock and timers (`clock_gettime(CLOCK_MONOTONIC)`)
- [ ] PRNG (PCG or xoshiro256**): seedable and reproducible, unlike `rand()`
- [ ] Generic sort and binary search that take a comparator (or macro-generated per type)

### Testing and quality
- [ ] Move `CHECK` out of `test_hash_map.c` into a tiny shared test header
      (`tests/test.h`), with per-test names and a pass/fail summary
- [ ] A `sanitize` CMake preset (`-fsanitize=address,undefined`) used for test runs
- [ ] Fuzzing with libFuzzer (`clang -fsanitize=fuzzer`) for the JSON parser, number parser
      and line reader. Parsers of untrusted input are exactly what fuzzing finds bugs in
- [ ] Doxygen config so `doxygen` turns the existing comments into browsable docs

### Packaging (using the library in other projects)
- [ ] Decide on static vs. shared. Static is simpler to carry around; no runtime loader paths
- [ ] Make `tools/` its own git repository; pull it into projects with `git submodule` or
      CMake `FetchContent`
- [ ] `install()` rules plus an exported CMake package, so other projects can use
      `find_package(tools)` and `target_link_libraries(app tools::tools)`
- [ ] Version number in a header (`TOOLS_VERSION_MAJOR`, ...) and a changelog
- [ ] A short README per module: purpose, example, gotchas
