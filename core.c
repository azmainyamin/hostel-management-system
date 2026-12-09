#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <conio.h>
#include <direct.h>
#endif

#include "hostel.h"

void clear_screen(void)
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pause_screen(void)
{
    char tmp[8];
    read_line("\nPress Enter to continue...", tmp, sizeof tmp);
}

/* INPUT */

void trim(char *s)
{
    size_t len = strlen(s), start = 0;

    while (len > 0 && isspace((unsigned char)s[len - 1]))
        s[--len] = '\0';
    while (s[start] && isspace((unsigned char)s[start]))
        start++;
    if (start > 0)
        memmove(s, s + start, len - start + 1);
}

void read_line(const char *prompt, char *buf, size_t size)
{
    size_t len;

    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, (int)size, stdin)) {
        printf("\nInput closed. Exiting.\n");
        exit(0);
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
    }
    trim(buf);
}

void read_text(const char *prompt, char *buf, size_t size)
{
    for (;;) {
        read_line(prompt, buf, size);
        if (buf[0] != '\0')
            return;
        printf("  This field cannot be empty.\n");
    }
}

int read_int(const char *prompt, int min, int max)
{
    char buf[64], *end;
    long v;

    for (;;) {
        read_line(prompt, buf, sizeof buf);
        if (buf[0] != '\0') {
            v = strtol(buf, &end, 10);
            if (*end == '\0' && v >= min && v <= max)
                return (int)v;
        }
        printf("  Please enter a number between %d and %d.\n", min, max);
    }
}

int read_yes_no(const char *prompt)
{
    char buf[16];

    for (;;) {
        read_line(prompt, buf, sizeof buf);
        if (buf[0] == 'y' || buf[0] == 'Y') return 1;
        if (buf[0] == 'n' || buf[0] == 'N') return 0;
        printf("  Please type y or n.\n");
    }
}

void read_password(const char *prompt, char *buf, size_t size)
{
#ifdef _WIN32
    size_t i = 0;
    int c;

    printf("%s", prompt);
    fflush(stdout);
    while ((c = _getch()) != '\r' && c != '\n') {
        if (c == 0 || c == 224) {
            _getch();
            continue;
        }
        if (c == '\b') {
            if (i > 0) { i--; printf("\b \b"); }
        } else if (i + 1 < size && c >= 32) {
            buf[i++] = (char)c;
            printf("*");
        }
    }
    buf[i] = '\0';
    printf("\n");
#else
    read_line(prompt, buf, size);
#endif
}

/* DATES */

static const char *MONTH_NAMES[12] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

int make_date(int y, int m, int d) { return y * 10000 + m * 100 + d; }
int date_year(int date)  { return date / 10000; }
int date_month(int date) { return (date / 100) % 100; }
int date_day(int date)   { return date % 100; }

static int days_in_month(int y, int m)
{
    static const int dm[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);

    return (m == 2 && leap) ? 29 : dm[m - 1];
}

int date_ym(int date) { return date_year(date) * 12 + date_month(date) - 1; }
int ym_year(int ym)   { return ym / 12; }
int ym_month(int ym)  { return ym % 12 + 1; }

int add_months(int date, int n)
{
    int ym = date_ym(date) + n;
    int y = ym_year(ym), m = ym_month(ym), d = date_day(date);
    int dim = days_in_month(y, m);

    if (d > dim) d = dim;
    return make_date(y, m, d);
}

int parse_date(const char *s, int *out)
{
    int y, m, d;
    char extra;

    if (sscanf(s, "%d-%d-%d%c", &y, &m, &d, &extra) != 3) return 0;
    if (y < 2000 || y > 2100 || m < 1 || m > 12) return 0;
    if (d < 1 || d > days_in_month(y, m)) return 0;
    *out = make_date(y, m, d);
    return 1;
}

void format_date(int date, char *buf)
{
    sprintf(buf, "%04d-%02d-%02d", date_year(date), date_month(date), date_day(date));
}

void format_ym(int ym, char *buf)
{
    sprintf(buf, "%s %d", MONTH_NAMES[ym_month(ym) - 1], ym_year(ym));
}

/* PASSWORDS */

void make_salt(char *salt)
{
    static const char cs[] =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    int i;

    for (i = 0; i < LEN_SALT - 1; i++)
        salt[i] = cs[rand() % (int)(sizeof cs - 1)];
    salt[LEN_SALT - 1] = '\0';
}

unsigned long long hash_password(const char *salt, const char *password)
{
    unsigned long long h = 14695981039346656037ULL;
    const char *parts[2];
    int round, p;
    const char *c;

    parts[0] = salt;
    parts[1] = password;
    for (round = 0; round < 1000; round++) {
        for (p = 0; p < 2; p++) {
            for (c = parts[p]; *c; c++) {
                h ^= (unsigned char)*c;
                h *= 1099511628211ULL;
            }
        }
    }
    return h;
}

/* TEXT */

const char *app_status_text(int status)
{
    switch (status) {
    case APP_PENDING:   return "PENDING";
    case APP_APPROVED:  return "APPROVED";
    case APP_REJECTED:  return "REJECTED";
    default:            return "CANCELLED";
    }
}

const char *req_status_text(int status)
{
    switch (status) {
    case REQ_PENDING:  return "PENDING";
    case REQ_APPROVED: return "APPROVED";
    default:           return "REJECTED";
    }
}

/* SECTION 2: FILE HANDLING - ALL .DAT FILES */

static void make_path(char *out, size_t n, const char *file)
{
    snprintf(out, n, "%s/%s", "data", file);
}

void data_init(void)
{
#ifdef _WIN32
    _mkdir("data");
#else
    mkdir("data", 0755);
#endif
}

void *load_all(const char *file, size_t size, int *count)
{
    char path[128];
    FILE *f;
    long len;
    int n;
    void *buf;

    *count = 0;
    make_path(path, sizeof path, file);
    f = fopen(path, "rb");
    if (!f)
        return calloc(1, size);

    fseek(f, 0, SEEK_END);
    len = ftell(f);
    rewind(f);
    n = (int)(len / (long)size);
    buf = calloc(n > 0 ? (size_t)n : 1, size);
    if (buf && n > 0)
        *count = (int)fread(buf, size, (size_t)n, f);
    fclose(f);
    return buf;
}

int save_all(const char *file, const void *items, size_t size, int count)
{
    char path[128], tmp[140];
    FILE *f;

    make_path(path, sizeof path, file);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    f = fopen(tmp, "wb");
    if (!f) {
        printf("Error: cannot write %s\n", path);
        return 0;
    }
    if (count > 0 && fwrite(items, size, (size_t)count, f) != (size_t)count) {
        fclose(f);
        remove(tmp);
        printf("Error: failed while saving %s\n", path);
        return 0;
    }
    fclose(f);
    remove(path);
    if (rename(tmp, path) != 0) {
        printf("Error: cannot update %s\n", path);
        return 0;
    }
    return 1;
}

int append_one(const char *file, const void *item, size_t size)
{
    char path[128];
    FILE *f;
    int ok;

    make_path(path, sizeof path, file);
    f = fopen(path, "ab");
    if (!f) {
        printf("Error: cannot write %s\n", path);
        return 0;
    }
    ok = (fwrite(item, size, 1, f) == 1);
    fclose(f);
    return ok;
}

/* CONFIG */

Config load_config(void)
{
    int n;
    Config *c = load_all(F_CONFIG, sizeof(Config), &n);
    Config out;

    if (n > 0) {
        out = c[0];
    } else {
        memset(&out, 0, sizeof out);
        out.semester = 1;
    }
    free(c);
    return out;
}

void save_config(const Config *cfg)
{
    save_all(F_CONFIG, cfg, sizeof(Config), 1);
}

int get_today(void)
{
    Config c = load_config();
    time_t t;
    struct tm *tm;

    if (c.demo_date != 0)
        return c.demo_date;
    t = time(NULL);
    tm = localtime(&t);
    return make_date(tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday);
}

/* QUICK LOOKUPS */

int find_student(const char *student_id, Student *out)
{
    int n, i, found = 0;
    Student *s = load_all(F_STUDENTS, sizeof(Student), &n);

    for (i = 0; i < n; i++) {
        if (strcmp(s[i].student_id, student_id) == 0) {
            *out = s[i];
            found = 1;
            break;
        }
    }
    free(s);
    return found;
}

int find_active_acc(const char *student_id, Accommodation *out)
{
    int n, i, found = 0;
    Accommodation *a = load_all(F_ACCS, sizeof(Accommodation), &n);

    for (i = 0; i < n; i++) {
        if (a[i].active && strcmp(a[i].student_id, student_id) == 0) {
            *out = a[i];
            found = 1;
            break;
        }
    }
    free(a);
    return found;
}

int next_acc_id(void)
{
    int n, i, max = 0;
    Accommodation *a = load_all(F_ACCS, sizeof(Accommodation), &n);

    for (i = 0; i < n; i++)
        if (a[i].acc_id > max) max = a[i].acc_id;
    free(a);
    return max + 1;
}

/* SEATS */

void make_floor_seats(int floor, int rooms)
{
    char path[128];
    FILE *f;
    int r, s;
    Seat st;

    make_path(path, sizeof path, F_SEATS);
    f = fopen(path, "ab");
    if (!f) {
        printf("Error: cannot write %s\n", path);
        return;
    }
    for (r = 1; r <= rooms; r++) {
        for (s = 1; s <= SEATS_PER_ROOM; s++) {
            memset(&st, 0, sizeof st);
            st.room_no = floor * 100 + r;
            st.floor = floor;
            st.seat_no = s;
            st.state = SEAT_FREE;
            fwrite(&st, sizeof st, 1, f);
        }
    }
    fclose(f);
}

/* SECTION 3: BILLING AND SIMULATED PAYMENTS */

/*
 * HOW BILLING WORKS
 *  - A student is billed for every calendar month from the month the seat was
 *    assigned (the full fee, even if assigned mid-month).
 *  - The fee for a month is due by the 5th of the NEXT month.
 *  - After the 5th an unpaid month is OVERDUE and the student's fixed late fee
 *    is added ONCE for that month (it is calculated from the dates, so running
 *    the check many times can never add it again).
 *  - Students may pay up to 2 months in advance. Payments are always for the
 *    oldest unpaid month first and always the full amount.
 */

static int due_date_for(int ym)
{
    return make_date(ym_year(ym + 1), ym_month(ym + 1), DUE_DAY);
}

Bill *load_bills(const Accommodation *a, int today, int *n)
{
    int np, i, k, cnt, start, last;
    Payment *pay = load_all(F_PAYMENTS, sizeof(Payment), &np);
    Bill *b;

    start = date_ym(a->assign_date);
    last = a->active ? date_ym(today) : date_ym(a->end_date);
    for (i = 0; i < np; i++)                         /* include months paid in advance */
        if (pay[i].acc_id == a->acc_id && pay[i].ym > last)
            last = pay[i].ym;
    if (last < start)
        last = start;

    cnt = last - start + 1;
    b = calloc((size_t)cnt, sizeof(Bill));
    for (k = 0; k < cnt; k++) {
        b[k].ym = start + k;
        b[k].fee = a->monthly_fee;
        b[k].due_date = due_date_for(b[k].ym);
        for (i = 0; i < np; i++) {
            if (pay[i].acc_id == a->acc_id && pay[i].ym == b[k].ym) {
                b[k].paid = 1;
                b[k].late_fee = pay[i].late_fee;
                b[k].paid_date = pay[i].paid_date;
                break;
            }
        }
        if (!b[k].paid && today > b[k].due_date) {
            b[k].overdue = 1;
            b[k].late_fee = a->late_fee;
        }
    }
    free(pay);
    *n = cnt;
    return b;
}

int bills_due_total(const Bill *b, int n, int today)
{
    int i, total = 0, now = date_ym(today);

    for (i = 0; i < n; i++)
        if (!b[i].paid && b[i].ym <= now)
            total += b[i].fee + b[i].late_fee;
    return total;
}

int bills_overdue_total(const Bill *b, int n)
{
    int i, total = 0;

    for (i = 0; i < n; i++)
        if (!b[i].paid && b[i].overdue)
            total += b[i].fee + b[i].late_fee;
    return total;
}

int bills_status(const Bill *b, int n, int today)
{
    int i, now = date_ym(today), status = BILL_PAID;

    for (i = 0; i < n; i++) {
        if (b[i].paid) continue;
        if (b[i].overdue) return BILL_OVERDUE;
        if (b[i].ym <= now) status = BILL_UNPAID;
    }
    return status;
}

const char *bill_status_text(int status)
{
    switch (status) {
    case BILL_PAID:    return "PAID";
    case BILL_UNPAID:  return "UNPAID";
    default:           return "OVERDUE";
    }
}

/* SCREENS */

static void show_bills(const Bill *b, int n, int today)
{
    int i, now = date_ym(today);
    char m[16], d[16];
    const char *st;

    printf("\n %-10s %8s %9s %9s  %-10s  %s\n", "Month", "Fee", "Late fee", "Total", "Due date", "Status");
    printf(" ------------------------------------------------------------------\n");
    for (i = 0; i < n; i++) {
        format_ym(b[i].ym, m);
        format_date(b[i].due_date, d);
        if (b[i].paid)         st = (b[i].ym > now) ? "PAID (advance)" : "PAID";
        else if (b[i].overdue) st = "OVERDUE";
        else                   st = "UNPAID";
        printf(" %-10s %8d %9d %9d  %-10s  %s\n",
               m, b[i].fee, b[i].late_fee, b[i].fee + b[i].late_fee, d, st);
    }
}

static void view_fees(const Accommodation *a)
{
    int today = get_today(), n;
    Bill *b = load_bills(a, today, &n);

    printf("\n--- My fee and outstanding payments ---\n");
    printf("Monthly fee (fixed for you) : %s %d\n", CURRENCY, a->monthly_fee);
    printf("Late fee (per overdue month): %s %d\n", CURRENCY, a->late_fee);
    printf("Rule: the fee for a month is due by the %dth of the next month.\n", DUE_DAY);
    printf("Payment status              : %s\n", bill_status_text(bills_status(b, n, today)));
    printf("Total outstanding           : %s %d\n", CURRENCY, bills_due_total(b, n, today));
    show_bills(b, n, today);
    free(b);
}

static int next_receipt_no(void)
{
    int n, i, max = 0;
    Payment *p = load_all(F_PAYMENTS, sizeof(Payment), &n);

    for (i = 0; i < n; i++)
        if (p[i].receipt_no > max) max = p[i].receipt_no;
    free(p);
    return max + 1;
}

typedef struct { int ym; int fee; int late; } PayItem;

static void pay_fees(const Accommodation *a)
{
    int today = get_today(), today_ym = date_ym(today);
    int start = date_ym(a->assign_date), limit = today_ym + MAX_ADVANCE_MONTHS;
    int n, ym, count = 0, i, k, total = 0, late_total = 0, method, rcpt;
    int slots = limit - start + 1;
    Bill *b = load_bills(a, today, &n);
    PayItem *items = calloc(slots > 0 ? (size_t)slots : 1, sizeof(PayItem));
    char mbuf[16], dbuf[16], prompt[96];
    const char *names[4] = {"", "bKash (simulated)", "Nagad (simulated)", "Card (simulated)"};
    Payment p;

    for (ym = start; ym <= limit; ym++) {
        int idx = ym - start, paid = 0, late = 0;

        if (idx < n) { paid = b[idx].paid; late = b[idx].late_fee; }
        if (!paid) {
            items[count].ym = ym;
            items[count].fee = a->monthly_fee;
            items[count].late = late;
            count++;
        }
    }
    if (count == 0) {
        printf("\nNothing to pay. All months are already paid.\n");
        free(b); free(items);
        return;
    }

    printf("\n--- Pay hostel fees (oldest month first, full amounts only) ---\n");
    for (i = 0; i < count; i++) {
        format_ym(items[i].ym, mbuf);
        printf(" %d. %-10s %s %d", i + 1, mbuf, CURRENCY, items[i].fee);
        if (items[i].late > 0) printf(" + late fee %d", items[i].late);
        if (items[i].ym > today_ym) printf("   (advance)");
        else if (items[i].late > 0) printf("   [OVERDUE]");
        printf("\n");
    }
    printf("You can pay at most %d month(s) in advance.\n", MAX_ADVANCE_MONTHS);

    snprintf(prompt, sizeof prompt, "\nHow many months do you want to pay? (1-%d, 0 to cancel): ", count);
    k = read_int(prompt, 0, count);
    if (k == 0) { free(b); free(items); return; }

    for (i = 0; i < k; i++) {
        total += items[i].fee + items[i].late;
        late_total += items[i].late;
    }
    printf("\nAmount to pay: %s %d", CURRENCY, total);
    if (late_total > 0) printf("  (includes late fees %s %d)", CURRENCY, late_total);
    printf("\n\nStep 1: choose a payment method\n 1. bKash (simulated)\n 2. Nagad (simulated)\n 3. Card (simulated)\n 0. Cancel\n");
    method = read_int("Choice: ", 0, 3);
    if (method == 0) { free(b); free(items); return; }

    printf("\nStep 2: review\n  Method : %s\n  Months : %d\n  Total  : %s %d\n", names[method], k, CURRENCY, total);
    if (!read_yes_no("Step 3: confirm payment? (y/n): ")) {
        printf("Payment cancelled.\n");
        free(b); free(items);
        return;
    }

    printf("\nConnecting to payment service (simulated)...\nVerifying payment...\n");

    rcpt = next_receipt_no();
    for (i = 0; i < k; i++) {
        memset(&p, 0, sizeof p);
        p.receipt_no = rcpt;
        p.acc_id = a->acc_id;
        strcpy(p.student_id, a->student_id);
        p.ym = items[i].ym;
        p.fee = items[i].fee;
        p.late_fee = items[i].late;
        p.paid_date = today;
        append_one(F_PAYMENTS, &p, sizeof p);
    }

    format_date(today, dbuf);
    printf("\nPayment successful!\n");
    printf("\n========== PAYMENT RECEIPT ==========\n");
    printf(" Receipt No : %d\n Student ID : %s\n Date       : %s\n Method     : %s\n",
           rcpt, a->student_id, dbuf, names[method]);
    for (i = 0; i < k; i++) {
        format_ym(items[i].ym, mbuf);
        printf(" Month      : %s\n", mbuf);
    }
    printf(" Late fees  : %s %d\n Total paid : %s %d\n", CURRENCY, late_total, CURRENCY, total);
    printf("=====================================\n");
    free(b);
    free(items);
}

void payment_history(const char *student_id)
{
    int n, i, shown = 0, sum = 0;
    Payment *p = load_all(F_PAYMENTS, sizeof(Payment), &n);
    char m[16], d[16];

    printf("\n--- Payment history ---\n");
    for (i = 0; i < n; i++) {
        if (strcmp(p[i].student_id, student_id) != 0) continue;
        if (shown == 0)
            printf(" %-8s %-10s %8s %9s %9s  %s\n", "Receipt", "Month", "Fee", "Late fee", "Total", "Paid on");
        format_ym(p[i].ym, m);
        format_date(p[i].paid_date, d);
        printf(" %-8d %-10s %8d %9d %9d  %s\n",
               p[i].receipt_no, m, p[i].fee, p[i].late_fee, p[i].fee + p[i].late_fee, d);
        sum += p[i].fee + p[i].late_fee;
        shown++;
    }
    if (shown == 0)
        printf("No payments made yet.\n");
    else
        printf("\nTotal paid so far: %s %d\n", CURRENCY, sum);
    free(p);
}

void payment_panel(const char *student_id)
{
    for (;;) {
        Accommodation a;
        int has = find_active_acc(student_id, &a);
        int choice;

        clear_screen();
        printf("=========== PAYMENT PANEL ===========\n");
        if (!has)
            printf("(You do not have a seat right now - only payment history is available.)\n");
        printf("1. View my fee, status and outstanding\n2. Pay fees\n3. Payment history\n0. Back\n");
        choice = read_int("Choice: ", 0, 3);
        if (choice == 0) return;

        if (choice == 3) {
            payment_history(student_id);
        } else if (!has) {
            printf("\nYou do not have a seat assigned.\n");
        } else if (choice == 1) {
            view_fees(&a);
        } else {
            pay_fees(&a);
        }
        pause_screen();
    }
}

/* SECTION 4: LOGIN AND STUDENT REGISTRATION */

static int is_cancel(const char *s) { return strcmp(s, "0") == 0; }

static int valid_student_id(const char *s)
{
    size_t i, len = strlen(s);

    if (len < 5 || len >= LEN_ID) return 0;
    for (i = 0; i < len; i++)
        if (!isalnum((unsigned char)s[i]) && s[i] != '-') return 0;
    return 1;
}

static int valid_username(const char *s)
{
    size_t i, len = strlen(s);

    if (len < 3 || len >= LEN_USER) return 0;
    for (i = 0; i < len; i++)
        if (!isalnum((unsigned char)s[i]) && s[i] != '_') return 0;
    return 1;
}

static int username_taken(const char *username)
{
    int n, i, taken = 0;
    Credential *c = load_all(F_CREDS, sizeof(Credential), &n);

    if (strcmp(username, ADMIN_ID) == 0) taken = 1;
    for (i = 0; i < n && !taken; i++)
        if (strcmp(c[i].username, username) == 0) taken = 1;
    free(c);
    return taken;
}

void register_student(void)
{
    Student st, tmp;
    Credential cr;
    char name[LEN_NAME], id[LEN_ID], dept[LEN_DEPT], user[LEN_USER];
    char pw[64], pw2[64];

    clear_screen();
    printf("=========== STUDENT REGISTRATION ===========\n");
    printf("(type 0 at any text question to cancel)\n\n");

    read_text("Full name: ", name, sizeof name);
    if (is_cancel(name)) return;

    for (;;) {
        read_text("Student ID: ", id, sizeof id);
        if (is_cancel(id)) return;
        if (!valid_student_id(id))
            printf("  Student ID must be 5-19 characters (letters, digits, '-').\n");
        else if (find_student(id, &tmp))
            printf("  This Student ID is already registered.\n");
        else
            break;
    }

    read_text("Department: ", dept, sizeof dept);
    if (is_cancel(dept)) return;

    for (;;) {
        read_text("Choose a username: ", user, sizeof user);
        if (is_cancel(user)) return;
        if (!valid_username(user))
            printf("  Username must be 3-19 characters (letters, digits, '_').\n");
        else if (username_taken(user))
            printf("  This username is not available.\n");
        else
            break;
    }

    for (;;) {
        read_password("Choose a password (min 6 characters): ", pw, sizeof pw);
        if (strlen(pw) < 6) {
            printf("  Password is too short.\n");
            continue;
        }
        read_password("Confirm password: ", pw2, sizeof pw2);
        if (strcmp(pw, pw2) != 0) {
            printf("  Passwords do not match.\n");
            continue;
        }
        break;
    }

    printf("\nVerifying student information (demo)...\n");

    memset(&st, 0, sizeof st);
    strcpy(st.student_id, id);
    strcpy(st.full_name, name);
    strcpy(st.department, dept);
    st.active = 1;
    st.reg_date = get_today();

    memset(&cr, 0, sizeof cr);
    strcpy(cr.student_id, id);
    strcpy(cr.username, user);
    make_salt(cr.salt);
    cr.hash = hash_password(cr.salt, pw);

    if (append_one(F_STUDENTS, &st, sizeof st) && append_one(F_CREDS, &cr, sizeof cr)) {
        printf("Verified. Registration successful - your account is active.\n");
        printf("You can log in now. Apply for a seat from your dashboard;\n");
        printf("a seat is given only after administrator approval.\n");
    }
    pause_screen();
}

void login(void)
{
    char user[LEN_USER], pw[64];
    int n, i, ok = 0;
    Credential *c;

    clear_screen();
    printf("================== LOGIN ==================\n");
    read_text("Username: ", user, sizeof user);
    read_password("Password: ", pw, sizeof pw);

    if (strcmp(user, ADMIN_ID) == 0) {
        if (strcmp(pw, ADMIN_PASSWORD) == 0)
            admin_menu();
        else {
            printf("\nInvalid username or password.\n");
            pause_screen();
        }
        return;
    }

    c = load_all(F_CREDS, sizeof(Credential), &n);
    for (i = 0; i < n; i++) {
        if (strcmp(c[i].username, user) == 0 &&
            c[i].hash == hash_password(c[i].salt, pw)) {
            char id[LEN_ID];

            strcpy(id, c[i].student_id);
            free(c);
            student_menu(id);
            ok = 1;
            c = NULL;
            break;
        }
    }
    if (!ok) {
        free(c);
        printf("\nInvalid username or password.\n");
        pause_screen();
    }
}
