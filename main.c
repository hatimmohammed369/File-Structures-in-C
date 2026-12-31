#include "fixed_menu.h"
#include "variable_menu.h"

// FLR: Fixed Length Record(s)

// VLR: Variable Length Record(s)
// VLR breadcrumb: external fragmentation

int main() {
    read_config();
    create_data_directory();
    open_FLR_file();
    open_VLR_file();

    while (true) {
    MAIN_MENU:
        printf("Choose your file structure:\n");
        printf("1 - Fixed length records file\n");
        printf("2 - Variable length records file\n");
        printf("0 - Exit program\n");
        printf("> ");
        scanf("%d", &choice);
        if (choice == 1 || choice == 2) printf("\n");

        if (choice == 0) goto EXIT;
        else if (choice == 1) {
            if (display_FLR_menu() == 0) goto EXIT;
        } else if (choice == 2) {
            display_VLR_menu();
        } else {
            printf("Invalid choice %d\n", choice);
            printf("Please try again\n\n");
        }
    }

EXIT:
    if (fclose(FLR_file) == EOF) {
        fprintf(
            stderr,
            "Failed to close file '%s'\n",
            FLR_filename
        );
        return EXIT_FAILURE;
    }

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
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
