#ifndef BALANCE_H
#define BALANCE_H
typedef struct { int id, product; long long received, issued, expired, available; } Totals;
int balanced(Totals t);
int advance_day(int day);
void show_balance(int product);
void report(int kind, int product, int export_file);
#endif
