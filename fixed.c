#include "fixed.h"

FILE* FLR_file = NULL;

void print_FLR(const fixed_record* r) {
    printf("ID: %u\n", r->id);
    printf("Name: %s\n", r->name);
    printf("Score: %u\n", r->score);
    printf("Year: %u\n", r->year);
    printf("Month: %u\n", r->month);
    printf("Day: %u\n", r->day);
}
