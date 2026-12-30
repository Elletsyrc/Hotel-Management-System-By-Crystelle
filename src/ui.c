#include "app.h"
#include <shlwapi.h>
HWND ui_button(HWND p,const char *t,int id){
    HWND b=CreateWindow("BUTTON",t,WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,0,0,10,10,p,(HMENU)(INT_PTR)id,NULL,NULL);
    SendMessage(b,WM_SETFONT,(WPARAM)g_font,0); return b;
}
void ui_draw_button(DRAWITEMSTRUCT *d){
    char t[64]; GetWindowText(d->hwndItem,t,64);
    int nav=d->CtlID>=100&&d->CtlID<200;
    COLORREF c=(d->itemState&(ODS_SELECTED|ODS_FOCUS))?CYAN:PURPLE;
    HBRUSH b=CreateSolidBrush(c); FillRect(d->hDC,&d->rcItem,b); DeleteObject(b);
    if(nav){ RECT r=d->rcItem; r.right=r.left+4; b=CreateSolidBrush(CYAN); FillRect(d->hDC,&r,b); DeleteObject(b); }
    SetBkMode(d->hDC,TRANSPARENT); SetTextColor(d->hDC,WHITE); SelectObject(d->hDC,g_font);
    DrawText(d->hDC,t,-1,&d->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}
HWND ui_edit(HWND p,int id,DWORD style){
    HWND e=CreateWindowEx(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL|style,0,0,10,10,p,(HMENU)(INT_PTR)id,NULL,NULL);
    SendMessage(e,WM_SETFONT,(WPARAM)g_font,0); SendMessage(e,EM_SETLIMITTEXT,200,0); return e;
}
void ui_fill(HWND lv,const char *sql,const char *find){
    ListView_DeleteAllItems(lv);
    while(ListView_DeleteColumn(lv,0));
    MYSQL_RES *r=db_query("%s",sql); if(!r) return;
    int n=mysql_num_fields(r); MYSQL_FIELD *f=mysql_fetch_fields(r);
    for(int i=0;i<n;i++){
        LVCOLUMN c={0}; c.mask=LVCF_TEXT|LVCF_WIDTH; c.pszText=f[i].name; c.cx=i?150:100;
        ListView_InsertColumn(lv,i,&c);
    }
    MYSQL_ROW row; int y=0;
    while((row=mysql_fetch_row(r))){
        int hit=!*find;
        for(int i=0;i<n&&!hit;i++) hit=row[i]&&StrStrI(row[i],find);
        if(!hit) continue;
        LVITEM it={0}; it.mask=LVIF_TEXT; it.iItem=y; it.pszText=row[0]?row[0]:"";
        ListView_InsertItem(lv,&it);
        for(int i=1;i<n;i++) ListView_SetItemText(lv,y,i,row[i]?row[i]:"");
        y++;
    }
    mysql_free_result(r);
}
