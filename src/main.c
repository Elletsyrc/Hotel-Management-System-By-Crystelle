#include "app.h"
int g_uid,g_role,g_guest; HFONT g_font,g_big;
static HWND win,lv,user,pass,login,find,add,edit,arch,refresh,out,nav[32],act[4];
static int cur;
static char perm(void){ return MODULES[cur].perm[g_role-1]; }
static void layout(void){
    RECT r; GetClientRect(win,&r); int W=r.right,H=r.bottom,in=g_uid>0;
    ShowWindow(user,!in); ShowWindow(pass,!in); ShowWindow(login,!in);
    MoveWindow(user,W/2-140,H/2-50,280,28,TRUE); MoveWindow(pass,W/2-140,H/2+15,280,28,TRUE); MoveWindow(login,W/2-140,H/2+65,280,38,TRUE);
    HWND main[]={lv,find,refresh,out}; for(int i=0;i<4;i++) ShowWindow(main[i],in);
    int y=70;
    for(int i=0;i<MODULE_COUNT;i++){
        int show=in&&MODULES[i].perm[g_role-1]!='-'; ShowWindow(nav[i],show);
        if(show){ MoveWindow(nav[i],0,y,180,31,TRUE); y+=32; }
    }
    MoveWindow(out,W-110,18,90,32,TRUE); MoveWindow(find,200,82,220,28,TRUE); MoveWindow(refresh,430,80,80,32,TRUE);
    MoveWindow(lv,200,125,W-220,H-145,TRUE);
    char p=in?perm():'-'; const Module *m=&MODULES[cur]; int x=520;
    int canAdd=in&&m->fields&&(p=='W'||p=='A'||(p=='O'&&!strcmp(m->name,"Reservations")));
    int canEdit=in&&m->fields&&(p=='W'||p=='E'), canArch=in&&m->archive&&p=='W';
    HWND b[]={add,edit,arch}; int s[]={canAdd,canEdit,canArch};
    for(int i=0;i<3;i++){ ShowWindow(b[i],s[i]); if(s[i]){ MoveWindow(b[i],x,80,80,32,TRUE); x+=88; } }
    char list[80]=""; if(in&&m->actions) snprintf(list,80,"%s",m->actions);
    char *t=strtok(list,"|");
    for(int i=0;i<4;i++){
        int show=0;
        if(t){
            show=p=='W'||p=='A'||(p=='O'&&(!strcmp(t,"Cancel")||!strcmp(t,"Receipt")));
            if(show){ SetWindowText(act[i],t); MoveWindow(act[i],x,80,90,32,TRUE); x+=98; }
            t=strtok(NULL,"|");
        }
        ShowWindow(act[i],show);
    }
    InvalidateRect(win,NULL,TRUE);
}
static void load(void){
    char q[2048],s[64]; const Module *m=&MODULES[cur];
    if(perm()=='O') snprintf(q,sizeof q,m->own,g_guest); else snprintf(q,sizeof q,"%s",m->sql);
    GetWindowText(find,s,64); ui_fill(lv,q,s);
}
static void do_login(void){
    char u[64],p[64],eu[130],ep[130]; GetWindowText(user,u,64); GetWindowText(pass,p,64); db_esc(eu,u); db_esc(ep,p);
    MYSQL_RES *r=db_query("SELECT id,role_id,IFNULL(guest_id,0) FROM users WHERE username='%s' AND pass_hash=SHA2(CONCAT(salt,'%s'),256) AND active=1",eu,ep);
    if(!r) return;
    MYSQL_ROW v=mysql_fetch_row(r);
    if(v){ g_uid=atoi(v[0]); g_role=atoi(v[1]); g_guest=atoi(v[2]); }
    mysql_free_result(r); SetWindowText(pass,"");
    if(!g_uid){ MessageBox(win,"Wrong username or password.","HMS",MB_ICONWARNING); return; }
    cur=0; db_log("Login","users"); layout(); load();
}
static void selected(char *id){
    int i=ListView_GetNextItem(lv,-1,LVNI_SELECTED); *id=0;
    if(i>=0) ListView_GetItemText(lv,i,0,id,16);
}
static void command(int c,int note){
    char id[16],t[32]; const Module *m=&MODULES[cur];
    if(!g_uid){ if(c==221||c==IDOK) do_login(); return; }
    if(c==230){ if(note==EN_CHANGE) load(); return; }
    if(c>=100&&c<100+MODULE_COUNT){ cur=c-100; SetWindowText(find,""); layout(); load(); return; }
    if(c==220){ g_uid=0; ListView_DeleteAllItems(lv); layout(); return; }
    selected(id);
    if(c==200) form_open(win,m,"");
    else if(c==201||c==202||(c>=210&&c<214)){
        if(!*id){ MessageBox(win,"Select a row first.","HMS",0); return; }
        if(c==201) form_open(win,m,id);
        else if(c==202){
            if(MessageBox(win,"Archive this record?","Confirm",MB_YESNO)==IDYES&&!db_exec("UPDATE %s SET active=0 WHERE id=%d",m->table,atoi(id))) db_log("Archive",m->table);
        } else { GetWindowText(act[c-210],t,32); run_action(win,t,id); }
    }
    load();
}
static void text(HDC d,HFONT f,COLORREF c,int x,int y,const char *s){ SelectObject(d,f); SetTextColor(d,c); TextOut(d,x,y,s,strlen(s)); }
static void box(HDC d,int l,int t,int r,int b,COLORREF c){ RECT q={l,t,r,b}; HBRUSH h=CreateSolidBrush(c); FillRect(d,&q,h); DeleteObject(h); }
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM l){
    switch(m){
    case WM_SIZE: if(lv) layout(); return 0;
    case WM_COMMAND: command(LOWORD(a),HIWORD(a)); return 0;
    case WM_DRAWITEM: ui_draw_button((DRAWITEMSTRUCT*)l); return TRUE;
    case WM_PAINT:{
        PAINTSTRUCT p; HDC d=BeginPaint(w,&p); RECT r; GetClientRect(w,&r); SetBkMode(d,TRANSPARENT);
        int W=r.right,H=r.bottom;
        if(!g_uid){
            box(d,0,0,W,H,PURPLE); box(d,W/2-180,H/2-150,W/2+180,H/2+130,WHITE); box(d,W/2-180,H/2-156,W/2+180,H/2-150,CYAN);
            text(d,g_big,PURPLE,W/2-140,H/2-132,"Hotel Management");
            text(d,g_font,PURPLE,W/2-140,H/2-72,"Username"); text(d,g_font,PURPLE,W/2-140,H/2-7,"Password");
        } else {
            box(d,0,0,W,H,WHITE); box(d,0,0,180,H,PURPLE); box(d,180,0,W,64,PALE); box(d,180,64,W,68,CYAN);
            text(d,g_big,WHITE,20,18,"HMS"); text(d,g_big,PURPLE,200,18,MODULES[cur].name);
        }
        EndPaint(w,&p); return 0; }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProc(w,m,a,l);
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE prev,LPSTR cmd,int show){
    INITCOMMONCONTROLSEX ic={sizeof ic,ICC_LISTVIEW_CLASSES}; InitCommonControlsEx(&ic);
    g_font=CreateFont(-15,0,0,0,FW_MEDIUM,0,0,0,0,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    g_big=CreateFont(-24,0,0,0,FW_BOLD,0,0,0,0,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    if(!db_connect()) return 1;
    WNDCLASS c={0}; c.lpfnWndProc=proc; c.hInstance=h; c.lpszClassName="Hms"; c.hCursor=LoadCursor(NULL,IDC_ARROW); RegisterClass(&c);
    win=CreateWindow("Hms","Hotel Management System",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,40,20,1200,720,NULL,NULL,h,NULL);
    user=ui_edit(win,231,0); pass=ui_edit(win,232,ES_PASSWORD); login=ui_button(win,"Sign in",221);
    find=ui_edit(win,230,0); SendMessage(find,EM_SETCUEBANNER,TRUE,(LPARAM)L"Search...");
    add=ui_button(win,"Add",200); edit=ui_button(win,"Edit",201); arch=ui_button(win,"Archive",202);
    refresh=ui_button(win,"Refresh",203); out=ui_button(win,"Log out",220);
    for(int i=0;i<4;i++) act[i]=ui_button(win,"",210+i);
    for(int i=0;i<MODULE_COUNT;i++) nav[i]=ui_button(win,MODULES[i].name,100+i);
    lv=CreateWindow(WC_LISTVIEW,"",WS_CHILD|WS_TABSTOP|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,0,0,10,10,win,NULL,h,NULL);
    ListView_SetExtendedListViewStyle(lv,LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES);
    SendMessage(lv,WM_SETFONT,(WPARAM)g_font,0); ListView_SetTextColor(lv,RGB(46,16,101));
    ShowWindow(win,show); layout(); SetFocus(user);
    MSG msg;
    while(GetMessage(&msg,NULL,0,0)) if(!IsDialogMessage(win,&msg)){ TranslateMessage(&msg); DispatchMessage(&msg); }
    return 0;
}
