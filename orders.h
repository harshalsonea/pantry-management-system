#ifndef ORDERS_H
#define ORDERS_H
#include "lots.h"
typedef struct Pick { int lot, units; struct Pick *next; } Pick;
void free_picks(Pick *p);
int plan_order(Heap *h, int wanted, int day, Pick **head, int *found);
int collection_allowed(int day, int deadline, int expiry);
int reserve_order(int key, int product, int wanted, int deadline);
int confirm_order(int key);
int cancel_order(int key);
void show_orders(int product);
#endif
