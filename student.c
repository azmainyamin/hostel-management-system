#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hostel.h"

static void show_profile(const Student *me)
{
    char d[16];

    format_date(me->reg_date, d);
    printf("\n--- My profile ---\n");
    printf(" Full name  : %s\n Student ID : %s\n Department : %s\n Registered : %s\n",
           me->full_name, me->student_id, me->department, d);
    printf(" Account    : %s\n", me->active ? "ACTIVE" : "INACTIVE");
}

static void apply_seat(const Student *me)
{
    Config cfg = load_config();
    Accommodation a;
    Application app, *apps;
    int n, i;

    if (!cfg.setup_done) {
        printf("\nThe hostel has not been set up yet. Please try again later.\n");
        return;
    }
    if (find_active_acc(me->student_id, &a)) {
        printf("\nYou already have a seat (Room %d, Seat %d).\n", a.room_no, a.seat_no);
        return;
    }

    apps = load_all(F_APPS, sizeof(Application), &n);
    for (i = 0; i < n; i++) {
        if (strcmp(apps[i].student_id, me->student_id) != 0) continue;
        if (apps[i].status == APP_PENDING) {
            printf("\nYou already have a pending application.\n");
            free(apps);
            return;
        }
        if (apps[i].status == APP_REJECTED && apps[i].semester == cfg.semester) {
            printf("\nSeat not available.\n");
            printf("Your application was rejected. You can apply again in the next semester.\n");
            free(apps);
            return;
        }
    }
    free(apps);

    printf("\nYou do not choose a room or seat - the administrator assigns it if approved.\n");
    if (!read_yes_no("Submit a hostel seat application? (y/n): "))
        return;

    memset(&app, 0, sizeof app);
    strcpy(app.student_id, me->student_id);
    app.status = APP_PENDING;
    app.semester = cfg.semester;
    app.applied_date = get_today();
    if (append_one(F_APPS, &app, sizeof app))
        printf("\nApplication submitted. Status: PENDING.\n");
}

static void application_status(const Student *me)
{
    int n, i, shown = 0, last = -1;
    Application *apps = load_all(F_APPS, sizeof(Application), &n);
    Accommodation a;
    char d[16];

    printf("\n--- My applications ---\n");
    for (i = 0; i < n; i++) {
        if (strcmp(apps[i].student_id, me->student_id) != 0) continue;
        if (!shown)
            printf(" %-12s %-9s %s\n", "Applied on", "Semester", "Status");
        format_date(apps[i].applied_date, d);
        printf(" %-12s %-9d %s\n", d, apps[i].semester, app_status_text(apps[i].status));
        last = i;
        shown++;
    }
    if (last < 0) {
        printf("You have not applied for a seat yet.\n");
    } else {
        printf("\n");
        switch (apps[last].status) {
        case APP_PENDING:
            printf("Your latest application is waiting for administrator review.\n");
            break;
        case APP_APPROVED:
            if (find_active_acc(me->student_id, &a))
                printf("Approved! Your seat: Room %d, Seat %d.\n", a.room_no, a.seat_no);
            else
                printf("Your latest application was approved (that stay has ended).\n");
            break;
        case APP_REJECTED:
            printf("Seat not available.\n");
            break;
        default:
            printf("You cancelled your latest application.\n");
        }
    }
    free(apps);
}

static void cancel_pending_application(const Student *me)
{
    int n, i, idx = -1;
    Application *apps = load_all(F_APPS, sizeof(Application), &n);

    for (i = 0; i < n; i++)
        if (strcmp(apps[i].student_id, me->student_id) == 0 && apps[i].status == APP_PENDING)
            idx = i;

    if (idx < 0) {
        printf("\nYou have no pending application to cancel.\n");
    } else if (read_yes_no("\nCancel your pending application? (y/n): ")) {
        apps[idx].status = APP_CANCELLED;
        apps[idx].decided_date = get_today();
        if (save_all(F_APPS, apps, sizeof(Application), n))
            printf("Your application has been cancelled.\n");
    }
    free(apps);
}

static void my_room(const Student *me)
{
    Accommodation a;
    int n, i;
    CancelReq *rq;
    char d[16], e[16];

    if (!find_active_acc(me->student_id, &a)) {
        printf("\nYou do not have a seat assigned.\n");
        return;
    }
    format_date(a.assign_date, d);
    format_date(add_months(a.assign_date, MIN_STAY_MONTHS), e);
    printf("\n--- My room and seat ---\n");
    printf(" Room number   : %d\n Seat number   : %d\n Assigned on   : %s\n", a.room_no, a.seat_no, d);
    printf(" Monthly fee   : %s %d\n Late fee      : %s %d\n", CURRENCY, a.monthly_fee, CURRENCY, a.late_fee);
    printf(" Cancellation can be requested on or after: %s\n", e);

    rq = load_all(F_CANCEL, sizeof(CancelReq), &n);
    for (i = 0; i < n; i++) {
        if (strcmp(rq[i].student_id, me->student_id) == 0 && rq[i].status == REQ_PENDING) {
            printf(" Cancellation request: PENDING\n");
            break;
        }
    }
    free(rq);
}

static void request_cancellation(const Student *me)
{
    Accommodation a;
    CancelReq req, *rq;
    Bill *b;
    int n, i, today = get_today(), due, nb;
    char d[16];

    if (!find_active_acc(me->student_id, &a)) {
        printf("\nYou do not have a seat to cancel.\n");
        return;
    }
    if (today < add_months(a.assign_date, MIN_STAY_MONTHS)) {
        format_date(add_months(a.assign_date, MIN_STAY_MONTHS), d);
        printf("\nYou must stay at least %d months. You can request cancellation on or after %s.\n",
               MIN_STAY_MONTHS, d);
        return;
    }

    rq = load_all(F_CANCEL, sizeof(CancelReq), &n);
    for (i = 0; i < n; i++) {
        if (strcmp(rq[i].student_id, me->student_id) == 0 && rq[i].status == REQ_PENDING) {
            printf("\nYou already have a pending cancellation request.\n");
            free(rq);
            return;
        }
    }
    free(rq);

    b = load_bills(&a, today, &nb);
    due = bills_due_total(b, nb, today);
    free(b);
    if (due > 0)
        printf("\nNote: you have unpaid dues of %s %d. The administrator can approve\n"
               "your request only after all dues are cleared.\n", CURRENCY, due);

    if (!read_yes_no("Submit seat cancellation request? (y/n): "))
        return;

    memset(&req, 0, sizeof req);
    strcpy(req.student_id, me->student_id);
    req.status = REQ_PENDING;
    req.request_date = today;
    if (append_one(F_CANCEL, &req, sizeof req))
        printf("\nCancellation request submitted. Status: PENDING.\n");
}

void student_menu(const char *student_id)
{
    for (;;) {
        Student me;
        int choice;

        if (!find_student(student_id, &me))
            return;

        clear_screen();
        printf("============ STUDENT DASHBOARD ============\n");
        printf(" %s  (ID: %s)\n", me.full_name, me.student_id);
        printf(" Account: %s\n", me.active ? "ACTIVE" : "INACTIVE (no current seat - you may apply again)");
        printf("-------------------------------------------\n");
        printf(" 1. My profile\n");
        printf(" 2. Apply for a hostel seat\n");
        printf(" 3. Application status\n");
        printf(" 4. Cancel my pending application\n");
        printf(" 5. My room and seat\n");
        printf(" 6. Request seat cancellation\n");
        printf(" 7. Payment panel\n");
        printf(" 0. Logout\n");
        choice = read_int("Choice: ", 0, 7);

        if (choice == 0) return;
        if (choice == 7) { payment_panel(student_id); continue; }

        switch (choice) {
        case 1: show_profile(&me);              break;
        case 2: apply_seat(&me);                break;
        case 3: application_status(&me);        break;
        case 4: cancel_pending_application(&me); break;
        case 5: my_room(&me);                   break;
        case 6: request_cancellation(&me);      break;
        }
        pause_screen();
    }
}
