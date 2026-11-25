#include "ht.h"

#include <stdio.h>

static int failures = 0;

static void check(const char *name, int good)
{
    printf("%s: %s\n", good ? "PASS" : "FAIL", name);
    if (!good) {
        failures++;
    }
}

static void test_small(void)
{
    check("zero buckets", ht_create(0) == NULL);

    ht_t *t = ht_create(10);
    if (t == NULL) {
        check("create table", 0);
        return;
    }
    check("empty table", ht_size(t) == 0 &&
          ht_longest_chain(t) == 0 && ht_count(t, 5) == 0);

    int added = ht_add(t, 5) == 0 && ht_add(t, 5) == 0 &&
                ht_add(t, 5) == 0;
    check("same key three times", added && ht_count(t, 5) == 3 &&
          ht_size(t) == 1);

    added = ht_add(t, 15) == 0;
    check("collision: 5 and 15", added && ht_count(t, 5) == 3 &&
          ht_count(t, 15) == 1 && ht_size(t) == 2 &&
          ht_longest_chain(t) == 2);
    check("25 was never added", ht_count(t, 25) == 0);
    ht_destroy(t);
}

static void test_many(void)
{
    ht_t *t = ht_create(1000);
    if (t == NULL) {
        check("create large table", 0);
        return;
    }
    int good = 1;
    for (int key = 1; key <= 1000; key++) {
        if (ht_add(t, key) != 0) {
            good = 0;
        }
    }
    for (int key = 1; key <= 1000; key++) {
        if (ht_count(t, key) != 1) {
            good = 0;
        }
    }
    check("1 through 1000 counted once", good && ht_size(t) == 1000);
    ht_destroy(t);
}

static void test_longest(const char *name, size_t buckets,
                         int step, int maximum, size_t expected)
{
    ht_t *t = ht_create(buckets);
    if (t == NULL) {
        check(name, 0);
        return;
    }
    int good = 1;
    for (int key = step; key <= maximum; key += step) {
        if (ht_add(t, key) != 0) {
            good = 0;
        }
    }
    check(name, good && ht_longest_chain(t) == expected);
    ht_destroy(t);
}

static void test_null(void)
{
    check("NULL arguments", ht_add(NULL, 1) == -1 &&
          ht_count(NULL, 1) == 0 && ht_size(NULL) == 0 &&
          ht_longest_chain(NULL) == 0);
    ht_destroy(NULL);
    check("destroy NULL", 1);
}

int main(void)
{
    test_small();
    test_many();
    test_longest("table row 1", 10, 1, 1000, 100);
    test_longest("table row 2", 1000, 1, 1000, 1);
    test_longest("table row 3", 1000, 10, 10000, 10);
    test_longest("table row 4", 1009, 10, 10000, 1);
    test_null();

    printf("\n%s: %d failed test(s)\n", failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
