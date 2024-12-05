#include <stdio.h>

#define MAX_NAME_LENGTH 15

int main() {
    while (1) {
        printf("Choose your file structure:\n");
        printf("1 - Fixed length records file\n");
        printf("2 - Variable length records file\n");
        printf("> ");
        int choice;
        scanf("%d", &choice);
        if (choice == 1) {
            // pass
        } else if (choice == 2) {
            // pass
        } else {
            printf("Invalid choice %d\n", choice);
            printf("Please try again\n\n");
        }
    }
    return 0;
}
