#ifndef COMMON_H
#define COMMON_H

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

// FLR: Fixed Length Record(s)
// VLR: Variable Length Record(s)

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

#define CONFIG_FLR_FILE_LABEL "FLR_FILE"
#define CONFIG_FLR_FILE_LABEL_LENGTH 8

#define CONFIG_VLR_FILE_LABEL "VLR_FILE"
#define CONFIG_VLR_FILE_LABEL_LENGTH 8

#define DATA_DIR_PREFIX_STRING "data/"
#define DATA_DIR_PREFIX_STRING_LEGNTH 5

#define FSEEK_CALL_SUCCESSFUL 0

extern int choice;

extern const uint32_t DELETED_RECORD_ID;
extern const int MONTHS_DAYS[12];
extern const char* MONTHS_NAMES[12];

extern char* names_filename;
extern char* FLR_filename;
extern char* VLR_filename;

FILE* open_regular(const char* path, int open_flags, const char* fdopen_mode);

typedef enum {
    OPERATION_SUCCESSFUL = 0,
    OPERATION_UNSUCCESSFUL = -1,
    OPERATION_ERROR = 1,
} status_t ;

status_t read_config(void);

status_t read_string(char** string, ssize_t* string_length);

#define DATA_DIR "data"
#define DATA_DIR_MODE 0755
status_t create_data_directory(void);

#endif
