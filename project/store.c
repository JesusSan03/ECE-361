#include "store.h"
#include <stdlib.h>

/* A binary search tree, this one balances itself.
 * timestamps arrive in order. Without balancing, the tree
 * would turn into a long chain and searching would get slow. */
typedef struct node {
    record_t record;
    struct node *left;
    struct node *right;
    int height;
} node_t;

struct store {
    node_t *root;
    size_t count;
};

/* Compare timestamps, not temperature, humidity, or state. */
int record_compare(const record_t *a, const record_t *b) {
    if (!a || !b) return 0;
    return (a->reading.timestamp > b->reading.timestamp) -
           (a->reading.timestamp < b->reading.timestamp);
}

static int node_height(const node_t *node) {
    return node ? node->height : 0;
}

static int max_int(int a, int b) {
    return a > b ? a : b;
}

static void update_height(node_t *node) {
    node->height = 1 + max_int(node_height(node->left), node_height(node->right));
}

/* Rotations move nodes around without changing timestamp order. */
static node_t *rotate_right(node_t *root) {
    node_t *new_root = root->left;
    root->left = new_root->right;
    new_root->right = root;
    update_height(root);
    update_height(new_root);
    return new_root;
}

static node_t *rotate_left(node_t *root) {
    node_t *new_root = root->right;
    root->right = new_root->left;
    new_root->left = root;
    update_height(root);
    update_height(new_root);
    return new_root;
}

static node_t *rebalance(node_t *root) {
    update_height(root);
    int difference = node_height(root->left) - node_height(root->right);
    if (difference > 1) {
        if (node_height(root->left->left) < node_height(root->left->right))
            root->left = rotate_left(root->left);
        return rotate_right(root);
    }
    if (difference < -1) {
        if (node_height(root->right->right) < node_height(root->right->left))
            root->right = rotate_right(root->right);
        return rotate_left(root);
    }
    return root;
}

store_t *store_create(void) {
    return calloc(1, sizeof(store_t));
}

/* result is 0 if we inserted, -1 if we failed or already had the key.
 * On a failure, we leave every old node in the tree. */
static node_t *insert_node(node_t *root, const record_t *record, int *result) {
    if (!root) {
        node_t *node = malloc(sizeof(*node));
        if (!node) { *result = -1; return NULL; }
        node->record = *record;
        node->left = NULL;
        node->right = NULL;
        node->height = 1;
        *result = 0;
        return node;
    }
    int cmp = record_compare(record, &root->record);
    if (cmp == 0) { *result = -1; return root; }
    if (cmp < 0) {
        node_t *left = insert_node(root->left, record, result);
        if (*result != 0) return root;
        root->left = left;
    } else {
        node_t *right = insert_node(root->right, record, result);
        if (*result != 0) return root;
        root->right = right;
    }
    return rebalance(root);
}

int store_insert(store_t *store, const record_t *record) {
    if (!store || !record || store->count == SIZE_MAX) return -1;
    int result = -1;
    store->root = insert_node(store->root, record, &result);
    if (result == 0) ++store->count;
    return result;
}

const record_t *store_find(const store_t *store, time_t timestamp) {
    if (!store) return NULL;
    const node_t *node = store->root;
    while (node) {
        if (timestamp == node->record.reading.timestamp)
            return &node->record;
        node = timestamp < node->record.reading.timestamp ? node->left : node->right;
    }
    return NULL;
}

static void walk_nodes(const node_t *node, store_visit_fn callback, void *user) {
    if (!node) return;
    walk_nodes(node->left, callback, user);
    callback(&node->record, user);
    walk_nodes(node->right, callback, user);
}

void store_walk(const store_t *store, store_visit_fn callback, void *user) {
    if (store && callback) walk_nodes(store->root, callback, user);
}

size_t store_count(const store_t *store) {
    return store ? store->count : 0;
}

int store_height(const store_t *store) {
    return store ? node_height(store->root) : 0;
}

static void destroy_nodes(node_t *node) {
    if (!node) return;
    destroy_nodes(node->left);
    destroy_nodes(node->right);
    free(node);
}

void store_destroy(store_t *store) {
    if (!store) return;
    destroy_nodes(store->root);
    free(store);
}
