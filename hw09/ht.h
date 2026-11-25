#ifndef HT_H
#define HT_H
#include <stddef.h>

typedef struct ht ht_t; /* opaque */

/* Takes the number of buckets. Returns an empty table, or NULL if the
   number is zero or memory cannot be allocated. */
ht_t *ht_create(size_t nbuckets);

/* Takes a table to free. Returns nothing. NULL is allowed. */
void ht_destroy(ht_t *t);

/* Takes a table and a nonnegative key. Returns 0 on success or -1 for
   NULL or an allocation failure. Failure leaves the table unchanged. */
int ht_add(ht_t *t, int key);

/* Takes a table and nonnegative key. Returns the number of times it
   was added, or 0 if absent or the table is NULL. */
size_t ht_count(const ht_t *t, int key);

/* Takes a table. Returns the number of different keys, or 0 for NULL. */
size_t ht_size(const ht_t *t);

/* Takes a table. Returns the most nodes in any bucket, or 0 for NULL
   or an empty table. */
size_t ht_longest_chain(const ht_t *t);

#endif
