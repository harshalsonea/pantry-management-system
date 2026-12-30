#ifndef DB_H
#define DB_H
#include <mysql.h>
typedef struct { const char *host, *user, *password; unsigned int port; } DBConfig;
extern MYSQL *db;
int db_connect(void);
void db_close(void);
int run(const char *format, ...); /* Only trusted SQL and integer interpolation. */
MYSQL_RES *query(const char *format, ...);
int write_values(const char *sql, const char *types, ...); /* i = int; s = string */
int begin_action(int *day);
int finish_action(int success);
int current_day(void);
int row_int(MYSQL_ROW row, int column);
long long row_long(MYSQL_ROW row, int column);
#endif
