#include "lots.h"
#include "db.h"
#include "input.h"
#include "ui.h"
static int latest_id(void) {
    MYSQL_RES *r=query("SELECT LAST_INSERT_ID()");
    if (!r) return 0;
    MYSQL_ROW row=mysql_fetch_row(r); int id=row ? row_int(row,0) : 0;
    mysql_free_result(r); return id;
}
int receive_lot(int product,const char *batch,int quantity,int expiry) {
    int day;
    if (!begin_action(&day)) return 0;
    if (product<1 || !valid_batch(batch) || !valid_receipt(quantity,expiry,day)) {
        output("Enter valid product, unique batch, whole quantity 1..1000000 and future expiry.\n");
        return finish_action(0);
    }
    int ok=write_values("INSERT INTO lots(product_id,batch_code,expires_day,units) VALUES(?,?,?,?)",
        "isii",product,batch,expiry,quantity);
    int id=ok ? latest_id() : 0;
    ok=id && write_values("INSERT INTO movements(lot_id,kind,quantity,day_no) VALUES(?,'RECEIPT',?,?)",
        "iii",id,quantity,day);
    if (!finish_action(ok)) return 0;
    output("Received %d units in lot %d, expiry day %d.\n",quantity,id,expiry);
    return 1;
}
int correct_expiry(int lot,int version,int expiry) {
    int day; if (!begin_action(&day)) return 0;
    MYSQL_RES *r=query("SELECT expires_day,version,units FROM lots WHERE id=%d",lot);
    if (!r) return finish_action(0);
    MYSQL_ROW row=mysql_fetch_row(r);
    int old=row ? row_int(row,0) : 0, v=row ? row_int(row,1) : 0, units=row ? row_int(row,2) : 0;
    mysql_free_result(r);
    r=query("SELECT COUNT(*) FROM picks p JOIN requests q ON q.id=p.request_id WHERE p.lot_id=%d AND q.state IN ('RESERVED','ISSUED')",lot);
    if (!r) return finish_action(0);
    row=mysql_fetch_row(r); int holds=row ? row_int(row,0) : 1; mysql_free_result(r);
    if (!old || v!=version || units<=0 || holds || expiry<=day || expiry>1000000 || expiry==old) {
        output("Correction rejected: stale version, unchanged/invalid expiry, empty lot or previously issued/reserved stock. Reload details.\n");
        return finish_action(0);
    }
    int ok=write_values("UPDATE lots SET expires_day=?,version=version+1 WHERE id=? AND version=?","iii",expiry,lot,version) &&
           write_values("INSERT INTO corrections(lot_id,old_expiry,new_expiry,day_no) VALUES(?,?,?,?)","iiii",lot,old,expiry,day);
    if (!finish_action(ok)) return 0;
    output("Expiry corrected from %d to %d; audit saved.\n",old,expiry); return 1;
}
void show_lots(int product,int sort_by_id) {
    int day=current_day();
    output("Day %d | Lots (product 0 = all)\nID | product | batch | expiry | physical | held | free | version | status\n",day);
    MYSQL_RES *r=query("SELECT l.id,p.code,l.batch_code,l.expires_day,l.units,COALESCE(h.held,0),l.version "
        "FROM lots l JOIN products p ON p.id=l.product_id LEFT JOIN "
        "(SELECT k.lot_id,SUM(k.units) held FROM picks k JOIN requests q ON q.id=k.request_id "
        "WHERE q.state='RESERVED' GROUP BY k.lot_id) h ON h.lot_id=l.id "
        "WHERE (%d=0 OR l.product_id=%d) ORDER BY %s",product,product,sort_by_id?"l.id":"l.expires_day,l.id");
    if (!r) return;
    MYSQL_ROW row; if (!mysql_num_rows(r)) output("No matching lots.\n");
    while ((row=mysql_fetch_row(r))) {
        int exp=row_int(row,3), physical=row_int(row,4), held=row_int(row,5);
        output("%s | %s | %s | %d | %d | %d | %d | %s | %s\n",row[0],row[1],row[2],exp,physical,held,
            exp>day ? physical-held : 0,row[6],exp<=day?"EXPIRED":exp-day<=2?"DUE SOON":"OK");
    }
    mysql_free_result(r);
}
void show_lot(int id) {
    MYSQL_RES *r=query("SELECT l.id,p.code,l.batch_code,l.expires_day,l.units,l.version FROM lots l JOIN products p ON p.id=l.product_id WHERE l.id=%d",id);
    if (!r) return;
    MYSQL_ROW row=mysql_fetch_row(r);
    if (row) output("Lot %s\nProduct: %s\nBatch: %s\nExpiry day: %s\nPhysical stock: %s\nVersion: %s\n",row[0],row[1],row[2],row[3],row[4],row[5]);
    else output("Lot not found.\n");
    mysql_free_result(r);
}
