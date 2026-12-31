#include "variable_menu.h"

void erase_VLR_file_menu(void) {
    printf("THIS IS DANGEROUS, are you sure ? \n");
    printf("0 - No\n");
    printf("1 - Yes\n");
    printf("> ");
    scanf("%d", &choice);
    if (choice == 1) {
        // Open in write mode which truncates
        VLR_file = fopen(
            VLR_filename, "wb+"
        );
        file_head_breadcrumb = ZERO_BREADCRUMB;
        fwrite(
            &file_head_breadcrumb, 1,
            sizeof(uint32_t), VLR_file
        );
        // Immediately write to file
        fflush(VLR_file);
        printf("All variable length records deleted\n");
    }
    printf("\n");
}

void access_VLR_menu(void) {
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
        access_VLR(id, NULL, NULL);
    if (retrieved_record) {
        printf("Retrieved record with ID '%ld':\n", id);
        print_VLR(retrieved_record);
        free(retrieved_record);
    } else {
        fprintf(stderr, "No record with ID '%ld'\n", id);
    }
    printf("\n");
}
