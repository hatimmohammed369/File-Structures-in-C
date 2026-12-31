#include "fixed_menu.h"
#include "variable_menu.h"

// FLR: Fixed Length Record(s)
// VLR: Variable Length Record(s)
// VLR breadcrumb: external fragmentation

#define CHOICE_FLR_MENU 1
#define CHOICE_VLR_MENU 2
#define CHOICE_EXIT 0

int main() {
    int ret;

    ret = read_config();
    if (ret == OPERATION_UNSUCCESSFUL || ret == OPERATION_ERROR)
        return EXIT_FAILURE;

    ret = create_data_directory();
    if (ret == OPERATION_UNSUCCESSFUL || ret == OPERATION_ERROR)
        return EXIT_FAILURE;

    ret = open_FLR_file();
    if (ret == OPERATION_UNSUCCESSFUL || ret == OPERATION_ERROR)
        return EXIT_FAILURE;

    ret = open_VLR_file();
    if (ret == OPERATION_UNSUCCESSFUL || ret == OPERATION_ERROR)
        return EXIT_FAILURE;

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
    return (
        close_FLR_file() == OPERATION_SUCCESSFUL &&
        close_VLR_file() == OPERATION_SUCCESSFUL ?
        EXIT_SUCCESS : EXIT_FAILURE
    );
}
