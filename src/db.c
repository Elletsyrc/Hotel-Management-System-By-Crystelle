#include "app.h"
#include <stdarg.h>
static MYSQL *db;
static void fail(void){ MessageBox(NULL,mysql_error(db),"Database",MB_ICONWARNING); }
int db_connect(void){
    char h[64],u[64],p[64],n[64];
    GetPrivateProfileString("db","host","127.0.0.1",h,64,".\\hms.ini");
    GetPrivateProfileString("db","user","root",u,64,".\\hms.ini");
    GetPrivateProfileString("db","password","",p,64,".\\hms.ini");
    GetPrivateProfileString("db","name","hotel_db",n,64,".\\hms.ini");
    db=mysql_init(NULL);
    my_bool off=0; /* XAMPP on localhost has no SSL */
    mysql_options(db,MYSQL_OPT_SSL_ENFORCE,&off);
    mysql_options(db,MYSQL_OPT_SSL_VERIFY_SERVER_CERT,&off);
    if(!mysql_real_connect(db,h,u,p,n,GetPrivateProfileInt("db","port",3306,".\\hms.ini"),NULL,0)){ fail(); return 0; }
    mysql_set_character_set(db,"latin1");
    return !db_exec("SET SESSION sql_mode='STRICT_ALL_TABLES'");
}
static int run(const char *f,va_list a){
    static char q[8192];
    if(vsnprintf(q,sizeof q,f,a)>=(int)sizeof q){ MessageBox(NULL,"Input too long","HMS",0); return 1; }
    if(mysql_query(db,q)){ fail(); return 1; }
    return 0;
}
int db_exec(const char *f,...){ va_list a; va_start(a,f); int r=run(f,a); va_end(a); return r; }
MYSQL_RES *db_query(const char *f,...){
    va_list a; va_start(a,f); int r=run(f,a); va_end(a);
    return r?NULL:mysql_store_result(db);
}
int db_value(char *out,int n,const char *f,...){
    va_list a; va_start(a,f); int r=run(f,a); va_end(a);
    if(r) return 0;
    MYSQL_RES *res=mysql_store_result(db); if(!res) return 0;
    MYSQL_ROW row=mysql_fetch_row(res); int ok=row!=NULL;
    if(ok) snprintf(out,n,"%s",row[0]?row[0]:"");
    mysql_free_result(res); return ok;
}
/* out must hold 2*strlen(in)+1 bytes */
void db_esc(char *out,const char *in){ mysql_real_escape_string(db,out,in,strlen(in)); }
void db_log(const char *a,const char *w){
    db_exec("INSERT INTO audit_logs(user_id,action,target) VALUES(%d,'%s','%s')",g_uid,a,w);
}
