#include "common.h"
#include "fixed_menu.h"
#include "variable_menu.h"

// FLR: Fixed Length Record(s)
// VLR: Variable Length Record(s)
// VLR breadcrumb: external fragmentation

#define CHOICE_FLR_MENU 1
#define CHOICE_VLR_MENU 2
#define CHOICE_EXIT 0

int main() {
    read_config();
    create_data_directory();
    open_FLR_file();
    open_VLR_file();

    int ret;
    while (true) {
    MAIN_MENU:
        printf("Choose your file structure:\n");
        printf("1 - Fixed length records file\n");
        printf("2 - Variable length records file\n");
        printf("0 - Exit program\n");
        printf("> ");
        scanf("%d", &choice);
        if (choice == CHOICE_FLR_MENU || choice == CHOICE_VLR_MENU)
            printf("\n");

        switch (choice) {
            case CHOICE_EXIT:
                goto EXIT;
            case CHOICE_FLR_MENU:
                ret = display_FLR_menu();
                switch (ret) {
                    case OPERATION_SUCCESSFUL:
                        goto MAIN_MENU;
                    case OPERATION_UNSUCCESSFUL:
                    case OPERATION_ERROR:
                        goto EXIT;
                }
            case CHOICE_VLR_MENU:
                ret = display_VLR_menu();
                switch (ret) {
                    case OPERATION_SUCCESSFUL:
                        goto MAIN_MENU;
                    case OPERATION_UNSUCCESSFUL:
                    case OPERATION_ERROR:
                        goto EXIT;
                }
            default:
                printf("Invalid choice %d\n", choice);
                printf("Please try again\n\n");
                goto MAIN_MENU;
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
