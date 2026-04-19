#include "chash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Tiny CLI demo: read "set key value" / "get key" / "del key" lines from
 * stdin and print the result. Exits on EOF or malformed input. */
int main(void) {
    chash_t *h = chash_create(8);
    if (!h) {
        fprintf(stderr, "chash_create failed\n");
        return 1;
    }
    char line[256];
    while (fgets(line, sizeof line, stdin)) {
        char op[8], key[128];
        int  value;
        if (sscanf(line, "%7s %127s %d", op, key, &value) == 3 &&
            strcmp(op, "set") == 0) {
            chash_insert(h, key, value);
            printf("OK\n");
        } else if (sscanf(line, "%7s %127s", op, key) == 2 &&
                   strcmp(op, "get") == 0) {
            int v;
            if (chash_lookup(h, key, &v)) printf("%d\n", v);
            else                          printf("NIL\n");
        } else if (sscanf(line, "%7s %127s", op, key) == 2 &&
                   strcmp(op, "del") == 0) {
            printf(chash_remove(h, key) ? "OK\n" : "NIL\n");
        } else {
            printf("ERR\n");
        }
    }
    chash_destroy(h);
    return 0;
}
