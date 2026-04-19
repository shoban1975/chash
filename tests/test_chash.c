#include "../chash.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_passed = 0;
static int g_total  = 0;

static void run(const char *name, void (*fn)(void)) {
    printf("RUN  %s\n", name);
    g_total++;
    fn();
    g_passed++;
    printf("PASS %s\n", name);
}

/* ------------------------------------------------------------------ */
/* Test 1: a single insert followed by a single lookup must round-trip. */
static void test_basic_insert_lookup(void) {
    chash_t *h = chash_create(8);
    assert(h);
    assert(chash_insert(h, "alpha", 1));
    int v = -1;
    assert(chash_lookup(h, "alpha", &v));
    assert(v == 1);
    assert(chash_size(h) == 1);
    chash_destroy(h);
}

/* Test 2: removing a key must make it not findable, and size must drop. */
static void test_remove_then_lookup(void) {
    chash_t *h = chash_create(8);
    assert(chash_insert(h, "x", 42));
    assert(chash_remove(h, "x"));
    int v = -1;
    assert(!chash_lookup(h, "x", &v));
    assert(chash_size(h) == 0);
    chash_destroy(h);
}

/* Test 3: inserting the same key twice must overwrite, not duplicate.
 * Size stays at 1; lookup returns the latest value. */
static void test_overwrite_existing_key(void) {
    chash_t *h = chash_create(8);
    assert(chash_insert(h, "key", 1));
    assert(chash_insert(h, "key", 2));
    assert(chash_size(h) == 1);
    int v = -1;
    assert(chash_lookup(h, "key", &v));
    assert(v == 2);
    chash_destroy(h);
}

/* Test 4: a moderately full table (load factor below the resize threshold)
 * will see hash collisions in practice. Every inserted key must be findable
 * via lookup, even when the entry was placed away from its natural slot by
 * the probe sequence. */
static void test_collision_lookup(void) {
    /* cap=64, 40 keys => load factor 0.625, no resize triggered. */
    chash_t *h = chash_create(64);
    assert(h);
    char buf[16];
    for (int i = 0; i < 40; i++) {
        snprintf(buf, sizeof buf, "key%02d", i);
        assert(chash_insert(h, buf, i));
    }
    assert(chash_size(h) == 40);
    int v;
    for (int i = 0; i < 40; i++) {
        snprintf(buf, sizeof buf, "key%02d", i);
        v = -1;
        assert(chash_lookup(h, buf, &v));
        assert(v == i);
    }
    chash_destroy(h);
}

/* Test 5: inserting many keys forces several resize cycles. After each
 * resize, every previously-inserted key must still be findable. */
static void test_resize_preserves_all_keys(void) {
    chash_t *h = chash_create(4);
    assert(h);
    char buf[16];
    for (int i = 0; i < 50; i++) {
        snprintf(buf, sizeof buf, "k%d", i);
        assert(chash_insert(h, buf, i));
    }
    assert(chash_size(h) == 50);
    int found = 0;
    int v;
    for (int i = 0; i < 50; i++) {
        snprintf(buf, sizeof buf, "k%d", i);
        v = -1;
        if (chash_lookup(h, buf, &v) && v == i) found++;
    }
    assert(found == 50);
    chash_destroy(h);
}

/* Test 6: when keys collide and are placed past their home slot by the
 * probe sequence, removing a key from earlier in the chain must NOT
 * make the surviving keys past it unreachable. The remove path has to
 * preserve the probe chain so that lookup can still walk past the
 * deleted slot to find later collision entries. */
static void test_remove_preserves_probe_chain(void) {
    /* cap=64 with 40 keys keeps load factor at 0.625 so no resize fires
     * and the probe chains stay stable for the duration of the test. */
    chash_t *h = chash_create(64);
    assert(h);
    char buf[16];
    for (int i = 0; i < 40; i++) {
        snprintf(buf, sizeof buf, "key%02d", i);
        assert(chash_insert(h, buf, i));
    }
    assert(chash_size(h) == 40);
    /* Remove every even-indexed key. With 40 colliding keys in 64 slots,
     * many odd-indexed survivors were placed past one or more even keys
     * via collision. Their lookups must still succeed after removal. */
    for (int i = 0; i < 40; i += 2) {
        snprintf(buf, sizeof buf, "key%02d", i);
        assert(chash_remove(h, buf));
    }
    assert(chash_size(h) == 20);
    int v;
    int survivors_found = 0;
    for (int i = 1; i < 40; i += 2) {
        snprintf(buf, sizeof buf, "key%02d", i);
        v = -1;
        if (chash_lookup(h, buf, &v) && v == i) survivors_found++;
    }
    assert(survivors_found == 20);
    chash_destroy(h);
}

int main(void) {
    run("test_basic_insert_lookup",         test_basic_insert_lookup);
    run("test_remove_then_lookup",          test_remove_then_lookup);
    run("test_overwrite_existing_key",      test_overwrite_existing_key);
    run("test_collision_lookup",            test_collision_lookup);
    run("test_resize_preserves_all_keys",   test_resize_preserves_all_keys);
    run("test_remove_preserves_probe_chain", test_remove_preserves_probe_chain);
    printf("\nALL TESTS PASSED (%d / %d)\n", g_passed, g_total);
    return 0;
}
