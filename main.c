#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "hostel.h"

int main(void)
{
    srand((unsigned)time(NULL) ^ (unsigned)clock());
    data_init();                    

    for (;;) {
        Config cfg = load_config();
        int choice;

        clear_screen();
        printf("=============================================\n");
        printf("          HOSTEL MANAGEMENT SYSTEM\n");
        if (cfg.setup_done)
            printf("          %s\n", cfg.name);
        printf("=============================================\n");
        printf(" 1. Login (admin or student)\n");
        printf(" 2. Student registration\n");
        printf(" 0. Exit\n");
        choice = read_int("Choice: ", 0, 2);

        if (choice == 1)      login();
        else if (choice == 2) register_student();
        else {
            printf("\nGoodbye!\n");
            return 0;
        }
    }
}
