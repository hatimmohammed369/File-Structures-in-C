#include "fixed.h"

FILE* FLR_file = NULL;
char* FLR_filepath = NULL;

status_t open_FLR_file(void) {
    size_t FLR_filename_length = strlen(FLR_filename);
    FLR_filepath = malloc(DATA_DIR_PREFIX_STRING_LEGNTH + FLR_filename_length + 1);
    FLR_filepath[DATA_DIR_PREFIX_STRING_LEGNTH + FLR_filename_length] = '\0';
    strncpy(
        &FLR_filepath[0],
        DATA_DIR_PREFIX_STRING,
        DATA_DIR_PREFIX_STRING_LEGNTH
    );
    strncpy(
        &FLR_filepath[DATA_DIR_PREFIX_STRING_LEGNTH],
        FLR_filename,
        FLR_filename_length
    );
    FLR_file = open_regular(FLR_filepath, O_RDWR, "rb+");
    if (!FLR_file) {
        // File does not exist
        printf(
            "Creating file '%s' . . .\n",
            FLR_filepath
        );
        FLR_file = fopen(FLR_filepath, "wb+");
        if (!FLR_file) {
            fprintf(
                stderr,
                "Failed to create file '%s': %s",
                FLR_filepath, strerror(errno)
            );
            return OPERATION_ERROR;
        }
        printf(
            "Created file '%s'\n\n",
            FLR_filepath
        );
    }
    return OPERATION_SUCCESSFUL;
}

void print_FLR(const fixed_record* r) {
    printf("ID: %u\n", r->id);
    printf("Name: %s\n", r->name);
    printf("Score: %u\n", r->score);
    printf("Year: %u\n", r->year);
    printf("Month: %u\n", r->month);
    printf("Day: %u\n", r->day);
}

status_t add_FLR(
    uint32_t id, const char* name, size_t name_length, uint8_t score,
    uint16_t year, uint8_t month, uint8_t day
) {
    // Move to beginning of file
    rewind(FLR_file);
    long last_deleted_record_offset = -1;
    uint32_t current_id;
    while (true) {
        if (
            fread(
                &current_id, 1,
                sizeof(uint32_t), FLR_file
            ) != sizeof(uint32_t)
        ) {
            if (!feof(FLR_file)) {
                // Failed to read record ID before end of file
                fprintf(
                    stderr,
                    "Failed to read record ID before end of file '%s'\n",
                    FLR_filename
                );
                return OPERATION_ERROR;
            } else {
                // End of File
                // Append new record
                break;
            }
        }

        // Successfully read ID
        if (current_id == id) {
            // Can not add record, given already (id) exists
            return OPERATION_UNSUCCESSFUL;
        } else {
            if (current_id == DELETED_RECORD_ID) {
                // Deleted record, potential insertion offset
                last_deleted_record_offset = ftell(FLR_file) - sizeof(uint32_t);
            }
            // Seek to next record
            if (
                fseek(
                    FLR_file,
                    FLR_SIZE - sizeof(uint32_t),
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    FLR_filename
                );
                return OPERATION_ERROR;
            }
        }
    }

    if (last_deleted_record_offset != -1) {
        // Seek to last deleted record offset
        fseek(FLR_file, last_deleted_record_offset - ftell(FLR_file), SEEK_CUR);
    }

    // Write new record
    fixed_record* new_record = malloc(FLR_SIZE);
    new_record->id = id;
    strncpy(&(new_record->name[0]), name, name_length);
    for (size_t i = name_length; i < FLR_NAME_FIELD_LENGTH; i++)
        new_record->name[i] = '\0';
    new_record->score = score;
    new_record->year = year;
    new_record->month = month;
    new_record->day = day;
    if (
        fwrite(
            new_record, 1,
            FLR_SIZE, FLR_file
        ) != FLR_SIZE
    ) {
        fprintf(
            stderr,
            "Failed to write record to file '%s'\n",
            FLR_filename
        );
        free(new_record);
        return OPERATION_ERROR;
    }

    free(new_record);
    // Immediately write to file
    fflush(FLR_file);
    // Record added successfully

    return OPERATION_SUCCESSFUL;
}

fixed_record* access_FLR(uint32_t id) {
    // Move to beginning of file
    rewind(FLR_file);
    fixed_record* current = malloc(FLR_SIZE);
    while (true) {
        if (
            fread(
                current, 1,
                FLR_SIZE, FLR_file
            ) == FLR_SIZE
        ) {
            if (current->id == id) {
                // Search succeeded, return data record
                return current;
            }
        } else if (!feof(FLR_file)) {
            // Failed to read record before end of file
            fprintf(
                stderr,
                "Failed to read record before end of file '%s'\n",
                FLR_filename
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

void display_all_FLR(void) {
    rewind(FLR_file);
    printf("################################################################\n");
    fixed_record r;
    while (
        fread(
            &r, 1,
            FLR_SIZE, FLR_file
        ) == FLR_SIZE
    ) {
        if (r.id != DELETED_RECORD_ID) {
            // Display only non-deleted records
            print_FLR(&r);
            printf("----------------------------------------------------------------\n");
        }
    }
    printf("################################################################\n\n");
}

void generate_FLR(void) {
    size_t names_filename_length = strlen(names_filename);
    char names_filepath[DATA_DIR_PREFIX_STRING_LEGNTH + names_filename_length + 1];
    names_filepath[DATA_DIR_PREFIX_STRING_LEGNTH + names_filename_length] = '\0';
    strncpy(
        &names_filepath[0],
        DATA_DIR_PREFIX_STRING,
        DATA_DIR_PREFIX_STRING_LEGNTH
    );
    strncpy(
        &names_filepath[DATA_DIR_PREFIX_STRING_LEGNTH],
        names_filename,
        names_filename_length
    );
    FILE* names_file = open_regular(names_filepath, O_RDWR, "rb+");
    if (!names_file) {
        fprintf(
            stderr,
            "Failed to read names file '%s': %s\n",
            names_filename, strerror(errno)
        );
        return;
    }

    char* name = NULL;
    size_t capacity;
    ssize_t nread;
    int id = 1;
    fixed_record* new_record = malloc(FLR_SIZE);
    while ((nread = getline(&name, &capacity, names_file)) != -1) {
        new_record->id = id++;
        strncpy(&(new_record->name[0]), name, nread);
        new_record->score = random() % 100 + 1;
        new_record->year = random() % 1995 + 10;
        new_record->month = random() % 12 + 1;
        new_record->day = random() % 31 + 1;
        if (
            fwrite(
                new_record, 1,
                FLR_SIZE, FLR_file
            ) != FLR_SIZE
        ) {
            fprintf(
                stderr,
                "Failed to write record to file '%s'\n",
                FLR_filename
            );
            free(new_record);
            if (fclose(names_file) == EOF) {
                fprintf(
                    stderr,
                    "Failed to close names file '%s': %s\n",
                    names_filepath, strerror(errno)
                );
            }
            exit(EXIT_FAILURE);
        }
    }
    free(new_record);
    // Immediately write to file
    fflush(FLR_file);
    // Record added successfully
    if (fclose(names_file) == EOF) {
        fprintf(
            stderr,
            "Failed to close names file '%s': %s\n",
            names_filepath, strerror(errno)
        );
    }
}

status_t close_FLR_file(void) {
    if (fclose(FLR_file) == EOF) {
        fprintf(
            stderr,
            "Failed to close file '%s'\n",
            FLR_filename
        );
        return OPERATION_ERROR;
    }
    return OPERATION_SUCCESSFUL;
}
