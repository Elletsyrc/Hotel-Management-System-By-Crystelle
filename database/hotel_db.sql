CREATE DATABASE hotel_db;
USE hotel_db;
CREATE TABLE roles(id INT AUTO_INCREMENT PRIMARY KEY,name VARCHAR(30) NOT NULL) ENGINE=InnoDB;
CREATE TABLE guests(id INT AUTO_INCREMENT PRIMARY KEY,full_name VARCHAR(100) NOT NULL,phone VARCHAR(30),email VARCHAR(100),id_number VARCHAR(50),preferences VARCHAR(255),active TINYINT DEFAULT 1) ENGINE=InnoDB;
CREATE TABLE users(id INT AUTO_INCREMENT PRIMARY KEY,username VARCHAR(40) NOT NULL UNIQUE,salt CHAR(36),pass_hash CHAR(64) NOT NULL,role_id INT NOT NULL,guest_id INT,active TINYINT DEFAULT 1,FOREIGN KEY(role_id) REFERENCES roles(id),FOREIGN KEY(guest_id) REFERENCES guests(id)) ENGINE=InnoDB;
CREATE TABLE employees(id INT AUTO_INCREMENT PRIMARY KEY,full_name VARCHAR(100) NOT NULL,position VARCHAR(50),phone VARCHAR(30),active TINYINT DEFAULT 1) ENGINE=InnoDB;
CREATE TABLE room_types(id INT AUTO_INCREMENT PRIMARY KEY,name VARCHAR(50) NOT NULL,rate DECIMAL(10,2) NOT NULL,description VARCHAR(255),active TINYINT DEFAULT 1) ENGINE=InnoDB;
CREATE TABLE rooms(id INT AUTO_INCREMENT PRIMARY KEY,number VARCHAR(10) NOT NULL UNIQUE,type_id INT NOT NULL,status ENUM('Vacant','Occupied','Dirty','Maintenance') DEFAULT 'Vacant',active TINYINT DEFAULT 1,FOREIGN KEY(type_id) REFERENCES room_types(id)) ENGINE=InnoDB;
CREATE TABLE reservations(id INT AUTO_INCREMENT PRIMARY KEY,guest_id INT NOT NULL,room_id INT NOT NULL,check_in DATE NOT NULL,check_out DATE NOT NULL,status ENUM('Pending','Confirmed','CheckedIn','CheckedOut','Cancelled') DEFAULT 'Pending',rate DECIMAL(10,2),discount DECIMAL(10,2) NOT NULL DEFAULT 0,requests VARCHAR(255),FOREIGN KEY(guest_id) REFERENCES guests(id),FOREIGN KEY(room_id) REFERENCES rooms(id)) ENGINE=InnoDB;
CREATE TABLE services(id INT AUTO_INCREMENT PRIMARY KEY,name VARCHAR(60) NOT NULL,price DECIMAL(10,2) NOT NULL,active TINYINT DEFAULT 1) ENGINE=InnoDB;
CREATE TABLE service_transactions(id INT AUTO_INCREMENT PRIMARY KEY,reservation_id INT NOT NULL,service_id INT NOT NULL,qty INT NOT NULL DEFAULT 1,price DECIMAL(10,2),FOREIGN KEY(reservation_id) REFERENCES reservations(id),FOREIGN KEY(service_id) REFERENCES services(id)) ENGINE=InnoDB;
CREATE TABLE payments(id INT AUTO_INCREMENT PRIMARY KEY,reservation_id INT NOT NULL,amount DECIMAL(10,2) NOT NULL,method ENUM('Cash','Card','GCash') DEFAULT 'Cash',paid_at DATETIME DEFAULT CURRENT_TIMESTAMP,FOREIGN KEY(reservation_id) REFERENCES reservations(id)) ENGINE=InnoDB;
CREATE TABLE invoices(id INT AUTO_INCREMENT PRIMARY KEY,reservation_id INT NOT NULL,total DECIMAL(10,2),issued_at DATETIME DEFAULT CURRENT_TIMESTAMP,FOREIGN KEY(reservation_id) REFERENCES reservations(id)) ENGINE=InnoDB;
CREATE TABLE check_ins(id INT AUTO_INCREMENT PRIMARY KEY,reservation_id INT NOT NULL,user_id INT,at DATETIME DEFAULT CURRENT_TIMESTAMP) ENGINE=InnoDB;
CREATE TABLE check_outs(id INT AUTO_INCREMENT PRIMARY KEY,reservation_id INT NOT NULL,user_id INT,at DATETIME DEFAULT CURRENT_TIMESTAMP) ENGINE=InnoDB;
CREATE TABLE housekeeping_tasks(id INT AUTO_INCREMENT PRIMARY KEY,room_id INT NOT NULL,employee_id INT,status ENUM('Pending','InProgress','Cleaned','Inspected') DEFAULT 'Pending',notes VARCHAR(255),FOREIGN KEY(room_id) REFERENCES rooms(id),FOREIGN KEY(employee_id) REFERENCES employees(id)) ENGINE=InnoDB;
CREATE TABLE maintenance_requests(id INT AUTO_INCREMENT PRIMARY KEY,room_id INT NOT NULL,issue VARCHAR(255) NOT NULL,employee_id INT,status ENUM('Open','InProgress','Resolved') DEFAULT 'Open',reported_at DATETIME DEFAULT CURRENT_TIMESTAMP,FOREIGN KEY(room_id) REFERENCES rooms(id),FOREIGN KEY(employee_id) REFERENCES employees(id)) ENGINE=InnoDB;
CREATE TABLE audit_logs(id INT AUTO_INCREMENT PRIMARY KEY,user_id INT,action VARCHAR(30),target VARCHAR(40),at DATETIME DEFAULT CURRENT_TIMESTAMP) ENGINE=InnoDB;

CREATE VIEW v_bills AS SELECT x.ID,x.guest_id,x.Guest,x.Status,x.RoomCharge,x.Services,x.RoomCharge+x.Services-x.Discount Total,x.Paid,x.RoomCharge+x.Services-x.Discount-x.Paid Balance FROM (
 SELECT r.id ID,r.guest_id,g.full_name Guest,r.status Status,r.discount Discount,
 r.rate*GREATEST(DATEDIFF(IF(r.status='CheckedIn',GREATEST(r.check_out,CURDATE()),r.check_out),r.check_in),1) RoomCharge,
 (SELECT IFNULL(SUM(qty*price),0) FROM service_transactions WHERE reservation_id=r.id) Services,
 (SELECT IFNULL(SUM(amount),0) FROM payments WHERE reservation_id=r.id) Paid
 FROM reservations r JOIN guests g ON g.id=r.guest_id WHERE r.status<>'Cancelled') x;

DELIMITER $$
CREATE TRIGGER res_bi BEFORE INSERT ON reservations FOR EACH ROW BEGIN
  DECLARE v INT;
  SELECT id INTO v FROM rooms WHERE id=NEW.room_id FOR UPDATE;
  IF NEW.check_out<=NEW.check_in THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Check-out must be after check-in'; END IF;
  IF NEW.status IN('Pending','Confirmed','CheckedIn') AND EXISTS(SELECT 1 FROM reservations WHERE room_id=NEW.room_id AND id<>IFNULL(NEW.id,0) AND status IN('Pending','Confirmed','CheckedIn') AND check_in<NEW.check_out AND check_out>NEW.check_in)
  THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Room already booked for these dates'; END IF;
  SET NEW.rate=(SELECT t.rate FROM rooms m JOIN room_types t ON t.id=m.type_id WHERE m.id=NEW.room_id);
END$$
CREATE TRIGGER res_bu BEFORE UPDATE ON reservations FOR EACH ROW BEGIN
  DECLARE v INT;
  SELECT id INTO v FROM rooms WHERE id=NEW.room_id FOR UPDATE;
  IF NEW.check_out<=NEW.check_in THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Check-out must be after check-in'; END IF;
  IF NEW.status IN('Pending','Confirmed','CheckedIn') AND EXISTS(SELECT 1 FROM reservations WHERE room_id=NEW.room_id AND id<>IFNULL(NEW.id,0) AND status IN('Pending','Confirmed','CheckedIn') AND check_in<NEW.check_out AND check_out>NEW.check_in)
  THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Room already booked for these dates'; END IF;
  IF NEW.room_id<>OLD.room_id OR NEW.check_in<>OLD.check_in THEN
    IF OLD.status NOT IN('Pending','Confirmed') THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='This stay can no longer be moved'; END IF;
    SET NEW.rate=(SELECT t.rate FROM rooms m JOIN room_types t ON t.id=m.type_id WHERE m.id=NEW.room_id);
  END IF;
END$$
CREATE TRIGGER svc_bi BEFORE INSERT ON service_transactions FOR EACH ROW SET NEW.price=(SELECT price FROM services WHERE id=NEW.service_id)$$
CREATE TRIGGER hk_au AFTER UPDATE ON housekeeping_tasks FOR EACH ROW
  UPDATE rooms SET status='Vacant' WHERE id=NEW.room_id AND status='Dirty' AND NEW.status IN('Cleaned','Inspected')$$
CREATE TRIGGER mt_ai AFTER INSERT ON maintenance_requests FOR EACH ROW
  UPDATE rooms SET status='Maintenance' WHERE id=NEW.room_id AND status<>'Occupied'$$
CREATE TRIGGER mt_au AFTER UPDATE ON maintenance_requests FOR EACH ROW
  UPDATE rooms SET status='Dirty' WHERE id=NEW.room_id AND status='Maintenance' AND NEW.status='Resolved'$$
DELIMITER ;

INSERT INTO roles(name) VALUES('Administrator'),('Manager'),('Receptionist'),('Housekeeping'),('Accountant'),('Guest');
INSERT INTO guests(full_name,phone) VALUES('Sample Guest','09170000000');
INSERT INTO room_types(name,rate,description) VALUES('Standard',1500,'1 queen bed'),('Deluxe',2500,'King bed, balcony'),('Suite',4500,'Living area');
INSERT INTO rooms(number,type_id) VALUES('101',1),('102',1),('201',2),('301',3);
INSERT INTO services(name,price) VALUES('Breakfast',350),('Laundry',200),('Late check-out',500);
INSERT INTO users(username,salt,pass_hash,role_id,guest_id) VALUES('admin','s1',SHA2('s1hms123',256),1,NULL);
INSERT INTO users(username,salt,pass_hash,role_id,guest_id) VALUES('manager','s2',SHA2('s2hms123',256),2,NULL);
INSERT INTO users(username,salt,pass_hash,role_id,guest_id) VALUES('desk','s3',SHA2('s3hms123',256),3,NULL);
INSERT INTO users(username,salt,pass_hash,role_id,guest_id) VALUES('house','s4',SHA2('s4hms123',256),4,NULL);
INSERT INTO users(username,salt,pass_hash,role_id,guest_id) VALUES('cashier','s5',SHA2('s5hms123',256),5,NULL);
INSERT INTO users(username,salt,pass_hash,role_id,guest_id) VALUES('guest','s6',SHA2('s6hms123',256),6,1);
