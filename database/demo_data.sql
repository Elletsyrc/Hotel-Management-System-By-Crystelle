-- Run once, after hotel_db.sql. Adds sample records.
USE hotel_db;
START TRANSACTION;
INSERT INTO rooms(number,type_id) SELECT CONCAT('D',seq),(SELECT MIN(id) FROM room_types)+(seq MOD 3) FROM seq_1_to_40;
INSERT INTO guests(full_name,phone,email,id_number)
SELECT CONCAT(ELT(1+(seq MOD 10),'Ana','Ben','Carla','Dino','Ella','Franco','Gina','Hugo','Iris','Jomar'),' ',ELT(1+((seq-1) DIV 10),'Santos','Reyes','Cruz','Garcia')),
CONCAT('0917',LPAD(seq,7,'0')),CONCAT('demo',seq,'@example.com'),CONCAT('ID-',1000+seq) FROM seq_1_to_40;
CREATE TEMPORARY TABLE demo AS SELECT seq,r.id room_id,g.id guest_id FROM seq_1_to_40
JOIN rooms r ON r.number=CONCAT('D',seq) JOIN guests g ON g.email=CONCAT('demo',seq,'@example.com');
INSERT INTO reservations(guest_id,room_id,check_in,check_out,status) SELECT guest_id,room_id,
CURDATE()+INTERVAL (CASE WHEN seq<=10 THEN -20 WHEN seq<=20 THEN -1 WHEN seq<=30 THEN 0 ELSE 5 END) DAY,
CURDATE()+INTERVAL (CASE WHEN seq<=10 THEN -18 WHEN seq<=30 THEN 2 ELSE 7 END) DAY,
CASE WHEN seq<=10 THEN 'CheckedOut' WHEN seq<=20 THEN 'CheckedIn' WHEN seq<=30 THEN 'Confirmed' WHEN seq<=36 THEN 'Pending' ELSE 'Cancelled' END FROM demo;
INSERT INTO service_transactions(reservation_id,service_id,qty) SELECT x.id,(SELECT MIN(id) FROM services),2 FROM reservations x JOIN demo d ON d.room_id=x.room_id WHERE d.seq<=20;
INSERT INTO payments(reservation_id,amount,method,paid_at) SELECT b.ID,IF(d.seq<=10,b.Balance,1000),IF(d.seq MOD 2,'Cash','GCash'),IF(d.seq<=10,x.check_out,NOW())
FROM v_bills b JOIN reservations x ON x.id=b.ID JOIN demo d ON d.room_id=x.room_id WHERE d.seq<=20;
INSERT INTO invoices(reservation_id,total) SELECT b.ID,b.Total FROM v_bills b JOIN reservations x ON x.id=b.ID JOIN demo d ON d.room_id=x.room_id WHERE d.seq<=10;
INSERT INTO check_ins(reservation_id,user_id,at) SELECT x.id,1,x.check_in FROM reservations x JOIN demo d ON d.room_id=x.room_id WHERE d.seq<=20;
INSERT INTO check_outs(reservation_id,user_id,at) SELECT x.id,1,x.check_out FROM reservations x JOIN demo d ON d.room_id=x.room_id WHERE d.seq<=10;
UPDATE rooms r JOIN demo d ON d.room_id=r.id SET r.status=CASE WHEN d.seq<=5 THEN 'Dirty' WHEN d.seq BETWEEN 11 AND 20 THEN 'Occupied' ELSE 'Vacant' END;
INSERT INTO employees(full_name,position,phone) SELECT CONCAT('Staff Member ',seq),ELT(1+(seq MOD 3),'Receptionist','Housekeeper','Technician'),CONCAT('0928',LPAD(seq,7,'0')) FROM seq_1_to_10;
INSERT INTO housekeeping_tasks(room_id,employee_id,status) SELECT room_id,(SELECT MAX(id) FROM employees),IF(seq<=5,'Pending','Cleaned') FROM demo WHERE seq<=20;
INSERT INTO maintenance_requests(room_id,issue) SELECT room_id,'Aircon needs repair' FROM demo WHERE seq>35;
COMMIT;
