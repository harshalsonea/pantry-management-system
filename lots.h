#ifndef LOTS_H
#define LOTS_H
#define MAX_LOTS 5000
#define MAX_UNITS 1000000
typedef struct { int id, product, expires, units; } Lot;
typedef struct { Lot data[MAX_LOTS]; int size; } Heap;
void heap_init(Heap *h);
int heap_push(Heap *h, Lot x);
int heap_pop(Heap *h, Lot *x);
int eligible(Lot x, int day);
int valid_receipt(int quantity, int expiry, int day);
int receive_lot(int product, const char *batch, int quantity, int expiry);
int correct_expiry(int lot, int version, int expiry);
void show_lots(int product, int sort_by_id);
void show_lot(int id);
#endif
