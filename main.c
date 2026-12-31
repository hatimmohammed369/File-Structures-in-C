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
            while (true) {
            VLR_MENU:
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
                    add_VLR_menu();
                } else if (choice == 2) {
                    update_FLR_menu();
                } else if (choice == 3) {
                    delete_VLR_menu();
                } else if (choice == 4) {
                    access_VLR_menu();
                } else if (choice == 5) {
                    display_all_VLR();
                } else if (choice == 6) {
                    erase_VLR_file_menu();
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
