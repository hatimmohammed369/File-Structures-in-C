#include "fixed_menu.h"
#include "common.h"

status_t erase_FLR_file_menu(void) {
    printf("THIS IS DANGEROUS, are you sure ? \n");
    printf("0 - No\n");
    printf("1 - Yes\n");
    printf("> ");
    scanf("%d", &choice);
    if (choice == 1) {
        // Open in write mode which truncates
        FLR_file = fopen(FLR_filepath, "wb+");
        if (!FLR_file) {
            fprintf(
                stderr,
                "Failed to erase file '%s': %s",
                FLR_filepath, strerror(errno)
            );
            return OPERATION_ERROR;
        }
        printf("All fixed length records deleted\n");
    }
    printf("\n");
    return OPERATION_SUCCESSFUL;
}

status_t access_FLR_menu(void) {
    // Access record by ID
    status_t ret;
    printf("Fixed length records -> access record by ID\n");
    int64_t id;
    while (true) {
        printf("Enter record ID > ");
        scanf("%ld", &id);
        if (id <= 0) printf("ID must be positive\n");
        else break;
    }
    fixed_record* retrieved_record = access_FLR(id);
    if (retrieved_record) {
        printf("Retrieved record with ID '%ld':\n", id);
        print_FLR(retrieved_record);
        free(retrieved_record);
        ret = OPERATION_SUCCESSFUL;
    } else {
        fprintf(stderr, "No record with ID '%ld'\n", id);
        ret = OPERATION_UNSUCCESSFUL;
    }
    printf("\n");
    return ret;
}

status_t delete_FLR_menu(void) {
    // Delete record by ID
    printf("Fixed length records -> delete record\n");
    int64_t requested_id;
    while (true) {
        printf("Enter record ID > ");
        scanf("%ld", &requested_id);
        if (requested_id <= 0) printf("ID must be positive\n");
        else break;
    }
    fixed_record* requested_record = access_FLR(requested_id);
    if (!requested_record) {
        fprintf(
            stderr,
            "Deletion failed, no record with ID %lu exists\n\n",
            requested_id
        );
        free(requested_record);
        return OPERATION_UNSUCCESSFUL;
    }
    printf("Requested record to be delete:\n");
    print_FLR(requested_record);
    printf("Confirm record deletion ?\n");
    printf("0 - No\n");
    printf("1 - Yes\n");
    printf("> ");
    scanf("%d", &choice);
    if (choice == 0) {
        printf("Deletion aborted\n\n");
        return OPERATION_UNSUCCESSFUL;
    }
    // Seek back to beginning of record
    fseek(
        FLR_file,
        -FIXED_LENGTH_RECORD_SIZE,
        SEEK_CUR
    );
    // Set ID field to 0
    fwrite(
        &DELETED_RECORD_ID, 1,
        sizeof(uint32_t), FLR_file
    );
    // Immediately write to file
    fflush(FLR_file);
    printf("Record deleted successfully\n\n");
    return OPERATION_SUCCESSFUL;
}

status_t update_FLR_menu(void) {
    // Update record
    printf("Fixed length records -> update record\n");
    int64_t requested_id;
    while (true) {
        printf("Enter record ID > ");
        scanf("%ld", &requested_id);
        if (requested_id <= 0) printf("ID must be positive\n");
        else break;
    }
    fixed_record* id_record = access_FLR(requested_id);
    status_t ret;
    if (!id_record) {
        fprintf(stderr, "No record with ID '%ld'\n\n", requested_id);
        ret = OPERATION_UNSUCCESSFUL;
        goto UPDATE_FLR_MENU_RETURN;
    }
    int update_values = 0;
    printf("Retrieved record with ID '%ld':\n", requested_id);
    print_FLR(id_record);
    while (true) {
UPDATE_FLR_MENU:
        printf("Fixed length record update menu:\n");
        printf("1 - Update field (ID)\n");
        printf("2 - Update field (Name)\n");
        printf("3 - Update field (Score)\n");
        printf("4 - Update field (Year)\n");
        printf("5 - Update field (Month)\n");
        printf("6 - Update field (Day)\n");
        printf("7 - Preview update\n");
        printf("8 - Apply update\n");
        printf("0 - Abort update\n");
        printf("> ");
        scanf("%d", &choice);

        if (choice == 0) {
            ret = OPERATION_UNSUCCESSFUL;
            goto UPDATE_FLR_MENU_RETURN;
        } else if (choice == 8) {
            printf("Confirm record update ?\n");
            printf("0 - No\n");
            printf("1 - Yes\n");
            printf("> ");
            scanf("%d", &choice);
            if (choice == 0) {
                printf("\n");
                goto UPDATE_FLR_MENU;
            } else if (choice && update_values) {
                long update_offset =
                    ftell(FLR_file) - FIXED_LENGTH_RECORD_SIZE;
                uint32_t updated_id = id_record->id;
                if (updated_id != requested_id && access_FLR(updated_id)) {
                    // New ID already exists, abort update
                    fprintf(stderr, "New ID %u already exists, failed to update\n", updated_id);
                    break;
                }
                long current_offset = ftell(FLR_file);
                if (current_offset != update_offset) {
                    // Seek back to first byte in requested record
                    long step = (
                        current_offset > update_offset ?
                        update_offset - current_offset :
                        current_offset - update_offset
                    );
                    fseek(FLR_file, step, SEEK_CUR);
                }
                // Update record
                if (
                    fwrite(
                        id_record, 1,
                        FIXED_LENGTH_RECORD_SIZE, FLR_file
                    ) == FIXED_LENGTH_RECORD_SIZE
                ) {
                    // Write succeeded
                    // Immediately write to disk
                    fflush(FLR_file);
                    printf("Record updated successfully\n");
                    ret = OPERATION_SUCCESSFUL;
                } else {
                    fprintf(stderr, "Failed to update record\n");
                    ret = OPERATION_ERROR;
                }
                printf("\n");
                goto UPDATE_FLR_MENU_RETURN;
            }
        } else if (choice == 7) {
            printf("Pending data:\n");
            print_FLR(id_record);
        } else if (choice == 1) {
            int64_t new_id;
            while (true) {
                printf("Enter new ID > ");
                scanf("%ld", &new_id);
                if (new_id <= 0) printf("ID must be positive\n");
                else break;
            }
            if (id_record->id != new_id) {
                id_record->id = new_id;
                update_values = 1;
            }
        } else if (choice == 2) {
            char* new_name = NULL;
            ssize_t* name_length = malloc(sizeof(ssize_t));
            while (true) {
                printf("name (15 characters max) > ");
                (void)getchar(); // Skip \n from last call to scanf
                ret = read_string(new_name, name_length);
                if (ret == OPERATION_SUCCESSFUL) {
                    if (*name_length == 0) printf("Empty name\n");
                    else if (*name_length > 15) printf("Name too long\n");
                    else break;
                } else {
                    free(new_name);
                    goto UPDATE_FLR_MENU_RETURN;
                }
            }
            int cmp = strncmp(id_record->name, new_name, FLR_NAME_FIELD_LENGTH);
            if (cmp) {
                strncpy(id_record->name, new_name, FLR_NAME_FIELD_LENGTH);
                if (!update_values) update_values = cmp;
            }
        } else if (choice == 3) {
            int new_score;
            while (true) {
                printf("Enter new score > ");
                scanf("%d", &new_score);
                if (new_score < 0 || new_score > 100) {
                    printf("Score is an integer in range 0..100 inclusive\n");
                } else {
                    break;
                }
            }
            if (id_record->score != new_score) {
                id_record->score = new_score;
                update_values = 1;
            }
        } else if (choice == 4) {
            int new_year;
            printf("Enter new year > ");
            scanf("%d", &new_year);
            if (id_record->year != new_year) {
                id_record->year = new_year;
                update_values = 1;
            }
        } else if (choice == 5) {
            int new_month;
            while (true) {
                printf("Enter new month > ");
                scanf("%d", &new_month);
                if (new_month <= 0 || new_month > 12) printf("Invalid month %d\n", new_month);
                else break;
            }
            if (id_record->month != new_month) {
                id_record->month = new_month;
                update_values = 1;
            }
        } else if (choice == 6) {
            int new_day;
            while (true) {
                printf("Enter new day > ");
                scanf("%d", &new_day);
                if (new_day == 0 || new_day > 31) {
                    printf("Invalid day value %d", new_day);
                } else {
                    break;
                }
            }
            if (id_record->day != new_day) {
                id_record->day = new_day;
                update_values = 1;
            }
        } else {
            printf("Invalid choice %d\n", choice);
            printf("Please try again\n\n");
        }
    }
UPDATE_FLR_MENU_RETURN:
    free(id_record);
    printf("\n");
    return ret;
}

status_t add_FLR_menu(void) {
    // Add record
    printf("Fixed length records -> add record\n");

    int64_t id;
    while (true) {
        printf("ID > ");
        scanf("%ld", &id);
        if (id <= 0) printf("ID must be positive\n");
        else break;
    }

    char* name = NULL;
    ssize_t* name_length = malloc(sizeof(ssize_t));
    while (true) {
        printf("name (15 characters max) > ");
        (void)getchar(); // Skip \n from last call to scanf
        int ret = read_string(name, name_length);
        if (ret == OPERATION_SUCCESSFUL) {
            if (*name_length == 0) printf("Empty name\n");
            else if (*name_length > 15) printf("Name too long\n");
            else break;
        } else {
            free(name);
            return ret;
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
        return OPERATION_UNSUCCESSFUL;
    }

    status_t added = add_FLR(
        id, name, score,
        (uint16_t)year, month, day
    );
    switch (added) {
        case OPERATION_UNSUCCESSFUL:
            fprintf(
                stderr,
                "Record with ID '%ld' already exists\n",
                id
            );
            break;
        case OPERATION_SUCCESSFUL:
            printf("Record added successfully\n");
            break;
        case OPERATION_ERROR:
            fprintf(stderr, "Failed to add record\n");
            break;
    }
    printf("\n");
    return added;
}

status_t display_FLR_menu(void) {
    while (true) {
        printf("Fixed length records data file menu:\n");
        printf("1 - Add record\n");
        printf("2 - Update record\n");
        printf("3 - Delete record\n");
        printf("4 - Access a record by ID\n");
        printf("5 - Display all records\n");
        printf("6 - Delete all records\n");
        printf("7 - Generate random data\n");
        printf("8 - Previous menu\n");
        printf("0 - Exit program\n");
        printf("> ");
        scanf("%d", &choice);
        if (0 < choice && choice <= 7) printf("\n");

        if (choice == 0) {
            return 0;
        } else if (choice == 7) {
            generate_FLR();
        } else if (choice == 8) {
            return 1;
        } else if (choice == 1) {
            if (add_FLR_menu() == 0) return 0;
        } else if (choice == 2) {
            if (update_FLR_menu() == 0) return 0;
        } else if (choice == 3) {
            delete_FLR_menu();
        } else if (choice == 4) {
            access_FLR_menu();
        } else if (choice == 5) {
            display_all_FLR();
        } else if (choice == 6) {
            erase_FLR_file_menu();
        } else {
            printf("Invalid choice %d\n", choice);
            printf("Please try again\n\n");
        }
    }
}
