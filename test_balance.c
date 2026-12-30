#include "test_common.h"
#include "balance.h"
#include "orders.h"
int main(void) {
    CHECK("T05","Completed issue and expiry quantities reconcile",balanced((Totals){1,1,18,12,6,0}));
    CHECK("T06","Detect mismatch in running totals",!balanced((Totals){1,1,18,12,5,0}) && balanced((Totals){1,1,18,12,0,6}));
    CHECK("EXTRA","Collection deadline inclusive; expiry exclusive",collection_allowed(2,2,3) && !collection_allowed(3,2,4) && !collection_allowed(3,3,3));
    return failures?1:0;
}
