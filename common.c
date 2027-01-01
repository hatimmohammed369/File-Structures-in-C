#include "common.h"

int choice;

const uint32_t DELETED_RECORD_ID = 0;

const int MONTHS_DAYS[12] = {
    31, 29, 31,
    30, 31, 30,
    31, 31, 30,
    31, 30, 31
};

const char* MONTHS_NAMES[12] = {
    "January", "Febuary", "March",
    "April", "May", "June",
    "July", "August", "September",
    "October", "November", "December"
};


char* names_filename = NULL;
char* FLR_filename = NULL;
char* VLR_filename = NULL;

FILE* open_regular(const char* path, int open_flags, const char* fdopen_mode) {
    // 1. Open read-only
    int fd = open(path, open_flags); // file descriptor
    if (fd == -1) return NULL;

    // 2. Inspect the actual opened object
    struct stat st;
    if (fstat(fd, &st) == -1) {
        close(fd);
        return NULL;
    }

    // 3. Accept regular files only
    if (!S_ISREG(st.st_mode)) {
        close(fd);
        errno = EINVAL;
        return NULL;
    }

    // 4. Convert file descriptor to FILE*
    FILE* file_ptr = fdopen(fd, fdopen_mode);
    if (!file_ptr) {
        close(fd);
        return NULL;
    }

    // it's now ensured that opened file with `path` is indeed a regular file
    return file_ptr;
}

status_t read_config(void) {
    FILE* config_file = open_regular(CONFIG_FILE, O_RDONLY, "r");
    if (!config_file) {
        fprintf(
            stderr,
            "Failed to open config file '%s': %s\n",
            CONFIG_FILE, strerror(errno)
        );
        return OPERATION_ERROR;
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
            line_length <= CONFIG_LINE_MAX_LENGTH // short enough to hold 255 bytes _filename_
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
        !names_filename && // respective filename pointer not initialized and
        strncmp(line, CONFIG_NAMES_FILE_LABEL, CONFIG_NAMES_FILE_LABEL_LENGTH) == 0 && // begins with NAMES_FILE label and
        line[CONFIG_NAMES_FILE_LABEL_LENGTH] == '=' && // first character after NAMES_FILE must be `=` and
        line[CONFIG_NAMES_FILE_LABEL_LENGTH+1] == '/' // first character after = must be opening /
    ) {
        const size_t filename_length = (
            // everything left but NAMES_FILE and = and opening /
            line_length - (CONFIG_NAMES_FILE_LABEL_LENGTH + 2)
        );
        if (filename_length == 0 || filename_length > CONFIG_LABEL_FILENAME_MAX_LENGTH) {
            // _filename_ empty or longer than 255 bytes
            // ignore this line
            goto READ_LINE;
        }
        names_filename = malloc(filename_length + 1); // actual _filename_ + terminating \0
        if (!names_filename) {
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
            free(names_filename);
            names_filename = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        const char* filename = line + read_offset;
        for (size_t i = 0; i < filename_length; i++) {
            char c = filename[i];
            if (c == '/' || c == '\0') {
                // closing / is followed by at least one character
                // or found an embedded \0
                // ignore this line
                free(names_filename);
                names_filename = NULL; // mark un-initialized again
                goto READ_LINE;
            }
            names_filename[i] = c;
        }
        names_filename[filename_length] = '\0'; // otherwise next strcmp calls will read past bound
        if (
            (FLR_filename && strcmp(FLR_filename, names_filename) == 0) ||
            (VLR_filename && strcmp(VLR_filename, names_filename) == 0)
        ) {
            // this _filename_ collides with another _filename_ in other LABEL
            // ignore this line
            free(names_filename);
            names_filename = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        goto READ_LINE; // always jump back to read more lines, config.txt can be reordered
    }

    // Check for FLR_FILE prefix FLR_FILE=/
    if (
        !FLR_filename && // respective filename pointer not initialized and
        strncmp(line, CONFIG_FLR_FILE_LABEL, CONFIG_FLR_FILE_LABEL_LENGTH) == 0 && // begins with FLR_FILE label and
        line[CONFIG_FLR_FILE_LABEL_LENGTH] == '=' && // first character after FLR_FILE must be `=` and
        line[CONFIG_FLR_FILE_LABEL_LENGTH+1] == '/' // first character after = must be opening /
    ) {
        const size_t filename_length = (
            // everything left but FLR_FILE and = and opening /
            line_length - (CONFIG_FLR_FILE_LABEL_LENGTH + 2)
        );
        if (filename_length == 0 || filename_length > CONFIG_LABEL_FILENAME_MAX_LENGTH) {
            // _filename_ empty or longer than 255 bytes
            // ignore this line
            goto READ_LINE;
        }
        FLR_filename = malloc(filename_length + 1); // actual _filename_ + terminating \0
        if (!FLR_filename) {
            // Fatal error, failed to allocate memory, terminate immediately
            fprintf(stderr, "Fatal error: failed to allocate memory\n");
            goto READ_CONFIG_CLEANUP_ON_ERROR;
        }
        const size_t read_offset = CONFIG_FLR_FILE_LABEL_LENGTH + 2;
        if (
            (filename_length == 1 && line[read_offset] == '.') ||
            (filename_length == 2 && line[read_offset] == '.' && line[read_offset+1] == '.')
        ) {
            // using . and .. as filenames
            // ignore this line
            free(FLR_filename);
            FLR_filename = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        const char* filename = line + read_offset;
        for (size_t i = 0; i < filename_length; i++) {
            char c = filename[i];
            if (c == '/' || c == '\0') {
                // closing / is followed by at least one character
                // or found an embedded \0
                // ignore this line
                free(FLR_filename);
                FLR_filename = NULL; // mark un-initialized again
                goto READ_LINE;
            }
            FLR_filename[i] = c;
        }
        FLR_filename[filename_length] = '\0'; // otherwise next strcmp calls will read past bound
        if (
            (names_filename && strcmp(names_filename, FLR_filename) == 0) ||
            (VLR_filename && strcmp(VLR_filename, FLR_filename) == 0)
        ) {
            // this _filename_ collides with another _filename_ in other LABEL
            // ignore this line
            free(FLR_filename);
            FLR_filename = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        goto READ_LINE; // always jump back to read more lines, config.txt can be reordered
    }

    // Check for VLR_FILE prefix VLR_FILE=/
    if (
        !VLR_filename && // respective filename pointer not initialized and
        strncmp(line, CONFIG_VLR_FILE_LABEL, CONFIG_VLR_FILE_LABEL_LENGTH) == 0 && // begins with VLR_FILE label and
        line[CONFIG_VLR_FILE_LABEL_LENGTH] == '=' && // first character after VLR_FILE must be `=` and
        line[CONFIG_VLR_FILE_LABEL_LENGTH+1] == '/' // first character after = must be opening /
    ) {
        const size_t filename_length = (
            // everything left but VLR_FILE and = and opening /
            line_length - (CONFIG_VLR_FILE_LABEL_LENGTH + 2)
        );
        if (filename_length == 0 || filename_length > CONFIG_LABEL_FILENAME_MAX_LENGTH) {
            // _filename_ empty or longer than 255 bytes
            // ignore this line
            goto READ_LINE;
        }
        VLR_filename = malloc(filename_length + 1); // actual _filename_ + terminating \0
        if (!VLR_filename) {
            // Fatal error, failed to allocate memory, terminate immediately
            fprintf(stderr, "Fatal error: failed to allocate memory\n");
            goto READ_CONFIG_CLEANUP_ON_ERROR;
        }
        const size_t read_offset = CONFIG_VLR_FILE_LABEL_LENGTH + 2;
        if (
            (filename_length == 1 && line[read_offset] == '.') ||
            (filename_length == 2 && line[read_offset] == '.' && line[read_offset+1] == '.')
        ) {
            // using . and .. as filenames
            // ignore this line
            free(VLR_filename);
            VLR_filename = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        const char* filename = line + read_offset;
        for (size_t i = 0; i < filename_length; i++) {
            char c = filename[i];
            if (c == '/' || c == '\0') {
                // closing / is followed by at least one character
                // or found an embedded \0
                // ignore this line
                free(VLR_filename);
                VLR_filename = NULL; // mark un-initialized again
                goto READ_LINE;
            }
            VLR_filename[i] = c;
        }
        VLR_filename[filename_length] = '\0'; // otherwise next strcmp calls will read past bound
        if (
            (names_filename && strcmp(names_filename, VLR_filename) == 0) ||
            (FLR_filename && strcmp(FLR_filename, VLR_filename) == 0)
        ) {
            // this _filename_ collides with another _filename_ in other LABEL
            // ignore this line
            free(VLR_filename);
            VLR_filename = NULL; // mark un-initialized again
            goto READ_LINE;
        }
        goto READ_LINE; // always jump back to read more lines, config.txt can be reordered
    }
    goto READ_LINE; // Attempt to read next if current line failed all three tests

CHECK_LABELS:
    if (
        names_filename &&
        FLR_filename &&
        VLR_filename
    ) {
        fclose(config_file);
        free(line);
        return OPERATION_SUCCESSFUL;
    }

    fprintf(
        stderr,
        "Invalid or incomplete config file '%s'\n",
        CONFIG_FILE
    );
    if (!names_filename) {
        fprintf(
            stderr,
            "Missing or invalid assignment for label '%s'\n",
            CONFIG_NAMES_FILE_LABEL
        );
    }
    if (!FLR_filename) {
        fprintf(
            stderr,
            "Missing or invalid assignment for label '%s'\n",
            CONFIG_FLR_FILE_LABEL
        );
    }
    if (!VLR_filename) {
        fprintf(
            stderr,
            "Missing or invalid assignment for label '%s'\n",
            CONFIG_VLR_FILE_LABEL
        );
    }
    fprintf(
        stderr,
        "\nCarefully, read this sample '%s':\n",
        CONFIG_FILE
    );
    fprintf(
        stderr,
        "# lines starting with # are comments and have no effect\n"
        "# empty lines have no effect\n"
        "# lines consisting only of whitespaces have no effect\n"
        "# exactly three lines are required, each is formatted as follows:\n"
        "# LABEL=/_filename_/\n"
        "# where LABEL takes value one of:\n"
        "# (1) NAMES_FILE\n"
        "# (2) FLR_FILE\n"
        "# (3) VLR_FILE\n"
        "# _filename_ represents a filename, not a filepath\n"
        "# _filename_ can not be empty or . or ..\n"
        "# _filename_ must not exceed 255 bytes\n"
        "# files are stored in directory `data`\n"
        "# do not use whitespaces before LABEL\n"
        "# do not use whitespaces after LABEL\n"
        "# do not use whitespaces before =\n"
        "# do not use whitespaces after =\n"
        "# do not use whitespaces before /_filename_/\n"
        "# do not use whitespaces after /_filename_/\n"
        "# do not leave trailing characters after closing /\n"
        "# two different _filename_s can not take the same value\n"
        "# duplicate LABEL assignments will be ignored, only first valid assignment is accepted\n"
        "NAMES_FILE=/first-names.txt/\n"
        "FLR_FILE=/FLR.dat/\n"
        "VLR_FILE=/VLR.dat/\n"
    );
READ_CONFIG_CLEANUP_ON_ERROR:
    fclose(config_file);
    free(line);
    free(names_filename);
    free(FLR_filename);
    free(VLR_filename);
    return OPERATION_ERROR;
}

status_t read_string(char* string, ssize_t* string_length) {
    size_t capacity = 0;
    *string_length = getline(&string, &capacity, stdin);
    if (*string_length == -1) {
        if (errno == ENOMEM) {
            fprintf(stderr, "Fatal error: failed to allocate memory\n");
            return OPERATION_ERROR;
        } else if (errno != 0) {
            fprintf(
                stderr,
                "I/O error occurred while reading '%s': %s\n",
                CONFIG_FILE, strerror(EIO)
            );
            return OPERATION_ERROR;
        }
        string = realloc(string, *string_length + 1);
        string[*string_length] = '\0';
    } else {
        *string_length = 0;
        return OPERATION_UNSUCCESSFUL;
    }
    return OPERATION_SUCCESSFUL;
}

status_t create_data_directory(void) {
    if (
        mkdir(DATA_DIR, DATA_DIR_MODE) == -1 &&
        errno != EEXIST
    ) {
        fprintf(
            stderr,
            "Failed to create data files directory '%s': %s\n",
            DATA_DIR, strerror(errno)
        );
        return OPERATION_ERROR;
    }
    return OPERATION_SUCCESSFUL;
}
