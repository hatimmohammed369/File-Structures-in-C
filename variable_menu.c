#include "variable_menu.h"

void erase_VLR_file_menu(void) {
    printf("THIS CAN NOT BE UNDONE, are you sure ? \n");
    printf("0 - No\n");
    printf("1 - Yes\n");
    printf("> ");
    scanf("%d", &choice);
    if (choice == 1) {
        // Open in write mode which truncates
        VLR_file = fopen(
            VLR_filename, "wb+"
        );
        file_head_breadcrumb = ZERO_BREADCRUMB;
        fwrite(
            &file_head_breadcrumb, 1,
            sizeof(uint32_t), VLR_file
        );
        // Immediately write to file
        fflush(VLR_file);
        printf("All variable length records deleted\n");
    }
}

void access_VLR_menu(void) {
    // Access record by ID
    printf("Variable length records -> access record by ID\n");
    int64_t id;
    while (true) {
        printf("Enter record ID > ");
        scanf("%ld", &id);
        if (id <= 0) printf("ID must be positive\n");
        else break;
    }
    variable_record* retrieved_record =
        access_VLR(id, NULL, NULL);
    if (retrieved_record) {
        printf("Retrieved record with ID '%ld':\n", id);
        print_VLR(retrieved_record);
        free(retrieved_record);
    } else {
        fprintf(stderr, "No record with ID '%ld'\n", id);
    }
}

status_t delete_VLR_menu(void) {
    // Delete record by ID
    printf("Variable length records -> delete record\n");
    int64_t requested_id;
    while (true) {
        printf("Enter record ID > ");
        scanf("%ld", &requested_id);
        if (requested_id <= 0) printf("ID must be positive\n");
        else break;
    }
    long last_non_deleted_record_breadcrumb_offset = -1;
    uint32_t last_non_deleted_record_breadcrumb = 0;
    variable_record* requested_record =
        access_VLR(
            requested_id,
            &last_non_deleted_record_breadcrumb_offset,
            &last_non_deleted_record_breadcrumb
        );
    if (!requested_record) {
        fprintf(
            stderr,
            "Deletion failed, no record with ID %lu exists\n",
            requested_id
        );
        free(requested_record);
        return OPERATION_UNSUCCESSFUL;
    }
    printf("Requested record to be deleted:\n");
    print_VLR(requested_record);
    printf("Confirm record deletion ?\n");
    printf("0 - No\n");
    printf("1 - Yes\n");
    printf("> ");
    scanf("%d", &choice);
    if (choice == 0) {
        printf("Deletion aborted\n");
        return OPERATION_UNSUCCESSFUL;
    }
    // Seek to set ID to 0
    fseek(
        VLR_file,
        -(requested_record->length),
        SEEK_CUR
    );
    // Set ID to 0
    fwrite(
        &DELETED_RECORD_ID, 1,
        sizeof(uint32_t), VLR_file
    );
    // Seek to reset breadcrumb of last non-deleted record before this requested record
    if (last_non_deleted_record_breadcrumb_offset == -1) {
        if (file_head_breadcrumb != ZERO_BREADCRUMB) {
            fprintf(
                stderr,
                "File head breadcrumb is not 0\n"
            );
        }
        file_head_breadcrumb += VLR_HEADER;
        file_head_breadcrumb += requested_record->length;
        file_head_breadcrumb += requested_record->breadcrumb;
        rewind(VLR_file);
        fwrite(
            &file_head_breadcrumb, 1,
            sizeof(uint32_t), VLR_file
        );
    } else {
        fseek(
            VLR_file,
            last_non_deleted_record_breadcrumb_offset - ftell(VLR_file),
            SEEK_CUR
        );
        uint32_t new_breadcrumb = 0;
        new_breadcrumb += last_non_deleted_record_breadcrumb;
        new_breadcrumb += VLR_HEADER;
        new_breadcrumb += requested_record->length;
        new_breadcrumb += requested_record->breadcrumb;
        fwrite(
            &new_breadcrumb, 1,
            sizeof(uint32_t), VLR_file
        );
    }
    // Immediately write to disk
    fflush(VLR_file);
    printf("Record deleted successfully\n");
    return OPERATION_SUCCESSFUL;
}

status_t update_VLR_menu(void) {
    // Update record
    printf("Variable length records -> update record\n");
    int64_t requested_id;
    while (true) {
        printf("Enter record ID > ");
        scanf("%ld", &requested_id);
        if (requested_id <= 0) printf("ID must be positive\n");
        else break;
    }
    variable_record* id_record =
        access_VLR(requested_id, NULL, NULL);
    if (!id_record) {
        fprintf(stderr, "No record with ID '%ld'\n", requested_id);
        return OPERATION_UNSUCCESSFUL;
    }
    long update_offset =
        ftell(VLR_file) -
        (id_record->length + VLR_HEADER);
    uint8_t old_length = id_record->length;
    uint32_t old_breadcrumb = id_record->breadcrumb;
    int update_values = 0;
    printf("Retrieved record with ID '%ld':\n", requested_id);
    print_VLR(id_record);
    while (true) {
UPDATE_VLR_MENU:
        printf("Variable length record update menu:\n");
        printf("1 - Update field (ID)\n");
        printf("2 - Update field (Name)\n");
        printf("3 - Update field (Score)\n");
        printf("4 - Update field (Year)\n");
        printf("5 - Update field (Month)\n");
        printf("6 - Update field (Day)\n");
        printf("7 - Review update\n");
        printf("8 - Apply update\n");
        printf("0 - Abort update\n");
        printf("> ");
        scanf("%d", &choice);
        if (choice == 0) {
            free(id_record->name);
            free(id_record);
            return OPERATION_UNSUCCESSFUL;
        } else if (choice == 8) {
            printf("Confirm record update ?\n");
            printf("0 - No\n");
            printf("1 - Yes\n");
            printf("> ");
            scanf("%d", &choice);
            if (choice == 0) {
                goto UPDATE_VLR_MENU;
            } else if (choice && update_values) {
                uint32_t updated_id = id_record->id;
                uint8_t updated_record_size =
                    VLR_FIXED_PARTS +
                    id_record->name_length;
                int ret;
                if (requested_id != updated_id && access_VLR(updated_id, NULL, NULL)) {
                    fprintf(
                        stderr,
                        "New ID %u already exists, update aborted\n",
                        updated_id
                    );
                    ret = OPERATION_UNSUCCESSFUL;
                } else if (updated_record_size <= old_length + old_breadcrumb) {
                    // Update in place
                    long current_offset = ftell(VLR_file);
                    if (current_offset != update_offset) {
                        // Seek back to first byte in requested record
                        long step = (
                            current_offset > update_offset ?
                            update_offset - current_offset :
                            current_offset - update_offset
                        );
                        fseek(VLR_file, step, SEEK_CUR);
                    }
                    fwrite(
                        &updated_record_size, 1,
                        sizeof(uint8_t), VLR_file
                    );
                    uint32_t updated_breadcrumb =
                        (old_length + old_breadcrumb) - updated_record_size;
                    fwrite(
                        &updated_breadcrumb, 1,
                        sizeof(uint32_t), VLR_file
                    );
                    fwrite(
                        &(id_record->id), 1,
                        sizeof(uint32_t), VLR_file
                    );
                    fwrite(
                        &(id_record->name_length), 1,
                        sizeof(uint8_t), VLR_file
                    );
                    fwrite(
                        id_record->name, 1,
                        id_record->name_length, VLR_file
                    );
                    fwrite(
                        &(id_record->score), 1,
                        sizeof(uint8_t), VLR_file
                    );
                    fwrite(
                        &(id_record->year), 1,
                        sizeof(uint16_t), VLR_file
                    );
                    fwrite(
                        &(id_record->month), 1,
                        sizeof(uint8_t), VLR_file
                    );
                    fwrite(
                        &(id_record->day), 1,
                        sizeof(uint8_t), VLR_file
                    );
                    // Immediately write to file
                    fflush(VLR_file);
                    printf("Record updated successfully\n");
                    ret = OPERATION_SUCCESSFUL;
                } else {
                    // New updated record is too large, delete old then insert new
                    int step = delete_VLR(requested_id);
                    if (step == 0) {
                        step = add_VLR(
                            id_record->id, id_record->name, id_record->name_length,
                            id_record->score, id_record->year,
                            id_record->month, id_record->day
                        );
                        if (step == 0) {
                            printf("Record updated successfully\n");
                            ret = OPERATION_SUCCESSFUL;
                        } else {
                            fprintf(stderr, "Failed to update record\n");
                            ret = OPERATION_ERROR;
                        }
                    } else {
                        fprintf(stderr, "Failed to update record\n");
                        ret = OPERATION_ERROR;
                    }
                }
                free(id_record->name);
                free(id_record);
                return ret;
            }
        } else if (choice == 7) {
            printf("Pending data:\n");
            print_VLR(id_record);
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
            ssize_t* new_name_length = malloc(sizeof(ssize_t));
            while (true) {
                printf("name > ");
                (void)getchar(); // Skip \n from last call to scanf
                int ret = read_string(&new_name, new_name_length);
                if (ret == OPERATION_SUCCESSFUL) {
                    if (*new_name_length == 0) printf("Empty name\n");
                    else break;
                } else {
                    free(id_record);
                    free(new_name);
                    return ret;
                }
            }
            if (
                id_record->name_length != *new_name_length ||
                strncmp(id_record->name, new_name, id_record->name_length)
            ) {
                id_record->name_length = *new_name_length;
                free(id_record->name);
                id_record->name = realloc(id_record->name, id_record->name_length);
                id_record->name[*new_name_length-1] = '\0';
                strncpy(id_record->name, new_name, *new_name_length);
                update_values = 1;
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
                    printf("Invalid day value %d\n", new_day);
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
            printf("Please try again\n");
        }
    }
}

status_t add_VLR_menu(void) {
    printf("Variable length records -> add record\n");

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
        printf("name > ");
        (void)getchar(); // Skip \n from last call to scanf
        int ret = read_string(&name, name_length);
        if (ret == OPERATION_SUCCESSFUL) {
            if (*name_length == 0) printf("Empty name\n");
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
        printf("Insertion aborted\n");
        return OPERATION_UNSUCCESSFUL;
    }

    int added = add_VLR(
        id, name, *name_length,
        score, (uint16_t)year, month, day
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
    return OPERATION_SUCCESSFUL;
}

status_t display_VLR_menu(void) {
    while (true) {
        printf("Variable length records data file menu:\n");
        printf("1 - Add record\n");
        printf("2 - Update record\n");
        printf("3 - Delete record\n");
        printf("4 - Access a record by ID\n");
        printf("5 - Display all records\n");
        printf("6 - Delete all records\n");
        printf("7 - Main menu\n");
        printf("> ");
        scanf("%d", &choice);
        if (0 < choice && choice <= 7) printf("\n");

        switch (choice) {
            case 1:
                add_VLR_menu();
                break;
            case 2:
                update_VLR_menu();
                break;
            case 3:
                delete_VLR_menu();
                break;
            case 4:
                access_VLR_menu();
                break;
            case 5:
                display_all_VLR();
                break;
            case 6:
                erase_VLR_file_menu();
                break;
            case 7:
                return OPERATION_SUCCESSFUL;
            default:
                printf("Invalid choice %d\n", choice);
                printf("Please try again\n");
        }
    }
}
