#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hostel.h"

/* FIRST-TIME SETUP */

static void hostel_setup(void)
{
    Config cfg = load_config();
    int ok = 0, f;

    clear_screen();
    printf("========== FIRST-TIME HOSTEL SETUP ==========\n");
    printf("This information is saved permanently.\n");
    printf("Every floor gets the same number of rooms; every room has %d seats.\n\n", SEATS_PER_ROOM);

    while (!ok) {
        read_text("Hostel name: ", cfg.name, sizeof cfg.name);
        read_text("Hostel address: ", cfg.address, sizeof cfg.address);
        cfg.floors = read_int("Total number of floors (1-20): ", 1, MAX_FLOORS);
        cfg.rooms_per_floor = read_int("Rooms per floor (1-99): ", 1, MAX_ROOMS_PER_FLOOR);
        cfg.monthly_fee = read_int("Monthly fee per seat (BDT): ", 1, 1000000);
        cfg.late_fee = read_int("Late payment fee (BDT): ", 0, 1000000);

        printf("\n--- Summary ---\n");
        printf(" %s, %s\n %d floors x %d rooms x %d seats = %d seats\n",
               cfg.name, cfg.address, cfg.floors, cfg.rooms_per_floor, SEATS_PER_ROOM,
               cfg.floors * cfg.rooms_per_floor * SEATS_PER_ROOM);
        printf(" Monthly fee: %s %d | Late fee: %s %d\n", CURRENCY, cfg.monthly_fee, CURRENCY, cfg.late_fee);
        ok = read_yes_no("Save this setup? (y/n): ");
        printf("\n");
    }

    cfg.setup_done = 1;
    if (cfg.semester < 1) cfg.semester = 1;
    save_config(&cfg);

    save_all(F_SEATS, &cfg, sizeof(Seat), 0);
    for (f = 1; f <= cfg.floors; f++)
        make_floor_seats(f, cfg.rooms_per_floor);

    printf("Setup complete. Rooms and seats were created automatically.\n");
    pause_screen();
}

/* DASHBOARD */

static void show_dashboard(void)
{
    Config cfg = load_config();
    int ns, nstu, na, nacc, nr, i, today = get_today();
    Seat *seats = load_all(F_SEATS, sizeof(Seat), &ns);
    Student *stu = load_all(F_STUDENTS, sizeof(Student), &nstu);
    Application *apps = load_all(F_APPS, sizeof(Application), &na);
    Accommodation *accs = load_all(F_ACCS, sizeof(Accommodation), &nacc);
    CancelReq *rq = load_all(F_CANCEL, sizeof(CancelReq), &nr);
    int total = 0, occ = 0, freec = 0, out = 0, staying = 0, pend_apps = 0, pend_req = 0;
    int ftot[MAX_FLOORS + 1] = {0}, focc[MAX_FLOORS + 1] = {0};
    int ffree[MAX_FLOORS + 1] = {0}, fout[MAX_FLOORS + 1] = {0};
    char d[16];

    for (i = 0; i < ns; i++) {
        int f = seats[i].floor;

        if (seats[i].state == SEAT_OUT)           { out++;  if (f <= MAX_FLOORS) fout[f]++; }
        else if (seats[i].state == SEAT_OCCUPIED) { total++; occ++;   if (f <= MAX_FLOORS) { ftot[f]++; focc[f]++; } }
        else                                      { total++; freec++; if (f <= MAX_FLOORS) { ftot[f]++; ffree[f]++; } }
    }
    for (i = 0; i < nacc; i++) if (accs[i].active) staying++;
    for (i = 0; i < na; i++)   if (apps[i].status == APP_PENDING) pend_apps++;
    for (i = 0; i < nr; i++)   if (rq[i].status == REQ_PENDING) pend_req++;

    format_date(today, d);
    clear_screen();
    printf("================ ADMIN DASHBOARD ================\n");
    printf(" Hostel : %s\n", cfg.name);
    printf(" Date   : %s%s   Semester: %d\n", d, cfg.demo_date ? " (demo date)" : "", cfg.semester);
    printf("-------------------------------------------------\n");
    printf(" Total registered students  : %d\n", nstu);
    printf(" Currently staying students : %d\n", staying);
    printf(" Total hostel seats         : %d\n", total);
    printf(" Occupied seats             : %d\n", occ);
    printf(" Available seats            : %d\n", freec);
    printf(" Out-of-service seats       : %d\n", out);
    printf(" Pending applications       : %d\n", pend_apps);
    printf(" Pending cancellation reqs  : %d\n", pend_req);
    printf("-------------------------------------------------\n");
    printf(" Floor-wise occupancy (live):\n");
    for (i = 1; i <= cfg.floors && i <= MAX_FLOORS; i++)
        printf("   Floor %-2d : %d/%d occupied | %d free | %d out of service\n",
               i, focc[i], ftot[i], ffree[i], fout[i]);
    printf("-------------------------------------------------\n");

    free(seats); free(stu); free(apps); free(accs); free(rq);
}

static void room_report(void)
{
    int ns, i, cur_room = -1, cur_floor = -1;
    Seat *seats = load_all(F_SEATS, sizeof(Seat), &ns);

    printf("\n--- Room-wise occupancy ---\n");
    for (i = 0; i < ns; i++) {
        if (seats[i].floor != cur_floor) {
            cur_floor = seats[i].floor;
            printf("\n== Floor %d ==\n", cur_floor);
        }
        if (seats[i].room_no != cur_room) {
            if (cur_room != -1) printf("\n");
            cur_room = seats[i].room_no;
            printf(" Room %d | ", cur_room);
        }
        printf("S%d:%s  ", seats[i].seat_no,
               seats[i].state == SEAT_FREE ? "free" :
               seats[i].state == SEAT_OUT ? "OUT" : seats[i].student_id);
    }
    printf("\n");
    free(seats);
}

/* APPLICATIONS */

static void set_student_active(const char *student_id, int active)
{
    int n, i;
    Student *s = load_all(F_STUDENTS, sizeof(Student), &n);

    for (i = 0; i < n; i++)
        if (strcmp(s[i].student_id, student_id) == 0) s[i].active = active;
    save_all(F_STUDENTS, s, sizeof(Student), n);
    free(s);
}

static void process_application(int app_index)
{
    Config cfg = load_config();
    int na, ns, i, seat_idx = -1, choice, today = get_today();
    Application *apps = load_all(F_APPS, sizeof(Application), &na);
    Seat *seats = load_all(F_SEATS, sizeof(Seat), &ns);
    Student st;

    if (!find_student(apps[app_index].student_id, &st)) {
        printf("Student record not found.\n");
        free(apps); free(seats);
        pause_screen();
        return;
    }
    for (i = 0; i < ns; i++) 
        if (seats[i].state == SEAT_FREE) { seat_idx = i; break; }

    printf("\n--- Application ---\n Name: %s\n Student ID: %s\n Department: %s\n",
           st.full_name, st.student_id, st.department);
    if (seat_idx >= 0)
        printf(" Suggested seat: Room %d, Seat %d\n", seats[seat_idx].room_no, seats[seat_idx].seat_no);
    else
        printf(" No seat is currently available.\n");
    printf("\n 1. Approve and assign the suggested seat\n 2. Reject (student sees \"Seat not available.\")\n 0. Back\n");
    choice = read_int("Choice: ", 0, 2);

    if (choice == 1) {
        if (seat_idx < 0) {
            printf("Cannot approve: no free seat. You may reject instead.\n");
        } else if (read_yes_no("Confirm this assignment? (y/n): ")) {
            Accommodation a;

            memset(&a, 0, sizeof a);
            a.acc_id = next_acc_id();
            strcpy(a.student_id, st.student_id);
            a.room_no = seats[seat_idx].room_no;
            a.seat_no = seats[seat_idx].seat_no;
            a.assign_date = today;
            a.monthly_fee = cfg.monthly_fee;
            a.late_fee = cfg.late_fee;
            a.active = 1;

            seats[seat_idx].state = SEAT_OCCUPIED;
            strcpy(seats[seat_idx].student_id, st.student_id);
            apps[app_index].status = APP_APPROVED;
            apps[app_index].decided_date = today;

            save_all(F_SEATS, seats, sizeof(Seat), ns);
            save_all(F_APPS, apps, sizeof(Application), na);
            append_one(F_ACCS, &a, sizeof a);
            set_student_active(st.student_id, 1);
            printf("Approved. Room %d, Seat %d assigned. Monthly fee fixed at %s %d.\n",
                   a.room_no, a.seat_no, CURRENCY, a.monthly_fee);
        }
    } else if (choice == 2 && read_yes_no("Reject this application? (y/n): ")) {
        apps[app_index].status = APP_REJECTED;
        apps[app_index].decided_date = today;
        save_all(F_APPS, apps, sizeof(Application), na);
        printf("Application rejected.\n");
    }
    free(apps);
    free(seats);
    pause_screen();
}

static void review_applications(void)
{
    for (;;) {
        int n, i, k = 0, pick, ai;
        Application *apps = load_all(F_APPS, sizeof(Application), &n);
        int *idx = calloc((size_t)n + 1, sizeof(int));
        char d[16];

        clear_screen();
        printf("========== PENDING SEAT APPLICATIONS ==========\n");
        for (i = 0; i < n; i++) {
            Student st;

            if (apps[i].status != APP_PENDING) continue;
            idx[k++] = i;
            format_date(apps[i].applied_date, d);
            if (find_student(apps[i].student_id, &st))
                printf(" %2d. %-14s %-22.22s %-12.12s applied %s\n", k, st.student_id, st.full_name, st.department, d);
        }
        free(apps);
        if (k == 0) {
            printf("No pending applications.\n");
            free(idx);
            pause_screen();
            return;
        }
        pick = read_int("\nSelect application number (0 = back): ", 0, k);
        ai = (pick > 0) ? idx[pick - 1] : -1;
        free(idx);
        if (pick == 0) return;
        process_application(ai);
    }
}

/* CANCELLATION REQUESTS */

static void process_cancellation(int req_index)
{
    int nr, na, ns, i, choice, today = get_today(), due = 0, nb, ai = -1;
    CancelReq *rq = load_all(F_CANCEL, sizeof(CancelReq), &nr);
    Accommodation *accs = load_all(F_ACCS, sizeof(Accommodation), &na);
    Seat *seats = load_all(F_SEATS, sizeof(Seat), &ns);
    Student st;
    char d[16];

    for (i = 0; i < na; i++)
        if (accs[i].active && strcmp(accs[i].student_id, rq[req_index].student_id) == 0) ai = i;

    if (ai < 0 || !find_student(rq[req_index].student_id, &st)) {
        printf("This student no longer has an active seat.\n");
        free(rq); free(accs); free(seats);
        pause_screen();
        return;
    }
    {
        Bill *b = load_bills(&accs[ai], today, &nb);
        due = bills_due_total(b, nb, today);
        free(b);
    }
    format_date(accs[ai].assign_date, d);
    printf("\n--- Cancellation request ---\n Name: %s\n Student ID: %s\n Seat: Room %d, Seat %d (since %s)\n",
           st.full_name, st.student_id, accs[ai].room_no, accs[ai].seat_no, d);
    printf(" Outstanding dues: %s %d\n", CURRENCY, due);
    printf("\n 1. Approve (seat becomes available)\n 2. Reject\n 0. Back\n");
    choice = read_int("Choice: ", 0, 2);

    if (choice == 1) {
        if (due > 0) {
            printf("Cannot approve: all dues must be cleared first.\n");
        } else if (read_yes_no("Approve this cancellation? (y/n): ")) {
            for (i = 0; i < ns; i++) {
                if (seats[i].room_no == accs[ai].room_no && seats[i].seat_no == accs[ai].seat_no) {
                    seats[i].state = SEAT_FREE;
                    seats[i].student_id[0] = '\0';
                }
            }
            accs[ai].active = 0;
            accs[ai].end_date = today;
            rq[req_index].status = REQ_APPROVED;
            rq[req_index].decided_date = today;
            save_all(F_SEATS, seats, sizeof(Seat), ns);
            save_all(F_ACCS, accs, sizeof(Accommodation), na);
            save_all(F_CANCEL, rq, sizeof(CancelReq), nr);
            set_student_active(st.student_id, 0);
            printf("Approved. The seat is available again; the student account is now inactive.\n");
        }
    } else if (choice == 2 && read_yes_no("Reject this request? (y/n): ")) {
        rq[req_index].status = REQ_REJECTED;
        rq[req_index].decided_date = today;
        save_all(F_CANCEL, rq, sizeof(CancelReq), nr);
        printf("Request rejected.\n");
    }
    free(rq); free(accs); free(seats);
    pause_screen();
}

static void review_cancellations(void)
{
    for (;;) {
        int n, i, k = 0, pick, ri;
        CancelReq *rq = load_all(F_CANCEL, sizeof(CancelReq), &n);
        int *idx = calloc((size_t)n + 1, sizeof(int));
        char d[16];

        clear_screen();
        printf("========== PENDING CANCELLATION REQUESTS ==========\n");
        for (i = 0; i < n; i++) {
            Student st;
            Accommodation a;

            if (rq[i].status != REQ_PENDING) continue;
            idx[k++] = i;
            format_date(rq[i].request_date, d);
            if (find_student(rq[i].student_id, &st) && find_active_acc(rq[i].student_id, &a))
                printf(" %2d. %-14s %-22.22s Room %d/Seat %d  requested %s\n",
                       k, st.student_id, st.full_name, a.room_no, a.seat_no, d);
        }
        free(rq);
        if (k == 0) {
            printf("No pending cancellation requests.\n");
            free(idx);
            pause_screen();
            return;
        }
        pick = read_int("\nSelect request number (0 = back): ", 0, k);
        ri = (pick > 0) ? idx[pick - 1] : -1;
        free(idx);
        if (pick == 0) return;
        process_cancellation(ri);
    }
}

/* STUDENTS */

static void search_student(void)
{
    char id[LEN_ID], d[16], e[16];
    Student st;
    Accommodation a;
    int today = get_today(), np, na, i, nb, count = 0, sum = 0, last = 0;
    Payment *pay;
    Accommodation *accs;

    read_text("\nEnter Student ID: ", id, sizeof id);
    if (!find_student(id, &st)) {
        printf("No student found with ID %s.\n", id);
        return;
    }
    format_date(st.reg_date, d);
    printf("\n--- Student information ---\n");
    printf(" Full name  : %s\n Student ID : %s\n Department : %s\n Registered : %s\n Account    : %s\n",
           st.full_name, st.student_id, st.department, d, st.active ? "ACTIVE" : "INACTIVE");

    if (find_active_acc(id, &a)) {
        Bill *b = load_bills(&a, today, &nb);

        format_date(a.assign_date, d);
        printf("\n Room number     : %d\n Seat number     : %d\n Assigned on     : %s\n",
               a.room_no, a.seat_no, d);
        printf(" Monthly fee     : %s %d (late fee %d)\n", CURRENCY, a.monthly_fee, a.late_fee);
        printf(" Payment status  : %s\n Outstanding     : %s %d\n",
               bill_status_text(bills_status(b, nb, today)), CURRENCY, bills_due_total(b, nb, today));
        free(b);
    } else {
        printf("\n Current seat    : none\n");
    }

    pay = load_all(F_PAYMENTS, sizeof(Payment), &np);
    for (i = 0; i < np; i++) {
        if (strcmp(pay[i].student_id, id) != 0) continue;
        sum += pay[i].fee + pay[i].late_fee;
        if (pay[i].paid_date > last) last = pay[i].paid_date;
        count++;
    }
    free(pay);
    printf(" Payments made   : %d (total %s %d)\n", count, CURRENCY, sum);
    if (count > 0) {
        format_date(last, d);
        printf(" Last payment on : %s\n", d);
    }

    accs = load_all(F_ACCS, sizeof(Accommodation), &na);
    for (i = 0; i < na; i++) {
        if (strcmp(accs[i].student_id, id) != 0 || accs[i].active) continue;
        format_date(accs[i].assign_date, d);
        format_date(accs[i].end_date, e);
        printf(" Previous stay   : Room %d/Seat %d, %s to %s\n", accs[i].room_no, accs[i].seat_no, d, e);
    }
    free(accs);
}

/* filter: 0 = all, 1 = currently staying, 2 = inactive accounts */
static void list_students(int filter)
{
    int ns, na, i, j, shown = 0;
    Student *stu = load_all(F_STUDENTS, sizeof(Student), &ns);
    Accommodation *accs = load_all(F_ACCS, sizeof(Accommodation), &na);

    printf("\n %-14s %-22s %-12s %-9s %s\n", "Student ID", "Name", "Department", "Account", "Seat");
    printf(" ----------------------------------------------------------------------\n");
    for (i = 0; i < ns; i++) {
        int room = 0, seat = 0;

        for (j = 0; j < na; j++)
            if (accs[j].active && strcmp(accs[j].student_id, stu[i].student_id) == 0) {
                room = accs[j].room_no;
                seat = accs[j].seat_no;
            }
        if (filter == 1 && room == 0) continue;
        if (filter == 2 && stu[i].active) continue;
        printf(" %-14s %-22.22s %-12.12s %-9s ", stu[i].student_id, stu[i].full_name,
               stu[i].department, stu[i].active ? "ACTIVE" : "INACTIVE");
        if (room) printf("Room %d/Seat %d\n", room, seat); else printf("-\n");
        shown++;
    }
    if (shown == 0) printf(" (none)\n");
    free(stu);
    free(accs);
}

static void students_menu(void)
{
    int c;

    printf("\n 1. All students\n 2. Currently staying\n 3. Inactive accounts\n 0. Back\n");
    c = read_int("Choice: ", 0, 3);
    if (c == 1) list_students(0);
    else if (c == 2) list_students(1);
    else if (c == 3) list_students(2);
}

/* ROOMS AND SEATS */

static int read_room_no(void)
{
    return read_int("Room number (e.g. 101): ", 101, MAX_FLOORS * 100 + MAX_ROOMS_PER_FLOOR);
}

static void room_out(void)
{
    int ns, i, room = read_room_no(), found = 0, occupied = 0;
    Seat *s = load_all(F_SEATS, sizeof(Seat), &ns);

    for (i = 0; i < ns; i++) {
        if (s[i].room_no != room) continue;
        found = 1;
        if (s[i].state == SEAT_OCCUPIED) occupied = 1;
    }
    if (!found) printf("Room %d does not exist.\n", room);
    else if (occupied) printf("Room %d has occupied seats. Nothing was changed.\n", room);
    else {
        for (i = 0; i < ns; i++)
            if (s[i].room_no == room && s[i].state == SEAT_FREE) s[i].state = SEAT_OUT;
        save_all(F_SEATS, s, sizeof(Seat), ns);
        printf("Room %d is now Out of Service.\n", room);
    }
    free(s);
}

static void room_restore(void)
{
    int ns, i, room = read_room_no(), found = 0;
    Seat *s = load_all(F_SEATS, sizeof(Seat), &ns);

    for (i = 0; i < ns; i++) {
        if (s[i].room_no != room) continue;
        found = 1;
        if (s[i].state == SEAT_OUT) s[i].state = SEAT_FREE;
    }
    if (!found) printf("Room %d does not exist.\n", room);
    else { save_all(F_SEATS, s, sizeof(Seat), ns); printf("Room %d restored (its out-of-service seats are available again).\n", room); }
    free(s);
}

static void seat_change(int from_state, int to_state)
{
    int ns, i, room = read_room_no(), seat, found = 0;
    Seat *s;

    seat = read_int("Seat number (1-4): ", 1, SEATS_PER_ROOM);
    s = load_all(F_SEATS, sizeof(Seat), &ns);
    for (i = 0; i < ns; i++) {
        if (s[i].room_no != room || s[i].seat_no != seat) continue;
        found = 1;
        if (s[i].state != from_state) {
            printf("Room %d Seat %d is %s, so it cannot be changed.\n", room, seat,
                   s[i].state == SEAT_OCCUPIED ? "occupied" : s[i].state == SEAT_OUT ? "already out of service" : "available");
        } else {
            s[i].state = to_state;
            save_all(F_SEATS, s, sizeof(Seat), ns);
            printf("Room %d Seat %d is now %s.\n", room, seat, to_state == SEAT_OUT ? "Out of Service" : "available");
        }
    }
    if (!found) printf("Room %d Seat %d does not exist.\n", room, seat);
    free(s);
}

static void add_floor(void)
{
    Config cfg = load_config();

    if (cfg.floors >= MAX_FLOORS) {
        printf("The maximum of %d floors is already reached.\n", MAX_FLOORS);
        return;
    }
    printf("\nNew floor %d will get %d rooms (%d..%d) with %d seats each.\n",
           cfg.floors + 1, cfg.rooms_per_floor, (cfg.floors + 1) * 100 + 1,
           (cfg.floors + 1) * 100 + cfg.rooms_per_floor, SEATS_PER_ROOM);
    if (read_yes_no("Add this floor? (y/n): ")) {
        make_floor_seats(cfg.floors + 1, cfg.rooms_per_floor);
        cfg.floors++;
        save_config(&cfg);
        printf("Floor %d added.\n", cfg.floors);
    }
}

static void manage_rooms(void)
{
    for (;;) {
        int c;

        clear_screen();
        printf("========== MANAGE ROOMS AND SEATS ==========\n");
        printf(" 1. Mark a room Out of Service\n 2. Mark a seat Out of Service\n");
        printf(" 3. Restore a room\n 4. Restore a seat\n 5. Add a new floor\n 0. Back\n");
        printf("(Only vacant rooms/seats can be changed. Nothing is ever deleted.)\n");
        c = read_int("Choice: ", 0, 5);
        if (c == 0) return;
        if (c == 1) room_out();
        else if (c == 2) seat_change(SEAT_FREE, SEAT_OUT);
        else if (c == 3) room_restore();
        else if (c == 4) seat_change(SEAT_OUT, SEAT_FREE);
        else add_floor();
        pause_screen();
    }
}

/* SETTINGS, INCOME, SEMESTER, DEMO DATE */

static void settings_menu(void)
{
    for (;;) {
        Config cfg = load_config();
        int c;

        clear_screen();
        printf("========== HOSTEL SETTINGS ==========\n");
        printf(" Name    : %s\n Address : %s\n Floors  : %d (%d rooms each, %d seats per room)\n",
               cfg.name, cfg.address, cfg.floors, cfg.rooms_per_floor, SEATS_PER_ROOM);
        printf(" Monthly fee for NEW assignments : %s %d\n Late fee for NEW assignments    : %s %d\n",
               CURRENCY, cfg.monthly_fee, CURRENCY, cfg.late_fee);
        printf("(Students already assigned keep their original fee.)\n\n");
        printf(" 1. Change monthly fee\n 2. Change late fee\n 3. Change hostel name\n 4. Change address\n 0. Back\n");
        c = read_int("Choice: ", 0, 4);
        if (c == 0) return;
        if (c == 1) cfg.monthly_fee = read_int("New monthly fee (BDT): ", 1, 1000000);
        else if (c == 2) cfg.late_fee = read_int("New late fee (BDT): ", 0, 1000000);
        else if (c == 3) read_text("New hostel name: ", cfg.name, sizeof cfg.name);
        else read_text("New address: ", cfg.address, sizeof cfg.address);
        save_config(&cfg);
        printf("Saved.\n");
        pause_screen();
    }
}

static void income_dashboard(void)
{
    int today = get_today(), now = date_ym(today), np, na, nb, i;
    long total = 0, month = 0, late_total = 0, outstanding = 0, overdue = 0;
    Payment *p = load_all(F_PAYMENTS, sizeof(Payment), &np);
    Accommodation *accs = load_all(F_ACCS, sizeof(Accommodation), &na);

    for (i = 0; i < np; i++) {
        long amt = p[i].fee + p[i].late_fee;

        total += amt;
        late_total += p[i].late_fee;
        if (date_ym(p[i].paid_date) == now) month += amt;
    }
    for (i = 0; i < na; i++) {
        Bill *b = load_bills(&accs[i], today, &nb);

        outstanding += bills_due_total(b, nb, today);
        overdue += bills_overdue_total(b, nb);
        free(b);
    }
    clear_screen();
    printf("============== INCOME DASHBOARD ==============\n");
    printf(" Total collected (all time)  : %s %ld\n", CURRENCY, total);
    printf(" Collected this month        : %s %ld\n", CURRENCY, month);
    printf(" Late fees collected         : %s %ld\n", CURRENCY, late_total);
    printf(" Total outstanding           : %s %ld\n", CURRENCY, outstanding);
    printf(" Total overdue               : %s %ld\n", CURRENCY, overdue);
    printf("==============================================\n");
    free(p);
    free(accs);
}

static void start_new_semester(void)
{
    Config cfg = load_config();

    printf("\nCurrent semester: %d\n", cfg.semester);
    printf("Starting a new semester lets students whose applications were rejected apply again.\n");
    if (read_yes_no("Start a new semester now? (y/n): ")) {
        cfg.semester++;
        save_config(&cfg);
        printf("Semester %d started.\n", cfg.semester);
    }
}

static void set_demo_date(void)
{
    Config cfg = load_config();
    char buf[32], d[16];
    int date;

    format_date(get_today(), d);
    printf("\nCurrent system date: %s%s\n", d, cfg.demo_date ? " (demo date)" : " (real date)");
    printf("A demo date lets you show overdue fees and the 4-month rule.\n");
    printf("Tip: move the date forward only; going back can confuse existing bills.\n");
    read_line("Enter YYYY-MM-DD (0 = use the real date): ", buf, sizeof buf);
    if (strcmp(buf, "0") == 0) {
        cfg.demo_date = 0;
        save_config(&cfg);
        printf("Using the real date again.\n");
    } else if (parse_date(buf, &date)) {
        cfg.demo_date = date;
        save_config(&cfg);
        printf("Demo date set.\n");
    } else {
        printf("Invalid date.\n");
    }
}

/* ADMIN MENU */

void admin_menu(void)
{
    Config cfg = load_config();

    if (!cfg.setup_done)
        hostel_setup();

    for (;;) {
        int c;

        show_dashboard();
        printf(" 1. Review seat applications\n");
        printf(" 2. Review cancellation requests\n");
        printf(" 3. Search student by ID\n");
        printf(" 4. Students list (all / staying / inactive)\n");
        printf(" 5. Room-wise occupancy report\n");
        printf(" 6. Manage rooms and seats\n");
        printf(" 7. Hostel settings and fees\n");
        printf(" 8. Income dashboard\n");
        printf(" 9. Start a new semester\n");
        printf("10. Set demo date\n");
        printf(" 0. Logout\n");
        c = read_int("Choice: ", 0, 10);

        switch (c) {
        case 0:  return;
        case 1:  review_applications();   continue;
        case 2:  review_cancellations();  continue;
        case 3:  search_student();        break;
        case 4:  students_menu();         break;
        case 5:  room_report();           break;
        case 6:  manage_rooms();          continue;
        case 7:  settings_menu();         continue;
        case 8:  income_dashboard();      break;
        case 9:  start_new_semester();    break;
        case 10: set_demo_date();         break;
        }
        pause_screen();
    }
}