// Name: Hatim Muhammed Sulaiman Abd-Al-Rahman
// ID: 19-502
// Department: Computer Science Mathematics

// breadcrumb: external fragmentation
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <ctype.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#define CONFIG_FILE "config.txt"

#define CONFIG_LABEL_FILENAME_MAX_LENGTH 255

// 8 (VLR_FILE or FLR_FILE) + 1 (=) + 1 (/) + 1 (x) + 1 (/)
// excluding \n accounting for last line which might lack \n
// using shortest label (VLR_FILE or FLR_FILE)
// shortest valid line: VLR_FILE=/x/ or FLR_FILE=/x/
#define CONFIG_LINE_MIN_LENGTH 12

// 10 (NAMES_FILE) + 1 (=) + 1 (/) + 255 (longest filename allowed) + 1 (/) + 1 (\n)
// longest valid line: NAMES_FILE=/255 bytes sequence/\n
#define CONFIG_LINE_MAX_LENGTH 269

#define CONFIG_NAMES_FILE_LABEL "NAMES_FILE"
#define CONFIG_NAMES_FILE_LABEL_LENGTH 10

#define FLR_FILE_CONFIG_LABEL "FLR_FILE"
#define FLR_FILE_CONFIG_LABEL_LENGTH 8

#define VLR_FILE_CONFIG_LABEL "VLR_FILE"
#define VLR_FILE_CONFIG_LABEL_LENGTH 8

static char* names_file_name = NULL;
static char* fixed_length_records_file_name = NULL;
static char* variable_length_records_file_name = NULL;

void read_config() {
    // 1. Open read-only
    int fd = open(CONFIG_FILE, O_RDONLY | O_NONBLOCK | O_CLOEXEC); // file descriptor
    if (fd == -1) {
        fprintf(
            stderr,
            "Failed to open config file '%s': %s\n",
            CONFIG_FILE, strerror(errno)
        );
        exit(EXIT_FAILURE);
    }

    struct stat st;
    // 2. Inspect the actual opened object
    if (fstat(fd, &st) == -1) {
        close(fd);
        fprintf(
            stderr,
            "Failed to open config file '%s': %s\n",
            CONFIG_FILE, strerror(errno)
        );
        exit(EXIT_FAILURE);
    }

    // 3. Accept regular files only
    if (!S_ISREG(st.st_mode)) {
        close(fd);
        errno = EINVAL;
        fprintf(
            stderr,
            "Failed to open config file '%s': %s\n",
            CONFIG_FILE, strerror(errno)
        );
        exit(EXIT_FAILURE);
    }

    // 4. Convert file descriptor to FILE*
    FILE* config_file = fdopen(fd, "r");
    // Now we ensured that config.txt is only opened as a regular file
    if (!config_file) {
        close(fd);
        fprintf(
            stderr,
            "Failed to open config file '%s': %s\n",
            CONFIG_FILE, strerror(errno)
        );
        exit(EXIT_FAILURE);
    }

    char* line = NULL;
    size_t capacity = 0;
    ssize_t line_length;
READ_LINE:
    while (true) {
        errno = 0;
        line_length = getline(&line, &capacity, config_file);
        if (line_length == -1) {
            if (errno == ENOMEM) {
                fprintf(stderr, "Fatal error: failed to allocate memory\n");
                goto READ_CONFIG_CLEANUP_ON_ERROR;
            } else if (errno != 0 || ferror(config_file)) {
                fprintf(
                    stderr,
                    "I/O error occurred while reading '%s': %s\n",
                    CONFIG_FILE, strerror(EIO)
                );
                goto READ_CONFIG_CLEANUP_ON_ERROR;
            }
            // Reached EOF successfully, no more lines to read
            goto CHECK_LABELS;
        }
        if (
            line[0] != '#' && // not commented and
            !isspace( (unsigned char) line[0] ) && // not whitespace prefixed and
            line_length >= CONFIG_LINE_MIN_LENGTH && // long enough to hold shortest valid line and
            line_length <= CONFIG_LINE_MAX_LENGTH // short enough to hold 255 bytes _file_name_
        ) {
            if (line[line_length-1] == '/') {
                // This is possibly last line
                line_length--; // Perform calculations without counting / at end
                break;
            } else if (line[line_length-1] == '\n' && line[line_length-2] == '/') {
                line_length -= 2; // Perform calculations without counting /\n at end
                break;
            } else {
                // This line is does not end with / or /\n
                // ignore this line
                continue;
            }
        }
    }

    // closing / and ending \n (if any) are subtracted after lines read while loop

    // Check for NAMES_FILE prefix NAMES_FILE=/
    if (
        !names_file_name && // respective filename pointer not initialized and
        strncmp(line, CONFIG_NAMES_FILE_LABEL, CONFIG_NAMES_FILE_LABEL_LENGTH) == 0 && // begins with NAMES_FILE label and
        line[CONFIG_NAMES_FILE_LABEL_LENGTH] == '=' && // first character after NAMES_FILE must be `=` and
        line[CONFIG_NAMES_FILE_LABEL_LENGTH+1] == '/' // first character after = must be opening /
    ) {
        const size_t filename_length = (
            // everything left but NAMES_FILE and = and opening /
            line_length - (CONFIG_NAMES_FILE_LABEL_LENGTH + 2)
        );
        if (filename_length == 0 || filename_length > CONFIG_LABEL_FILENAME_MAX_LENGTH) {
            // _file_name_ empty or longer than 255 bytes
            // ignore this line
            goto READ_LINE;
        }
        names_file_name = malloc(filename_length + 1); // actual _file_name_ + terminating \0
        if (!names_file_name) {
            // Fatal error, failed to allocate memory, terminate immediately
            fprintf(stderr, "Fatal error: failed to allocate memory\n");
            goto READ_CONFIG_CLEANUP_ON_ERROR;
        }
        const size_t read_offset = CONFIG_NAMES_FILE_LABEL_LENGTH + 2;
        if (
            (filename_length == 1 && line[read_offset] == '.') ||
            (filename_length == 2 && line[read_offset] == '.' && line[read_offset+1] == '.')
        ) {
            // using . and .. as filenames
            // ignore this line
            free(names_file_name);
            names_file_name = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        const char* filename = line + read_offset;
        for (size_t i = 0; i < filename_length; i++) {
            char c = filename[i];
            if (c == '/' || c == '\0') {
                // closing / is followed by at least one character
                // or found an embedded \0
                // ignore this line
                free(names_file_name);
                names_file_name = NULL; // mark un-initialized again
                goto READ_LINE;
            }
            names_file_name[i] = c;
        }
        names_file_name[filename_length] = '\0'; // otherwise next strcmp calls will read past bound
        if (
            (fixed_length_records_file_name && strcmp(fixed_length_records_file_name, names_file_name) == 0) ||
            (variable_length_records_file_name && strcmp(variable_length_records_file_name, names_file_name) == 0)
        ) {
            // this _file_name_ collides with another _file_name_ in other LABEL
            // ignore this line
            free(names_file_name);
            names_file_name = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        goto READ_LINE; // always jump back to read more lines, config.txt can be reordered
    }

    // Check for FLR_FILE prefix FLR_FILE=/
    if (
        !fixed_length_records_file_name && // respective filename pointer not initialized and
        strncmp(line, FLR_FILE_CONFIG_LABEL, FLR_FILE_CONFIG_LABEL_LENGTH) == 0 && // begins with FLR_FILE label and
        line[FLR_FILE_CONFIG_LABEL_LENGTH] == '=' && // first character after FLR_FILE must be `=` and
        line[FLR_FILE_CONFIG_LABEL_LENGTH+1] == '/' // first character after = must be opening /
    ) {
        const size_t filename_length = (
            // everything left but FLR_FILE and = and opening /
            line_length - (FLR_FILE_CONFIG_LABEL_LENGTH + 2)
        );
        if (filename_length == 0 || filename_length > CONFIG_LABEL_FILENAME_MAX_LENGTH) {
            // _file_name_ empty or longer than 255 bytes
            // ignore this line
            goto READ_LINE;
        }
        fixed_length_records_file_name = malloc(filename_length + 1); // actual _file_name_ + terminating \0
        if (!fixed_length_records_file_name) {
            // Fatal error, failed to allocate memory, terminate immediately
            fprintf(stderr, "Fatal error: failed to allocate memory\n");
            goto READ_CONFIG_CLEANUP_ON_ERROR;
        }
        const size_t read_offset = FLR_FILE_CONFIG_LABEL_LENGTH + 2;
        if (
            (filename_length == 1 && line[read_offset] == '.') ||
            (filename_length == 2 && line[read_offset] == '.' && line[read_offset+1] == '.')
        ) {
            // using . and .. as filenames
            // ignore this line
            free(fixed_length_records_file_name);
            fixed_length_records_file_name = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        const char* filename = line + read_offset;
        for (size_t i = 0; i < filename_length; i++) {
            char c = filename[i];
            if (c == '/' || c == '\0') {
                // closing / is followed by at least one character
                // or found an embedded \0
                // ignore this line
                free(fixed_length_records_file_name);
                fixed_length_records_file_name = NULL; // mark un-initialized again
                goto READ_LINE;
            }
            fixed_length_records_file_name[i] = c;
        }
        fixed_length_records_file_name[filename_length] = '\0'; // otherwise next strcmp calls will read past bound
        if (
            (names_file_name && strcmp(names_file_name, fixed_length_records_file_name) == 0) ||
            (variable_length_records_file_name && strcmp(variable_length_records_file_name, fixed_length_records_file_name) == 0)
        ) {
            // this _file_name_ collides with another _file_name_ in other LABEL
            // ignore this line
            free(fixed_length_records_file_name);
            fixed_length_records_file_name = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        goto READ_LINE; // always jump back to read more lines, config.txt can be reordered
    }

    // Check for VLR_FILE prefix VLR_FILE=/
    if (
        !variable_length_records_file_name && // respective filename pointer not initialized and
        strncmp(line, VLR_FILE_CONFIG_LABEL, VLR_FILE_CONFIG_LABEL_LENGTH) == 0 && // begins with VLR_FILE label and
        line[VLR_FILE_CONFIG_LABEL_LENGTH] == '=' && // first character after VLR_FILE must be `=` and
        line[VLR_FILE_CONFIG_LABEL_LENGTH+1] == '/' // first character after = must be opening /
    ) {
        const size_t filename_length = (
            // everything left but VLR_FILE and = and opening /
            line_length - (VLR_FILE_CONFIG_LABEL_LENGTH + 2)
        );
        if (filename_length == 0 || filename_length > CONFIG_LABEL_FILENAME_MAX_LENGTH) {
            // _file_name_ empty or longer than 255 bytes
            // ignore this line
            goto READ_LINE;
        }
        variable_length_records_file_name = malloc(filename_length + 1); // actual _file_name_ + terminating \0
        if (!variable_length_records_file_name) {
            // Fatal error, failed to allocate memory, terminate immediately
            fprintf(stderr, "Fatal error: failed to allocate memory\n");
            goto READ_CONFIG_CLEANUP_ON_ERROR;
        }
        const size_t read_offset = VLR_FILE_CONFIG_LABEL_LENGTH + 2;
        if (
            (filename_length == 1 && line[read_offset] == '.') ||
            (filename_length == 2 && line[read_offset] == '.' && line[read_offset+1] == '.')
        ) {
            // using . and .. as filenames
            // ignore this line
            free(variable_length_records_file_name);
            variable_length_records_file_name = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        const char* filename = line + read_offset;
        for (size_t i = 0; i < filename_length; i++) {
            char c = filename[i];
            if (c == '/' || c == '\0') {
                // closing / is followed by at least one character
                // or found an embedded \0
                // ignore this line
                free(variable_length_records_file_name);
                variable_length_records_file_name = NULL; // mark un-initialized again
                goto READ_LINE;
            }
            variable_length_records_file_name[i] = c;
        }
        variable_length_records_file_name[filename_length] = '\0'; // otherwise next strcmp calls will read past bound
        if (
            (names_file_name && strcmp(names_file_name, variable_length_records_file_name) == 0) ||
            (fixed_length_records_file_name && strcmp(fixed_length_records_file_name, variable_length_records_file_name) == 0)
        ) {
            // this _file_name_ collides with another _file_name_ in other LABEL
            // ignore this line
            free(variable_length_records_file_name);
            variable_length_records_file_name = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        goto READ_LINE; // always jump back to read more lines, config.txt can be reordered
    }
    goto READ_LINE; // Attempt to read next if current line failed all three tests

CHECK_LABELS:
    if (
        names_file_name &&
        fixed_length_records_file_name &&
        variable_length_records_file_name
    ) {
        fclose(config_file);
        free(line);
        return;
    }

    fprintf(
        stderr,
        "Invalid or incomplete config file '%s'\n",
        CONFIG_FILE
    );
    if (!names_file_name) {
        fprintf(
            stderr,
            "Missing or invalid assignment for label '%s'\n",
            CONFIG_NAMES_FILE_LABEL
        );
    }
    if (!fixed_length_records_file_name) {
        fprintf(
            stderr,
            "Missing or invalid assignment for label '%s'\n",
            FLR_FILE_CONFIG_LABEL
        );
    }
    if (!variable_length_records_file_name) {
        fprintf(
            stderr,
            "Missing or invalid assignment for label '%s'\n",
            VLR_FILE_CONFIG_LABEL
        );
    }
    fprintf(
        stderr,
        "\nRead carefully this sample '%s':\n",
        CONFIG_FILE
    );
    fprintf(
        stderr,
        "# lines starting with # are comments and have no effect\n"
        "# empty lines have no effect\n"
        "# lines consisting only of whitespaces have no effect\n"
        "# exactly three lines are required, each is formatted as follows:\n"
        "# LABEL=/_file_name_/\n"
        "# where LABEL takes value one of:\n"
        "# (1) NAMES_FILE\n"
        "# (2) FLR_FILE\n"
        "# (3) VLR_FILE\n"
        "# _file_name_ represents a filename, not a filepath\n"
        "# _file_name_ can not be empty or . or ..\n"
        "# _file_name_ must not exceed 255 bytes\n"
        "# files are stored in directory `data`\n"
        "# do not use whitespaces before LABEL\n"
        "# do not use whitespaces after LABEL\n"
        "# do not use whitespaces before =\n"
        "# do not use whitespaces after =\n"
        "# do not use whitespaces before /_file_name_/\n"
        "# do not use whitespaces after /_file_name_/\n"
        "# do not leave trailing characters after closing /\n"
        "# two different _file_name_s can not take the same value\n"
        "# duplicate LABEL assignments will be ignored, only first valid assignment is accepted\n"
        "NAMES_FILE=/first-names.txt/\n"
        "FLR_FILE=/fixed_length_records.dat/\n"
        "VLR_FILE=/variable_length_records.dat/\n"
    );
READ_CONFIG_CLEANUP_ON_ERROR:
    fclose(config_file);
    free(line);
    free(names_file_name);
    free(fixed_length_records_file_name);
    free(variable_length_records_file_name);
    exit(EXIT_FAILURE);
}

#define FSEEK_CALL_SUCCESSFUL 0
static const uint32_t DELETED_RECORD_ID = 0;

static int MONTHS_DAYS[12] = {
    31, 29, 31,
    30, 31, 30,
    31, 31, 30,
    31, 30, 31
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

#define FIXED_LENGTH_RECORD_SIZE sizeof(fixed_record)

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
    while (true) {
        if (
            fread(
                &current_id, 1,
                sizeof(uint32_t), fixed_length_records_file
            ) != sizeof(uint32_t)
        ) {
            if (!feof(fixed_length_records_file)) {
                // Failed to read record ID before end of file
                fprintf(
                    stderr,
                    "Failed to read record ID before end of file '%s'\n",
                    fixed_length_records_file_name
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
            fseek(fixed_length_records_file, -sizeof(uint32_t), SEEK_CUR);
            break;
        } else {
            // This record is not deleted
            // Seek to next record
            if (
                fseek(
                    fixed_length_records_file,
                    FIXED_LENGTH_RECORD_SIZE - sizeof(uint32_t),
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    fixed_length_records_file_name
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
    if (
        fwrite(
            new_record, 1,
            FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file
        ) != FIXED_LENGTH_RECORD_SIZE
    ) {
        fprintf(
            stderr,
            "Failed to write record to file '%s'\n",
            fixed_length_records_file_name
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
    while (true) {
        if (
            fread(
                current, 1,
                FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file
            ) == FIXED_LENGTH_RECORD_SIZE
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
                fixed_length_records_file_name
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

void display_all_fixed_length_records() {
    rewind(fixed_length_records_file);
    printf("################################################################\n");
    fixed_record r;
    while (
        fread(
            &r, 1,
            FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file
        ) == FIXED_LENGTH_RECORD_SIZE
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

#define VARIABLE_LENGTH_RECORD_FIXED_PARTS 10 // id, name_bytes, score, year, month, day
#define VARIABLE_LENGTH_RECORD_HEADER \
    (sizeof(uint8_t) + sizeof(uint32_t)) // Length byte + breadcrumb 4-bytes unsigned integer

char* read_string() {
    char *buffer = NULL;
    size_t capacity;
    ssize_t nread;
    if ((nread = getline(&buffer, &capacity, stdin)) != -1) {
        const char* end = buffer + capacity;
        for (char* p = buffer; ; p++) {
            if (*p == '\n') {
                for (; p != end ; p++) *p = '\0';
                break;
            }
        }
    } else {
        free(buffer);
    }
    return buffer;
}

// File structure:
// FILE HEAD EXTERNAL FRAGMENTATION 4-BYTES COUNTER|RECORD LENGTH BYTE|BREADCRUMB LENGTH 4 BYTES|DATA BYTES|BREADCRUMB BYTES
static FILE* variable_length_records_file;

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
    uint8_t length; // 4 (ID) + 1 (name length byte) + Name field bytes + 1 (score) + 2 (year) + 1 (month) + 1 (day)
    uint32_t breadcrumb; // external fragement following this record
    uint32_t id;
    uint8_t name_bytes; // number of characters + 1 (null character)
    char *name;
    uint8_t score;
    uint16_t year;
    uint8_t month;
    uint8_t day;
} variable_record;
#pragma pack(pop)

static const uint32_t ZERO_BREADCRUMB = 0;
static uint32_t file_head_breadcrumb = ZERO_BREADCRUMB;

// -1 : Can not add record, given already (id) exists
// 0 : Success
// else : error
int add_variable_length_record(
    uint32_t id, const char* name, uint8_t score,
    uint16_t year, uint8_t month, uint8_t day
) {
    // Move to fifth byte in file
    // First 4 bytes are external fragmentation at file head
    fseek(variable_length_records_file, 4L, SEEK_SET);

    size_t name_bytes = strlen(name);
    uint8_t new_record_length =
        VARIABLE_LENGTH_RECORD_FIXED_PARTS + name_bytes;
    uint8_t current_record_length = 0;
    uint32_t current_record_breadcrumb = 0;
    uint32_t new_record_breadcrumb = 0;

    long last_non_deleted_record_breadcrumb_offset = -1;
    uint32_t last_non_deleted_record_breadcrumb = 0;

    if (file_head_breadcrumb >= VARIABLE_LENGTH_RECORD_HEADER + new_record_length) {
        new_record_breadcrumb =
            file_head_breadcrumb -
            (VARIABLE_LENGTH_RECORD_HEADER + new_record_length);
        goto INSERT_RECORD;
    }

    while (true) {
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
                    variable_length_records_file_name
                );
                return 1;
            } else {
                // End of File
                // Append new record
                break;
            }
        }

        // 2 - Read breadcrumb length
        if (fread(&current_record_breadcrumb, 1, sizeof(uint32_t), variable_length_records_file) != sizeof(uint32_t)) {
            if (!feof(variable_length_records_file)) {
                // Failed to read record breadcrumb length before end of file
                fprintf(
                    stderr,
                    "Failed to read record breadcrumb length before end of file '%s'\n",
                    variable_length_records_file_name
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing breadcrumb length in file '%s'\n",
                    variable_length_records_file_name
                );
            }
            return 1;
        }

        // 3 - Read ID field
        uint32_t current_id;
        if (fread(&current_id, 1, sizeof(uint32_t), variable_length_records_file) != sizeof(uint32_t)) {
            if (!feof(variable_length_records_file)) {
                // Failed to read record ID before end of file
                fprintf(
                    stderr,
                    "Failed to read record ID before end of file '%s'\n",
                    variable_length_records_file_name
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing ID in file '%s'\n",
                    variable_length_records_file_name
                );
            }
            return 1;
        }

        if (current_id == id) {
            // Record already exists
            return -1;
        } else if (
            current_id != DELETED_RECORD_ID &&
            current_record_breadcrumb >= VARIABLE_LENGTH_RECORD_HEADER + new_record_length
        ) {
            new_record_breadcrumb =
                current_record_breadcrumb -
                (VARIABLE_LENGTH_RECORD_HEADER + new_record_length);
            // Seek back to set breadcrumb to 0
            fseek(
                variable_length_records_file,
                -(sizeof(uint32_t/*ID*/) + sizeof(uint32_t/*to first byte in breadcrumb*/)),
                SEEK_CUR
            );
            fwrite(
                &ZERO_BREADCRUMB, 1,
                sizeof(uint32_t), variable_length_records_file
            );
            // Immediately write to file
            fflush(variable_length_records_file);
            // Seek over all data bytes to first byte in breadcrumb
            if (
                fseek(
                    variable_length_records_file,
                    current_record_length,
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek over record data bytes in file '%s'",
                    variable_length_records_file_name
                );
                return 1;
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
            fseek(variable_length_records_file, steps, SEEK_CUR);
            break;
        } else {
            // No enough space
            // Seek to next record
            if (current_id != DELETED_RECORD_ID) {
                last_non_deleted_record_breadcrumb_offset =
                    ftell(variable_length_records_file) -
                    (sizeof(uint32_t/*breadcrumb*/) + sizeof(uint32_t/*ID*/));
                last_non_deleted_record_breadcrumb = current_record_breadcrumb;
            }
            long steps = 0;
            // Seek over remaining record date bytes
            steps += (current_record_length - sizeof(uint32_t))/*we consumed ID*/;
            steps += current_record_breadcrumb; // Seek over breadcrumb
            if (
                fseek(
                    variable_length_records_file,
                    steps,
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    variable_length_records_file_name
                );
                return 1;
            }
        }
    }

INSERT_RECORD:
    // Write record length byte
    if (
        fwrite(
            &new_record_length, 1,
            sizeof(uint8_t), variable_length_records_file
        ) != sizeof(uint8_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record length byte in file '%s'\n",
            variable_length_records_file_name
        );
        return 1;
    }

    // Write breadcrumb length
    if (
        fwrite(
            &new_record_breadcrumb, 1,
            sizeof(uint32_t), variable_length_records_file
        ) != sizeof(uint32_t)
    ) {
        fprintf(
            stderr,
            "Failed to write record breadcrumb 4 bytes in file '%s'\n",
            variable_length_records_file_name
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
            variable_length_records_file_name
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
            variable_length_records_file_name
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
            variable_length_records_file_name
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
            variable_length_records_file_name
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
            variable_length_records_file_name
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
            variable_length_records_file_name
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
            variable_length_records_file_name
        );
        return 1;
    }

    // Reset breadcrumb of last non-deleted record before this new record
    if (last_non_deleted_record_breadcrumb_offset == -1) {
        // No non-deleted records preceede this new record
        // Use 4-bytes file head fragmentation field
        file_head_breadcrumb = ZERO_BREADCRUMB;
        rewind(variable_length_records_file);
        fwrite(
            &file_head_breadcrumb, 1,
            sizeof(uint32_t), variable_length_records_file
        );
    } else {
        fseek(
            variable_length_records_file,
            last_non_deleted_record_breadcrumb_offset - ftell(variable_length_records_file),
            SEEK_CUR
        );
        uint32_t used =
            VARIABLE_LENGTH_RECORD_HEADER +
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
            sizeof(uint32_t), variable_length_records_file
        );
    }

    // Immediately write to disk
    fflush(variable_length_records_file);

    // Successfully added record
    return 0;
}

variable_record* access_variable_length_record(
    uint32_t id,
    long *last_non_deleted_record_breadcrumb_offset,
    uint32_t *last_non_deleted_record_breadcrumb
) {
    // Move to fifth byte in file
    // First 4 bytes are external fragmentation at file head
    fseek(variable_length_records_file, 4L, SEEK_SET);

    variable_record* requested = calloc(1, sizeof(variable_record));
    while (true) {
        // Read record length byte
        if (
            fread(
                &(requested->length), 1,
                sizeof(uint8_t), variable_length_records_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record length byte before end of file '%s'\n",
                    variable_length_records_file_name
                );
            }
            break;
        }

        // Read breadcrumb length
        if (
            fread(
                &(requested->breadcrumb), 1,
                sizeof(uint32_t), variable_length_records_file
            ) != sizeof(uint32_t)
        ) {
            fprintf(
                stderr,
                "Failed to read record breadcrumb length in file '%s'\n",
                variable_length_records_file_name
            );
            break;
        }

        // 1 - Read ID
        if (
            fread(
                &(requested->id), 1,
                sizeof(uint32_t), variable_length_records_file
            ) != sizeof(uint32_t)
        ) {
            fprintf(
                stderr,
                "Failed to read record ID in file '%s'\n",
                variable_length_records_file_name
            );
            break;
        }

        if (requested->id == id) {
            // 2 - Read name length byte
            if (
                fread(
                    &(requested->name_bytes), 1,
                    sizeof(uint8_t), variable_length_records_file
                ) != sizeof(uint8_t)
            ) {
                fprintf(
                    stderr,
                    "Failed to read record name length byte in file '%s'\n",
                    variable_length_records_file_name
                );
                break;
            }

            // 3 - Read name
            requested->name = calloc(1, requested->name_bytes);
            if (
                fread(
                    requested->name, 1,
                    requested->name_bytes, variable_length_records_file
                ) != requested->name_bytes
            ) {
                fprintf(
                    stderr,
                    "Failed to read record name field in file '%s'\n",
                    variable_length_records_file_name
                );
                free(requested->name);
                break;
            }
            requested->name[requested->name_bytes] = '\0';

            if (
                fread(
                    &(requested->score), 1,
                    sizeof(uint8_t), variable_length_records_file
                ) != sizeof(uint8_t)
            ) {
                fprintf(
                    stderr,
                    "Failed to read record score field in file '%s'\n",
                    variable_length_records_file_name
                );
                break;
            }

            if (
                fread(
                    &(requested->year), 1,
                    sizeof(uint16_t), variable_length_records_file
                ) != sizeof(uint16_t)
            ) {
                fprintf(
                    stderr,
                    "Failed to read record year field in file '%s'\n",
                    variable_length_records_file_name
                );
                break;
            }

            if (
                fread(
                    &(requested->month), 1,
                    sizeof(uint8_t), variable_length_records_file
                ) != sizeof(uint8_t)
            ) {
                fprintf(
                    stderr,
                    "Failed to read record month field in file '%s'\n",
                    variable_length_records_file_name
                );
                break;
            }

            // 6 - Read day
            if (
                fread(
                    &(requested->day), 1,
                    sizeof(uint8_t), variable_length_records_file
                ) != sizeof(uint8_t)
            ) {
                fprintf(
                    stderr,
                    "Failed to read record day field in file '%s'\n",
                    variable_length_records_file_name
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
                    ftell(variable_length_records_file) -
                    (sizeof(uint32_t/*ID*/) + sizeof(uint32_t/*breadcrumb*/));
                *last_non_deleted_record_breadcrumb = requested->breadcrumb;
            }
            long steps = 0;
            steps += (requested->length - sizeof(uint32_t/*ID*/));
            steps += requested->breadcrumb; // Seek over breadcrumb
            if (
                fseek(
                    variable_length_records_file,
                    steps,
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    variable_length_records_file_name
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
int delete_variable_length_record(uint32_t id) {
    // Move to fifth byte in file
    // First 4 bytes are external fragmentation at file head
    fseek(variable_length_records_file, 4L, SEEK_SET);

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
                sizeof(uint8_t), variable_length_records_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record length byte before end of file '%s'\n",
                    variable_length_records_file_name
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
                sizeof(uint32_t), variable_length_records_file
            ) != sizeof(uint32_t)
        ) {
            fprintf(
                stderr,
                "Failed to read record breadcrumb length in file '%s'\n",
                variable_length_records_file_name
            );
            return 1;
        }

        // 1 - Read ID
        if (
            fread(
                &current_id, 1,
                sizeof(uint32_t), variable_length_records_file
            ) != sizeof(uint32_t)
        ) {
            fprintf(
                stderr,
                "Failed to read record ID in file '%s'\n",
                variable_length_records_file_name
            );
            return 1;
        }

        if (current_id == id) {
            // Seek back to first byte in ID field
            fseek(variable_length_records_file, -sizeof(uint32_t), SEEK_CUR);
            // Set ID to zero
            fwrite(
                &DELETED_RECORD_ID, 1,
                sizeof(uint32_t), variable_length_records_file
            );

            if (last_non_deleted_record_breadcrumb_offset == -1) {
                // Reset file head breadcrumb
                if (file_head_breadcrumb != ZERO_BREADCRUMB) {
                    fprintf(
                        stderr,
                        "File head breadcrumb is not 0\n"
                    );
                }
                file_head_breadcrumb += VARIABLE_LENGTH_RECORD_HEADER;
                file_head_breadcrumb += current_length;
                file_head_breadcrumb += current_breadcrumb;
                rewind(variable_length_records_file);
                fwrite(
                    &file_head_breadcrumb, 1,
                    sizeof(uint32_t), variable_length_records_file
                );
            } else {
                // Reset breadcrumb of last non-deleted record before this new record
                fseek(
                    variable_length_records_file,
                    last_non_deleted_record_breadcrumb_offset - ftell(variable_length_records_file),
                    SEEK_CUR
                );
                uint32_t new_breadcrumb = 0;
                new_breadcrumb += last_non_deleted_record_breadcrumb;
                new_breadcrumb += VARIABLE_LENGTH_RECORD_HEADER;
                new_breadcrumb += current_length;
                new_breadcrumb += current_breadcrumb;
                fwrite(
                    &new_breadcrumb, 1,
                    sizeof(uint32_t), variable_length_records_file
                );
            }

            // Immediately write to file
            fflush(variable_length_records_file);

            // Record deleted successfully
            return 0;
        } else {
            // This record's ID does not match requested ID
            // Seek to next record
            // Seek over remaining bytes in this record
            if (current_id != DELETED_RECORD_ID) {
                last_non_deleted_record_breadcrumb_offset =
                    ftell(variable_length_records_file) -
                    (sizeof(uint32_t/*ID*/) + sizeof(uint32_t/*breadcrumb*/));
                last_non_deleted_record_breadcrumb = current_breadcrumb;
            }
            long steps = 0;
            steps += (current_length - sizeof(uint32_t));
            steps += current_breadcrumb; // Seek over breadcrumb
            if (
                fseek(
                    variable_length_records_file,
                    steps,
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    variable_length_records_file_name
                );
                return 1;
            }
        }
    }

    // Deletion failed, no matching ID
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
    // Move to fifth byte in file
    // First 4 bytes are external fragmentation at file head
    fseek(variable_length_records_file, 4L, SEEK_SET);

    printf("################################################################\n");
    uint8_t length;
    uint32_t breadcrumb;

    uint32_t id;
    uint8_t name_bytes;
    char *name;
    uint8_t score;
    uint16_t year;
    uint8_t month;
    uint8_t day;

    while (true) {
        if (
            fread(
                &length, 1,
                sizeof(uint8_t), variable_length_records_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record length byte before end of file '%s'",
                    variable_length_records_file_name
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
                sizeof(uint32_t), variable_length_records_file
            ) != sizeof(uint32_t)
        ) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record breadcrumb length before end of file '%s'\n",
                    variable_length_records_file_name
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing breadcrumb length in file '%s'\n",
                    variable_length_records_file_name
                );
            }
            return;
        }

        if (
            fread(
                &id, 1,
                sizeof(uint32_t), variable_length_records_file
            ) != sizeof(uint32_t)
        ) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record ID before end of file '%s'\n",
                    variable_length_records_file_name
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing ID field in file '%s'\n",
                    variable_length_records_file_name
                );
            }
            return;
        }

        if (id == DELETED_RECORD_ID) {
            // Seek over data and breadcrumb
            if (
                fseek(
                    variable_length_records_file,
                    (length-sizeof(uint32_t/*id*/))+breadcrumb,
                    SEEK_CUR
                ) != FSEEK_CALL_SUCCESSFUL
            ) {
                fprintf(
                    stderr,
                    "Failed to seek to next record in file '%s'\n",
                    variable_length_records_file_name
                );
                return;
            }
            continue;
        }
        printf("ID: %u\n", id);

        if (
            fread(
                &name_bytes, 1,
                sizeof(uint8_t), variable_length_records_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record name length before end of file '%s'\n",
                    variable_length_records_file_name
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing name length field in file '%s'\n",
                    variable_length_records_file_name
                );
            }
            return;
        }
        name = calloc(1, name_bytes);

        if (
            fread(
                name, 1,
                name_bytes, variable_length_records_file
            ) != name_bytes
        ) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record name length before end of file '%s'\n",
                    variable_length_records_file_name
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing name length field in file '%s'\n",
                    variable_length_records_file_name
                );
            }
            return;
        }
        name[name_bytes] = '\0';
        printf("Name: %s\n", name);
        free(name);

        if (
            fread(
                &score, 1,
                sizeof(uint8_t), variable_length_records_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record score before end of file '%s'\n",
                    variable_length_records_file_name
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing score field in file '%s'\n",
                    variable_length_records_file_name
                );
            }
            return;
        }
        printf("Score: %d\n", score);

        if (
            fread(
                &year, 1,
                sizeof(uint16_t), variable_length_records_file
            ) != sizeof(uint16_t)
        ) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record year before end of file '%s'\n",
                    variable_length_records_file_name
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing year field in file '%s'\n",
                    variable_length_records_file_name
                );
            }
            return;
        }
        printf("Year: %d\n", year);

        if (
            fread(
                &month, 1,
                sizeof(uint8_t), variable_length_records_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record month before end of file '%s'\n",
                    variable_length_records_file_name
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing month field in file '%s'\n",
                    variable_length_records_file_name
                );
            }
            return;
        }
        printf("Month: %d\n", month);

        if (
            fread(
                &day, 1,
                sizeof(uint8_t), variable_length_records_file
            ) != sizeof(uint8_t)
        ) {
            if (!feof(variable_length_records_file)) {
                fprintf(
                    stderr,
                    "Failed to read record day before end of file '%s'\n",
                    variable_length_records_file_name
                );
            } else {
                fprintf(
                    stderr,
                    "Incomplete record missing day field in file '%s'\n",
                    variable_length_records_file_name
                );
            }
            return;
        }
        printf("Day: %d\n", day);
        printf("----------------------------------------------------------------\n");

        // Seek over breadcrumb
        if (
            fseek(
                variable_length_records_file,
                breadcrumb,
                SEEK_CUR
            ) != FSEEK_CALL_SUCCESSFUL
        ) {
            fprintf(
                stderr,
                "Failed to seek to next record in file '%s'\n",
                variable_length_records_file_name
            );
            return;
        }
    }
    printf("################################################################\n");
}

void generate_fixed_length_records() {
    FILE* names_file = fopen(names_file_name, "r");
    if (!names_file) {
        fprintf(
            stderr,
            "Failed to read names file '%s'",
            CONFIG_FILE
        );
        return;
    }
    char* name = NULL;
    size_t capacity;
    ssize_t nread;
    int id = 1;
    fixed_record *new_record = calloc(1, FIXED_LENGTH_RECORD_SIZE);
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
                FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file
            ) != FIXED_LENGTH_RECORD_SIZE
        ) {
            fprintf(
                stderr,
                "Failed to write record to file '%s'\n",
                fixed_length_records_file_name
            );
            free(new_record);
            return;
        }
    }
    free(new_record);
    // Immediately write to file
    fflush(fixed_length_records_file);
    // Record added successfully
}

int main() {
    read_config();

    fixed_length_records_file = fopen(
        fixed_length_records_file_name, "rb+"
    );
    if (!fixed_length_records_file) {
        // File does not exist
        printf(
            "Creating file '%s' . . .\n",
            fixed_length_records_file_name
        );
        fixed_length_records_file = fopen(
            fixed_length_records_file_name, "wb+"
        );
        printf(
            "Created file '%s'\n\n",
            fixed_length_records_file_name
        );
    }

    variable_length_records_file = fopen(
        variable_length_records_file_name, "rb+"
    );
    if (!variable_length_records_file) {
        // File does not exist
        printf(
            "Creating file '%s' . . .\n",
            variable_length_records_file_name
        );
        variable_length_records_file = fopen(
            variable_length_records_file_name, "wb+"
        );
        if (file_head_breadcrumb != ZERO_BREADCRUMB) {
            fprintf(
                stderr,
                "File head breadcrumb is not 0\n"
            );
        }
        fwrite(
            &file_head_breadcrumb, 1,
            sizeof(uint32_t), variable_length_records_file
        );
        // Immediately write to file
        fflush(variable_length_records_file);
        printf(
            "Created file '%s'\n\n",
            variable_length_records_file_name
        );
    } else {
        if (
            fread(
                &file_head_breadcrumb, 1,
                sizeof(uint32_t), variable_length_records_file
            ) != sizeof(uint32_t)
        ) {
            rewind(variable_length_records_file);
            fwrite(
                &file_head_breadcrumb, 1,
                sizeof(uint32_t), variable_length_records_file
            );
            // Immediately write to file
            fflush(variable_length_records_file);
        }
    }

    while (true) {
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
            while (true) {
            FIXED_LENGTH_RECORDS_MENU:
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
                    goto EXIT;
                } else if (choice == 7) {
                    generate_fixed_length_records();
                } else if (choice == 8) {
                    goto MAIN_MENU;
                } else if (choice == 1) {
                    // Add record
                    printf("Fixed length records -> add record\n");

                    int64_t id;
                    while (true) {
                        printf("ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }

                    char *name;
                    while (true) {
                        printf("name (15 characters max) > ");
                        (void)getchar(); // Skip \n from last call to scanf
                        name = read_string();
                        if (strlen(name) == 0) printf("Empty name\n");
                        else break;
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
                    int64_t requested_id;
                    while (true) {
                        printf("Enter record ID > ");
                        scanf("%ld", &requested_id);
                        if (requested_id <= 0) printf("ID must be positive\n");
                        else break;
                    }
                    fixed_record* id_record = access_fixed_length_record(requested_id);
                    if (!id_record) {
                        fprintf(stderr, "No record with ID '%ld'\n\n", requested_id);
                        goto FIXED_LENGTH_RECORDS_MENU;
                    }
                    int update_values = 0;
                    printf("Retrieved record with ID '%ld':\n", requested_id);
                    print_fixed_length_record(id_record);
                    while (true) {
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
                            break;
                        } else if (choice == 8) {
                            printf("Confirm record update ?\n");
                            printf("0 - No\n");
                            printf("1 - Yes\n");
                            printf("> ");
                            scanf("%d", &choice);
                            if (choice == 0) {
                                printf("Update aborted\n\n");
                                free(id_record);
                                goto FIXED_LENGTH_RECORDS_MENU;
                            }
                            if (choice && update_values) {
                                long update_offset =
                                    ftell(fixed_length_records_file) - FIXED_LENGTH_RECORD_SIZE;
                                uint32_t updated_id = id_record->id;
                                if (updated_id != requested_id && access_fixed_length_record(updated_id)) {
                                    // New ID already exists, abort update
                                    fprintf(stderr, "New ID %u already exists, failed to update\n", updated_id);
                                    break;
                                }
                                long current_offset = ftell(fixed_length_records_file);
                                if (current_offset != update_offset) {
                                    // Seek back to first byte in requested record
                                    long step = (
                                        current_offset > update_offset ?
                                        update_offset - current_offset :
                                        current_offset - update_offset
                                    );
                                    fseek(fixed_length_records_file, step, SEEK_CUR);
                                }
                                // Update record
                                if (
                                    fwrite(
                                        id_record, 1,
                                        FIXED_LENGTH_RECORD_SIZE, fixed_length_records_file
                                    ) == FIXED_LENGTH_RECORD_SIZE
                                ) {
                                    // Write succeeded
                                    // Immediately write to disk
                                    fflush(fixed_length_records_file);
                                    printf("Record updated successfully\n");
                                } else {
                                    fprintf(stderr, "Failed to update record\n");
                                }
                                printf("\n");
                                free(id_record);
                                goto FIXED_LENGTH_RECORDS_MENU;
                            }
                        } else if (choice == 7) {
                            printf("Pending data:\n");
                            print_fixed_length_record(id_record);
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
                            char *new_name;
                            while (true) {
                                printf("Enter new name (15 characters max) > ");
                                (void)getchar(); // Skip \n from last call to scanf
                                new_name = read_string();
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
                    free(id_record);
                    printf("\n");
                } else if (choice == 3) {
                    // Delete record by ID
                    printf("Fixed length records -> delete record\n");
                    int64_t requested_id;
                    while (true) {
                        printf("Enter record ID > ");
                        scanf("%ld", &requested_id);
                        if (requested_id <= 0) printf("ID must be positive\n");
                        else break;
                    }
                    fixed_record* requested_record =
                        access_fixed_length_record(requested_id);
                    if (!requested_record) {
                        fprintf(
                            stderr,
                            "Deletion failed, no record with ID %lu exists\n\n",
                            requested_id
                        );
                        free(requested_record);
                        goto FIXED_LENGTH_RECORDS_MENU;
                    }
                    printf("Requested record to be delete:\n");
                    print_fixed_length_record(requested_record);
                    printf("Confirm record deletion ?\n");
                    printf("0 - No\n");
                    printf("1 - Yes\n");
                    printf("> ");
                    scanf("%d", &choice);
                    if (choice == 0) {
                        printf("Deletion aborted\n\n");
                        goto FIXED_LENGTH_RECORDS_MENU;
                    }
                    // Seek back to beginning of record
                    fseek(
                        fixed_length_records_file,
                        -FIXED_LENGTH_RECORD_SIZE,
                        SEEK_CUR
                    );
                    // Set ID field to 0
                    fwrite(
                        &DELETED_RECORD_ID, 1,
                        sizeof(uint32_t), fixed_length_records_file
                    );
                    // Immediately write to file
                    fflush(fixed_length_records_file);
                    printf("Record deleted successfully\n\n");
                } else if (choice == 4) {
                    // Access record by ID
                    printf("Fixed length records -> access record by ID\n");
                    int64_t id;
                    while (true) {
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
                    printf("THIS IS DANGEROUS, are you sure ? \n");
                    printf("0 - No\n");
                    printf("1 - Yes\n");
                    printf("> ");
                    scanf("%d", &choice);
                    if (choice == 1) {
                        // Write all pending data
                        fflush(fixed_length_records_file);
                        // Open in write mode which truncates
                        fixed_length_records_file = fopen(
                            fixed_length_records_file_name, "wb+"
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
            while (true) {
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
                    while (true) {
                        printf("ID > ");
                        scanf("%ld", &id);
                        if (id <= 0) printf("ID must be positive\n");
                        else break;
                    }

                    char *name;
                    while (true) {
                        printf("name > ");
                        (void)getchar(); // Skip \n from last call to scanf
                        name = read_string();
                        if (strlen(name) == 0) printf("Empty name\n");
                        else break;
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
                        goto VARIABLE_LENGTH_RECORDS_MENU;
                    }

                    int added = add_variable_length_record(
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
                    printf("Variable length records -> update record\n");
                    int64_t requested_id;
                    while (true) {
                        printf("Enter record ID > ");
                        scanf("%ld", &requested_id);
                        if (requested_id <= 0) printf("ID must be positive\n");
                        else break;
                    }
                    variable_record* id_record =
                        access_variable_length_record(requested_id, NULL, NULL);
                    if (!id_record) {
                        fprintf(stderr, "No record with ID '%ld'\n\n", requested_id);
                        goto VARIABLE_LENGTH_RECORDS_MENU;
                    }
                    long update_offset =
                        ftell(variable_length_records_file) -
                        (id_record->length + VARIABLE_LENGTH_RECORD_HEADER);
                    uint8_t old_length = id_record->length;
                    uint32_t old_breadcrumb = id_record->breadcrumb;
                    int update_values = 0;
                    printf("Retrieved record with ID '%ld':\n", requested_id);
                    print_variable_length_record(id_record);
                    while (true) {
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
                            if (choice == 0) {
                                printf("Update aborted\n\n");
                                free(id_record);
                                goto VARIABLE_LENGTH_RECORDS_MENU;
                            }
                            if (choice && update_values) {
                                uint32_t updated_id = id_record->id;
                                uint8_t updated_record_size =
                                    VARIABLE_LENGTH_RECORD_FIXED_PARTS +
                                    id_record->name_bytes;
                                if (requested_id != updated_id && access_variable_length_record(updated_id, NULL, NULL)) {
                                    fprintf(
                                        stderr,
                                        "New ID %u already exists, update aborted\n",
                                        updated_id
                                    );
                                } else if (updated_record_size <= old_length + old_breadcrumb) {
                                    // Update in place
                                    long current_offset = ftell(variable_length_records_file);
                                    if (current_offset != update_offset) {
                                        // Seek back to first byte in requested record
                                        long step = (
                                            current_offset > update_offset ?
                                            update_offset - current_offset :
                                            current_offset - update_offset
                                        );
                                        fseek(variable_length_records_file, step, SEEK_CUR);
                                    }
                                    fwrite(
                                        &updated_record_size, 1,
                                        sizeof(uint8_t), variable_length_records_file
                                    );
                                    uint32_t updated_breadcrumb =
                                        (old_length + old_breadcrumb) - updated_record_size;
                                    fwrite(
                                        &updated_breadcrumb, 1,
                                        sizeof(uint32_t), variable_length_records_file
                                    );
                                    fwrite(
                                        &(id_record->id), 1,
                                        sizeof(uint32_t), variable_length_records_file
                                    );
                                    fwrite(
                                        &(id_record->name_bytes), 1,
                                        sizeof(uint8_t), variable_length_records_file
                                    );
                                    fwrite(
                                        id_record->name, 1,
                                        id_record->name_bytes, variable_length_records_file
                                    );
                                    fwrite(
                                        &(id_record->score), 1,
                                        sizeof(uint8_t), variable_length_records_file
                                    );
                                    fwrite(
                                        &(id_record->year), 1,
                                        sizeof(uint16_t), variable_length_records_file
                                    );
                                    fwrite(
                                        &(id_record->month), 1,
                                        sizeof(uint8_t), variable_length_records_file
                                    );
                                    fwrite(
                                        &(id_record->day), 1,
                                        sizeof(uint8_t), variable_length_records_file
                                    );
                                    // Immediately write to file
                                    fflush(variable_length_records_file);
                                    printf("Record updated successfully\n");
                                } else {
                                    // New updated record is too large, delete old then insert new
                                    int step = delete_variable_length_record(requested_id);
                                    if (step == 0) {
                                        step = add_variable_length_record(
                                            id_record->id, id_record->name,
                                            id_record->score, id_record->year,
                                            id_record->month, id_record->day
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
                                free(id_record);
                                printf("\n");
                                goto VARIABLE_LENGTH_RECORDS_MENU;
                            }
                        } else if (choice == 7) {
                            printf("Pending data:\n");
                            print_variable_length_record(id_record);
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
                            char *new_name;
                            while (true) {
                                printf("Enter new name > ");
                                (void)getchar(); // Skip \n from last call to scanf
                                new_name = read_string();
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
                            printf("Please try again\n\n");
                        }
                    }
                    printf("\n");
                } else if (choice == 3) {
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
                        access_variable_length_record(
                            requested_id,
                            &last_non_deleted_record_breadcrumb_offset,
                            &last_non_deleted_record_breadcrumb
                        );
                    if (!requested_record) {
                        fprintf(
                            stderr,
                            "Deletion failed, no record with ID %lu exists\n\n",
                            requested_id
                        );
                        free(requested_record);
                        goto VARIABLE_LENGTH_RECORDS_MENU;
                    }
                    printf("Requested record to be deleted:\n");
                    print_variable_length_record(requested_record);
                    printf("Confirm record deletion ?\n");
                    printf("0 - No\n");
                    printf("1 - Yes\n");
                    printf("> ");
                    scanf("%d", &choice);
                    if (choice == 0) {
                        printf("Deletion aborted\n\n");
                        goto VARIABLE_LENGTH_RECORDS_MENU;
                    }
                    // Seek to set ID to 0
                    fseek(
                        variable_length_records_file,
                        -(requested_record->length),
                        SEEK_CUR
                    );
                    // Set ID to 0
                    fwrite(
                        &DELETED_RECORD_ID, 1,
                        sizeof(uint32_t), variable_length_records_file
                    );
                    // Seek to reset breadcrumb of last non-deleted record before this requested record
                    if (last_non_deleted_record_breadcrumb_offset == -1) {
                        if (file_head_breadcrumb != ZERO_BREADCRUMB) {
                            fprintf(
                                stderr,
                                "File head breadcrumb is not 0\n"
                            );
                        }
                        file_head_breadcrumb += VARIABLE_LENGTH_RECORD_HEADER;
                        file_head_breadcrumb += requested_record->length;
                        file_head_breadcrumb += requested_record->breadcrumb;
                        rewind(variable_length_records_file);
                        fwrite(
                            &file_head_breadcrumb, 1,
                            sizeof(uint32_t), variable_length_records_file
                        );
                    } else {
                        fseek(
                            variable_length_records_file,
                            last_non_deleted_record_breadcrumb_offset - ftell(variable_length_records_file),
                            SEEK_CUR
                        );
                        uint32_t new_breadcrumb = 0;
                        new_breadcrumb += last_non_deleted_record_breadcrumb;
                        new_breadcrumb += VARIABLE_LENGTH_RECORD_HEADER;
                        new_breadcrumb += requested_record->length;
                        new_breadcrumb += requested_record->breadcrumb;
                        fwrite(
                            &new_breadcrumb, 1,
                            sizeof(uint32_t), variable_length_records_file
                        );
                    }
                    // Immediately write to disk
                    fflush(variable_length_records_file);
                    printf("Record deleted successfully\n\n");
                } else if (choice == 4) {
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
                        access_variable_length_record(id, NULL, NULL);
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
                    printf("THIS IS DANGEROUS, are you sure ? \n");
                    printf("0 - No\n");
                    printf("1 - Yes\n");
                    printf("> ");
                    scanf("%d", &choice);
                    if (choice == 1) {
                        // Write all pending data
                        fflush(variable_length_records_file);
                        // Open in write mode which truncates
                        variable_length_records_file = fopen(
                            variable_length_records_file_name, "wb+"
                        );
                        file_head_breadcrumb = ZERO_BREADCRUMB;
                        fwrite(
                            &file_head_breadcrumb, 1,
                            sizeof(uint32_t), variable_length_records_file
                        );
                        // Immediately write to file
                        fflush(variable_length_records_file);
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
    if (fclose(fixed_length_records_file) == EOF) {
        fprintf(
            stderr,
            "Failed to close file '%s'\n",
            fixed_length_records_file_name
        );
        return EXIT_FAILURE;
    }

    rewind(variable_length_records_file);
    fwrite(
        &file_head_breadcrumb, 1,
        sizeof(uint32_t), variable_length_records_file
    );
    if (fclose(variable_length_records_file) == EOF) {
        fprintf(
            stderr,
            "Failed to close file '%s'\n",
            variable_length_records_file_name
        );
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
