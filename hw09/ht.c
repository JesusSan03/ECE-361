#include "ht.h"
#include <stdint.h>
#include <stdlib.h>

typedef struct node {
    int key;
    size_t count;
    struct node *next;
} node_t;

struct ht {
    size_t nbuckets;
    size_t size;
    node_t **buckets;
};

ht_t *ht_create(size_t nbuckets)
{
    if (nbuckets == 0 || nbuckets > SIZE_MAX / sizeof(node_t *)) {
        return NULL;
    }

    ht_t *t = malloc(sizeof(*t));
    if (t == NULL) {
        return NULL;
    }

    t->buckets = calloc(nbuckets, sizeof(*t->buckets));
    if (t->buckets == NULL) {
        free(t);
        return NULL;
    }

    t->nbuckets = nbuckets;
    t->size = 0;
    return t;
}

void ht_destroy(ht_t *t)
{
    if (t == NULL) {
        return;
    }

    for (size_t i = 0; i < t->nbuckets; i++) {
        node_t *current = t->buckets[i];
        while (current != NULL) {
            node_t *next = current->next;
            free(current);
            current = next;
        }
    }

    free(t->buckets);
    free(t);
}

int ht_add(ht_t *t, int key)
{
    if (t == NULL || key < 0) {
        return -1;
    }

    size_t bucket = (size_t)key % t->nbuckets;
    for (node_t *current = t->buckets[bucket]; current != NULL;
         current = current->next) {
        if (current->key == key) {
            if (current->count == SIZE_MAX) {
                return -1;
            }
            current->count++;
            return 0;
        }
    }

    if (t->size == SIZE_MAX) {
        return -1;
    }
    node_t *new_node = malloc(sizeof(*new_node));
    if (new_node == NULL) {
        return -1;
    }

    new_node->key = key;
    new_node->count = 1;
    new_node->next = t->buckets[bucket];
    t->buckets[bucket] = new_node;
    t->size++;
    return 0;
}

size_t ht_count(const ht_t *t, int key)
{
    if (t == NULL || key < 0) {
        return 0;
    }

    size_t bucket = (size_t)key % t->nbuckets;
    for (const node_t *current = t->buckets[bucket]; current != NULL;
         current = current->next) {
        if (current->key == key) {
            return current->count;
        }
    }
    return 0;
}

size_t ht_size(const ht_t *t)
{
    return t == NULL ? 0 : t->size;
}

size_t ht_longest_chain(const ht_t *t)
{
    if (t == NULL) {
        return 0;
    }

    size_t longest = 0;
    for (size_t i = 0; i < t->nbuckets; i++) {
        size_t length = 0;
        for (const node_t *current = t->buckets[i]; current != NULL;
             current = current->next) {
            length++;
        }
        if (length > longest) {
            longest = length;
        }
    }
    return longest;
}
