#include "app.h"
#define RES "SELECT r.id ID,g.full_name Guest,rm.number Room,r.check_in CheckIn,r.check_out CheckOut,r.status Status,r.rate Rate,r.discount Discount,r.requests Requests FROM reservations r JOIN guests g ON g.id=r.guest_id JOIN rooms rm ON rm.id=r.room_id"
/* perm order: Admin, Manager, Receptionist, Housekeeping, Accountant, Guest.
   W=full, A=add+view, E=edit+view, V=view, O=own records, -=hidden */
Module MODULES[]={
{"Dashboard","VVVVVO","SELECT 'Vacant rooms' Metric,COUNT(*) Value FROM rooms WHERE status='Vacant' AND active=1 UNION ALL SELECT 'Occupied rooms',COUNT(*) FROM rooms WHERE status='Occupied' UNION ALL SELECT 'Dirty rooms',COUNT(*) FROM rooms WHERE status='Dirty' UNION ALL SELECT 'Arrivals today',COUNT(*) FROM reservations WHERE check_in=CURDATE() AND status IN('Pending','Confirmed') UNION ALL SELECT 'Departures due',COUNT(*) FROM reservations WHERE check_out<=CURDATE() AND status='CheckedIn'",RES" WHERE r.guest_id=%d",NULL,NULL,0,NULL},
{"Rooms","WWVVVV","SELECT r.id ID,r.number Room,t.name Type,t.rate Rate,t.description Description,r.status Status FROM rooms r JOIN room_types t ON t.id=r.type_id WHERE r.active=1",NULL,"rooms","number:Room number;type_id:Room type ID;status:Status (Vacant/Occupied/Dirty/Maintenance)",1,NULL},
{"Room Types","WW----","SELECT id ID,name Name,rate Rate,description Description FROM room_types WHERE active=1",NULL,"room_types","name:Name;rate:Nightly rate;description:Description",1,NULL},
{"Guests","WWW-VO","SELECT id ID,full_name Name,phone Phone,email Email,id_number IDNumber,preferences Preferences FROM guests WHERE active=1","SELECT id ID,full_name Name,phone Phone,email Email FROM guests WHERE id=%d","guests","full_name:Full name;phone:Phone;email:Email;id_number:ID number;preferences:Preferences",1,NULL},
{"Reservations","WWW-VO",RES" ORDER BY r.id DESC",RES" WHERE r.guest_id=%d","reservations","guest_id:Guest ID;room_id:Room ID (see Rooms);check_in:Check-in (YYYY-MM-DD);check_out:Check-out (YYYY-MM-DD);requests:Special requests",0,"Confirm|Check In|Check Out|Cancel"},
{"Discounts","EE----",RES" WHERE r.status NOT IN('Cancelled','CheckedOut')",NULL,"reservations","discount:Discount amount",0,NULL},
{"Services","WWV---","SELECT id ID,name Name,price Price FROM services WHERE active=1",NULL,"services","name:Name;price:Price",1,NULL},
{"Service Charges","AAA-V-","SELECT s.id ID,s.reservation_id Reservation,v.name Service,s.qty Qty,s.price Price FROM service_transactions s JOIN services v ON v.id=s.service_id",NULL,"service_transactions","reservation_id:Reservation ID;service_id:Service ID;qty:Quantity",0,NULL},
{"Billing","VVV-VO","SELECT * FROM v_bills","SELECT * FROM v_bills WHERE guest_id=%d",NULL,NULL,0,NULL},
{"Payments","AAA-AO","SELECT id ID,reservation_id Reservation,amount Amount,method Method,paid_at PaidAt FROM payments ORDER BY id DESC","SELECT p.id ID,p.reservation_id Reservation,p.amount Amount,p.method Method,p.paid_at PaidAt FROM payments p JOIN reservations r ON r.id=p.reservation_id WHERE r.guest_id=%d","payments","reservation_id:Reservation ID;amount:Amount (negative = refund);method:Method (Cash/Card/GCash)",0,"Receipt"},
{"Housekeeping","WWVE--","SELECT h.id ID,r.number Room,e.full_name Staff,h.status Status,h.notes Notes FROM housekeeping_tasks h JOIN rooms r ON r.id=h.room_id LEFT JOIN employees e ON e.id=h.employee_id ORDER BY h.id DESC",NULL,"housekeeping_tasks","room_id:Room ID;employee_id:Employee ID;status:Status (Pending/InProgress/Cleaned/Inspected);notes:Notes",0,NULL},
{"Maintenance","WWAA--","SELECT m.id ID,r.number Room,m.issue Issue,e.full_name Assigned,m.status Status,m.reported_at Reported FROM maintenance_requests m JOIN rooms r ON r.id=m.room_id LEFT JOIN employees e ON e.id=m.employee_id ORDER BY m.id DESC",NULL,"maintenance_requests","room_id:Room ID;issue:Issue;employee_id:Employee ID;status:Status (Open/InProgress/Resolved)",0,NULL},
{"Revenue","VV--V-","SELECT DATE(paid_at) Day,SUM(amount) Revenue FROM payments GROUP BY DATE(paid_at) UNION ALL SELECT DATE_FORMAT(paid_at,'%Y-%m'),SUM(amount) FROM payments GROUP BY DATE_FORMAT(paid_at,'%Y-%m') ORDER BY Day DESC",NULL,NULL,NULL,0,NULL},
{"Reports","VV----","SELECT 'Occupancy %' Report,ROUND(100*SUM(status='Occupied')/COUNT(*),1) Value FROM rooms WHERE active=1 UNION ALL SELECT CONCAT('Reservations: ',status),COUNT(*) FROM reservations GROUP BY status UNION ALL SELECT CONCAT('Bookings for ',t.name),COUNT(*) FROM reservations r JOIN rooms m ON m.id=r.room_id JOIN room_types t ON t.id=m.type_id WHERE r.status<>'Cancelled' GROUP BY t.name UNION ALL SELECT 'Registered guests',COUNT(*) FROM guests",NULL,NULL,NULL,0,NULL},
{"Employees","WW----","SELECT id ID,full_name Name,position Position,phone Phone FROM employees WHERE active=1",NULL,"employees","full_name:Full name;position:Position;phone:Phone",1,NULL},
{"Users","WV----","SELECT u.id ID,u.username Username,r.name Role,u.guest_id GuestID FROM users u JOIN roles r ON r.id=u.role_id WHERE u.active=1",NULL,"users","username:Username;pw:Password (blank keeps current);role_id:Role ID (1-6);guest_id:Guest ID (guest role only)",1,NULL},
{"Audit Log","V-----","SELECT a.id ID,u.username User,a.action Action,a.target Target,a.at Time FROM audit_logs a JOIN users u ON u.id=a.user_id ORDER BY a.id DESC LIMIT 500",NULL,NULL,NULL,0,NULL}
};
const int MODULE_COUNT=sizeof MODULES/sizeof *MODULES;

static void receipt(const char *id){
    MYSQL_RES *r=db_query("SELECT p.id,g.full_name,p.reservation_id,p.amount,p.method,p.paid_at FROM payments p JOIN reservations x ON x.id=p.reservation_id JOIN guests g ON g.id=x.guest_id WHERE p.id=%d",atoi(id));
    if(!r) return;
    MYSQL_ROW v=mysql_fetch_row(r); char file[64]; snprintf(file,64,"receipt_%d.txt",atoi(id));
    FILE *f=v?fopen(file,"w"):NULL;
    if(f){
        fprintf(f,"HOTEL RECEIPT #%s\nGuest: %s\nReservation: %s\nAmount: %s\nMethod: %s\nDate: %s\n",v[0],v[1],v[2],v[3],v[4],v[5]);
        fclose(f); ShellExecute(NULL,"open",file,NULL,NULL,SW_SHOW);
    }
    mysql_free_result(r);
}
void run_action(HWND w,const char *a,const char *id){
    int n=atoi(id), bad=0; char ok[8]="0";
    if(!strcmp(a,"Receipt")){ receipt(id); return; }
    if(MessageBox(w,a,"Confirm action",MB_YESNO|MB_ICONQUESTION)!=IDYES) return;
    if(db_exec("START TRANSACTION")) return;
    db_value(ok,8,"SELECT id FROM reservations WHERE id=%d FOR UPDATE",n);
    if(!strcmp(a,"Confirm")){
        db_value(ok,8,"SELECT status='Pending' FROM reservations WHERE id=%d",n);
        if(atoi(ok)) bad=db_exec("UPDATE reservations SET status='Confirmed' WHERE id=%d",n);
    } else if(!strcmp(a,"Cancel")){
        db_value(ok,8,"SELECT status IN('Pending','Confirmed') FROM reservations WHERE id=%d",n);
        if(atoi(ok)) bad=db_exec("UPDATE reservations SET status='Cancelled' WHERE id=%d",n);
    } else if(!strcmp(a,"Check In")){
        db_value(ok,8,"SELECT r.status='Confirmed' AND m.status='Vacant' AND CURDATE()>=r.check_in AND CURDATE()<r.check_out FROM reservations r JOIN rooms m ON m.id=r.room_id WHERE r.id=%d",n);
        if(atoi(ok)) bad=db_exec("UPDATE reservations r JOIN rooms m ON m.id=r.room_id SET r.status='CheckedIn',m.status='Occupied' WHERE r.id=%d",n)
            || db_exec("INSERT INTO check_ins(reservation_id,user_id) VALUES(%d,%d)",n,g_uid);
    } else {
        db_value(ok,8,"SELECT Status='CheckedIn' AND Balance<=0 FROM v_bills WHERE ID=%d",n);
        if(atoi(ok)) bad=db_exec("INSERT INTO invoices(reservation_id,total) SELECT ID,Total FROM v_bills WHERE ID=%d",n)
            || db_exec("UPDATE reservations r JOIN rooms m ON m.id=r.room_id SET r.check_out=GREATEST(r.check_out,CURDATE()),r.status='CheckedOut',m.status='Dirty' WHERE r.id=%d",n)
            || db_exec("INSERT INTO check_outs(reservation_id,user_id) VALUES(%d,%d)",n,g_uid)
            || db_exec("INSERT INTO housekeeping_tasks(room_id) SELECT room_id FROM reservations WHERE id=%d",n);
    }
    if(!atoi(ok)||bad){
        db_exec("ROLLBACK");
        if(!bad) MessageBox(w,"Not allowed.\nCheck In: Confirmed booking, vacant room, date within stay.\nCheck Out: checked in and balance fully paid.\nConfirm/Cancel: booking not yet checked in.","HMS",MB_ICONINFORMATION);
        return;
    }
    db_log(a,"reservations"); db_exec("COMMIT");
}
