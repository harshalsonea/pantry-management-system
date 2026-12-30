#include <stdlib.h>
#include <errno.h>
#include <ctype.h>
#include <string.h>
#include "input.h"
Number parse_number(const char *s, int min, int max) {
    Number n = {0,0}; char *end;
    if (!s || !*s) return n;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (errno || end == s || *end || v < min || v > max) return n;
    n.value = (int)v; n.valid = 1; return n;
}
int valid_batch(const char *s) {
    if (!s || !*s || strlen(s) > 40) return 0;
    for (; *s; s++) if (!isalnum((unsigned char)*s) && *s != '_' && *s != '-') return 0;
    return 1;
}
