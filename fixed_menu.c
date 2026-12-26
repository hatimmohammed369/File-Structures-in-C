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
