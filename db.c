#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include "db.h"
#include "ui.h"
MYSQL *db = NULL;
int db_connect(void) {
    const char *user = getenv("PANTRY_USER"), *pw = getenv("PANTRY_PASSWORD");
    const char *schema = getenv("PANTRY_DB");
    if (!schema) schema="s27_pantry";
    if (strcmp(schema,"s27_pantry") && strcmp(schema,"s27_pantry_test")) {
        output("Invalid PANTRY_DB.\n"); return 0;
    }
    db = mysql_init(NULL);
    if (!db) return 0;
    if (!mysql_real_connect(db, "127.0.0.1", user ? user : "c_app",
         pw ? pw : "", schema, 3306, NULL, 0)) {
        output("Connection error: %s\n", mysql_error(db)); db_close(); return 0;
    }
    return 1;
}
void db_close(void) { if (db) mysql_close(db); db = NULL; }
static int sql_format(char *buf, size_t size, const char *fmt, va_list ap) {
    int len = vsnprintf(buf,size,fmt,ap);
    if (len < 0 || (size_t)len >= size) { output("SQL too long.\n"); return 0; }
    return 1;
}
int run(const char *fmt, ...) {
    char buf[8192]; va_list ap;
    va_start(ap,fmt); int ok=sql_format(buf,sizeof buf,fmt,ap); va_end(ap);
    if (!ok) return 0;
    if (mysql_query(db,buf)) { output("SQL error: %s\n",mysql_error(db)); return 0; }
    return 1;
}
MYSQL_RES *query(const char *fmt, ...) {
    char buf[8192]; va_list ap;
    va_start(ap,fmt); int ok=sql_format(buf,sizeof buf,fmt,ap); va_end(ap);
    if (!ok) return NULL;
    if (mysql_query(db,buf)) { output("SQL error: %s\n",mysql_error(db)); return NULL; }
    MYSQL_RES *r=mysql_store_result(db);
    if (!r) output("Read failed: %s\n",mysql_error(db));
    return r;
}
/* Bind every supplied value. Max 12 parameters, all ints or short strings. */
int write_values(const char *sql, const char *types, ...) {
    MYSQL_STMT *st=mysql_stmt_init(db);
    MYSQL_BIND b[12]; int nums[12]; unsigned long lengths[12];
    size_t n=strlen(types); va_list ap; int ok=0;
    if (!st) return 0;
    if (n>12 || mysql_stmt_prepare(st,sql,(unsigned long)strlen(sql))) goto done;
    if (mysql_stmt_param_count(st)!=n) goto done;
    memset(b,0,sizeof b);
    va_start(ap,types);
    for (size_t i=0;i<n;i++) {
        if (types[i]=='i') {
            nums[i]=va_arg(ap,int); b[i].buffer_type=MYSQL_TYPE_LONG; b[i].buffer=&nums[i];
        } else {
            const char *s=va_arg(ap,const char *);
            lengths[i]=(unsigned long)strlen(s); b[i].buffer_type=MYSQL_TYPE_STRING;
            b[i].buffer=(void *)s; b[i].buffer_length=lengths[i]; b[i].length=&lengths[i];
        }
    }
    va_end(ap);
    if (n && mysql_stmt_bind_param(st,b)) goto done;
    if (mysql_stmt_execute(st)) goto done;
    ok=1;
done:
    if (!ok) output("Save error: %s\n",mysql_stmt_error(st));
    mysql_stmt_close(st); return ok;
}
int row_int(MYSQL_ROW r,int c) { return r[c] ? atoi(r[c]) : 0; }
long long row_long(MYSQL_ROW r,int c) { return r[c] ? atoll(r[c]) : 0; }
int begin_action(int *day) {
    if (!run("START TRANSACTION")) return 0;
    MYSQL_RES *r=query("SELECT day_no FROM settings WHERE id=1 FOR UPDATE");
    if (!r) { run("ROLLBACK"); return 0; }
    MYSQL_ROW row=mysql_fetch_row(r);
    *day=row ? row_int(row,0) : 0; mysql_free_result(r);
    if (!*day) { run("ROLLBACK"); return 0; }
    return 1;
}
int finish_action(int success) {
    if (success && run("COMMIT")) return 1;
    run("ROLLBACK"); return 0;
}
int current_day(void) {
    MYSQL_RES *r=query("SELECT day_no FROM settings WHERE id=1");
    if (!r) return 0;
    MYSQL_ROW row=mysql_fetch_row(r); int day=row ? row_int(row,0) : 0;
    mysql_free_result(r); return day;
}
