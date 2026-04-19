# chash

A small open-addressing hash table in C. String keys, integer values. Linear
probing with tombstone slots for deletion. No third-party dependencies, builds
with plain `make`.

## Build

```
make
```

Produces:

- `test_chash` — the assert.h-based test binary
- `chash_demo`  — a tiny CLI that exercises the library

## Test

```
make test
```

Expected on a healthy library:

```
ALL TESTS PASSED (5 / 5)
```

## Public API (`chash.h`)

```c
chash_t *chash_create(size_t initial_capacity);
void     chash_destroy(chash_t *h);

int      chash_insert(chash_t *h, const char *key, int value);
int      chash_lookup(const chash_t *h, const char *key, int *out);
int      chash_remove(chash_t *h, const char *key);

size_t   chash_size(const chash_t *h);
size_t   chash_capacity(const chash_t *h);
```

## License

MIT. See `LICENSE`.
