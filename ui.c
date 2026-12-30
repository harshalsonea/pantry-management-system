#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "db.h"
#include "input.h"
#include "lots.h"
#include "orders.h"
#include "balance.h"
#include "ui.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static HWND window, fields[8], result;
static HFONT font;
enum { HOME=100, RECEIVE, LOTS, LOTSORT, DETAIL, CORRECT, RESERVE, CONFIRM, CANCEL, REQUESTS, ADVANCE, BALANCE, R1,R2,R3,HELP };
static const char *labels[]={"Product ID (0 all)","Batch code","Quantity","Expiry / deadline","Request key","Lot ID","Lot version","New day"};
static const char *defaults[]={"1","A","8","3","101","1","1","2"};
static const char *buttons[]={"Home","Receive lot","Lots by expiry","Lots by ID","Lot details","Correct expiry","Reserve / preview","Confirm collection","Cancel basket","Requests","Advance day","Reconcile","Expiry report + export","Shortfall report + export","Movement report + export","Help"};
static HWND control(const char *class_name,const char *name,DWORD style,int x,int y,int w,int h,int id) {
    HWND c=CreateWindowExA(0,class_name,name,WS_CHILD|WS_VISIBLE|style,x,y,w,h,window,(HMENU)(INT_PTR)id,GetModuleHandle(NULL),NULL);
    SendMessage(c,WM_SETFONT,(WPARAM)font,TRUE); return c;
}
void output(const char *fmt,...) {
    char b[4096],windows_text[8192]; va_list ap;
    va_start(ap,fmt); vsnprintf(b,sizeof b,fmt,ap); va_end(ap);
    if (!result) { fputs(b,stderr); return; }
    size_t j=0;
    for (size_t i=0;b[i] && j+2<sizeof windows_text;i++) {
        if (b[i]=='\n') windows_text[j++]='\r';
        windows_text[j++]=b[i];
    }
    windows_text[j]=0;
    SendMessage(result,EM_SETREADONLY,FALSE,0);
    SendMessage(result,EM_SETSEL,(WPARAM)-1,(LPARAM)-1);
    SendMessageA(result,EM_REPLACESEL,FALSE,(LPARAM)windows_text);
    SendMessage(result,EM_SETREADONLY,TRUE,0);
}
void output_clear(void) { if (result) SetWindowTextA(result,""); }
static int number(int i,int min,int *value) {
    char s[64]; GetWindowTextA(fields[i],s,sizeof s);
    Number n=parse_number(s,min,1000000);
    if (!n.valid) { output("Invalid %s: enter a whole number from %d to 1000000.\n",labels[i],min); SetFocus(fields[i]); return 0; }
    *value=n.value; return 1;
}
static void help(void) {
    output("FOOD DONATION INVENTORY | S27\n"
        "Products: 1=RICE, 2=DAL, 3=BISCUITS (fictional packets).\n"
        "Receive: product, distinct batch, quantity and expiry day.\n"
        "Reserve / preview: product, quantity, request key (unique) and collection deadline.\n"
        "Confirm collection: request key; cancel releases held units.\n"
        "Advance day: enter a later simulated day. Expiry starts at the start of that day.\n"
        "Lots: choose product 0 for all; sort by expiry or ID. Lot details: enter lot ID.\n"
        "Correct expiry: read Lot details first; enter lot ID, current version and new expiry.\n"
        "Reports: choose product 0 for all, click report; text file is saved in working folder.\n"
        "Reconcile: received = issued + expired + physical stock.\n");
}
static void act(int action) {
    Form f={0}; output_clear();
    if (action==HELP) { help(); return; }
    if (!db) { output("Database not connected; restart after checking MySQL and credentials.\n"); return; }
    if (action==HOME) { output("S27 Food Donation Inventory | Current day %d\n",current_day()); show_balance(0); show_orders(0); return; }
    switch(action) {
        case RECEIVE:
            if (!number(0,1,&f.product)||!number(2,1,&f.quantity)||!number(3,1,&f.date)) return;
            GetWindowTextA(fields[1],f.batch,sizeof f.batch);
            receive_lot(f.product,f.batch,f.quantity,f.date); break;
        case LOTS: case LOTSORT: if(number(0,0,&f.product)) show_lots(f.product,action==LOTSORT); break;
        case DETAIL: if(number(5,1,&f.lot)) show_lot(f.lot); break;
        case CORRECT:
            if(number(5,1,&f.lot)&&number(6,1,&f.version)&&number(3,1,&f.date)) correct_expiry(f.lot,f.version,f.date); break;
        case RESERVE:
            if(number(0,1,&f.product)&&number(2,1,&f.quantity)&&number(3,1,&f.date)&&number(4,1,&f.key))
                reserve_order(f.key,f.product,f.quantity,f.date); break;
        case CONFIRM:
            if(number(4,1,&f.key) && MessageBoxA(window,"Confirm and issue this basket?","Confirm collection",MB_YESNO|MB_ICONQUESTION)==IDYES) confirm_order(f.key); break;
        case CANCEL: if(number(4,1,&f.key)) cancel_order(f.key); break;
        case REQUESTS: if(number(0,0,&f.product)) show_orders(f.product); break;
        case ADVANCE:
            if(number(7,1,&f.day)&&MessageBoxA(window,"Advance the simulation? Expiry cannot be undone.","Advance day",MB_YESNO|MB_ICONQUESTION)==IDYES) advance_day(f.day); break;
        case BALANCE: if(number(0,0,&f.product)) show_balance(f.product); break;
        case R1: case R2: case R3: if(number(0,0,&f.product)) report(action-R1+1,f.product,1); break;
    }
    if(db && (action==RECEIVE||action==ADVANCE||action==CONFIRM||action==CANCEL||action==CORRECT)) output("\nCurrent day: %d\n",current_day());
}
static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM w,LPARAM l) {
    switch(msg) {
        case WM_CREATE:
            window=hwnd; font=(HFONT)GetStockObject(DEFAULT_GUI_FONT);
            control("STATIC","S27 | FOOD DONATION INVENTORY",0,12,9,550,24,0);
            for(int i=0;i<8;i++){
                int x=12+(i%4)*220,y=38+(i/4)*58;
                control("STATIC",labels[i],0,x,y,204,19,0);
                fields[i]=control("EDIT",defaults[i],WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,x,y+20,204,25,200+i);
                SendMessage(fields[i],EM_SETLIMITTEXT,i==1?40:10,0);
            }
            for(int i=0;i<16;i++) {
                int x=12+(i%4)*220,y=156+(i/4)*36;
                control("BUTTON",buttons[i],WS_TABSTOP,x,y,204,30,HOME+i);
            }
            result=control("EDIT","",WS_BORDER|WS_TABSTOP|WS_VSCROLL|WS_HSCROLL|ES_AUTOHSCROLL|ES_AUTOVSCROLL|ES_MULTILINE|ES_READONLY,12,307,864,300,300);
            SendMessage(result,EM_SETLIMITTEXT,2000000,0);
            if(db_connect()) act(HOME);
            return 0;
        case WM_SIZE:
            if(result) {
                int width=LOWORD(l),height=HIWORD(l);
                MoveWindow(result,12,307,width>24?width-24:1,height>319?height-319:1,TRUE);
            }
            return 0;
        case WM_GETMINMAXINFO: {
            MINMAXINFO *m=(MINMAXINFO *)l; m->ptMinTrackSize.x=920; m->ptMinTrackSize.y=520; return 0;
        }
        case WM_COMMAND:
            if(LOWORD(w)>=HOME && LOWORD(w)<=HELP && HIWORD(w)==BN_CLICKED) {
                EnableWindow((HWND)l,FALSE); act(LOWORD(w)); EnableWindow((HWND)l,TRUE);
            }
            return 0;
        case WM_DESTROY: db_close(); PostQuitMessage(0); return 0;
    }
    return DefWindowProc(hwnd,msg,w,l);
}
int run_ui(void) {
    HINSTANCE inst=GetModuleHandle(NULL);
    WNDCLASSA wc={0};
    wc.lpfnWndProc=proc; wc.hInstance=inst; wc.lpszClassName="S27Pantry";
    wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    if(!RegisterClassA(&wc)) return 1;
    HWND hwnd=CreateWindowA(wc.lpszClassName,"S27 Pantry Manager",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,950,730,NULL,NULL,inst,NULL);
    if(!hwnd) return 1;
    ShowWindow(hwnd,SW_SHOW); UpdateWindow(hwnd);
    MSG msg; while(GetMessage(&msg,NULL,0,0)>0) { if(!IsDialogMessage(hwnd,&msg)){TranslateMessage(&msg); DispatchMessage(&msg);} }
    return 0;
}
#else
/* Optional terminal mode for development on Linux with a MySQL client. */
void output(const char *fmt,...) { va_list ap; va_start(ap,fmt); vprintf(fmt,ap); va_end(ap); }
void output_clear(void) {}
int run_ui(void) {
    if(!db_connect()) return 1;
    int action,p,q,d,k,v,id; char batch[41];
    for(;;) {
        printf("\nDay %d | 1 receive 2 lots 3 reserve 4 confirm 5 cancel 6 advance 7 balance 8 requests 9 report 10 correct 11 details 0 exit\n",current_day());
        if(scanf("%d",&action)!=1||action==0)break;
        switch(action) {
            case 1: printf("Product batch quantity expiry: "); if(scanf("%d %40s %d %d",&p,batch,&q,&d)==4)receive_lot(p,batch,q,d); break;
            case 2: printf("Product (0 all): ");if(scanf("%d",&p)==1)show_lots(p,0);break;
            case 3: printf("Key product quantity deadline: ");if(scanf("%d %d %d %d",&k,&p,&q,&d)==4)reserve_order(k,p,q,d);break;
            case 4: printf("Request key: ");if(scanf("%d",&k)==1)confirm_order(k);break;
            case 5: printf("Request key: ");if(scanf("%d",&k)==1)cancel_order(k);break;
            case 6: printf("New day: ");if(scanf("%d",&d)==1)advance_day(d);break;
            case 7: printf("Product (0 all): ");if(scanf("%d",&p)==1)show_balance(p);break;
            case 8: printf("Product (0 all): ");if(scanf("%d",&p)==1)show_orders(p);break;
            case 9: printf("Report (1 expiry, 2 shortfall, 3 movement) product: ");if(scanf("%d %d",&k,&p)==2&&k>=1&&k<=3)report(k,p,1);break;
            case 10: printf("Lot version new expiry: ");if(scanf("%d %d %d",&id,&v,&d)==3)correct_expiry(id,v,d);break;
            case 11: printf("Lot ID: ");if(scanf("%d",&id)==1)show_lot(id);break;
        }
    }
    db_close(); return 0;
}
#endif
