#ifndef UI_H
#define UI_H
typedef struct { int product, quantity, date, key, lot, version, day; char batch[41]; } Form;
void output(const char *format, ...);
void output_clear(void);
int run_ui(void);
#endif
