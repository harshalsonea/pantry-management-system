#include "test_common.h"
#include "orders.h"
static void fill(Heap *h) { heap_init(h); heap_push(h,(Lot){2,1,5,10}); heap_push(h,(Lot){1,1,3,8}); }
int main(void) {
    Heap h; Pick *p=NULL; int found;
    fill(&h); int ok=plan_order(&h,12,2,&p,&found);
    CHECK("T03","Plan 12 using earliest 8 + next 4",ok==1 && found==12 && p && p->lot==1 && p->units==8 && p->next && p->next->lot==2 && p->next->units==4 && !p->next->next);
    free_picks(p);
    fill(&h); ok=plan_order(&h,19,2,&p,&found);
    CHECK("T04","Insufficient cancels preview",ok==0 && p==NULL && found==18);
    fill(&h); ok=plan_order(&h,1,5,&p,&found);
    CHECK("T14","Expired lots cannot form preview",ok==0 && p==NULL && found==0);
    return failures?1:0;
}
