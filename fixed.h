#ifndef FIXED_H
#define FIXED_H

#include "common.h"

extern FILE* FLR_file;
extern char* FLR_filepath;

#define FLR_NAME_FIELD_LENGTH 16 // 15 characters + \0 character

// Fixed length records:
// ID: 4 bytes
// Name: 16 bytes
// Score: 1 byte
// Year: 2 bytes
// Month: 1 byte
// Day: 1 byte
// RECORD = 25 BYTES
#pragma pack(push, 1)
typedef struct {
    // uint8_t, uint16_t, uint32_t are defined in <stdint.h>, line 1
    uint32_t id; // Unsigned 32-bit (4 bytes) integer
    char name[FLR_NAME_FIELD_LENGTH]; // 16 bytes, FLR_NAME_FIELD_LENGTH is 16, line 6
    uint8_t score; // 8-bit (1 byte) unsigned integer
    uint16_t year; // 16-bit (2 bytes) unsigned integer
    uint8_t month; // 8-bit (1 byte) unsigned integer
    uint8_t day; // 8-bit (1 byte) unsigned integer
} fixed_record;
#pragma pack(pop)
// #pragma is used to disable (compiler padding) such that
// a object of fixed_record is EXACTLY 25 bytes long

#define FIXED_LENGTH_RECORD_SIZE sizeof(fixed_record)

status_t open_FLR_file(void);

void print_FLR(const fixed_record* r);

status_t add_FLR(
    uint32_t id, const char* name, size_t name_length, uint8_t score,
    uint16_t year, uint8_t month, uint8_t day
);

fixed_record* access_FLR(uint32_t id);

void display_all_FLR(void);

void generate_FLR(void);

status_t close_FLR_file(void);

#endif
