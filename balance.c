#include <stdio.h>
#include <stdlib.h>
#include "balance.h"
#include "lots.h"
#include "db.h"
#include "ui.h"
int advance_day(int day) {
    int old; if (!begin_action(&old)) return 0;
    if (day<=old || day>1000000) { output("New day must be later than current day.\n"); return finish_action(0); }
    int ok=write_values("UPDATE requests q SET state='CANCELLED' WHERE q.state='RESERVED' AND "
        "(q.deadline<? OR EXISTS(SELECT 1 FROM picks p JOIN lots l ON l.id=p.lot_id WHERE p.request_id=q.id AND l.expires_day<=?))","ii",day,day)
        && write_values("INSERT INTO movements(lot_id,kind,quantity,day_no) SELECT id,'EXPIRED',units,expires_day FROM lots WHERE expires_day<=? AND units>0","i",day)
        && write_values("UPDATE lots SET units=0,version=version+1 WHERE expires_day<=? AND units>0","i",day)
        && write_values("UPDATE settings SET day_no=? WHERE id=1","i",day);
    if (!finish_action(ok)) return 0;
    output("Day advanced from %d to %d. Expired stock posted, invalid baskets cancelled.\n",old,day); return 1;
}
void show_balance(int product) {
    MYSQL_RES *r=query("SELECT l.id,l.product_id,COALESCE(SUM(CASE WHEN m.kind='RECEIPT' THEN m.quantity ELSE 0 END),0),"
        "COALESCE(SUM(CASE WHEN m.kind='ISSUE' THEN m.quantity ELSE 0 END),0),"
        "COALESCE(SUM(CASE WHEN m.kind='EXPIRED' THEN m.quantity ELSE 0 END),0),l.units "
        "FROM lots l LEFT JOIN movements m ON m.lot_id=l.id WHERE (%d=0 OR l.product_id=%d) "
        "GROUP BY l.id,l.product_id,l.units ORDER BY l.product_id,l.id",product,product);
    if (!r) return;
    size_t n=(size_t)mysql_num_rows(r);
    Totals *a=calloc(n?n:1,sizeof *a);
    if (!a) { mysql_free_result(r); output("Insufficient memory.\n"); return; }
    MYSQL_ROW row; size_t i=0;
    while ((row=mysql_fetch_row(r))) {
        Totals t={row_int(row,0),row_int(row,1),row_long(row,2),row_long(row,3),row_long(row,4),row_long(row,5)};
        a[i++]=t;
    }
    mysql_free_result(r);
    output("Lot | product | received | issued | expired | available* | check\n");
    if (!n) output("No matching lots.\n");
    for (i=0;i<n;i++) {
        Totals t=a[i]; output("%d | %d | %lld | %lld | %lld | %lld | %s\n",t.id,t.product,t.received,t.issued,t.expired,t.available,balanced(t)?"OK":"ERROR");
    }
    for (i=0;i<n;) {
        Totals total={0,a[i].product,0,0,0,0}; int good=1;
        do { Totals t=a[i++]; good=good && balanced(t); total.received+=t.received; total.issued+=t.issued; total.expired+=t.expired; total.available+=t.available; }
        while (i<n && a[i].product==total.product);
        output("Product %d totals: received %lld = issued %lld + expired %lld + available %lld | %s\n",
            total.product,total.received,total.issued,total.expired,total.available,good&&balanced(total)?"PASS":"FAIL");
    }
    output("*Available in reconciliation includes physically held but unissued units. Free stock is shown in Lots.\n");
    free(a);
}
void report(int kind,int product,int export_file) {
    MYSQL_RES *r=NULL; const char *name=NULL,*header=NULL,*filename=NULL;
    if (kind==1) {
        name="Expiry losses"; header="Lot | product | expiry day | units lost"; filename="expiry_losses.txt";
        r=query("SELECT l.id,p.code,m.day_no,m.quantity FROM movements m JOIN lots l ON l.id=m.lot_id JOIN products p ON p.id=l.product_id "
            "WHERE m.kind='EXPIRED' AND (%d=0 OR l.product_id=%d) ORDER BY m.day_no,l.id",product,product);
    } else if (kind==2) {
        name="Request shortfalls"; header="Request | product | wanted | found | missing"; filename="request_shortfalls.txt";
        r=query("SELECT q.request_key,p.code,q.wanted,q.found,q.wanted-q.found FROM requests q JOIN products p ON p.id=q.product_id "
            "WHERE q.state='SHORTFALL' AND (%d=0 OR q.product_id=%d) ORDER BY q.id",product,product);
    } else {
        name="Lot movements"; header="Lot | product | kind | day | units"; filename="lot_movements.txt";
        r=query("SELECT l.id,p.code,m.kind,m.day_no,m.quantity FROM movements m JOIN lots l ON l.id=m.lot_id JOIN products p ON p.id=l.product_id "
            "WHERE (%d=0 OR l.product_id=%d) ORDER BY m.id",product,product);
    }
    if (!r) return;
    FILE *f=export_file?fopen(filename,"w"):NULL;
    if (export_file && !f) output("Cannot open export file.\n");
    output("%s | product filter %d (0 = all)\n%s\n",name,product,header);
    if (f) fprintf(f,"%s | product filter %d (0 = all)\n%s\n",name,product,header);
    MYSQL_ROW row; long long sum=0; int count=0;
    unsigned int cols=mysql_num_fields(r);
    while ((row=mysql_fetch_row(r))) {
        count++; sum+=row_long(row,cols-1);
        for (unsigned int i=0;i<cols;i++) {
            output("%s%s",row[i]?row[i]:"",i+1==cols?"\n":" | ");
            if (f) fprintf(f,"%s%s",row[i]?row[i]:"",i+1==cols?"\n":" | ");
        }
    }
    if (!count) { output("No matching records.\n"); if (f) fprintf(f,"No matching records.\n"); }
    output("Records: %d | Total units: %lld\n",count,sum);
    if (f) { fprintf(f,"Records: %d | Total units: %lld\n",count,sum); if (fclose(f)==0) output("Exported %s\n",filename); else output("Export failed.\n"); }
    mysql_free_result(r);
}
