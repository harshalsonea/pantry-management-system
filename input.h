#ifndef INPUT_H
#define INPUT_H
typedef struct { int value, valid; } Number;
Number parse_number(const char *s, int min, int max);
int valid_batch(const char *s);
#endif
