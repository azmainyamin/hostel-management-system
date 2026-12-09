/* hostel.h - shared header of the Hostel Management System */
#ifndef HOSTEL_H
#define HOSTEL_H

#include <stddef.h>

/* SETTINGS, STATUS CODES AND RECORD STRUCTURES */

/* ===================== PROJECT SETTINGS (change here) */
#define ADMIN_ID             "admin"      /* predefined admin login            */
#define ADMIN_PASSWORD       "admin123"   /* predefined admin password         */
#define CURRENCY             "BDT"
#define DUE_DAY              5            /* a month's fee is due by the 5th of the NEXT month */
#define MIN_STAY_MONTHS      4            /* minimum stay before cancellation  */
#define MAX_ADVANCE_MONTHS   2            /* months a student may pay in advance */
#define SEATS_PER_ROOM       4
#define MAX_FLOORS           20
#define MAX_ROOMS_PER_FLOOR  99

/* FIELD SIZES */
#define LEN_ID     20
#define LEN_NAME   50
#define LEN_DEPT   30
#define LEN_USER   20
#define LEN_SALT   17
#define LEN_HOSTEL 60
#define LEN_ADDR   100

enum { APP_PENDING, APP_APPROVED, APP_REJECTED, APP_CANCELLED };
enum { REQ_PENDING, REQ_APPROVED, REQ_REJECTED };
enum { SEAT_FREE, SEAT_OCCUPIED, SEAT_OUT };


typedef struct {
    int  setup_done;
    char name[LEN_HOSTEL];
    char address[LEN_ADDR];
    int  floors;
    int  rooms_per_floor;
    int  monthly_fee;
    int  late_fee;
    int  semester;
    int  demo_date;
} Config;

typedef struct {
    char student_id[LEN_ID];
    char full_name[LEN_NAME];
    char department[LEN_DEPT];
    int  active;
    int  reg_date;
} Student;

typedef struct {
    char student_id[LEN_ID];
    char username[LEN_USER];
    char salt[LEN_SALT];
    unsigned long long hash;
} Credential;

typedef struct {
    char student_id[LEN_ID];
    int  status;
    int  semester;
    int  applied_date;
    int  decided_date;
} Application;

typedef struct {
    int  room_no;
    int  floor;
    int  seat_no;         
    int  state;           
    char student_id[LEN_ID];
} Seat;

typedef struct {
    int  acc_id;
    char student_id[LEN_ID];
    int  room_no;
    int  seat_no;
    int  assign_date;
    int  end_date;      
    int  monthly_fee;      
    int  late_fee;         
    int  active;        
} Accommodation;

/* cancellations.dat */
typedef struct {
    char student_id[LEN_ID];
    int  status;     
    int  request_date;
    int  decided_date;
} CancelReq;

typedef struct {
    int  receipt_no;
    int  acc_id;
    char student_id[LEN_ID];
    int  ym;          
    int  fee;
    int  late_fee;    
    int  paid_date;
} Payment;

void clear_screen(void);
void pause_screen(void);
void trim(char *s);
void read_line(const char *prompt, char *buf, size_t size);
void read_text(const char *prompt, char *buf, size_t size);
int  read_int(const char *prompt, int min, int max);
int  read_yes_no(const char *prompt);
void read_password(const char *prompt, char *buf, size_t size);

int  make_date(int y, int m, int d);
int  date_year(int date);
int  date_month(int date);
int  date_day(int date);
int  date_ym(int date);              
int  ym_year(int ym);
int  ym_month(int ym);
int  add_months(int date, int n);
int  parse_date(const char *s, int *out);
void format_date(int date, char *buf);     
void format_ym(int ym, char *buf);       

/* PASSWORD HELPERS */
void make_salt(char *salt);
unsigned long long hash_password(const char *salt, const char *password);

const char *app_status_text(int status);
const char *req_status_text(int status);

/* FILE HANDLING (implemented in core.c) */

#define F_CONFIG   "config.dat"
#define F_STUDENTS "students.dat"
#define F_CREDS    "credentials.dat"
#define F_APPS     "applications.dat"
#define F_SEATS    "seats.dat"
#define F_ACCS     "accommodations.dat"
#define F_CANCEL   "cancellations.dat"
#define F_PAYMENTS "payments.dat"

void  data_init(void);                             

void *load_all(const char *file, size_t size, int *count);
int   save_all(const char *file, const void *items, size_t size, int count);
int   append_one(const char *file, const void *item, size_t size);

Config load_config(void);
void   save_config(const Config *cfg);
int    get_today(void);                               

int  find_student(const char *student_id, Student *out);
int  find_active_acc(const char *student_id, Accommodation *out);
int  next_acc_id(void);
void make_floor_seats(int floor, int rooms);

/* BILLING AND PAYMENTS (implemented in core.c) */

enum { BILL_PAID, BILL_UNPAID, BILL_OVERDUE };

typedef struct {
    int ym;      
    int fee;
    int late_fee;   
    int paid;
    int overdue;
    int due_date;
    int paid_date;
} Bill;

Bill       *load_bills(const Accommodation *a, int today, int *n); 
int         bills_due_total(const Bill *b, int n, int today);       
int         bills_overdue_total(const Bill *b, int n);
int         bills_status(const Bill *b, int n, int today);       
const char *bill_status_text(int status);

void payment_panel(const char *student_id);      
void payment_history(const char *student_id);

/*   LOGIN AND REGISTRATION (implemented in core.c) */

void register_student(void); 
void login(void);          

/*   STUDENT DASHBOARD (implemented in student.c) */

void student_menu(const char *student_id); 

/*   ADMIN DASHBOARD (implemented in admin.c) */

void admin_menu(void); 

#endif
