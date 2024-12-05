#include <stdint.h>
#include <stdio.h>

#define MAX_NAME_LENGTH 15

static FILE* fixed_length_records_file;

// Fixed length record:
// ID: 4 bytes
// name: 15 bytes
// score: 1 byte
// year: 1 byte
// month: 1 byte
// day: 1 byte
struct _fixed_length_record {
    uint16_t id;
    char name[MAX_NAME_LENGTH];
    uint8_t score;
    uint8_t year;
    uint8_t month;
    uint8_t day;
};
typedef struct _fixed_length_record fixed_record;

// Fixed length record:
// ID: 4 bytes
// name: variable length
// score: 1 byte
// year: 1 byte
// month: 1 byte
// day: 1 byte
struct _variable_length_record {
    uint16_t id;
    char* name;
    uint8_t name_length;
    uint8_t score;
    uint8_t year;
    uint8_t month;
    uint8_t day;
};
typedef struct _variable_length_record variable_record;

int add_fixed_length_record();

int main() {
    fixed_length_records_file = fopen("./DATA_FIXED_LENGTH", "wr");

    while (1) {
        printf("Choose your file structure:\n");
        printf("1 - Fixed length records file\n");
        printf("2 - Variable length records file\n");
        printf("> ");
        int choice;
        scanf("%d", &choice);
        if (choice == 1) {
            while (1) {
                printf("Fixed length records data file menu:\n");
                printf("1 - Add record\n");
                printf("2 - Update record\n");
                printf("3 - Delete record\n");
                printf("4 - Access a record by ID");
                printf("> ");
                scanf("%d", &choice);
            }
        } else if (choice == 2) {
            // pass
        } else {
            printf("Invalid choice %d\n", choice);
            printf("Please try again\n\n");
        }
    }
    return 0;
}
