#include "test_common.h"
#include "lots.h"
#include "input.h"
int main(void) {
    Heap h; Lot x;
    heap_init(&h);
    int ok=heap_push(&h,(Lot){1,1,3,8}) && heap_push(&h,(Lot){2,1,5,10}) && heap_pop(&h,&x);
    CHECK("T01","Receive validation and heap earliest lot",ok && x.id==1 && valid_receipt(8,3,1));
    CHECK("T02","Lot excluded starting expiry day",!eligible((Lot){1,1,3,8},3) && eligible((Lot){1,1,3,8},2));
    CHECK("T07","Empty batch and number rejected",!valid_batch("") && !parse_number("",1,100).valid);
    CHECK("T08","Noninteger quantity rejected",!parse_number("1.5",1,100).valid && !parse_number("abc",1,100).valid);
    CHECK("T09","Lower quantity limit",valid_receipt(1,2,1) && !valid_receipt(0,2,1));
    heap_init(&h); int full=1;
    for(int i=0;i<MAX_LOTS;i++) full=full && heap_push(&h,(Lot){i+1,1,2,1});
    CHECK("T10","Upper quantity and heap capacity",valid_receipt(MAX_UNITS,2,1)&&full&&!heap_push(&h,(Lot){6000,1,2,1}));
    CHECK("T11","Outside permitted quantity",!valid_receipt(MAX_UNITS+1,2,1));
    heap_init(&h); heap_push(&h,(Lot){5,1,4,1}); heap_push(&h,(Lot){2,1,4,1}); heap_pop(&h,&x);
    CHECK("T13","Tie resolves by lower lot ID",x.id==2);
    return failures?1:0;
}
