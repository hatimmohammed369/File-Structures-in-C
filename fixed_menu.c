#include "fixed_menu.h"

void erase_FLR_file(void) {
    int choice;
    printf("THIS IS DANGEROUS, are you sure ? \n");
    printf("0 - No\n");
    printf("1 - Yes\n");
    printf("> ");
    scanf("%d", &choice);
    if (choice == 1) {
        // Open in write mode which truncates
        FLR_file = fopen(FLR_filepath, "wb+");
        if (!FLR_file) {
            fprintf(
                stderr,
                "Failed to erase file '%s': %s",
                FLR_filepath, strerror(errno)
            );
            exit(EXIT_FAILURE);
        }
        printf("All fixed length records deleted\n");
    }
    printf("\n");
}

void access_FLR_menu(void) {
    // Access record by ID
    printf("Fixed length records -> access record by ID\n");
    int64_t id;
    while (true) {
        printf("Enter record ID > ");
        scanf("%ld", &id);
        if (id <= 0) printf("ID must be positive\n");
        else break;
    }
    fixed_record* retrieved_record = access_FLR(id);
    if (retrieved_record) {
        printf("Retrieved record with ID '%ld':\n", id);
        print_FLR(retrieved_record);
        free(retrieved_record);
    } else {
        fprintf(stderr, "No record with ID '%ld'\n", id);
    }
    printf("\n");
}
