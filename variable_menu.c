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

void delete_VLR_menu(void) {
    // Delete record by ID
    printf("Variable length records -> delete record\n");
    int64_t requested_id;
    while (true) {
        printf("Enter record ID > ");
        scanf("%ld", &requested_id);
        if (requested_id <= 0) printf("ID must be positive\n");
        else break;
    }
    long last_non_deleted_record_breadcrumb_offset = -1;
    uint32_t last_non_deleted_record_breadcrumb = 0;
    variable_record* requested_record =
        access_VLR(
            requested_id,
            &last_non_deleted_record_breadcrumb_offset,
            &last_non_deleted_record_breadcrumb
        );
    if (!requested_record) {
        fprintf(
            stderr,
            "Deletion failed, no record with ID %lu exists\n\n",
            requested_id
        );
        free(requested_record);
        goto VLR_MENU;
    }
    printf("Requested record to be deleted:\n");
    print_VLR(requested_record);
    printf("Confirm record deletion ?\n");
    printf("0 - No\n");
    printf("1 - Yes\n");
    printf("> ");
    scanf("%d", &choice);
    if (choice == 0) {
        printf("Deletion aborted\n\n");
        goto VLR_MENU;
    }
    // Seek to set ID to 0
    fseek(
        VLR_file,
        -(requested_record->length),
        SEEK_CUR
    );
    // Set ID to 0
    fwrite(
        &DELETED_RECORD_ID, 1,
        sizeof(uint32_t), VLR_file
    );
    // Seek to reset breadcrumb of last non-deleted record before this requested record
    if (last_non_deleted_record_breadcrumb_offset == -1) {
        if (file_head_breadcrumb != ZERO_BREADCRUMB) {
            fprintf(
                stderr,
                "File head breadcrumb is not 0\n"
            );
        }
        file_head_breadcrumb += VLR_HEADER;
        file_head_breadcrumb += requested_record->length;
        file_head_breadcrumb += requested_record->breadcrumb;
        rewind(VLR_file);
        fwrite(
            &file_head_breadcrumb, 1,
            sizeof(uint32_t), VLR_file
        );
    } else {
        fseek(
            VLR_file,
            last_non_deleted_record_breadcrumb_offset - ftell(VLR_file),
            SEEK_CUR
        );
        uint32_t new_breadcrumb = 0;
        new_breadcrumb += last_non_deleted_record_breadcrumb;
        new_breadcrumb += VLR_HEADER;
        new_breadcrumb += requested_record->length;
        new_breadcrumb += requested_record->breadcrumb;
        fwrite(
            &new_breadcrumb, 1,
            sizeof(uint32_t), VLR_file
        );
    }
    // Immediately write to disk
    fflush(VLR_file);
    printf("Record deleted successfully\n\n");
}
