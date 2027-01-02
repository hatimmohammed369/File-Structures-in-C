#include "variable.h"

FILE* VLR_file = NULL;
char* VLR_filepath = NULL;

const uint32_t ZERO_BREADCRUMB = 0;
uint32_t file_head_breadcrumb = ZERO_BREADCRUMB;

status_t open_VLR_file(void) {
    size_t VLR_filename_length = strlen(VLR_filename);
    VLR_filepath = malloc(DATA_DIR_PREFIX_STRING_LEGNTH + VLR_filename_length + 1);
    VLR_filepath[DATA_DIR_PREFIX_STRING_LEGNTH + VLR_filename_length] = '\0';
    strncpy(
        &VLR_filepath[0],
        DATA_DIR_PREFIX_STRING,
        DATA_DIR_PREFIX_STRING_LEGNTH
    );
    strncpy(
        &VLR_filepath[DATA_DIR_PREFIX_STRING_LEGNTH],
        VLR_filename,
        VLR_filename_length
    );
    VLR_file = open_regular(VLR_filepath, O_RDWR, "rb+");
    if (!VLR_file) {
        // File does not exist
        printf(
            "Creating file '%s' . . .\n",
            VLR_filepath
        );
        VLR_file = fopen(VLR_filepath, "wb+");
        if (!VLR_file) {
            fprintf(
                stderr,
                "Failed to create file '%s': %s",
                VLR_filepath, strerror(errno)
            );
            return OPERATION_ERROR;
        }
        if (file_head_breadcrumb != ZERO_BREADCRUMB) {
            fprintf(
                stderr,
                "Variable length records file '%s' error\n"
                "File head breadcrumb is not 0\n",
                VLR_filepath
            );
            return OPERATION_ERROR;
        }
        fwrite(
            &file_head_breadcrumb, 1,
            sizeof(uint32_t), VLR_file
        );
        // Immediately write to file
        fflush(VLR_file);
        printf(
            "Created file '%s'\n",
            VLR_filepath
        );
    } else {
        if (
            fread(
                &file_head_breadcrumb, 1,
                sizeof(uint32_t), VLR_file
            ) <= sizeof(uint32_t)
        ) {
            rewind(VLR_file);
            fwrite(
                &file_head_breadcrumb, 1,
                sizeof(uint32_t), VLR_file
            );
            // Immediately write to file
            fflush(VLR_file);
        } else {
            // Probably a corrupt file
            return OPERATION_ERROR;
        }
    }
    return OPERATION_SUCCESSFUL;
}

status_t add_VLR(
    uint32_t id, const char* name, uint8_t score,
    uint16_t year, uint8_t month, uint8_t day
) {
    // Move to fifth byte in file
    // First 4 bytes are external fragmentation at file head
    fseek(VLR_file, 4L, SEEK_SET);

    size_t name_length = strlen(name);
    uint8_t new_record_length =
        VLR_FIXED_PARTS + name_length;
    uint8_t current_record_length = 0;
    uint32_t current_record_breadcrumb = 0;
    uint32_t new_record_breadcrumb = 0;

    long last_non_deleted_record_breadcrumb_offset = -1;
    uint32_t last_non_deleted_record_breadcrumb = 0;

    if (file_head_breadcrumb >= VLR_HEADER + new_record_length) {
        new_record_breadcrumb =
            file_head_breadcrumb -
            (VLR_HEADER + new_record_length);
        goto INSERT_RECORD;
    }

    while (true) {
        // 1 - Read record length byte
        if (
            fread(&current_record_length, 1, sizeof(uint8_t), VLR_file) !=
            sizeof(uint8_t)
        ) {
            if (!feof(VLR_file)) {
                // Failed to read record length before end of file
                fprintf(
                    stderr,
                    "Failed to read record length byte before end of file '%s'\n",
                    VLR_filename
                );
                return OPERATION_ERROR;
            } else {
                // End of File
                // Append new record
                break;
            }
        }

        // 2 - Read breadcrumb length
        if (fread(&current_record_breadcrumb, 1, sizeof(uint32_t), VLR_file) != sizeof(uint32_t)) {
            if (!feof(VLR_file)) {
                // Failed to read record breadcrumb length before end of file
                fprintf(
                    stderr,
                    "Failed to read record breadcrumb length before end of file '%s'\n",
                    VLR_filename
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing breadcrumb length in file '%s'\n",
                    VLR_filename
                );
            }
            return OPERATION_ERROR;
        }

        // 3 - Read ID field
        uint32_t current_id;
        if (fread(&current_id, 1, sizeof(uint32_t), VLR_file) != sizeof(uint32_t)) {
            if (!feof(VLR_file)) {
                // Failed to read record ID before end of file
                fprintf(
                    stderr,
                    "Failed to read record ID before end of file '%s'\n",
                    VLR_filename
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing ID in file '%s'\n",
                    VLR_filename
                );
            }
            return OPERATION_ERROR;
        }

        if (current_id == id) {
            // Record already exists
            return OPERATION_UNSUCCESSFUL;
        } else if (
            current_id != DELETED_RECORD_ID &&
            current_record_breadcrumb >= VLR_HEADER + new_record_length
        ) {
            new_record_breadcrumb =
                current_record_breadcrumb -
                (VLR_HEADER + new_record_length);
            // Seek back to set breadcrumb to 0
            fseek(
                VLR_file,
                -(sizeof(uint32_t/*ID*/) + sizeof(uint32_t/*to first byte in breadcrumb*/)),
                SEEK_CUR
            );
            fwrite(
                &ZERO_BREADCRUMB, 1,
                sizeof(uint32_t), VLR_file
            );
            // Immediately write to file
            fflush(VLR_file);
            // Seek over all data bytes to first byte in breadcrumb
            if (
                fseek(
                    VLR_file,
                    current_record_length,
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek over record data bytes in file '%s'",
                    VLR_filename
                );
                return OPERATION_ERROR;
            }
            break;
        } else if (
            current_id == DELETED_RECORD_ID &&
            new_record_length <= current_record_length + current_record_breadcrumb
        ) {
            new_record_breadcrumb =
                (current_record_length + current_record_breadcrumb) -
                new_record_length;
            long steps = 0;
            // Seek back to overwrite this deleted record
            steps += sizeof(uint32_t); // Seek over ID
            steps += sizeof(uint32_t); // Seek over breadcrumb 4 bytes
            steps += sizeof(uint8_t); // Seek to record length byte
            steps *= -1; // Seek backwards
            fseek(VLR_file, steps, SEEK_CUR);
            break;
        } else {
            // No enough space
            // Seek to next record
            if (current_id != DELETED_RECORD_ID) {
                last_non_deleted_record_breadcrumb_offset =
                    ftell(VLR_file) -
                    (sizeof(uint32_t/*breadcrumb*/) + sizeof(uint32_t/*ID*/));
                last_non_deleted_record_breadcrumb = current_record_breadcrumb;
            }
            long steps = 0;
            // Seek over remaining record date bytes
            steps += (current_record_length - sizeof(uint32_t))/*we consumed ID*/;
            steps += current_record_breadcrumb; // Seek over breadcrumb
            if (
                fseek(
                    VLR_file,
                    steps,
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    VLR_filename
                );
                return OPERATION_ERROR;
            }
        }
    }

INSERT_RECORD:
    // Write record length byte
    if (
        fwrite(
            &new_record_length, 1,
            sizeof(uint8_t), VLR_file
        ) != sizeof(uint8_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record length byte in file '%s'\n",
            VLR_filename
        );
        return OPERATION_ERROR;
    }

    // Write breadcrumb length
    if (
        fwrite(
            &new_record_breadcrumb, 1,
            sizeof(uint32_t), VLR_file
        ) != sizeof(uint32_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record breadcrumb 4 bytes in file '%s'\n",
            VLR_filename
        );
        return OPERATION_ERROR;
    }

    // Write record data
    // 1 - ID
    if (
        fwrite(
            &id, 1,
            sizeof(uint32_t), VLR_file
        ) != sizeof(uint32_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record ID in file '%s'\n",
            VLR_filename
        );
        return OPERATION_ERROR;
    }

    // 2 - Name length field
    if (
        fwrite(
            &name_length, 1,
            sizeof(uint8_t), VLR_file
        ) != sizeof(uint8_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record name length byte in file '%s'\n",
            VLR_filename
        );
        return OPERATION_ERROR;
    }

    // 3 - Name
    if (
        fwrite(
            name, 1,
            name_length, VLR_file
        ) != name_length
    ) {
        fprintf(
            stderr,
            "Failed to write record name field in file '%s'\n",
            VLR_filename
        );
        return OPERATION_ERROR;
    }

    // 4 - Score
    if (
        fwrite(
            &score, 1,
            sizeof(uint8_t), VLR_file
        ) != sizeof(uint8_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record score field in file '%s'\n",
            VLR_filename
        );
        return OPERATION_ERROR;
    }

    // 5 - Year
    if (
        fwrite(
            &year, 1,
            sizeof(uint16_t), VLR_file
        ) != sizeof(uint16_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record year field in file '%s'\n",
            VLR_filename
        );
        return OPERATION_ERROR;
    }

    // 6 - Month
    if (
        fwrite(
            &month, 1,
            sizeof(uint8_t), VLR_file
        ) != sizeof(uint8_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record month field in file '%s'\n",
            VLR_filename
        );
        return OPERATION_ERROR;
    }

    // 7 - Day
    if (
        fwrite(
            &day, 1,
            sizeof(uint8_t), VLR_file
        ) != sizeof(uint8_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record day field in file '%s'\n",
            VLR_filename
        );
        return OPERATION_ERROR;
    }

    // Reset breadcrumb of last non-deleted record before this new record
    if (last_non_deleted_record_breadcrumb_offset == -1) {
        // No non-deleted records preceede this new record
        // Use 4-bytes file head fragmentation field
        file_head_breadcrumb = ZERO_BREADCRUMB;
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
        uint32_t used =
            VLR_HEADER +
            new_record_length +
            new_record_breadcrumb;
        uint32_t new_breadcrumb;
        if (used <= last_non_deleted_record_breadcrumb) {
            new_breadcrumb =
                last_non_deleted_record_breadcrumb - used;
        } else {
            // Ignore small breadcrumb counts
            new_breadcrumb = 0;
        }
        fwrite(
            &new_breadcrumb, 1,
            sizeof(uint32_t), VLR_file
        );
    }

    // Immediately write to disk
    fflush(VLR_file);

    // Successfully added record
    return OPERATION_SUCCESSFUL;
}

variable_record* access_VLR(
    uint32_t id,
    long* last_non_deleted_record_breadcrumb_offset,
    uint32_t* last_non_deleted_record_breadcrumb
) {
    // Move to fifth byte in file
    // First 4 bytes are external fragmentation at file head
    fseek(VLR_file, 4L, SEEK_SET);

    variable_record* requested = malloc(sizeof(variable_record));
    while (true) {
        // Read record length byte
        if (
            fread(
                &(requested->length), 1,
                sizeof(uint8_t), VLR_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(VLR_file)) {
                fprintf(
                    stderr,
                    "Failed to read record length byte before end of file '%s'\n",
                    VLR_filename
                );
            }
            break;
        }

        // Read breadcrumb length
        if (
            fread(
                &(requested->breadcrumb), 1,
                sizeof(uint32_t), VLR_file
            ) != sizeof(uint32_t)
        ) {
            fprintf(
                stderr,
                "Failed to read record breadcrumb length in file '%s'\n",
                VLR_filename
            );
            break;
        }

        // 1 - Read ID
        if (
            fread(
                &(requested->id), 1,
                sizeof(uint32_t), VLR_file
            ) != sizeof(uint32_t)
        ) {
            fprintf(
                stderr,
                "Failed to read record ID in file '%s'\n",
                VLR_filename
            );
            break;
        }

        if (requested->id == id) {
            // 2 - Read name length byte
            if (
                fread(
                    &(requested->name_length), 1,
                    sizeof(uint8_t), VLR_file
                ) != sizeof(uint8_t)
            ) {
                fprintf(
                    stderr,
                    "Failed to read record name length byte in file '%s'\n",
                    VLR_filename
                );
                break;
            }

            // 3 - Read name
            requested->name = malloc(requested->name_length);
            requested->name[requested->name_length-1] = '\0';
            if (
                fread(
                    requested->name, 1,
                    requested->name_length, VLR_file
                ) != requested->name_length
            ) {
                fprintf(
                    stderr,
                    "Failed to read record name field in file '%s'\n",
                    VLR_filename
                );
                free(requested->name);
                break;
            }

            if (
                fread(
                    &(requested->score), 1,
                    sizeof(uint8_t), VLR_file
                ) != sizeof(uint8_t)
            ) {
                fprintf(
                    stderr,
                    "Failed to read record score field in file '%s'\n",
                    VLR_filename
                );
                break;
            }

            if (
                fread(
                    &(requested->year), 1,
                    sizeof(uint16_t), VLR_file
                ) != sizeof(uint16_t)
            ) {
                fprintf(
                    stderr,
                    "Failed to read record year field in file '%s'\n",
                    VLR_filename
                );
                break;
            }

            if (
                fread(
                    &(requested->month), 1,
                    sizeof(uint8_t), VLR_file
                ) != sizeof(uint8_t)
            ) {
                fprintf(
                    stderr,
                    "Failed to read record month field in file '%s'\n",
                    VLR_filename
                );
                break;
            }

            // 6 - Read day
            if (
                fread(
                    &(requested->day), 1,
                    sizeof(uint8_t), VLR_file
                ) != sizeof(uint8_t)
            ) {
                fprintf(
                    stderr,
                    "Failed to read record day field in file '%s'\n",
                    VLR_filename
                );
                break;
            }

            // Successfully read request record
            return requested;
        } else {
            // This record's ID does not match requested ID
            // Seek to next record
            // Seek over remaining bytes in this record
            if (
                requested->id != DELETED_RECORD_ID &&
                last_non_deleted_record_breadcrumb_offset &&
                last_non_deleted_record_breadcrumb
            ) {
                *last_non_deleted_record_breadcrumb_offset =
                    ftell(VLR_file) -
                    (sizeof(uint32_t/*ID*/) + sizeof(uint32_t/*breadcrumb*/));
                *last_non_deleted_record_breadcrumb = requested->breadcrumb;
            }
            long steps = 0;
            steps += (requested->length - sizeof(uint32_t/*ID*/));
            steps += requested->breadcrumb; // Seek over breadcrumb
            if (
                fseek(
                    VLR_file,
                    steps,
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    VLR_filename
                );
                break;
            }
        }
    }

    free(requested);
    return NULL;
}

// -1 : No matching ID
// 0 : Deletetion successful
// 1 : Error
int delete_VLR(uint32_t id) {
    // Move to fifth byte in file
    // First 4 bytes are external fragmentation at file head
    fseek(VLR_file, 4L, SEEK_SET);

    long last_non_deleted_record_breadcrumb_offset = -1;
    uint32_t last_non_deleted_record_breadcrumb = 0;

    uint8_t current_length;
    uint32_t current_breadcrumb;
    uint32_t current_id;

    while (true) {
        // Read record length byte
        if (
            fread(
                &current_length, 1,
                sizeof(uint8_t), VLR_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(VLR_file)) {
                fprintf(
                    stderr,
                    "Failed to read record length byte before end of file '%s'\n",
                    VLR_filename
                );
                return 1;
            } else {
                break;
            }
        }

        // Read breadcrumb length
        if (
            fread(
                &current_breadcrumb, 1,
                sizeof(uint32_t), VLR_file
            ) != sizeof(uint32_t)
        ) {
            fprintf(
                stderr,
                "Failed to read record breadcrumb length in file '%s'\n",
                VLR_filename
            );
            return 1;
        }

        // 1 - Read ID
        if (
            fread(
                &current_id, 1,
                sizeof(uint32_t), VLR_file
            ) != sizeof(uint32_t)
        ) {
            fprintf(
                stderr,
                "Failed to read record ID in file '%s'\n",
                VLR_filename
            );
            return 1;
        }

        if (current_id == id) {
            // Seek back to first byte in ID field
            fseek(VLR_file, -sizeof(uint32_t), SEEK_CUR);
            // Set ID to zero
            fwrite(
                &DELETED_RECORD_ID, 1,
                sizeof(uint32_t), VLR_file
            );

            if (last_non_deleted_record_breadcrumb_offset == -1) {
                // Reset file head breadcrumb
                if (file_head_breadcrumb != ZERO_BREADCRUMB) {
                    fprintf(
                        stderr,
                        "File head breadcrumb is not 0\n"
                    );
                }
                file_head_breadcrumb += VLR_HEADER;
                file_head_breadcrumb += current_length;
                file_head_breadcrumb += current_breadcrumb;
                rewind(VLR_file);
                fwrite(
                    &file_head_breadcrumb, 1,
                    sizeof(uint32_t), VLR_file
                );
            } else {
                // Reset breadcrumb of last non-deleted record before this new record
                fseek(
                    VLR_file,
                    last_non_deleted_record_breadcrumb_offset - ftell(VLR_file),
                    SEEK_CUR
                );
                uint32_t new_breadcrumb = 0;
                new_breadcrumb += last_non_deleted_record_breadcrumb;
                new_breadcrumb += VLR_HEADER;
                new_breadcrumb += current_length;
                new_breadcrumb += current_breadcrumb;
                fwrite(
                    &new_breadcrumb, 1,
                    sizeof(uint32_t), VLR_file
                );
            }

            // Immediately write to file
            fflush(VLR_file);

            // Record deleted successfully
            return 0;
        } else {
            // This record's ID does not match requested ID
            // Seek to next record
            // Seek over remaining bytes in this record
            if (current_id != DELETED_RECORD_ID) {
                last_non_deleted_record_breadcrumb_offset =
                    ftell(VLR_file) -
                    (sizeof(uint32_t/*ID*/) + sizeof(uint32_t/*breadcrumb*/));
                last_non_deleted_record_breadcrumb = current_breadcrumb;
            }
            long steps = 0;
            steps += (current_length - sizeof(uint32_t));
            steps += current_breadcrumb; // Seek over breadcrumb
            if (
                fseek(
                    VLR_file,
                    steps,
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    VLR_filename
                );
                return 1;
            }
        }
    }

    // Deletion failed, no matching ID
    return -1;
}

void print_VLR(const variable_record* r) {
    printf("ID: %u\n", r->id);
    printf("Name: %s\n", r->name);
    printf("Score: %u\n", r->score);
    printf("Year: %u\n", r->year);
    printf("Month: %u\n", r->month);
    printf("Day: %u\n", r->day);
}

void display_all_VLR(void) {
    // Move to fifth byte in file
    // First 4 bytes are external fragmentation at file head
    fseek(VLR_file, 4L, SEEK_SET);

    printf("################################################################\n");
    uint8_t length;
    uint32_t breadcrumb;

    uint32_t id;
    uint8_t name_length;
    char* name;
    uint8_t score;
    uint16_t year;
    uint8_t month;
    uint8_t day;

    while (true) {
        if (
            fread(
                &length, 1,
                sizeof(uint8_t), VLR_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(VLR_file)) {
                fprintf(
                    stderr,
                    "Failed to read record length byte before end of file '%s'",
                    VLR_filename
                );
                return;
            } else {
                // End of file
                // stop
                break;
            }
        }

        if (
            fread(
                &breadcrumb, 1,
                sizeof(uint32_t), VLR_file
            ) != sizeof(uint32_t)
        ) {
            if (!feof(VLR_file)) {
                fprintf(
                    stderr,
                    "Failed to read record breadcrumb length before end of file '%s'\n",
                    VLR_filename
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing breadcrumb length in file '%s'\n",
                    VLR_filename
                );
            }
            return;
        }

        if (
            fread(
                &id, 1,
                sizeof(uint32_t), VLR_file
            ) != sizeof(uint32_t)
        ) {
            if (!feof(VLR_file)) {
                fprintf(
                    stderr,
                    "Failed to read record ID before end of file '%s'\n",
                    VLR_filename
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing ID field in file '%s'\n",
                    VLR_filename
                );
            }
            return;
        }

        if (id == DELETED_RECORD_ID) {
            // Seek over data and breadcrumb
            if (
                fseek(
                    VLR_file,
                    (length-sizeof(uint32_t/*id*/))+breadcrumb,
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    VLR_filename
                );
                return;
            }
            continue;
        }
        printf("ID: %u\n", id);

        if (
            fread(
                &name_length, 1,
                sizeof(uint8_t), VLR_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(VLR_file)) {
                fprintf(
                    stderr,
                    "Failed to read record name length before end of file '%s'\n",
                    VLR_filename
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing name length field in file '%s'\n",
                    VLR_filename
                );
            }
            return;
        }
        name = malloc(name_length);
        name[name_length-1] = '\0';

        if (
            fread(
                name, 1,
                name_length, VLR_file
            ) != name_length
        ) {
            if (!feof(VLR_file)) {
                fprintf(
                    stderr,
                    "Failed to read record name length before end of file '%s'\n",
                    VLR_filename
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing name length field in file '%s'\n",
                    VLR_filename
                );
            }
            return;
        }
        name[name_length] = '\0';
        printf("Name: %s\n", name);
        free(name);

        if (
            fread(
                &score, 1,
                sizeof(uint8_t), VLR_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(VLR_file)) {
                fprintf(
                    stderr,
                    "Failed to read record score before end of file '%s'\n",
                    VLR_filename
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing score field in file '%s'\n",
                    VLR_filename
                );
            }
            return;
        }
        printf("Score: %d\n", score);

        if (
            fread(
                &year, 1,
                sizeof(uint16_t), VLR_file
            ) != sizeof(uint16_t)
        ) {
            if (!feof(VLR_file)) {
                fprintf(
                    stderr,
                    "Failed to read record year before end of file '%s'\n",
                    VLR_filename
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing year field in file '%s'\n",
                    VLR_filename
                );
            }
            return;
        }
        printf("Year: %d\n", year);

        if (
            fread(
                &month, 1,
                sizeof(uint8_t), VLR_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(VLR_file)) {
                fprintf(
                    stderr,
                    "Failed to read record month before end of file '%s'\n",
                    VLR_filename
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing month field in file '%s'\n",
                    VLR_filename
                );
            }
            return;
        }
        printf("Month: %d\n", month);

        if (
            fread(
                &day, 1,
                sizeof(uint8_t), VLR_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(VLR_file)) {
                fprintf(
                    stderr,
                    "Failed to read record day before end of file '%s'\n",
                    VLR_filename
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing day field in file '%s'\n",
                    VLR_filename
                );
            }
            return;
        }
        printf("Day: %d\n", day);
        printf("----------------------------------------------------------------\n");

        // Seek over breadcrumb
        if (
            fseek(
                VLR_file,
                breadcrumb,
                SEEK_CUR
            ) != FSEEK_CALL_SUCCESSFUL
        ) {
            fprintf(
                stderr,
                "Failed to seek to next record in file '%s'\n",
                VLR_filename
            );
            return;
        }
    }
    printf("################################################################\n");
}

int close_VLR_file(void) {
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
        return OPERATION_ERROR;
    }
    return OPERATION_SUCCESSFUL;
}
