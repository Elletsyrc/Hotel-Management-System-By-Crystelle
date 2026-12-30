![Hotel Management System](docs/banner.svg)

# Hotel Management System
A desktop-based Hotel Management System developed using C and MySQL, designed to streamline hotel operations through centralized reservation, room, guest, billing, and employee management.

## Overview
Departments share one database: the front desk books and checks in guests, payments settle the bill, check-out creates a cleaning task, and housekeeping returns the room to Vacant.

```mermaid
flowchart LR
  A[Pending] --> B[Confirmed] --> C[Checked in] --> D[Paid] --> E[Checked out] --> F[Cleaning] --> G[Vacant]
  A --> X[Cancelled]
  B --> X
```

## Features
### Reservation Management
Create, edit, confirm, cancel and search bookings. Database triggers reject overlapping dates for the same room.
### Room Management
Rooms, types, nightly rates and status (Vacant, Occupied, Dirty, Maintenance).
### Guest Management
Profiles, contact and ID details, preferences and booking records.
### Check-in and Check-out
Check-in needs a Confirmed booking and a Vacant room. Check-out needs a settled balance.
### Billing and Payment
Room nights, extra services, manager discounts, refunds (negative payments), invoices stored at check-out and text receipts.
### Housekeeping
Cleaning tasks with staff assignment and progress.
### Maintenance
Issue reports, assignment and repair status.
### Reports and Analytics
Daily and monthly revenue, occupancy, reservations by status, bookings per room type and guest count.

## User Roles and Permissions
| Module | Admin | Manager | Receptionist | Housekeeping | Accountant | Guest |
|---|---|---|---|---|---|---|
| Rooms | Full | Full | View | View | View | View |
| Guests | Full | Full | Full | - | View | Own |
| Reservations | Full | Full | Full | - | View | Own, request, cancel |
| Payments | Add | Add | Add, no refunds | - | Add | Own |
| Housekeeping | Full | Full | View | Update | - | - |
| Maintenance | Full | Full | Report | Report | - | - |
| Revenue | View | View | - | - | View | - |
| Users | Full | View | - | - | - | - |

## Technology Stack
C (C99), Win32 API, MariaDB Connector/C, MariaDB/MySQL from XAMPP.

## System Requirements
Windows 10 or 11, XAMPP, and MSYS2 (UCRT64).

## Installation and Setup
### Clone Repository
```bash
git clone https://github.com/YOUR-USERNAME/hotel-management-system.git
cd hotel-management-system
```
Or extract the ZIP.
### Install Dependencies
In the MSYS2 UCRT64 terminal:
```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-libmariadbclient
```
### Configure XAMPP
Start **MySQL** (and Apache for phpMyAdmin).
### Import Database
Open `http://localhost/phpmyadmin`, choose **Import**, and select `database/hotel_db.sql`.
### Configure Database Connection
Edit `hms.ini` if your port or password differs.
### Build and Run
```bash
sh build.sh
./hms.exe
```
Run from the project folder. To launch by double-click, copy `libmariadb.dll` from `ucrt64/bin` beside `hms.exe` (plus any other DLL Windows asks for).

Demo accounts: `admin`, `manager`, `desk`, `house`, `cashier`, `guest`. Password: `hms123`.

## Project Structure
```
src/main.c      window, login, navigation
src/ui.c        theme and table view
src/db.c        database access
src/modules.c   modules, permissions, workflows
src/forms.c     add/edit form
src/app.h       shared declarations
database/       schema and sample data
docs/           banner
```

## Database Architecture
### Database Schema
`users`, `roles`, `employees`, `guests`, `rooms`, `room_types`, `reservations` (one room each), `check_ins`, `check_outs`, `invoices`, `payments`, `services`, `service_transactions`, `housekeeping_tasks`, `maintenance_requests`, `audit_logs`, and the `v_bills` view.
### Entity Relationship Diagram
```mermaid
erDiagram
  roles ||--o{ users : has
  guests ||--o{ reservations : makes
  room_types ||--o{ rooms : classifies
  rooms ||--o{ reservations : booked_in
  reservations ||--o{ payments : paid_by
  reservations ||--o{ service_transactions : adds
  services ||--o{ service_transactions : used_in
  reservations ||--o| invoices : billed_as
  rooms ||--o{ housekeeping_tasks : needs
  rooms ||--o{ maintenance_requests : needs
  employees ||--o{ housekeeping_tasks : assigned
```

## Screenshots
Add captures to `docs/` after your first run.

## User Guide
1. Sign in. The sidebar shows only your role's modules.
2. Add a guest, note the guest ID and a room ID, then add a reservation.
3. Select it and press **Confirm**, then **Check In** on the arrival date.
4. Add service charges and payments until the Billing balance is zero.
5. Press **Check Out**, then mark the cleaning task `Cleaned`.

## Security and Access Control
Salted SHA-256 password hashes, escaped input, role-based buttons and an audit log. Transactions are never deleted; other records are archived.

## Known Issues
- Permissions are enforced by the app, not the database. Anyone with the database login can bypass them, so this is for coursework or demos, not production.
- XAMPP's default `root` with no password should be changed.
- SHA-256 is fast to brute-force; use Argon2 or bcrypt for real deployments.
- Forms take numeric IDs instead of drop-downs. Text is Latin-1.
- Early departures are charged the booked nights.

## Future Improvements
Drop-down pickers, multi-room bookings, PDF receipts, graphical charts, backups.

## Contributors
Add your name and GitHub profile.

## License
MIT License. Add a `LICENSE` file with your name before publishing.
