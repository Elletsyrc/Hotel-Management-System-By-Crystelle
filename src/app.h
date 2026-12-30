#ifndef APP_H
#define APP_H
#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>
#include <mysql.h>
#include <stdio.h>
#include <string.h>
#define PURPLE RGB(91,33,182)
#define CYAN   RGB(6,182,212)
#define WHITE  RGB(255,255,255)
#define PALE   RGB(245,243,255)
typedef struct { const char *name,*perm,*sql,*own,*table,*fields; int archive; const char *actions; } Module;
extern Module MODULES[]; extern const int MODULE_COUNT;
extern int g_uid,g_role,g_guest; extern HFONT g_font,g_big;
int db_connect(void); int db_exec(const char *f,...); MYSQL_RES *db_query(const char *f,...);
int db_value(char *out,int n,const char *f,...); void db_esc(char *out,const char *in); void db_log(const char *a,const char *w);
HWND ui_button(HWND p,const char *t,int id); void ui_draw_button(DRAWITEMSTRUCT *d);
HWND ui_edit(HWND p,int id,DWORD style); void ui_fill(HWND lv,const char *sql,const char *find);
void form_open(HWND owner,const Module *m,const char *id);
void run_action(HWND w,const char *action,const char *id);
#endif
