/* Run only against s27_pantry_test. All resets are restricted to that database. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "test_common.h"
#include "db.h"
#include "ui.h"
#include "lots.h"
#include "orders.h"
#include "balance.h"
static int quiet=0;
void output(const char *format,...) {
    if(quiet)return;
    va_list ap; va_start(ap,format); vprintf(format,ap); va_end(ap);
}
void output_clear(void) {}
static long long scalar(const char *s) {
    MYSQL_RES *r=query("%s",s);
    if(!r)return -999;
    MYSQL_ROW row=mysql_fetch_row(r); long long value=row?row_long(row,0):-999;
    mysql_free_result(r);return value;
}
static int reset(void) {
    return run("DELETE FROM corrections") && run("DELETE FROM movements") && run("DELETE FROM picks") &&
           run("DELETE FROM requests") && run("DELETE FROM lots") && run("UPDATE settings SET day_no=1 WHERE id=1");
}
static int file_contains(const char *path,const char *needle) {
    char line[512]; FILE *f=fopen(path,"r"); if(!f)return 0;
    int found=0;while(fgets(line,sizeof line,f))if(strstr(line,needle)){found=1;break;}
    fclose(f);return found;
}
int main(void) {
    const char *name=getenv("PANTRY_DB");
    if(!name || strcmp(name,"s27_pantry_test")) { puts("Refusing: set PANTRY_DB=s27_pantry_test first.");return 2; }
    if(!db_connect())return 2;
    if(!reset())return 2;
    int ok=receive_lot(1,"A",8,3) && receive_lot(1,"B",10,5);
    CHECK("T15","Receive A8+B10 on day1",ok && scalar("SELECT SUM(units) FROM lots")==18);
    CHECK("T12","Duplicate batch refused",!receive_lot(1,"A",8,3) && scalar("SELECT SUM(units) FROM lots")==18);
    ok=advance_day(2)&&reserve_order(101,1,12,2)&&confirm_order(101);
    CHECK("T16","Issue A8+B4 on day2",ok && scalar("SELECT SUM(units) FROM lots")==6 &&
        scalar("SELECT SUM(m.quantity) FROM movements m JOIN lots l ON l.id=m.lot_id WHERE m.kind='ISSUE' AND l.batch_code='A'")==8 &&
        scalar("SELECT SUM(m.quantity) FROM movements m JOIN lots l ON l.id=m.lot_id WHERE m.kind='ISSUE' AND l.batch_code='B'")==4);
    CHECK("T17","Request 7 refused with six intact",!reserve_order(102,1,7,2) && scalar("SELECT SUM(units) FROM lots")==6 &&
        scalar("SELECT COUNT(*) FROM requests WHERE state='SHORTFALL'")==1);
    ok=advance_day(5);db_close();ok=ok&&db_connect();
    CHECK("T18","Day5 reload: 18 received,12 issued,6 expired,0 stock",ok && scalar("SELECT SUM(units) FROM lots")==0 &&
        scalar("SELECT SUM(quantity) FROM movements WHERE kind='RECEIPT'")==18 &&
        scalar("SELECT SUM(quantity) FROM movements WHERE kind='ISSUE'")==12 &&
        scalar("SELECT SUM(quantity) FROM movements WHERE kind='EXPIRED'")==6);
    if(!ok)return 2;
    db_close();ok=db_connect();
    CHECK("T19","Restart retains day and requests",ok&&current_day()==5&&scalar("SELECT COUNT(*) FROM requests")==2);
    if(!ok)return 2;
    CHECK("T20","Repeated collection and repeated request are rejected",!confirm_order(101)&&!reserve_order(101,1,1,5)&&scalar("SELECT SUM(quantity) FROM movements WHERE kind='ISSUE'")==12);
    ok=receive_lot(2,"CORRECT",5,9);int lot=(int)scalar("SELECT id FROM lots WHERE batch_code='CORRECT'");
    ok=ok&&correct_expiry(lot,1,10);
    CHECK("T21","Stale correction rejected; audit retained",ok&&!correct_expiry(lot,1,11)&&scalar("SELECT COUNT(*) FROM corrections")==1);
    int day;ok=begin_action(&day);
    if(ok) {
        ok=write_values("INSERT INTO lots(product_id,batch_code,expires_day,units) VALUES(2,'ROLLBACK',12,3)","");
        int failed=!write_values("INSERT INTO movements(lot_id,kind,quantity,day_no) VALUES(-1,'RECEIPT',3,5)","");
        finish_action(0);ok=ok&&failed;
    }
    CHECK("T22","Failed linked write rolls back lot insert",ok&&scalar("SELECT COUNT(*) FROM lots WHERE batch_code='ROLLBACK'")==0);
    remove("expiry_losses.txt"); report(1,1,1);CHECK("T23","Expiry report file matches independent count",file_contains("expiry_losses.txt","Total units: 6"));
    remove("request_shortfalls.txt"); report(2,1,1);CHECK("T24","Shortfall report contains missing unit",file_contains("request_shortfalls.txt","Total units: 1"));
    remove("lot_movements.txt"); report(3,1,1);CHECK("T25","Movement report sums receipt+issue+expiry",file_contains("lot_movements.txt","Total units: 36"));
    ok=reserve_order(103,2,2,5)&&advance_day(6);
    CHECK("T26","Missed deadline cancels reservation and frees stock",ok&&!confirm_order(103)&&scalar("SELECT COUNT(*) FROM requests WHERE request_key=103 AND state='CANCELLED'")==1);
    ok=receive_lot(3,"EXP",2,7)&&reserve_order(104,3,2,8)&&advance_day(7);
    CHECK("T27","Expiry day blocks collection",ok&&!confirm_order(104)&&scalar("SELECT COUNT(*) FROM requests WHERE request_key=104 AND state='CANCELLED'")==1);
    ok=reset();quiet=1;
    for(int i=0;i<400&&ok;i++){char b[20];snprintf(b,sizeof b,"LOAD%d",i);ok=receive_lot(i<50?1:2,b,i<50?2:3,i<50?2:4);}
    for(int i=0;i<1000&&ok;i++)ok=reserve_order(10000+i,2,1,1)&&confirm_order(10000+i);
    ok=ok&&advance_day(2);quiet=0;
    CHECK("T28","400 lots, 1000 requests, 50 expiry lots",ok&&scalar("SELECT COUNT(*) FROM lots")==400&&
        scalar("SELECT COUNT(*) FROM requests WHERE state='ISSUED'")==1000&&
        scalar("SELECT COUNT(*) FROM movements WHERE kind='EXPIRED'")==50&&
        scalar("SELECT SUM(units) FROM lots WHERE product_id=2")==50&&
        scalar("SELECT SUM(units) FROM lots WHERE product_id=1")==0&&
        scalar("SELECT SUM(quantity) FROM movements WHERE kind='EXPIRED'")==100&&
        scalar("SELECT SUM(quantity) FROM movements WHERE kind='ISSUE'")==1000&&
        scalar("SELECT COUNT(*) FROM movements m JOIN lots l ON l.id=m.lot_id WHERE m.kind='ISSUE' AND m.day_no>=l.expires_day")==0);
    show_balance(0);db_close();
    puts("T29: clean install on second machine (manual).");
    puts("T30: run all four test executables after rebuild (manual final sign-off).");
    return failures?1:0;
}
