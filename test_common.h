#ifndef TEST_COMMON_H
#define TEST_COMMON_H
#include <stdio.h>
static int failures=0;
#define CHECK(id,description,condition) do { int pass=!!(condition); printf("%s | %s | %s\n",id,description,pass?"PASS":"FAIL"); if(!pass) failures++; } while(0)
#endif
