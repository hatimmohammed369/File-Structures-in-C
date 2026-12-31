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
