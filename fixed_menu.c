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

void delete_FLR_menu(void) {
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
        access_FLR(requested_id);
    if (!requested_record) {
        fprintf(
            stderr,
            "Deletion failed, no record with ID %lu exists\n\n",
            requested_id
        );
        free(requested_record);
        return;
    }
    printf("Requested record to be delete:\n");
    print_FLR(requested_record);
    int choice;
    printf("Confirm record deletion ?\n");
    printf("0 - No\n");
    printf("1 - Yes\n");
    printf("> ");
    scanf("%d", &choice);
    if (choice == 0) {
        printf("Deletion aborted\n\n");
        return;
    }
    // Seek back to beginning of record
    fseek(
        FLR_file,
        -FIXED_LENGTH_RECORD_SIZE,
        SEEK_CUR
    );
    // Set ID field to 0
    fwrite(
        &DELETED_RECORD_ID, 1,
        sizeof(uint32_t), FLR_file
    );
    // Immediately write to file
    fflush(FLR_file);
    printf("Record deleted successfully\n\n");
}
