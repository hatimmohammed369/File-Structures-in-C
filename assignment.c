#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#define FSEEK_CALL_SUCCESSFUL 0
#define DELETED_RECORD_ID 0

static int MONTHS_DAYS[12] = {
    31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

static const char* MONTHS_NAMES[12] = {
    "January", "Febuary", "March",
    "April", "May", "June",
    "July", "August", "September",
    "October", "November", "December"
};

// ------------------------------------------------------------------------

// Fixed length records

#define MAX_NAME_FIELD_LENGTH 16 // 15 characters + \0 character
#define FIXED_LENGTH_RECORDS_FILE "DATA_FIXED_LENGTH"
#define FIXED_LENGTH_RECORD_SIZE 25

static FILE* fixed_length_records_file;

// Fixed length records:
// ID: 4 bytes
// Name: 16 bytes
// Score: 1 byte
// Year: 2 bytes
// Month: 1 byte
// Day: 1 byte
// RECORD = 25 BYTES
#pragma pack(push, 1)
typedef struct {
    // uint8_t, uint16_t, uint32_t are defined in <stdint.h>, line 1
    uint32_t id; // Unsigned 32-bit (4 bytes) integer
    char name[MAX_NAME_FIELD_LENGTH]; // 16 bytes, MAX_NAME_FIELD_LENGTH is 16, line 6
    uint8_t score; // 8-bit (1 byte) unsigned integer
    uint16_t year; // 16-bit (2 bytes) unsigned integer
    uint8_t month; // 8-bit (1 byte) unsigned integer
    uint8_t day; // 8-bit (1 byte) unsigned integer
} fixed_record;
#pragma pack(pop)
// #pragma is used to disable (compiler padding) such that
// a object of fixed_record is EXACTLY 25 bytes long

void print_fixed_length_record(const fixed_record* r) {
    printf("ID: %u\n", r->id);
    printf("Name: %s\n", r->name);
    printf("Score: %u\n", r->score);
    printf("Year: %u\n", r->year);
    printf("Month: %u\n", r->month);
    printf("Day: %u\n", r->day);
}

// -1 : Can not add record, given (id) exists
// 0 : Success
// else : error
int add_fixed_length_record(
    uint32_t id, const char* name, uint8_t score,
    uint16_t year, uint8_t month, uint8_t day
) {
    // Move to beginning of file
    rewind(fixed_length_records_file);
    const long rest = FIXED_LENGTH_RECORD_SIZE - sizeof(uint32_t);
    uint32_t current_id;
    while (1) {
        size_t bytes_received = fread(
            &current_id, 1,
            sizeof(uint32_t), fixed_length_records_file
        );
        if (bytes_received == sizeof(uint32_t)) {
            if (current_id == id) {
                // Can not add record, given (id) exists
                return -1;
            } else if (current_id == DELETED_RECORD_ID) {
                // Overwrite this record
                // Seek to record head
                // Move sizeof(uint32_t) steps backwards
                if (fseek(fixed_length_records_file, -sizeof(uint32_t), SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                    fprintf(
                        stderr,
                        "Failed to seek to record head in file '%s'",
                        FIXED_LENGTH_RECORDS_FILE
                    );
                    return 1;
                } else {
                    // Seek to record head successful
                    break;
                }
            } else {
                // Seek to next record
                if (fseek(fixed_length_records_file, rest, SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                    fprintf(
                        stderr,
                        "Failed to seek to next record in file '%s'\n",
                        FIXED_LENGTH_RECORDS_FILE
                    );
                    return 1;
                }
            }
        } else if (!feof(fixed_length_records_file)) {
            // Failed to read record ID before end of file
            fprintf(
                stderr,
                "Failed to read record ID before end of file '%s'\n",
                FIXED_LENGTH_RECORDS_FILE
            );
            return 1;
        } else {
            // End of File
            // Append new record
            break;
        }
    }
    // Write new record
    fixed_record *new_record = calloc(1, FIXED_LENGTH_RECORD_SIZE);
    new_record->id = id;
    strncpy(&(new_record->name[0]), name, strlen(name));
    new_record->score = score;
    new_record->year = year;
    new_record->month = month;
    new_record->day = day;
    size_t bytes_written = fwrite(
        new_record, 1,
        FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file
    );
    // Immediately write to file
    fflush(fixed_length_records_file);
    free(new_record);
    if (bytes_written != FIXED_LENGTH_RECORD_SIZE) {
        fprintf(
            stderr,
            "Failed to write record to file '%s'\n",
            FIXED_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    // Record added successfully
    return 0;
}

fixed_record* access_fixed_length_record(uint32_t id) {
    // Move to beginning of file
    rewind(fixed_length_records_file);
    fixed_record* current = calloc(1, FIXED_LENGTH_RECORD_SIZE);
    while (1) {
        size_t bytes_received = fread(
            current, 1,
            FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file
        );
        if (bytes_received == FIXED_LENGTH_RECORD_SIZE) {
            if (current->id == id) return current;
        } else if (!feof(fixed_length_records_file)) {
            // Failed to read record before end of file
            fprintf(
                stderr,
                "Failed to read record in file '%s'\n",
                FIXED_LENGTH_RECORDS_FILE
            );
            break;
        } else {
            // End of File
            break;
        }
    }
    free(current);
    return NULL;
}

// -1: no matching ID
// 0: Success
// 1: Error
int delete_fixed_length_record(uint32_t id) {
    // Move to beginning of file
    rewind(fixed_length_records_file);
    const long rest = FIXED_LENGTH_RECORD_SIZE - sizeof(uint32_t);
    uint32_t current_id;
    while (1) {
        size_t bytes_received = fread(
            &current_id, 1,
            sizeof(uint32_t), fixed_length_records_file
        );
        if (bytes_received == sizeof(uint32_t)) {
            if (current_id == id) {
                // Invalidate record by setting its ID to 0
                // First, seek to record head
                if (fseek(fixed_length_records_file, -sizeof(uint32_t), SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                    fprintf(
                        stderr,
                        "Failed to seek to record head in file '%s' end\n",
                        FIXED_LENGTH_RECORDS_FILE
                    );
                }
                // Invalidate ID
                for (size_t i = 1;i <= sizeof(uint32_t);i++)
                    fputc(0, fixed_length_records_file);
                // Immediately write to file
                fflush(fixed_length_records_file);
                // Record deleted successfully
                return 0;
            } else {
                // Seek to next record
                if (fseek(fixed_length_records_file, rest, SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                    fprintf(
                        stderr,
                        "Failed to seek to next record head in file '%s' end\n",
                        FIXED_LENGTH_RECORDS_FILE
                    );
                }
            }
        } else if (!feof(fixed_length_records_file)) {
            // Failed to read record ID before end of file
            fprintf(
                stderr,
                "Failed to read record ID in file '%s'\n",
                FIXED_LENGTH_RECORDS_FILE
            );
            return 1; // Error
        } else {
            // End of File, no matching ID
            break;
        }
    }
    return -1; // no matching ID
}

int main() {
    fixed_length_records_file = fopen(
        FIXED_LENGTH_RECORDS_FILE, "rb+"
    );
    if (!fixed_length_records_file) {
        // File does not exist
        printf(
            "Creating file '%s' . . .\n",
            FIXED_LENGTH_RECORDS_FILE
        );
        fixed_length_records_file = fopen(
            FIXED_LENGTH_RECORDS_FILE, "wb+"
        );
        printf(
            "Created file '%s'\n\n",
            FIXED_LENGTH_RECORDS_FILE
        );
    }

    while (1) {
    MAIN_MENU:
        printf("Choose your file structure:\n");
        printf("1 - Fixed length records file\n");
        printf("2 - Variable length records file\n");
        printf("0 - Exit program\n");
        printf("> ");
        int choice;
        scanf("%d", &choice);
        if (choice == 0) goto EXIT;
        else if (choice == 1) {
            while (1) {
            FIXED_LENGTH_RECORDS_MENU:
                printf("\nFixed length records data file menu:\n");
                printf("1 - Add record\n");
                printf("2 - Update record\n");
                printf("3 - Delete record\n");
                printf("4 - Access a record by ID\n");
                printf("5 - Previous menu\n");
                printf("0 - Exit program\n");
                printf("> ");
                scanf("%d", &choice);

                if (choice == 0) {
                    goto EXIT;
                } else if (choice == 5) {
                    printf("\n");
                    goto MAIN_MENU;
                } else if (choice == 1) {
                    // Add record
                    printf("Fixed length records -> add record\n");

                    int64_t id;
                    while (1) {
                        printf("ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }

                    printf("name (15 characters max) > ");
                    char* name = calloc(1, MAX_NAME_FIELD_LENGTH);
                    (void)getchar(); // Skip \n from last call to scanf
                    fgets(name, MAX_NAME_FIELD_LENGTH, stdin);
                    for (size_t i = 0;;i++) {
                        if (name[i] == '\n') {
                            name[i] = '\0';
                            break;
                        }
                    }

                    int score;
                    while (1) {
                        printf("score > ");
                        scanf("%d", &score);
                        if (score < 0 || score > 100) {
                            printf("Score is an integer in range 0..100 inclusive\n");
                        } else {
                            break;
                        }
                    }

                    int year;
                    while (1) {
                        printf("year > ");
                        scanf("%d", &year);
                        if (year < 1970) printf("Year is at least 1970\n");
                        else break;
                    }
                    int is_leap_year = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));

                    int month;
                    while (1) {
                        printf("month > ");
                        scanf("%d", &month);
                        if (month < 0 || month > 12) printf("Invalid month %d\n", month);
                        else break;
                    }

                    int day;
                    while (1) {
                        printf("day > ");
                        scanf("%d", &day);
                        uint32_t max = MONTHS_DAYS[month-1];
                        if (month == 2 && is_leap_year) max = 28;
                        if (day == 0 || day > max) {
                            printf("Invalid day for month %s\n", MONTHS_NAMES[month-1]);
                            printf("Allowed values in range 1..%u\n", max);
                        } else break;
                    }

                    int added = add_fixed_length_record(
                        id, name, score,
                        (uint16_t)year, month, day
                    );
                    if (added == -1)
                        fprintf(
                            stderr,
                            "Record with ID '%ld' already exists\n",
                            id
                        );
                    else if (added == 0)
                        printf("Record added successfully\n");
                    else
                        fprintf(stderr, "Failed to add record\n");
                } else if (choice == 2) {
                    // Update record
                    printf("Fixed length records -> update record\n");
                    int64_t id;
                    while (1) {
                        printf("Enter record ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }
                    fixed_record* id_record = access_fixed_length_record(id);
                    if (!id_record) {
                        fprintf(stderr, "No record with ID '%ld'\n", id);
                    } else {
                        int update_values = 0;
                        printf("Retrieved record with ID '%ld':\n", id);
                        print_fixed_length_record(id_record);
                        while (1) {
                            printf("Fixed length record update menu:\n");
                            printf("1 - Update field (ID)\n");
                            printf("2 - Update field (Name)\n");
                            printf("3 - Update field (Score)\n");
                            printf("4 - Update field (Year)\n");
                            printf("5 - Update field (Month)\n");
                            printf("6 - Update field (Day)\n");
                            printf("7 - View new record\n");
                            printf("8 - Finish and update record\n");
                            printf("9 - Previous menu\n");
                            printf("0 - Exit program\n");
                            printf("> ");
                            scanf("%d", &choice);
                            if (choice == 0) {
                                free(id_record);
                                goto EXIT;
                            } else if (choice == 9) {
                                free(id_record);
                                goto FIXED_LENGTH_RECORDS_MENU;
                            } else if (choice == 8) {
                                if (update_values) {
                                    // Move to record head
                                    if (fseek(fixed_length_records_file, -FIXED_LENGTH_RECORD_SIZE, SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                                        fprintf(
                                            stderr,
                                            "Failed to seek to record head in file '%s' end\n",
                                            FIXED_LENGTH_RECORDS_FILE
                                        );
                                        free(id_record);
                                        goto FIXED_LENGTH_RECORDS_MENU;
                                    }
                                    int update_id = id_record->id != id;
                                    if (update_id) {
                                        // Invalidate record by setting its ID to 0
                                        for (size_t i = 1;i <= sizeof(uint32_t);i++)
                                            fputc(0, fixed_length_records_file);
                                        fflush(fixed_length_records_file);
                                        // Move to end of file to write the new ID record
                                        if (fseek(fixed_length_records_file, 0L, SEEK_END) != FSEEK_CALL_SUCCESSFUL) {
                                            fprintf(
                                                stderr,
                                                "Failed to seek to file '%s' end\n",
                                                FIXED_LENGTH_RECORDS_FILE
                                            );
                                            free(id_record);
                                            goto FIXED_LENGTH_RECORDS_MENU;
                                        }
                                    }
                                    // Update record
                                    size_t bytes_written = fwrite(
                                        id_record, 1,
                                        FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file
                                    );
                                    fflush(fixed_length_records_file);
                                    if (bytes_written == FIXED_LENGTH_RECORD_SIZE) {
                                        printf("Record updated successfully\n");
                                    } else {
                                        fprintf(stderr, "Failed to update record\n");
                                    }
                                }
                                free(id_record);
                                goto FIXED_LENGTH_RECORDS_MENU;
                            } else if (choice == 7) {
                                printf("Pending data:\n");
                                print_fixed_length_record(id_record);
                            } else if (choice == 1) {
                                int64_t new_id;
                                while (1) {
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
                                printf("Enter new name (15 characters max) > ");
                                char* new_name = calloc(1, MAX_NAME_FIELD_LENGTH);
                                (void)getchar(); // Skip \n from last call to scanf
                                fgets(new_name, MAX_NAME_FIELD_LENGTH, stdin);
                                for (size_t i = 0;;i++) {
                                    if (new_name[i] == '\n') {
                                        new_name[i] = '\0';
                                        break;
                                    }
                                }
                                int cmp = strncmp(id_record->name, new_name, MAX_NAME_FIELD_LENGTH);
                                if (cmp) {
                                    strncpy(id_record->name, new_name, MAX_NAME_FIELD_LENGTH);
                                    if (!update_values) update_values = cmp;
                                }
                            } else if (choice == 3) {
                                int new_score;
                                while (1) {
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
                                while (1) {
                                    printf("Enter new year > ");
                                    scanf("%d", &new_year);
                                    if (new_year < 1970) printf("Year is at least 1970\n");
                                    else break;
                                }
                                if (id_record->year != new_year) {
                                    id_record->year = new_year;
                                    update_values = 1;
                                }
                            } else if (choice == 5) {
                                int new_month;
                                while (1) {
                                    printf("Enter new month > ");
                                    scanf("%d", &new_month);
                                    if (new_month < 0 || new_month > 12) printf("Invalid month %d\n", new_month);
                                    else break;
                                }
                                if (id_record->month != new_month) {
                                    id_record->month = new_month;
                                    update_values = 1;
                                }
                            } else if (choice == 6) {
                                int new_day;
                                while (1) {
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
                            }
                        }
                    }
                } else if (choice == 3) {
                    // Delete record
                    printf("Fixed length records -> delete record\n");
                    int64_t id;
                    while (1) {
                        printf("Enter record ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }
                    int deleted = delete_fixed_length_record(id);
                    if (deleted == -1)
                        fprintf(
                            stderr,
                            "Deletion failed, no record with ID '%ld' exists\n",
                            id
                        );
                    else if (deleted == 0)
                        printf("Record deleted successfully\n");
                    else
                        fprintf(stderr, "Failed to delete record\n");
                } else if (choice == 4) {
                    // Access record by ID
                    printf("Fixed length records -> access record by ID\n");
                    int64_t id;
                    while (1) {
                        printf("Enter record ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }
                    fixed_record* retrieved_record = access_fixed_length_record(id);
                    if (retrieved_record) {
                        printf("Retrieved record with ID '%ld':\n", id);
                        print_fixed_length_record(retrieved_record);
                        free(retrieved_record);
                    } else {
                        fprintf(stderr, "No record with ID '%ld'\n", id);
                    }
                } else {
                    printf("Invalid choice %d\n", choice);
                    printf("Please try again\n");
                }
            }
        } else if (choice == 2) {
            // pass
        } else {
            printf("Invalid choice %d\n", choice);
            printf("Please try again\n\n");
        }
    }

EXIT:
    if(fclose(fixed_length_records_file) == EOF) {
        fprintf(
            stderr,
            "Failed to close file '%s'",
            FIXED_LENGTH_RECORDS_FILE
        );
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
