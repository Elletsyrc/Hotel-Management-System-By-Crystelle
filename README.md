<a id="top"></a>
![Hotel Management System](docs/banner.svg)

# Hotel Management System
A desktop-based Hotel Management System developed using C and MySQL, designed to streamline hotel operations through centralized reservation, room, guest, billing, and employee management.

**Developed by Crystelle Villanueva**

### Contents
- [Overview](#overview)
- [Purpose](#purpose)
- [Problem and Solution](#problem-and-solution)
- [Features](#features)
- [User Roles and Permissions](#user-roles-and-permissions)
- [Technology Stack](#technology-stack)
- [System Requirements](#system-requirements)
- [Installation and Setup](#installation-and-setup)
- [Troubleshooting](#troubleshooting)
- [Project Structure](#project-structure)
- [Database Architecture](#database-architecture)
- [Screenshots](#screenshots)
- [User Guide](#user-guide)
- [Security and Access Control](#security-and-access-control)
- [Known Issues](#known-issues)
- [Future Improvements](#future-improvements)
- [What This Project Helped Me Realize About IT](#what-this-project-helped-me-realize-about-it)
- [Contributors](#contributors)
- [License](#license)

<a id="overview"></a>
## Overview
![Overview](docs/h_overview.svg)

This desktop application centralizes reservations, rooms, guests, billing, housekeeping and maintenance in one MySQL database, with six user roles.

![Workflow](docs/workflow.svg)

[Back to top](#top)

<a id="purpose"></a>
## Purpose
![Purpose](docs/h_purpose.svg)

To give hotel departments one shared, role-based system, and to demonstrate applied C programming, GUI design and relational database work.

[Back to top](#top)

<a id="problem-and-solution"></a>
## Problem and Solution
![Problem and Solution](docs/h_problem_and_solution.svg)

| Problem in manual operations | Solution in this system |
|---|---|
| Two guests booked into one room | Database triggers reject overlapping dates |
| Front desk unsure which rooms are ready | Live room status: Vacant, Occupied, Dirty, Maintenance |
| Bills computed by hand | Billing view totals nights, services, discounts and payments |
| Checkout not communicated to housekeeping | Check-out creates a cleaning task |
| No record of who did what | Audit log of sign-ins and changes |

[Back to top](#top)

<a id="features"></a>
## Features
![Features](docs/h_features.svg)

### Reservation Management
Add, edit, confirm, cancel and search bookings.
### Room Management
Room numbers, types, nightly rates and status.
### Guest Management
Profiles, contact details, ID numbers and preferences.
### Check-in and Check-out
Check-in requires a confirmed booking and a vacant room. Check-out requires a zero balance.
### Billing and Payment
Service charges, discounts, refunds, invoices and text receipts.
### Housekeeping
Cleaning tasks with staff assignment and progress.
### Maintenance
Issue reporting, assignment and repair status.
### Reports and Analytics
Revenue by day and month, occupancy, booking status and room type demand.

[Back to top](#top)

<a id="user-roles-and-permissions"></a>
## User Roles and Permissions
![User Roles and Permissions](docs/h_user_roles_and_permissions.svg)

| Role | Username | Can do |
|---|---|---|
| Administrator | admin | Everything, including users and audit log |
| Manager | manager | Operations, rates, discounts, reports; view users |
| Receptionist | desk | Guests, reservations, check-in and check-out, payments |
| Housekeeping | house | Update cleaning tasks, report maintenance |
| Accountant | cashier | Payments, billing, revenue |
| Guest | guest | Browse rooms, request or cancel own booking, view own bill |

All demo accounts use the password `hms123`.

[Back to top](#top)

<a id="technology-stack"></a>
## Technology Stack
![Technology Stack](docs/h_technology_stack.svg)

| Layer | Tool |
|---|---|
| Language | C |
| Interface | Win32 API and Common Controls |
| Database | MariaDB (XAMPP) |
| Connector | MariaDB Connector/C |
| Compiler | GCC on MSYS2 UCRT64 |

[Back to top](#top)

<a id="system-requirements"></a>
## System Requirements
![System Requirements](docs/h_system_requirements.svg)

- Windows 10 or 11
- XAMPP with MySQL running
- MSYS2 with the UCRT64 environment

[Back to top](#top)

<a id="installation-and-setup"></a>
## Installation and Setup
![Installation and Setup](docs/h_installation_and_setup.svg)

### Clone Repository
```bash
git clone https://github.com/YOUR-USERNAME/hotel-management-system.git
```
Replace `YOUR-USERNAME`, or extract the ZIP.
### Install Dependencies
Open **MSYS2 UCRT64** (not Git Bash).
```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-libmariadbclient
```
### Configure XAMPP
Start Apache and MySQL.
### Import Database
In [phpMyAdmin](http://localhost/phpmyadmin), import [`database/hotel_db.sql`](database/hotel_db.sql), then optionally [`database/demo_data.sql`](database/demo_data.sql). Skip both if your database is already set up. To start over, drop `hotel_db` first; this deletes its records.
### Configure Database Connection
Edit [`hms.ini`](hms.ini) if your port or password differs.
### Build and Run
```bash
cd "/c/path/to/hotel-management-system"
sh build.sh && ./hms.exe
```

[Back to top](#top)

<a id="troubleshooting"></a>
## Troubleshooting
![Troubleshooting](docs/h_troubleshooting.svg)

| Message or symptom | Fix |
|---|---|
| `mysql.h: No such file or directory` | Build in MSYS2 UCRT64 and install the packages above |
| `SSL is required, but the server does not support it` | Already handled in `src/db.c`; rebuild |
| `#1442 Can't update table 'rooms'` | Old triggers. Re-import the current `hotel_db.sql` into a fresh database, or remove the `FOR UPDATE` lines from both reservation triggers |
| `redefinition of 'off'` | The SSL lines were pasted twice in `src/db.c`; keep one copy |
| `Duplicate entry` on import | The data already exists |
| Cannot connect | Start MySQL in XAMPP and check `hms.ini` |
| Tables look empty | Import the demo data, clear Search, press Refresh |
| Missing DLL on double-click | Copy the named DLL from `C:/msys64/ucrt64/bin` beside `hms.exe` |

[Back to top](#top)

<a id="project-structure"></a>
## Project Structure
![Project Structure](docs/h_project_structure.svg)

```
src/        main.c, ui.c, db.c, modules.c, forms.c, app.h
database/   hotel_db.sql, demo_data.sql
docs/       banner, section headers, workflow, interface images
build.sh    build command
hms.ini     connection settings
LICENSE     MIT
```

[Back to top](#top)

<a id="database-architecture"></a>
## Database Architecture
![Database Architecture](docs/h_database_architecture.svg)

### Database Schema
Sixteen tables plus the `v_bills` view. See [`hotel_db.sql`](database/hotel_db.sql).
### Entity Relationship Diagram
```mermaid
erDiagram
  roles ||--o{ users : has
  guests ||--o{ reservations : makes
  room_types ||--o{ rooms : classifies
  rooms ||--o{ reservations : booked
  reservations ||--o{ payments : paid
  reservations ||--o{ service_transactions : charged
  services ||--o{ service_transactions : used
  reservations ||--o| invoices : billed
  rooms ||--o{ housekeeping_tasks : cleaned
  rooms ||--o{ maintenance_requests : repaired
```

[Back to top](#top)

<a id="screenshots"></a>
## Screenshots
![Screenshots](docs/h_screenshots.svg)

These are illustrated interface previews, not captures. To use real screenshots, save PNG files in `docs/` and change the links below.

[Login](#view-login) | [Dashboard](#view-dashboard) | [Rooms](#view-rooms) | [Guests](#view-guests) | [Reservations](#view-reservations) | [Billing](#view-billing) | [Payments](#view-payments) | [Housekeeping](#view-housekeeping) | [Maintenance](#view-maintenance) | [Reports](#view-reports) | [Users](#view-users)

<a id="view-login"></a>
### Login
[![Login](docs/login.svg)](docs/login.svg)

[Back to top](#top)

<a id="view-dashboard"></a>
### Dashboard
[![Dashboard](docs/dashboard.svg)](docs/dashboard.svg)

[Back to top](#top)

<a id="view-rooms"></a>
### Rooms
[![Rooms](docs/rooms.svg)](docs/rooms.svg)

[Back to top](#top)

<a id="view-guests"></a>
### Guests
[![Guests](docs/guests.svg)](docs/guests.svg)

[Back to top](#top)

<a id="view-reservations"></a>
### Reservations
[![Reservations](docs/reservations.svg)](docs/reservations.svg)

[Back to top](#top)

<a id="view-billing"></a>
### Billing
[![Billing](docs/billing.svg)](docs/billing.svg)

[Back to top](#top)

<a id="view-payments"></a>
### Payments
[![Payments](docs/payments.svg)](docs/payments.svg)

[Back to top](#top)

<a id="view-housekeeping"></a>
### Housekeeping
[![Housekeeping](docs/housekeeping.svg)](docs/housekeeping.svg)

[Back to top](#top)

<a id="view-maintenance"></a>
### Maintenance
[![Maintenance](docs/maintenance.svg)](docs/maintenance.svg)

[Back to top](#top)

<a id="view-reports"></a>
### Reports
[![Reports](docs/reports.svg)](docs/reports.svg)

[Back to top](#top)

<a id="view-users"></a>
### Users
[![Users](docs/users.svg)](docs/users.svg)

[Back to top](#top)

[Back to top](#top)

<a id="user-guide"></a>
## User Guide
![User Guide](docs/h_user_guide.svg)

1. Sign in as `desk`.
2. Add a guest, then add a reservation using the guest ID and a room ID.
3. Select the booking and press **Confirm**, then **Check In** on the arrival date.
4. Record service charges and payments until the balance is zero.
5. Press **Check Out**.
6. Sign in as `house` and mark the task `Cleaned`.

[Back to top](#top)

<a id="security-and-access-control"></a>
## Security and Access Control
![Security and Access Control](docs/h_security_and_access_control.svg)

Salted SHA-256 password hashes, escaped input, role-based screens and an audit log. SSL is disabled because the database runs on the same computer; enable it for a remote server.

[Back to top](#top)

<a id="known-issues"></a>
## Known Issues
![Known Issues](docs/h_known_issues.svg)

- Permissions are enforced by the application, not the database.
- Two computers booking one room at the same instant could both succeed.
- Forms use numeric IDs instead of drop-downs.
- Intended for learning and demonstration, not production.

[Back to top](#top)

<a id="future-improvements"></a>
## Future Improvements
![Future Improvements](docs/h_future_improvements.svg)

Drop-down pickers, multi-room bookings, PDF receipts, charts, backups and stronger password hashing.

[Back to top](#top)

<a id="what-this-project-helped-me-realize-about-it"></a>
## What This Project Helped Me Realize About IT
![What This Project Helped Me Realize About IT](docs/h_what_this_project_helped_me_realize_about_it.svg)

*Crystelle Villanueva*

- IT connects people's work: one booking affects the front desk, cashier and housekeeping.
- Setup is part of development. A missing header and an SSL mismatch had to be solved before the system could run.
- Database rules matter, and so does testing them: a trigger that looked right failed on real data.
- Error messages are clues. Reading them carefully leads to the fix.
- Security and access control have to be considered from the design stage.

[Back to top](#top)

<a id="contributors"></a>
## Contributors
![Contributors](docs/h_contributors.svg)

**Crystelle Villanueva** - project owner and developer.

[Back to top](#top)

<a id="license"></a>
## License
![License](docs/h_license.svg)

Released under the [MIT License](LICENSE). Copyright 2026 Crystelle Villanueva.

[Back to top](#top)
