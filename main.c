#include "fixed_menu.h"
#include "variable_menu.h"

// FLR: Fixed Length Record(s)

// VLR: Variable Length Record(s)
// VLR breadcrumb: external fragmentation

int main() {
    read_config();
    create_data_directory();
    open_FLR_file();
    open_VLR_file();

    while (true) {
    MAIN_MENU:
        printf("Choose your file structure:\n");
        printf("1 - Fixed length records file\n");
        printf("2 - Variable length records file\n");
        printf("0 - Exit program\n");
        printf("> ");
        scanf("%d", &choice);
        if (choice == 1 || choice == 2) printf("\n");

        if (choice == 0) goto EXIT;
        else if (choice == 1) {
            if (display_FLR_menu() == 0) goto EXIT;
        } else if (choice == 2) {
            while (true) {
            VLR_MENU:
                printf("Variable length records data file menu:\n");
                printf("1 - Add record\n");
                printf("2 - Update record\n");
                printf("3 - Delete record\n");
                printf("4 - Access a record by ID\n");
                printf("5 - Display all records\n");
                printf("6 - Delete all records\n");
                printf("7 - Previous menu\n");
                printf("0 - Exit program\n");
                printf("> ");
                scanf("%d", &choice);
                if (0 < choice && choice <= 7) printf("\n");

                if (choice == 0) {
                    goto EXIT;
                } else if (choice == 7) {
                    goto MAIN_MENU;
                } else if (choice == 1) {
                    printf("Variable length records -> add record\n");

                    int64_t id;
                    while (true) {
                        printf("ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }

                    char* name = NULL;
                    ssize_t* name_length;
                    while (true) {
                        printf("name > ");
                        (void)getchar(); // Skip \n from last call to scanf
                        if (read_string(name, name_length) == 0) {
                            if (*name_length == 0) printf("Empty name\n");
                            else break;
                        } else {
                            free(name);
                            goto EXIT;
                        }
                    }

                    int score;
                    while (true) {
                        printf("score > ");
                        scanf("%d", &score);
                        if (score < 0 || score > 100) {
                            printf("Score is an integer in range 0..100 inclusive\n");
                        } else {
                            break;
                        }
                    }

                    int year;
                    printf("year > ");
                    scanf("%d", &year);
                    int is_leap_year = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));

                    int month;
                    while (true) {
                        printf("month > ");
                        scanf("%d", &month);
                        if (month <= 0 || month > 12) printf("Invalid month %d\n", month);
                        else break;
                    }

                    int day;
                    while (true) {
                        printf("day > ");
                        scanf("%d", &day);
                        uint32_t max = MONTHS_DAYS[month-1];
                        if (month == 2 && is_leap_year) max = 28;
                        if (day == 0 || day > max) {
                            printf("Invalid day for month %s\n", MONTHS_NAMES[month-1]);
                            printf("Allowed values in range 1..%u\n", max);
                        } else break;
                    }

                    printf("Confirm record insertion ?\n");
                    printf("0 - No\n");
                    printf("1 - Yes\n");
                    printf("> ");
                    scanf("%d", &choice);
                    if (choice == 0) {
                        printf("Insertion aborted\n\n");
                        goto VLR_MENU;
                    }

                    int added = add_VLR(
                        id, name, score,
                        (uint16_t)year, month, day
                    );
                    if (added == -1) {
                        fprintf(
                            stderr,
                            "Record with ID '%ld' already exists\n",
                            id
                        );
                    } else if (added == 0) {
                        printf("Record added successfully\n");
                    } else {
                        fprintf(stderr, "Failed to add record\n");
                    }
                    printf("\n");
                } else if (choice == 2) {
                    update_FLR_menu();
                } else if (choice == 3) {
                    delete_VLR_menu();
                } else if (choice == 4) {
                    access_VLR_menu();
                } else if (choice == 5) {
                    display_all_VLR();
                } else if (choice == 6) {
                    erase_VLR_file_menu();
                } else {
                    printf("Invalid choice %d\n", choice);
                    printf("Please try again\n\n");
                }
            }
        } else {
            printf("Invalid choice %d\n", choice);
            printf("Please try again\n\n");
        }
    }

EXIT:
    if (fclose(FLR_file) == EOF) {
        fprintf(
            stderr,
            "Failed to close file '%s'\n",
            FLR_filename
        );
        return EXIT_FAILURE;
    }

    rewind(VLR_file);
    fwrite(
        &file_head_breadcrumb, 1,
        sizeof(uint32_t), VLR_file
    );
    if (fclose(VLR_file) == EOF) {
        fprintf(
            stderr,
            "Failed to close file '%s'\n",
            VLR_filename
        );
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
