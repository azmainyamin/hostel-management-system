# Hostel Management System

A console-based Hostel Management System written in **C**. It handles student registration, hostel seat applications, room and seat assignment, monthly fees and (simulated) payments. All records are stored permanently in files using C **file handling**, so data is still there after the program is closed and reopened.

**Course:** Software Development Capstone Project

**Department:** Software Engineering, Daffodil International University (DIU)

## Team

| Name | Student ID | Contribution |
|---|---|---|
| Azmain Yamin Siam | 253-35-428 | Admin module, core module (file handling, login, billing), shared header |
| Md Sahim Rana | 253-35-010 | Main menu, student module |

**Supervisor:** Md Shahadat Hossain

## Features

### Administrator (one predefined account)
- First-time hostel setup: name, address, floors, rooms per floor, monthly fee, late fee. Rooms and seats (4 per room) are created and numbered automatically (e.g. 101, 102, 201).
- Live dashboard: registered and staying students, total / occupied / available seats, pending applications and cancellation requests, floor-wise occupancy.
- Review seat applications: the system suggests a free seat, the admin confirms or rejects.
- Review seat cancellation requests (approval requires all dues to be cleared).
- Search a student by ID: room, seat, assignment date, fee, payment status and payment details.
- Student lists: all, currently staying, inactive accounts. Nothing is ever deleted.
- Room-wise occupancy report; mark rooms or seats Out of Service and restore them; add a new floor.
- Hostel settings: change fees for new assignments, name and address.
- Income dashboard: total collected, collected this month, late fees, outstanding and overdue amounts.
- Start a new semester (lets rejected students apply again).
- Demo date option to show overdue fees and the minimum-stay rule without waiting.

### Student (many accounts)
- Self-registration (name, student ID, department, username, password); the account is active immediately.
- Apply for a seat, view application status, cancel a pending application.
- View assigned room and seat after approval.
- Request seat cancellation after the minimum stay.
- Payment panel: view fee and outstanding amount, pay (simulated), payment history, payment status.

## Rules implemented
- Students cannot choose their room or seat; the admin assigns it after approval.
- A rejected student sees "Seat not available." and can apply again only in a new semester.
- The monthly fee and late fee are fixed for each student at the time the seat is assigned.
- The full month's fee is charged even when the seat is assigned mid-month.
- The fee for a month is due by the **5th of the next month**. After that the month is **Overdue** and the late fee is added **once** for that month.
- Payments are simulated (bKash / Nagad / Card steps) but the records are real. Full amounts only, oldest month first, up to **2 months in advance**.
- A seat can be cancelled only after a **4-month** minimum stay and only when all dues are cleared. The account then becomes inactive (records are kept) and the seat becomes available.
- Passwords are never stored as plain text: each is saved as a salted hash in a separate file.

## Project structure

```
hostel-management-system/
├── hostel.h    shared settings, record structures, function declarations
├── main.c      program entry point and main menu
├── student.c   student dashboard
├── admin.c     admin dashboard and all admin features
├── core.c      file handling, login/registration, billing and payments, helpers
└── data/       created automatically on first run (not committed to Git)
```

## Data files

All files are created automatically in the `data` folder next to where the program is run.

| File | Contents |
|---|---|
| `config.dat` | hostel configuration, semester, demo date |
| `students.dat` | student profiles |
| `credentials.dat` | usernames and salted password hashes |
| `applications.dat` | seat applications and their status |
| `seats.dat` | every seat: room, seat number, state, occupant |
| `accommodations.dat` | every stay with its fixed fees (history is kept) |
| `cancellations.dat` | seat cancellation requests |
| `payments.dat` | one record per paid month, including late fees |

To reset the system, close the program and delete the `data` folder.

## Build and run (Windows)

Requires GCC (MinGW-w64). Check with `gcc --version`.

```
gcc -Wall -o hostel.exe main.c student.c admin.c core.c
.\hostel.exe
```

Run it from a terminal (PowerShell or the VS Code terminal) so the window stays open after exit.

## First run

1. Log in as the administrator (default login below). The setup wizard runs once and creates the rooms and seats.
2. Register one or more students from the main menu.
3. Log in as a student and apply for a seat; log in as admin to approve it.

**Default admin login:** `admin` / `admin123`
(Both are defined at the top of `hostel.h` and can be changed before building.)

## Limitations
- Console interface only; payments are a simulation and no real payment service is used.
- Student verification at registration is a format check only (no university database).
- The admin credentials are fixed in the source code and cannot be changed from inside the program.
- The password hash is suitable for a learning project, not for production use.
- Windows-oriented console handling (`cls`, masked password input); the core logic also builds on Linux.

---

## 📚 Project Documentation

For detailed project documentation, like the project report:

**[View Project Documentation](https://github.com/azmainyamin/hostel-management-system/releases/tag/Documentations)**

