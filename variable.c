#include "variable.h"

FILE* VLR_file = NULL;
char* VLR_filepath = NULL;

const uint32_t ZERO_BREADCRUMB = 0;
uint32_t file_head_breadcrumb = ZERO_BREADCRUMB;

void open_VLR_file(void) {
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
            exit(EXIT_FAILURE);
        }
        if (file_head_breadcrumb != ZERO_BREADCRUMB) {
            fprintf(
                stderr,
                "Variable length records file '%s' error\n"
                "File head breadcrumb is not 0\n",
                VLR_filepath
            );
        }
        fwrite(
            &file_head_breadcrumb, 1,
            sizeof(uint32_t), VLR_file
        );
        // Immediately write to file
        fflush(VLR_file);
        printf(
            "Created file '%s'\n\n",
            VLR_filepath
        );
    } else {
        if (
            fread(
                &file_head_breadcrumb, 1,
                sizeof(uint32_t), VLR_file
            ) != sizeof(uint32_t)
        ) {
            rewind(VLR_file);
            fwrite(
                &file_head_breadcrumb, 1,
                sizeof(uint32_t), VLR_file
            );
            // Immediately write to file
            fflush(VLR_file);
        }
    }
}
