/* Core algorithms use only arrays, structs, loops, pointers and malloc. */
#include <stdlib.h>
#include "lots.h"
#include "orders.h"
#include "balance.h"
#include "input.h"
#include <ctype.h>
#include <errno.h>
#include <string.h>
void heap_init(Heap *h) { h->size = 0; }
static int earlier(Lot a, Lot b) {
    return a.expires < b.expires || (a.expires == b.expires && a.id < b.id);
}
int heap_push(Heap *h, Lot x) {
    if (h->size == MAX_LOTS) return 0;
    int i = h->size++;
    while (i > 0 && earlier(x, h->data[(i-1)/2])) {
        h->data[i] = h->data[(i-1)/2]; i = (i-1)/2;
    }
    h->data[i] = x;
    return 1;
}
int heap_pop(Heap *h, Lot *x) {
    if (!h->size) return 0;
    *x = h->data[0];
    Lot last = h->data[--h->size];
    int i = 0;
    while (2*i+1 < h->size) {
        int child = 2*i+1;
        if (child+1 < h->size && earlier(h->data[child+1], h->data[child])) child++;
        if (!earlier(h->data[child], last)) break;
        h->data[i] = h->data[child]; i = child;
    }
    if (h->size) h->data[i] = last;
    return 1;
}
int eligible(Lot x, int day) { return x.units > 0 && x.expires > day; }
int valid_receipt(int q, int expiry, int day) {
    return q >= 1 && q <= MAX_UNITS && expiry > day && expiry <= 1000000;
}
void free_picks(Pick *p) {
    while (p) { Pick *next = p->next; free(p); p = next; }
}
/* The heap is a disposable snapshot; physical database stock is not changed. */
int plan_order(Heap *h, int wanted, int day, Pick **head, int *found) {
    Lot x; Pick *tail = NULL;
    *head = NULL; *found = 0;
    if (wanted < 1 || wanted > MAX_UNITS) return 0;
    while (*found < wanted && heap_pop(h, &x)) {
        if (!eligible(x, day)) continue;
        Pick *p = malloc(sizeof *p);
        if (!p) { free_picks(*head); *head = NULL; return -1; }
        p->lot = x.id; p->units = x.units < wanted-*found ? x.units : wanted-*found;
        p->next = NULL;
        if (tail) tail->next = p; else *head = p;
        tail = p; *found += p->units;
    }
    if (*found != wanted) { free_picks(*head); *head = NULL; return 0; }
    return 1;
}
int collection_allowed(int day, int deadline, int expiry) {
    return day <= deadline && day < expiry;
}
int balanced(Totals t) {
    return t.received >= 0 && t.issued >= 0 && t.expired >= 0 &&
           t.available >= 0 && t.received == t.issued+t.expired+t.available;
}
