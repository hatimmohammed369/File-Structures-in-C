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

char* read_string(size_t max) {
    char *buffer = NULL;
    size_t buffer_size;
    ssize_t buffer_length;
    if ((buffer_length = getline(&buffer, &buffer_size, stdin)) != -1) {
        for (size_t i = 0;i < buffer_length;i++)
            if (buffer[i] == '\n') {
                for (size_t j = i;j < buffer_length;j++) buffer[j] = '\0';
                break;
            }
    }
    return buffer;
}
// ------------------------------------------------------------------------

// Fixed length records

#define MAX_NAME_FIELD_LENGTH 16 // 15 characters + \0 character
#define FIXED_LENGTH_RECORDS_FILE "fixed_length_records.dat"
#define FIXED_LENGTH_RECORD_SIZE 25
#define FIXED_RECORD_MINUS_ID (FIXED_LENGTH_RECORD_SIZE - sizeof(uint32_t))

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

// -1 : Can not add record, given already (id) exists
// 0 : Success
// else : error
int add_fixed_length_record(
    uint32_t id, const char* name, uint8_t score,
    uint16_t year, uint8_t month, uint8_t day
) {
    // Move to beginning of file
    rewind(fixed_length_records_file);
    uint32_t current_id;
    while (1) {
        if (
            fread(&current_id, 1, sizeof(uint32_t), fixed_length_records_file) !=
            sizeof(uint32_t)
        ) {
            if (!feof(fixed_length_records_file)) {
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
        // Successfully read ID
        if (current_id == id) {
            // Can not add record, given already (id) exists
            return -1;
        } else if (current_id == DELETED_RECORD_ID) {
            // Overwrite this record
            // Seek to record head
            // Move sizeof(uint32_t) steps backwards
            if (fseek(fixed_length_records_file, -sizeof(uint32_t), SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                fprintf(
                    stderr,
                    "Failed to seek to record head in file '%s'\n",
                    FIXED_LENGTH_RECORDS_FILE
                );
                return 1;
            } else {
                // Seek to record head successful
                // Overwrite this record with new data
                break;
            }
        } else {
            // Seek to next record
            if (fseek(fixed_length_records_file, FIXED_RECORD_MINUS_ID, SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    FIXED_LENGTH_RECORDS_FILE
                );
                return 1;
            }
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
    if (fwrite(new_record, 1, FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file) != FIXED_LENGTH_RECORD_SIZE) {
        fprintf(
            stderr,
            "Failed to write record to file '%s'\n",
            FIXED_LENGTH_RECORDS_FILE
        );
        free(new_record);
        return 1;
    }
    free(new_record);
    // Immediately write to file
    fflush(fixed_length_records_file);
    // Record added successfully
    return 0;
}

fixed_record* access_fixed_length_record(uint32_t id) {
    // Move to beginning of file
    rewind(fixed_length_records_file);
    fixed_record* current = calloc(1, FIXED_LENGTH_RECORD_SIZE);
    while (1) {
        if (
            fread(current, 1, FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file) ==
            FIXED_LENGTH_RECORD_SIZE
        ) {
            if (current->id == id) {
                // Search succeeded, return data record
                return current;
            }
        } else if (!feof(fixed_length_records_file)) {
            // Failed to read record before end of file
            fprintf(
                stderr,
                "Failed to read record before end of file '%s'\n",
                FIXED_LENGTH_RECORDS_FILE
            );
            break;
        } else {
            // End of File
            // No more records, stop
            break;
        }
    }
    // Search failed, free (current)
    free(current);
    return NULL;
}

// -1: no matching ID
// 0: Success
// 1: Error
int delete_fixed_length_record(uint32_t id) {
    // Move to beginning of file
    rewind(fixed_length_records_file);
    uint32_t current_id;
    while (1) {
        if (
            fread(&current_id, 1, sizeof(uint32_t), fixed_length_records_file) !=
            sizeof(uint32_t)
        ) {
            if (!feof(fixed_length_records_file)) {
                // Failed to read record ID before end of file
                fprintf(
                    stderr,
                    "Failed to read record ID before end of file '%s'\n",
                    FIXED_LENGTH_RECORDS_FILE
                );
                return 1; // Error
            } else {
                // End of File, no matching ID
                // Stop search
                break;
            }
        }
        // Successfully obtained ID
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
            for (int i = 1;i <= sizeof(uint32_t);i++)
                fputc(0, fixed_length_records_file); // set each byte to 0
            // Immediately write to file
            fflush(fixed_length_records_file);
            // Record deleted successfully
            return 0;
        } else {
            // This record does not match
            // Seek to next record
            if (fseek(fixed_length_records_file, FIXED_RECORD_MINUS_ID, SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                fprintf(
                    stderr,
                    "Failed to seek to next record head in file '%s' end\n",
                    FIXED_LENGTH_RECORDS_FILE
                );
                return 1;
            }
        }
    }
    return -1; // no matching ID
}

void display_all_fixed_length_records() {
    rewind(fixed_length_records_file);
    printf("################################################################\n");
    fixed_record r;
    while (
        fread(&r, 1, FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file) ==
        FIXED_LENGTH_RECORD_SIZE
    ) {
        if (r.id != DELETED_RECORD_ID) {
            // Display only non-deleted records
            print_fixed_length_record(&r);
            printf("----------------------------------------------------------------\n");
        }
    }
    printf("################################################################\n");
}

// ------------------------------------------------------------------------

// Variable length records

#define BIG_NAME_LENGTH 64
#define VARIABLE_LENGTH_RECORD_SIZE 18
#define VARIABLE_LENGTH_RECORDS_FILE "variable_length_records.dat"
#define VARIABLE_LENGTH_RECORD_FIXED_PARTS 10 // id, name_bytes, score, year, month, day

static FILE* variable_length_records_file;
// File structure:
// |RECORD LENGTH BYTE|BREADCRUMB LENGTH BYTE|DATA BYTES|BREADCRUMB BYTES

// Variable length records:
// ID: 4 bytes
// name_bytes: 1 byte (characters + \0)
// Name: 8 bytes
// Score: 1 byte
// Year: 2 bytes
// Month: 1 byte
// Day: 1 byte
// RECORD = 18 BYTES
#pragma pack(push, 1)
typedef struct {
    uint32_t id;
    uint8_t name_bytes; // number of characters + 1 (null character)
    char *name;
    uint8_t score;
    uint16_t year;
    uint8_t month;
    uint8_t day;
} variable_record;
#pragma pack(pop)

// -1 : Can not add record, given already (id) exists
// 0 : Success
// else : error
int add_variable_length_record(
    uint32_t id, const char* name, uint8_t score,
    uint16_t year, uint8_t month, uint8_t day,
    int search, uint8_t insertion_breadcrumb
) {
    size_t name_bytes = strlen(name);
    uint8_t new_record_length =
        VARIABLE_LENGTH_RECORD_FIXED_PARTS + name_bytes;
    uint8_t current_record_length = 0, current_breadcrumb_length = 0;
    uint8_t new_record_breadcrumb_bytes = 0;
    if (!search) {
        // Insert record at this position directly
        goto INSERTION;
    }
    // Move to beginning of file
    rewind(variable_length_records_file);
    while (1) {
        // 1 - Read record length byte
        if (
            fread(&current_record_length, 1, sizeof(uint8_t), variable_length_records_file) !=
            sizeof(uint8_t)
        ) {
            if (!feof(variable_length_records_file)) {
                // Failed to read record length before end of file
                fprintf(
                    stderr,
                    "Failed to read record length byte before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                return 1;
            } else {
                // End of File
                // Append new record
                break;
            }
        }

        // 2 - Read breadcrumb length byte
        if (fread(&current_breadcrumb_length, 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
            if (!feof(variable_length_records_file)) {
                // Failed to read record breadcrumb length before end of file
                fprintf(
                    stderr,
                    "Failed to read record breadcrumb length byte before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing breadcrumb length byte in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            return 1;
        }

        // 3 - Read ID field
        uint32_t current_id;
        if (fread(&current_id, 1, sizeof(uint32_t), variable_length_records_file) != sizeof(uint32_t)) {
            if (!feof(variable_length_records_file)) {
                // Failed to read record breadcrumb length before end of file
                fprintf(
                    stderr,
                    "Failed to read record ID before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing ID in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            return 1;
        }

        if (current_id == DELETED_RECORD_ID && new_record_length <= current_record_length + current_breadcrumb_length) {
            new_record_breadcrumb_bytes = (current_record_length + current_breadcrumb_length) - new_record_length;
            long steps = 0;
            steps += sizeof(uint32_t); // Seek over ID
            steps += sizeof(uint8_t); // Seek over breadcrumb length byte
            steps += sizeof(uint8_t); // Seek to record length byte
            steps *= -1; // Seek backwards
            fseek(variable_length_records_file, steps, SEEK_CUR);
            break;
        } else if (current_id != DELETED_RECORD_ID && new_record_length+2 <= current_breadcrumb_length) {
            new_record_breadcrumb_bytes = current_breadcrumb_length - (new_record_length + 2);
            // Seek back to breadcrumb length byte to zero it
            long steps = 0;
            steps += sizeof(uint32_t); // Seek over ID
            steps += 1; // Seek to breadcrumb byte
            steps *= -1; // Seek backwards
            fseek(variable_length_records_file, steps, SEEK_CUR);
            // Set breadcrumb length byte to zero
            fputc(0, variable_length_records_file);
            // Immediately write to file
            fflush(variable_length_records_file);
            // Seek over all data bytes
            if (fseek(variable_length_records_file, current_record_length, SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                fprintf(
                    stderr,
                    "Failed to seek over record data bytes in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                return 1;
            }
            break;
        } else {
            // No enough space
            // Seek to next record
            long steps = 0;
            steps += current_record_length - sizeof(uint32_t)/*we consumed ID*/; // Seek over remaining record date bytes
            steps += current_breadcrumb_length; // Seek over breadcrumb
            if (fseek(variable_length_records_file, steps, SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                return 1;
            }
        }
    }
INSERTION:
    // Write record length byte
    if (
        fputc(new_record_length, variable_length_records_file) !=
            new_record_length
    ) {
        fprintf(
            stderr,
            "Failed to write record length byte in file '%s'\n",
            VARIABLE_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    // Write breadcrumb length byte
    uint8_t breadcrumb = search ? new_record_breadcrumb_bytes : insertion_breadcrumb ;
    if (fputc(breadcrumb, variable_length_records_file) != breadcrumb) {
        fprintf(
            stderr,
            "Failed to write new record breadcrumb length byte in file '%s'\n",
            VARIABLE_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    // Write record data
    // 1 - ID
    if (
        fwrite(
            &id, 1,
            sizeof(uint32_t), variable_length_records_file
        ) != sizeof(uint32_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record ID in file '%s'\n",
            VARIABLE_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    // 2 - Name length field
    if (
        fwrite(
            &name_bytes, 1,
            sizeof(uint8_t), variable_length_records_file
        ) != sizeof(uint8_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record name length byte in file '%s'\n",
            VARIABLE_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    // 3 - Name
    if (
        fwrite(
            name, 1,
            name_bytes, variable_length_records_file
        ) != name_bytes
    ) {
        fprintf(
            stderr,
            "Failed to write record name field in file '%s'\n",
            VARIABLE_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    // 4 - Score
    if (
        fwrite(
            &score, 1,
            sizeof(uint8_t), variable_length_records_file
        ) != sizeof(uint8_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record score field in file '%s'\n",
            VARIABLE_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    // 5 - Year
    if (
        fwrite(
            &year, 1,
            sizeof(uint16_t), variable_length_records_file
        ) != sizeof(uint16_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record year field in file '%s'\n",
            VARIABLE_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    // 6 - Month
    if (
        fwrite(
            &month, 1,
            sizeof(uint8_t), variable_length_records_file
        ) != sizeof(uint8_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record month field in file '%s'\n",
            VARIABLE_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    // 7 - Day
    if (
        fwrite(
            &day, 1,
            sizeof(uint8_t), variable_length_records_file
        ) != sizeof(uint8_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record day field in file '%s'\n",
            VARIABLE_LENGTH_RECORDS_FILE
        );
        return 1;
    }
    // Immediately write to disk
    fflush(variable_length_records_file);
    // Successfully added record
    return 0;
}

variable_record* access_variable_length_record(uint32_t id, uint8_t* breadcrumb_length) {
    rewind(variable_length_records_file);
    variable_record* requested = calloc(1, VARIABLE_LENGTH_RECORD_SIZE);
    uint8_t length_byte, breadcrumb_byte;
    while (1) {
        // Read record length byte
        if (fread(&length_byte, 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record length byte before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            break;
        }
        // Read breadcrumb length byte
        if (fread(&breadcrumb_byte, 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
            fprintf(
                stderr,
                "Failed to read record breadcrumb length byte in file '%s'\n",
                VARIABLE_LENGTH_RECORDS_FILE
            );
            break;
        }
        if (breadcrumb_length) *breadcrumb_length = breadcrumb_byte;
        // 1 - Read ID
        if (fread(&(requested->id), 1, sizeof(uint32_t), variable_length_records_file) != sizeof(uint32_t)) {
            fprintf(
                stderr,
                "Failed to read record ID in file '%s'\n",
                VARIABLE_LENGTH_RECORDS_FILE
            );
            break;
        }
        if (requested->id == id) {
            // 2 - Read name length byte
            if (fread(&(requested->name_bytes), 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
                fprintf(
                    stderr,
                    "Failed to read record name length byte ID in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                break;
            }
            // 3 - Read name
            requested->name = calloc(1, requested->name_bytes);
            if (fread(requested->name, 1, requested->name_bytes, variable_length_records_file) != requested->name_bytes) {
                fprintf(
                    stderr,
                    "Failed to read record name field ID in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                free(requested->name);
                break;
            }
            // 4 - Read score
            if (fread(&(requested->score), 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
                fprintf(
                    stderr,
                    "Failed to read record score field ID in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                break;
            }
            // 5 - Read Year
            if (fread(&(requested->year), 1, sizeof(uint16_t), variable_length_records_file) != sizeof(uint16_t)) {
                fprintf(
                    stderr,
                    "Failed to read record year field ID in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                break;
            }
            // 6 - Read month
            if (fread(&(requested->month), 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
                fprintf(
                    stderr,
                    "Failed to read record month field ID in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                break;
            }
            // 6 - Read day
            if (fread(&(requested->day), 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
                fprintf(
                    stderr,
                    "Failed to read record day field ID in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                break;
            }
            // Successfully read request record
            return requested;
        } else {
            // This record's ID does not match requested ID
            // Seek to next record
            // Seek over remaining bytes in this record
            long steps = length_byte - sizeof(uint32_t);
            steps += breadcrumb_byte; // Seek over breadcrumb
            if (fseek(variable_length_records_file, steps, SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                break;
            }
        }
    }
    free(requested);
    return NULL;
}

int delete_variable_length_record(uint32_t id) {
    rewind(variable_length_records_file);
    uint8_t record_length, breadcrumb_length;
    uint32_t current_id;
    long previous_breadcrumb_offset = -1;
    uint8_t previous_breadcrumb_value = 0;
    while (1) {
        // Read record length byte
        if (fread(&record_length, 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
            if (!feof(variable_length_records_file)) {
                // Failed to read record length before end of file
                fprintf(
                    stderr,
                    "Failed to read record length byte before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                return 1;
            } else {
                // End of File
                // No matching ID found
                break;
            }
        }
        // Read breadcrumb length byte
        if (fread(&breadcrumb_length, 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
            fprintf(
                stderr,
                "Failed to read record breadcrumb length byte in file '%s'\n",
                VARIABLE_LENGTH_RECORDS_FILE
            );
            return 1;
        }
        // Read record ID
        if (fread(&current_id, 1, sizeof(uint32_t), variable_length_records_file) != sizeof(uint32_t)) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record ID before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record with missing ID field in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            return 1; // Error
        }
        if (current_id == id) {
            // Invalidate record by setting its ID to 0
            // First, seek to record head
            if (fseek(variable_length_records_file, -sizeof(uint32_t), SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                fprintf(
                    stderr,
                    "Failed to seek to record head in file '%s' end\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            // Invalidate ID
            for (int i = 1;i <= sizeof(uint32_t);i++)
                fputc(0, variable_length_records_file);
            // Immediately write to file
            fflush(variable_length_records_file);
            fseek(
                variable_length_records_file,
                previous_breadcrumb_offset - ftell(variable_length_records_file),
                SEEK_CUR
            );
            fputc(
                breadcrumb_length +
                previous_breadcrumb_value +
                record_length + 2,
                variable_length_records_file
            );
            fflush(variable_length_records_file);
            // Record deleted successfully
            return 0;
        } else {
            // This record's ID does not match requested ID
            previous_breadcrumb_value = breadcrumb_length;
            previous_breadcrumb_offset = ftell(variable_length_records_file) - sizeof(uint32_t) - 1;
            // Seek to next record
            // Seek over remaining bytes in this record
            long steps = 0;
            steps += record_length - sizeof(uint32_t);
            steps += breadcrumb_length;
            if (fseek(variable_length_records_file, steps, SEEK_CUR) != FSEEK_CALL_SUCCESSFUL) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                return 1;
            }
        }
    }
    // Deletion failed, no matching ID found
    return -1;
}

void print_variable_length_record(const variable_record* r) {
    printf("ID: %u\n", r->id);
    printf("Name: %s\n", r->name);
    printf("Score: %u\n", r->score);
    printf("Year: %u\n", r->year);
    printf("Month: %u\n", r->month);
    printf("Day: %u\n", r->day);
}

void display_all_variable_length_records() {
    rewind(variable_length_records_file);
    printf("################################################################\n");
    uint8_t current_record_length, current_record_breadcrumb;
    uint32_t id;
    uint8_t name_bytes;
    char *name;
    uint8_t score;
    uint16_t year;
    uint8_t month;
    uint8_t day;
    while (1) {
        if (fread(&current_record_length, 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record length byte before end of file '%s'",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                return;
            } else {
                // End of file
                // stop
                break;
            }
        }
        if (fread(&current_record_breadcrumb, 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record breadcrumb length byte before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing breadcrumb length byte in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            return;
        }
        if (fread(&id, 1, sizeof(uint32_t), variable_length_records_file) != sizeof(uint32_t)) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record ID before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing ID field in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            return;
        }
        if (id == DELETED_RECORD_ID) {
            // Seek over data and breadcrumb
            if (
                fseek(variable_length_records_file, current_record_length+current_record_breadcrumb, SEEK_CUR) !=
                FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
                return;
            }
            continue;
        }
        printf("ID: %u\n", id);
        if (fread(&name_bytes, 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record name length before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing name length field in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            return;
        }
        name = calloc(1, name_bytes);
        if (fread(name, 1, name_bytes, variable_length_records_file) != name_bytes) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record name length before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing name length field in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            return;
        }
        name[name_bytes] = '\0';
        printf("Name: %s\n", name);
        free(name);
        if (fread(&score, 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record score before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing score field in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            return;
        }
        printf("Score: %d\n", score);
        if (fread(&year, 1, sizeof(uint16_t), variable_length_records_file) != sizeof(uint16_t)) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record year before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing year field in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            return;
        }
        printf("Year: %d\n", year);
        if (fread(&month, 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record month before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing month field in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            return;
        }
        printf("Month: %d\n", month);
        if (fread(&day, 1, sizeof(uint8_t), variable_length_records_file) != sizeof(uint8_t)) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record day before end of file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing day field in file '%s'\n",
                    VARIABLE_LENGTH_RECORDS_FILE
                );
            }
            return;
        }
        printf("Day: %d\n", day);
        printf("----------------------------------------------------------------\n");
        if (
            fseek(variable_length_records_file, current_record_breadcrumb, SEEK_CUR) !=
            FSEEK_CALL_SUCCESSFUL
        ) {
            fprintf(
                stderr,
                "Failed to seek to next record in file '%s'\n",
                VARIABLE_LENGTH_RECORDS_FILE
            );
            return;
        }
    }
    printf("################################################################\n");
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

    variable_length_records_file = fopen(
        VARIABLE_LENGTH_RECORDS_FILE, "rb+"
    );
    if (!variable_length_records_file) {
        // File does not exist
        printf(
            "Creating file '%s' . . .\n",
            VARIABLE_LENGTH_RECORDS_FILE
        );
        variable_length_records_file = fopen(
            VARIABLE_LENGTH_RECORDS_FILE, "wb+"
        );
        printf(
            "Created file '%s'\n\n",
            VARIABLE_LENGTH_RECORDS_FILE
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
        if (choice == 1 || choice == 2) printf("\n");

        if (choice == 0) goto EXIT;
        else if (choice == 1) {
            while (1) {
            FIXED_LENGTH_RECORDS_MENU:
                printf("Fixed length records data file menu:\n");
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
                    // Add record
                    printf("Fixed length records -> add record\n");

                    int64_t id;
                    while (1) {
                        printf("ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }

                    char *name;
                    while (1) {
                        printf("name (15 characters max) > ");
                        (void)getchar(); // Skip \n from last call to scanf
                        name = read_string(MAX_NAME_FIELD_LENGTH);
                        if (strlen(name) == 0) printf("Empty name\n");
                        else break;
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
                    printf("year > ");
                    scanf("%d", &year);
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

                    printf("Confirm record insertion ?\n");
                    printf("0 - No\n");
                    printf("1 - Yes\n");
                    printf("> ");
                    scanf("%d", &choice);
                    if (choice == 0) {
                        printf("Insertion aborted\n\n");
                        goto FIXED_LENGTH_RECORDS_MENU;
                    }

                    int added = add_fixed_length_record(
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
                                    if (id != id_record->id) {
                                        // Different IDs, check new ID does not exist
                                        long update_offset = 0;
                                        update_offset += ftell(fixed_length_records_file);
                                        update_offset -= FIXED_LENGTH_RECORD_SIZE;
                                        if (!access_fixed_length_record(id_record->id)) {
                                            // New ID does not exist, update
                                            // Seek back to record head
                                            long current_offset = ftell(fixed_length_records_file);
                                            if (current_offset != update_offset)
                                                fseek(
                                                    fixed_length_records_file,
                                                    (current_offset > update_offset ? update_offset - current_offset : current_offset - update_offset),
                                                    SEEK_CUR
                                                );
                                            // Update record
                                            if (
                                                fwrite(id_record, 1, FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file) ==
                                                FIXED_LENGTH_RECORD_SIZE
                                            ) {
                                                // Write succeeded
                                                // Immediately write to disk
                                                fflush(fixed_length_records_file);
                                                printf("Record updated successfully\n");
                                            } else {
                                                fprintf(stderr, "Failed to update record\n");
                                            }
                                        } else {
                                            // New ID already exists, abort update
                                            fprintf(stderr, "New ID %u already exists, failed to update\n", id_record->id);
                                        }
                                    } else {
                                        // Same ID, update in place
                                        // Move to record head
                                        fseek(fixed_length_records_file, -FIXED_LENGTH_RECORD_SIZE, SEEK_CUR);
                                        // Update record
                                        if (
                                            fwrite(id_record, 1, FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file) ==
                                            FIXED_LENGTH_RECORD_SIZE
                                        ) {
                                            // Write succeeded
                                            // Immediately write to disk
                                            fflush(fixed_length_records_file);
                                            printf("Record updated successfully\n");
                                        } else {
                                            fprintf(stderr, "Failed to update record\n");
                                        }
                                    }
                                }
                                free(id_record);
                                printf("\n");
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
                                char *new_name;
                                while (1) {
                                    printf("Enter new name (15 characters max) > ");
                                    (void)getchar(); // Skip \n from last call to scanf
                                    new_name = read_string(MAX_NAME_FIELD_LENGTH);
                                    if (strlen(new_name) == 0) printf("Empty name\n");
                                    else break;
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
                                printf("Enter new year > ");
                                scanf("%d", &new_year);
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
                    printf("\n");
                } else if (choice == 3) {
                    // Delete record by ID
                    printf("Fixed length records -> delete record\n");
                    int64_t id;
                    while (1) {
                        printf("Enter record ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }
                    printf("Confirm record deletion ?\n");
                    printf("0 - No\n");
                    printf("1 - Yes\n");
                    printf("> ");
                    scanf("%d", &choice);
                    if (choice == 0) {
                        printf("Deletion aborted\n\n");
                        goto FIXED_LENGTH_RECORDS_MENU;
                    }
                    int deleted = delete_fixed_length_record(id);
                    if (deleted == -1) {
                        fprintf(
                            stderr,
                            "Deletion failed, no record with ID '%ld' exists\n",
                            id
                        );
                    } else if (deleted == 0) {
                        printf("Record deleted successfully\n");
                    } else {
                        fprintf(stderr, "Failed to delete record\n");
                    }
                    printf("\n");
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
                    printf("\n");
                } else if (choice == 5) {
                    display_all_fixed_length_records();
                    printf("\n");
                } else if (choice == 6) {
                    printf("This is DANGEROUS, are you sure ? \n");
                    printf("0 - No\n");
                    printf("1 - Yes\n");
                    printf("> ");
                    scanf("%d", &choice);
                    if (choice == 1) {
                        // Write all pending data
                        fflush(fixed_length_records_file);
                        // Open in write mode which truncates
                        fixed_length_records_file = fopen(
                            FIXED_LENGTH_RECORDS_FILE, "wb+"
                        );
                        printf("All fixed length records deleted\n");
                    }
                    printf("\n");
                } else {
                    printf("Invalid choice %d\n", choice);
                    printf("Please try again\n\n");
                }
            }
        } else if (choice == 2) {
            while (1) {
            VARIABLE_LENGTH_RECORDS_MENU:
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
                    while (1) {
                        printf("ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }

                    char *name;
                    while (1) {
                        printf("name > ");
                        (void)getchar(); // Skip \n from last call to scanf
                        name = read_string(BIG_NAME_LENGTH);
                        if (strlen(name) == 0) printf("Empty name\n");
                        else break;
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
                    printf("year > ");
                    scanf("%d", &year);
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

                    printf("Confirm record insertion ?\n");
                    printf("0 - No\n");
                    printf("1 - Yes\n");
                    printf("> ");
                    scanf("%d", &choice);
                    if (choice == 0) {
                        printf("Insertion aborted\n\n");
                        goto VARIABLE_LENGTH_RECORDS_MENU;
                    }

                    int added = add_variable_length_record(
                        id, name, score,
                        (uint16_t)year, month, day, 1, 0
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
                    // Update record
                    printf("Variable length records -> update record\n");
                    int64_t requested_id;
                    while (1) {
                        printf("Enter record ID > ");
                        scanf("%ld", &requested_id);
                        if (requested_id <= 0) printf("ID must be positive\n");
                        else break;
                    }
                    uint8_t breadcrumb_length;
                    variable_record* id_record =
                        access_variable_length_record(requested_id, &breadcrumb_length);
                    if (!id_record) {
                        fprintf(stderr, "No record with ID '%ld'\n", requested_id);
                    } else {
                        uint8_t old_record_size =
                            VARIABLE_LENGTH_RECORD_FIXED_PARTS +
                            id_record->name_bytes;
                        int update_values = 0;
                        printf("Retrieved record with ID '%ld':\n", requested_id);
                        print_variable_length_record(id_record);
                        while (1) {
                            printf("Variable length record update menu:\n");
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
                                printf("\n");
                                free(id_record);
                                goto VARIABLE_LENGTH_RECORDS_MENU;
                            } else if (choice == 8) {
                                printf("Confirm record update ?\n");
                                printf("0 - No\n");
                                printf("1 - Yes\n");
                                printf("> ");
                                scanf("%d", &choice);
                                if (choice == 0) printf("Update aborted\n\n");
                                if (choice && update_values) {
                                    long update_offset = 
                                        ftell(variable_length_records_file);
                                    uint8_t updated_record_size = VARIABLE_LENGTH_RECORD_FIXED_PARTS + id_record->name_bytes;
                                    uint32_t updated_id = id_record->id;
                                    if (updated_id != requested_id && access_variable_length_record(updated_id, NULL)) {
                                        // New ID already exists, abort update
                                        fprintf(stderr, "New ID %u already exists, failed to update\n", updated_id);
                                    } else if (updated_record_size <= old_record_size + breadcrumb_length) {
                                        // Update in place
                                        long current_offset = ftell(variable_length_records_file);
                                        if (current_offset != update_offset)
                                            fseek(
                                                fixed_length_records_file,
                                                (current_offset > update_offset ? update_offset - current_offset : current_offset - update_offset),
                                                SEEK_CUR
                                            );
                                        // Insert in place
                                        add_variable_length_record(
                                            updated_id, id_record->name, id_record->score,
                                            id_record->year, id_record->month, id_record->day,
                                            0, (old_record_size + breadcrumb_length) - updated_record_size
                                        );
                                        printf("Record updated successfully\n");
                                    } else {
                                        // New record is too large, delete it then insert updated record
                                        int step = delete_variable_length_record(requested_id);
                                        if (step == 0) {
                                            step = add_variable_length_record(
                                                updated_id, id_record->name, id_record->score,
                                                id_record->year, id_record->month, id_record->day, 1, 0
                                            );
                                            if (step == 0) {
                                                printf("Record updated successfully\n");
                                            } else {
                                                fprintf(stderr, "Failed to update record\n");
                                            }
                                        } else {
                                            fprintf(stderr, "Failed to update record\n");
                                        }
                                    }
                                }
                                free(id_record);
                                printf("\n");
                                goto VARIABLE_LENGTH_RECORDS_MENU;
                            } else if (choice == 7) {
                                printf("Pending data:\n");
                                print_variable_length_record(id_record);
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
                                char *new_name;
                                while (1) {
                                    printf("Enter new name > ");
                                    (void)getchar(); // Skip \n from last call to scanf
                                    new_name = read_string(BIG_NAME_LENGTH);
                                    if (strlen(new_name) == 0) printf("Empty name\n");
                                    else break;
                                }
                                uint8_t new_name_len = strlen(new_name);
                                if (
                                    id_record->name_bytes != new_name_len ||
                                    strncmp(id_record->name, new_name, id_record->name_bytes)
                                ) {
                                    id_record->name_bytes = new_name_len;
                                    free(id_record->name);
                                    id_record->name = calloc(1, id_record->name_bytes);
                                    strncpy(id_record->name, new_name, new_name_len);
                                    update_values = 1;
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
                                printf("Enter new year > ");
                                scanf("%d", &new_year);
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
                                        printf("Invalid day value %d\n", new_day);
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
                    printf("\n");
                } else if (choice == 3) {
                    // Delete record by ID
                    printf("Variable length records -> delete record\n");
                    int64_t id;
                    while (1) {
                        printf("Enter record ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }
                    printf("Confirm record deletion ?\n");
                    printf("0 - No\n");
                    printf("1 - Yes\n");
                    printf("> ");
                    scanf("%d", &choice);
                    if (choice == 0) {
                        printf("Deletion aborted\n\n");
                        goto VARIABLE_LENGTH_RECORDS_MENU;
                    }
                    int deleted = delete_variable_length_record(id);
                    if (deleted == -1) {
                        fprintf(
                            stderr,
                            "Deletion failed, no record with ID '%ld' exists\n",
                            id
                        );
                    } else if (deleted == 0) {
                        printf("Record deleted successfully\n");
                    } else {
                        fprintf(stderr, "Failed to delete record\n");
                    }
                    printf("\n");
                } else if (choice == 4) {
                    // Access record by ID
                    printf("Variable length records -> access record by ID\n");
                    int64_t id;
                    while (1) {
                        printf("Enter record ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }
                    variable_record* retrieved_record =
                        access_variable_length_record(id, NULL);
                    if (retrieved_record) {
                        printf("Retrieved record with ID '%ld':\n", id);
                        print_variable_length_record(retrieved_record);
                        free(retrieved_record);
                    } else {
                        fprintf(stderr, "No record with ID '%ld'\n", id);
                    }
                    printf("\n");
                } else if (choice == 5) {
                    display_all_variable_length_records();
                    printf("\n");
                } else if (choice == 6) {
                    printf("This is DANGEROUS, are you sure ? \n");
                    printf("0 - No\n");
                    printf("1 - Yes\n");
                    printf("> ");
                    scanf("%d", &choice);
                    if (choice == 1) {
                        // Write all pending data
                        fflush(variable_length_records_file);
                        // Open in write mode which truncates
                        variable_length_records_file = fopen(
                            VARIABLE_LENGTH_RECORDS_FILE, "wb+"
                        );
                        printf("All variable length records deleted\n");
                    }
                    printf("\n");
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
    if(fclose(fixed_length_records_file) == EOF) {
        fprintf(
            stderr,
            "Failed to close file '%s'\n",
            FIXED_LENGTH_RECORDS_FILE
        );
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
