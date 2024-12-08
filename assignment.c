#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static int MONTHS_DAYS[12] = {
    31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

static const char* MONTHS_NAMES[12] = {
    "January", "Febuary", "March",
    "April", "May", "June",
    "July", "August", "September",
    "October", "November", "December"
};

#define MAX_NAME_LENGTH 16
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
    uint32_t id;
    char name[MAX_NAME_LENGTH];
    uint8_t score;
    uint16_t year;
    uint8_t month;
    uint8_t day;
} fixed_record;
#pragma pack(pop)

// -1 : Record exists
// 0 : Success
// else : error
int add_fixed_length_record(
    uint32_t id, const char* name, uint8_t score,
    uint16_t year, uint8_t month, uint8_t day
) {
    if (fseek(fixed_length_records_file, 0L, SEEK_SET)) {
        fprintf(
            stderr,
            "Failed to seek to file '%s' beginning\n",
            FIXED_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    int id_exists = 0;
    fixed_record* current = calloc(1, FIXED_LENGTH_RECORD_SIZE);
    while (1) {
        size_t bytes_received = fread(
            current, 1,
            FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file
        );
        if (bytes_received == FIXED_LENGTH_RECORD_SIZE) {
            if (current->id == id) {
                id_exists = 1;
                break;
            }
        } else if (!feof(fixed_length_records_file)) {
            // Failed to read record before end of file
            fprintf(
                stderr,
                "Failed to read record in file '%s'\n",
                FIXED_LENGTH_RECORDS_FILE
            );
            free(current);
            return 1;
        } else {
            // End of File
            break;
        }
    }
    free(current);
    if (id_exists) return -1;
    if (fseek(fixed_length_records_file, 0, SEEK_END)) {
        fprintf(
            stderr,
            "Failed to seek to file '%s' end\n",
            FIXED_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    fixed_record *new_record = calloc(1, FIXED_LENGTH_RECORD_SIZE);
    new_record->id = id;
    strncpy(&(new_record->name[0]), name, strlen(name));
    new_record->score = score;
    new_record->year = year;
    new_record->month = month;
    new_record->day = day;
    int write = fwrite(
        new_record, 1, FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file
    ) == FIXED_LENGTH_RECORD_SIZE;
    free(new_record);
    if (!write) {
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

fixed_record* access_fixed_length_record_by_id(uint32_t id) {
    rewind(fixed_length_records_file);
    fixed_record* current = calloc(1, FIXED_LENGTH_RECORD_SIZE);
    while (1) {
        if (
            fread(
                current, 1, FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file
            ) == FIXED_LENGTH_RECORD_SIZE
        ) {
            if (current->id == id) {
                return current;
            }
        } else {
            fprintf(stderr, "Failed to read record in file '%s'", FIXED_LENGTH_RECORDS_FILE);
            return NULL;
        }
    }
    return NULL;
}

int main() {
    fixed_length_records_file = fopen(FIXED_LENGTH_RECORDS_FILE, "rb+");
    if (!fixed_length_records_file) {
        fprintf(
            stderr,
            "Error opening file '%s'\n",
            FIXED_LENGTH_RECORDS_FILE
        );
        return EXIT_FAILURE;
    }

    while (1) {
    MAIN_MENU:
        printf("Choose your file structure:\n");
        printf("1 - Fixed length records file\n");
        printf("2 - Variable length records file\n");
        printf("0 - Exit\n");
        printf("> ");
        int choice;
        scanf("%d", &choice);
        if (choice == 0) goto EXIT;
        else if (choice == 1) {
            while (1) {
                printf("\nFixed length records data file menu:\n");
                printf("1 - Add record\n");
                printf("2 - Update record\n");
                printf("3 - Delete record\n");
                printf("4 - Access a record by ID\n");
                printf("5 - Previous menu\n");
                printf("0 - Exit\n");
                printf("> ");
                scanf("%d", &choice);
                if (choice == 0) goto EXIT;
                else if (choice == 5) {
                    printf("\n");
                    goto MAIN_MENU;
                }
                else if (choice == 1) {
                    // Add record
                    printf("Add new record:\n");

                    printf("ID > ");
                    uint32_t id;
                    scanf("%u", &id);

                    printf("name > ");
                    char name[MAX_NAME_LENGTH];
                    scanf("%s", name);

                READ_SCORE:
                    printf("score > ");
                    uint32_t score;
                    scanf("%u", &score);
                    if (score < 0 || score > 100) {
                        printf("Invalid score %u\n", score);
                        goto READ_SCORE;
                    }

                    printf("year > ");
                    uint32_t year;
                    scanf("%u", &year);

                READ_MONTH:
                    printf("month > ");
                    uint32_t month;
                    scanf("%u", &month);
                    if (month < 0 || month > 12) {
                        printf("Invalid month %u\n", month);
                        goto READ_MONTH;
                    }

                READ_DAY:
                    printf("day > ");
                    uint32_t day;
                    scanf("%u", &day);
                    if (day < 1 || day > MONTHS_DAYS[month]) {
                        printf("Invalid day for month %s\n", MONTHS_NAMES[month]);
                        uint32_t max = MONTHS_DAYS[month];
                        if (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) max = 28;
                        printf("Allowed values integers in range 1 to %u\n", max);
                        goto READ_DAY;
                    }

                    int added = add_fixed_length_record(
                        id, name, score, (uint16_t)year, month, day
                    );
                    if (added == -1)
                        fprintf(
                            stderr, "Record with ID '%u' already exists\n", id
                        );
                    else if (added)
                        printf("Record added successfully\n");
                    else
                        fprintf(stderr, "Failed to add record\n");
                } else if (choice == 2) {
                    // Update record
                } else if (choice == 3) {
                    // Delete record
                } else if (choice == 4) {
                    printf("Enter record ID > ");
                    uint32_t id;
                    scanf("%u", &id);
                    fixed_record* retrieved_record = access_fixed_length_record_by_id(id);
                    if (retrieved_record) {
                        printf("ID: %u\n", retrieved_record->id);
                        printf("Name: %s\n", retrieved_record->name);
                        printf("Score: %u\n", retrieved_record->score);
                        printf("Year: %u\n", retrieved_record->year);
                        printf("Month: %u\n", retrieved_record->month);
                        printf("Day: %u\n", retrieved_record->day);
                    } else {
                        fprintf(stderr, "No record with ID '%u'\n", id);
                    }
                } else {
                    printf("Invalid choice %u\n", choice);
                    printf("Please try again\n");
                }
            }
        } else if (choice == 2) {
            // pass
        } else {
            printf("Invalid choice %u\n", choice);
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
