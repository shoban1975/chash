#ifndef CHASH_H
#define CHASH_H

#include <stddef.h>

typedef struct chash chash_t;

/* Construct an empty table. initial_capacity is rounded up to at least 4. */
chash_t *chash_create(size_t initial_capacity);

/* Free the table and all internally-held key copies. Safe to pass NULL. */
void chash_destroy(chash_t *h);

/* Insert (key, value) into the table. If key already exists, the value is
 * overwritten and the table size is unchanged. The key is copied internally;
 * the caller retains ownership of the passed pointer.
 *
 * Returns 1 on success, 0 on allocation failure. */
int chash_insert(chash_t *h, const char *key, int value);

/* Look up key. If found, *out is set to the stored value (when out != NULL)
 * and the function returns 1. Returns 0 if key is not present. */
int chash_lookup(const chash_t *h, const char *key, int *out);

/* Remove key. Returns 1 if removed, 0 if key was not present. */
int chash_remove(chash_t *h, const char *key);

/* Number of live entries in the table. */
size_t chash_size(const chash_t *h);

/* Number of slots in the underlying entries array (grows on insert). */
size_t chash_capacity(const chash_t *h);

#endif /* CHASH_H */
