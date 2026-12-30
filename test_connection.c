#include <stdio.h>
#include <stdarg.h>
#include "db.h"
void output(const char *fmt,...) {
    va_list ap; va_start(ap,fmt); vprintf(fmt,ap); va_end(ap);
}
int main(void) {
    if(!db_connect()) return 1;
    MYSQL_RES *r=query("SELECT DATABASE(),id,code FROM products ORDER BY id LIMIT 1");
    if(!r) { db_close(); return 1; }
    MYSQL_ROW row=mysql_fetch_row(r);
    int ok=row!=NULL;
    if(ok) printf("Database: %s | Product ID: %s | Code: %s\n",row[0],row[1],row[2]);
    else puts("No seeded products found.");
    mysql_free_result(r); db_close(); return ok?0:1;
}
