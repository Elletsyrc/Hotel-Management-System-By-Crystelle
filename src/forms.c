#include "app.h"
static const Module *M; static char rid[16],cols[8][32],labels[8][64]; static int count,done; static HWND edits[8];
static void save(HWND w){
    char q[6000]="",v[256],e[520]; int len=0;
    for(int i=0;i<count;i++){
        GetWindowText(edits[i],v,sizeof v); db_esc(e,v);
        if(!*v&&(!*rid||!strcmp(cols[i],"pw"))) continue;
        if(!strcmp(cols[i],"amount")&&g_role==3&&atof(v)<=0){ MessageBox(w,"Refunds need an accountant or manager.","HMS",0); return; }
        if(!strcmp(cols[i],"pw")) len+=snprintf(q+len,sizeof q-len,"salt=UUID(),pass_hash=SHA2(CONCAT(salt,'%s'),256),",e);
        else if(*v) len+=snprintf(q+len,sizeof q-len,"%s='%s',",cols[i],e);
        else len+=snprintf(q+len,sizeof q-len,"%s=NULL,",cols[i]);
    }
    if(g_role==6) len+=snprintf(q+len,sizeof q-len,"guest_id=%d,",g_guest);
    if(!len) return;
    q[len-1]=0;
    int bad=*rid?db_exec("UPDATE %s SET %s WHERE id=%s",M->table,q,rid):db_exec("INSERT INTO %s SET %s",M->table,q);
    if(!bad){ db_log(*rid?"Edit":"Add",M->table); done=1; DestroyWindow(w); }
}
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM l){
    if(m==WM_COMMAND){ if(LOWORD(a)==IDOK) save(w); else if(LOWORD(a)==IDCANCEL) DestroyWindow(w); return 0; }
    if(m==WM_DRAWITEM){ ui_draw_button((DRAWITEMSTRUCT*)l); return TRUE; }
    if(m==WM_PAINT){
        PAINTSTRUCT p; HDC d=BeginPaint(w,&p); SelectObject(d,g_font); SetTextColor(d,PURPLE); SetBkMode(d,TRANSPARENT);
        for(int i=0;i<count;i++) TextOut(d,20,12+i*56,labels[i],strlen(labels[i]));
        EndPaint(w,&p); return 0;
    }
    if(m==WM_CLOSE){ DestroyWindow(w); return 0; }
    if(m==WM_DESTROY) done=1;
    return DefWindowProc(w,m,a,l);
}
void form_open(HWND owner,const Module *mod,const char *id){
    static int reg; char spec[512]; M=mod; count=done=0; snprintf(rid,16,"%s",id);
    if(!reg){ WNDCLASS c={0}; c.lpfnWndProc=proc; c.lpszClassName="HmsForm"; c.hbrBackground=CreateSolidBrush(PALE); c.hCursor=LoadCursor(NULL,IDC_ARROW); RegisterClass(&c); reg=1; }
    snprintf(spec,512,"%s",g_role==6?"room_id:Room ID (see Rooms);check_in:Check-in (YYYY-MM-DD);check_out:Check-out (YYYY-MM-DD);requests:Special requests":mod->fields);
    for(char *t=strtok(spec,";");t&&count<8;t=strtok(NULL,";"),count++){
        char *c=strchr(t,':'); *c=0; snprintf(cols[count],32,"%s",t); snprintf(labels[count],64,"%s",c+1);
    }
    HWND w=CreateWindow("HmsForm",mod->name,WS_POPUP|WS_CAPTION|WS_SYSMENU,300,100,420,count*56+110,owner,NULL,NULL,NULL);
    for(int i=0;i<count;i++){
        char v[256]="";
        edits[i]=ui_edit(w,300+i,strcmp(cols[i],"pw")?0:ES_PASSWORD); MoveWindow(edits[i],20,32+i*56,360,26,TRUE);
        if(*rid&&strcmp(cols[i],"pw")){ db_value(v,256,"SELECT %s FROM %s WHERE id=%s",cols[i],mod->table,rid); SetWindowText(edits[i],v); }
    }
    MoveWindow(ui_button(w,"Save",IDOK),160,count*56+20,100,34,TRUE);
    MoveWindow(ui_button(w,"Close",IDCANCEL),280,count*56+20,100,34,TRUE);
    EnableWindow(owner,FALSE); ShowWindow(w,SW_SHOW); SetFocus(edits[0]);
    MSG msg;
    while(!done&&GetMessage(&msg,NULL,0,0)) if(!IsDialogMessage(w,&msg)){ TranslateMessage(&msg); DispatchMessage(&msg); }
    EnableWindow(owner,TRUE); SetForegroundWindow(owner);
}
