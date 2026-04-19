#define _POSIX_C_SOURCE 200809L

#include "chash.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Sentinel for deleted slots (tombstone). */
#define TOMB ((char *)-1)

/* FNV-1a 64-bit hash. */
static size_t fnv1a(const char *s) {
    size_t h = 1469598103934665603ULL;
    while (*s) {
        h ^= (unsigned char)(*s++);
        h *= 1099511628211ULL;
    }
    return h;
}

struct chash {
    char  **keys;
    int    *values;
    size_t  size;
    size_t  cap;
};

static int chash_resize(chash_t *h, size_t new_cap);

chash_t *chash_create(size_t initial_capacity) {
    if (initial_capacity < 4) initial_capacity = 4;
    chash_t *h = calloc(1, sizeof *h);
    if (!h) return NULL;
    h->keys   = calloc(initial_capacity, sizeof *h->keys);
    h->values = calloc(initial_capacity, sizeof *h->values);
    if (!h->keys || !h->values) {
        free(h->keys);
        free(h->values);
        free(h);
        return NULL;
    }
    h->cap  = initial_capacity;
    h->size = 0;
    return h;
}

void chash_destroy(chash_t *h) {
    if (!h) return;
    for (size_t i = 0; i < h->cap; i++) {
        if (h->keys[i] && h->keys[i] != TOMB) {
            free(h->keys[i]);
        }
    }
    free(h->keys);
    free(h->values);
    free(h);
}

int chash_insert(chash_t *h, const char *key, int value) {
    if (!h || !key) return 0;

    /* Resize when the next insert would push load factor above 0.75. */
    if ((h->size + 1) * 4 > h->cap * 3) {
        if (!chash_resize(h, h->cap * 2)) return 0;
    }

    size_t start = fnv1a(key) % h->cap;
    for (size_t i = 0; i < h->cap; i++) {
        size_t idx = (start + i) % h->cap;
        if (h->keys[idx] == NULL || h->keys[idx] == TOMB) {
            char *dup = strdup(key);
            if (!dup) return 0;
            h->keys[idx]   = dup;
            h->values[idx] = value;
            h->size++;
            return 1;
        }
        /* Slot is occupied; keep probing. */
    }
    return 0;
}

int chash_lookup(const chash_t *h, const char *key, int *out) {
    if (!h || !key) return 0;
    size_t start = fnv1a(key) % h->cap;
    for (size_t i = 0; i < h->cap; i++) {
        size_t idx = (start + h->cap - i) % h->cap;
        if (h->keys[idx] == NULL) return 0;
        if (h->keys[idx] != TOMB && strcmp(h->keys[idx], key) == 0) {
            if (out) *out = h->values[idx];
            return 1;
        }
    }
    return 0;
}

int chash_remove(chash_t *h, const char *key) {
    if (!h || !key) return 0;
    size_t start = fnv1a(key) % h->cap;
    for (size_t i = 0; i < h->cap; i++) {
        size_t idx = (start + i) % h->cap;
        if (h->keys[idx] == NULL) return 0;
        if (h->keys[idx] != TOMB && strcmp(h->keys[idx], key) == 0) {
            free(h->keys[idx]);
            h->keys[idx] = NULL;
            h->size--;
            return 1;
        }
    }
    return 0;
}

size_t chash_size(const chash_t *h) {
    return h ? h->size : 0;
}

size_t chash_capacity(const chash_t *h) {
    return h ? h->cap : 0;
}

static int chash_resize(chash_t *h, size_t new_cap) {
    char **new_keys   = calloc(new_cap, sizeof *new_keys);
    int   *new_values = calloc(new_cap, sizeof *new_values);
    if (!new_keys || !new_values) {
        free(new_keys);
        free(new_values);
        return 0;
    }
    for (size_t i = 0; i < h->cap; i++) {
        if (h->keys[i] && h->keys[i] != TOMB) {
            size_t s = fnv1a(h->keys[i]) % new_cap;
            for (size_t j = 0; j < new_cap; j++) {
                size_t idx = (s + j) % new_cap;
                if (new_keys[idx] == NULL) {
                    new_keys[idx]   = h->keys[i];
                    new_values[idx] = h->values[i];
                    break;
                }
            }
        }
    }
    free(h->keys);
    free(h->values);
    h->keys   = new_keys;
    h->values = new_values;
    h->cap    = new_cap;
    return 1;
}
