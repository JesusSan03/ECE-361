#ifndef REPORT_H
#define REPORT_H
/* Use the tree through store.h only; we never peek inside it here. */
#include "store.h"
#include <stdio.h>
int report_print(FILE *out, const store_t *store, float threshold);
#endif
