#include <stdlib.h>
#include "orders.h"
#include "db.h"
#include "ui.h"
static int load_heap(Heap *h,int product,int day) {
    heap_init(h);
    MYSQL_RES *r=query("SELECT l.id,l.product_id,l.expires_day,l.units-COALESCE(h.held,0) "
        "FROM lots l LEFT JOIN (SELECT p.lot_id,SUM(p.units) held FROM picks p JOIN requests q ON q.id=p.request_id "
        "WHERE q.state='RESERVED' GROUP BY p.lot_id) h ON h.lot_id=l.id "
        "WHERE l.product_id=%d AND l.expires_day>%d AND l.units>COALESCE(h.held,0) ORDER BY l.id",product,day);
    if (!r) return 0;
    MYSQL_ROW row; int ok=1;
    while ((row=mysql_fetch_row(r))) {
        Lot x={row_int(row,0),row_int(row,1),row_int(row,2),row_int(row,3)};
        if (!heap_push(h,x)) { output("Maximum 5000 eligible lots per product.\n"); ok=0; break; }
    }
    mysql_free_result(r); return ok;
}
int reserve_order(int key,int product,int wanted,int deadline) {
    int day; if (!begin_action(&day)) return 0;
    if (key<1 || product<1 || wanted<1 || wanted>MAX_UNITS || deadline<day || deadline>1000000) {
        output("Invalid request key, product, quantity or deadline.\n"); return finish_action(0);
    }
    Heap h;
    if (!load_heap(&h,product,day)) return finish_action(0);
    Pick *head=NULL; int found=0;
    output("Heap before preview: %d eligible lots.\n",h.size);
    if (h.size) output("Earliest lot: %d (expiry day %d).\n",h.data[0].id,h.data[0].expires);
    int result=plan_order(&h,wanted,day,&head,&found);
    if (result<0) { output("Not enough memory. No change.\n"); return finish_action(0); }
    const char *state=result ? "RESERVED" : "SHORTFALL";
    int ok=write_values("INSERT INTO requests(request_key,product_id,wanted,found,state,day_no,deadline) VALUES(?,?,?,?,?,?,?)",
        "iiiisii",key,product,wanted,found,state,day,deadline);
    int id=0;
    if (ok) {
        MYSQL_RES *r=query("SELECT id FROM requests WHERE request_key=%d",key);
        if (r) { MYSQL_ROW row=mysql_fetch_row(r); if (row) id=row_int(row,0); mysql_free_result(r); }
    }
    ok=ok && id;
    for (Pick *p=head;ok && p;p=p->next)
        ok=write_values("INSERT INTO picks(request_id,lot_id,units) VALUES(?,?,?)","iii",id,p->lot,p->units);
    if (!finish_action(ok)) { free_picks(head); return 0; }
    if (!result) output("SHORTFALL: wanted %d, only %d available. No stock consumed or held.\n",wanted,found);
    else {
        output("Basket %d reserved until day %d. Physical stock unchanged.\nLinked list preview:\n",key,deadline);
        for (Pick *p=head;p;p=p->next) output("Lot %d: %d units%s\n",p->lot,p->units,p->next?" ->":"");
        output("Confirm collection using request key %d, or cancel.\n",key);
    }
    free_picks(head); return result;
}
int confirm_order(int key) {
    int day; if (!begin_action(&day)) return 0;
    MYSQL_RES *r=query("SELECT id,state,wanted,deadline FROM requests WHERE request_key=%d",key);
    if (!r) return finish_action(0);
    MYSQL_ROW row=mysql_fetch_row(r);
    int id=0,wanted=0,deadline=0; 
    if (row && row[1] && row[1][0]=='R') { id=row_int(row,0); wanted=row_int(row,2); deadline=row_int(row,3); }
    mysql_free_result(r);
    if (!id) { output("No active reservation. No duplicate issue.\n"); return finish_action(0); }
    r=query("SELECT p.lot_id,p.units,l.expires_day,l.units FROM picks p JOIN lots l ON l.id=p.lot_id WHERE p.request_id=%d",id);
    if (!r) return finish_action(0);
    int ok=1,sum=0;
    while ((row=mysql_fetch_row(r))) {
        int n=row_int(row,1);
        sum+=n;
        if (!collection_allowed(day,deadline,row_int(row,2)) || n>row_int(row,3)) ok=0;
    }
    mysql_free_result(r);
    if (!ok || sum!=wanted) {
        output("Collection rejected: basket expired or invalid. Cancel and reserve again.\n");
        return finish_action(0);
    }
    ok=write_values("INSERT INTO movements(lot_id,kind,quantity,day_no,request_id) "
        "SELECT lot_id,'ISSUE',units,?,request_id FROM picks WHERE request_id=?","ii",day,id) &&
        write_values("UPDATE lots l JOIN picks p ON p.lot_id=l.id SET l.units=l.units-p.units,l.version=l.version+1 WHERE p.request_id=?","i",id) &&
        write_values("UPDATE requests SET state='ISSUED' WHERE id=?","i",id);
    if (!finish_action(ok)) return 0;
    output("Issued %d units from basket %d.\n",wanted,key); return 1;
}
int cancel_order(int key) {
    int day; if (!begin_action(&day)) return 0;
    MYSQL_RES *r=query("SELECT id FROM requests WHERE request_key=%d AND state='RESERVED'",key);
    if (!r) return finish_action(0);
    MYSQL_ROW row=mysql_fetch_row(r); int id=row?row_int(row,0):0; mysql_free_result(r);
    if (!id) { output("No active basket to cancel.\n"); return finish_action(0); }
    int ok=write_values("UPDATE requests SET state='CANCELLED' WHERE id=?","i",id);
    if (!finish_action(ok)) return 0;
    output("Basket cancelled; held units released.\n"); return 1;
}
void show_orders(int product) {
    MYSQL_RES *r=query("SELECT q.request_key,p.code,q.wanted,q.found,q.state,q.deadline FROM requests q JOIN products p ON p.id=q.product_id WHERE (%d=0 OR q.product_id=%d) ORDER BY q.id DESC",product,product);
    if (!r) return;
    output("Key | product | wanted | found | state | deadline\n");
    if (!mysql_num_rows(r)) output("No matching requests.\n");
    MYSQL_ROW row; while ((row=mysql_fetch_row(r))) output("%s | %s | %s | %s | %s | %s\n",row[0],row[1],row[2],row[3],row[4],row[5]);
    mysql_free_result(r);
    r=query("SELECT q.request_key,l.id,l.batch_code,k.units,l.expires_day FROM picks k JOIN requests q ON q.id=k.request_id "
        "JOIN lots l ON l.id=k.lot_id WHERE q.state='RESERVED' AND (%d=0 OR q.product_id=%d) ORDER BY q.request_key,l.expires_day,l.id",product,product);
    if (!r) return;
    output("\nActive basket details (key | lot | batch | units | expiry):\n");
    if (!mysql_num_rows(r)) output("No active baskets.\n");
    while ((row=mysql_fetch_row(r))) output("%s | %s | %s | %s | %s\n",row[0],row[1],row[2],row[3],row[4]);
    mysql_free_result(r);
}
