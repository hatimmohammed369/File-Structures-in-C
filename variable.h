#ifndef VARIABLE_H
#define VARIABLE_H

#include "common.h"

#define VLR_FIXED_PARTS 10 // id, name_length, score, year, month, day
#define VLR_HEADER \
    (sizeof(uint8_t) + sizeof(uint32_t)) // Length byte + breadcrumb 4-bytes unsigned integer

// File structure:
// FILE HEAD EXTERNAL FRAGMENTATION 4-BYTES COUNTER|RECORD LENGTH BYTE|BREADCRUMB LENGTH 4 BYTES|DATA BYTES|BREADCRUMB BYTES
extern FILE* VLR_file;
extern char* VLR_filepath;

// Variable length records:
// ID: 4 bytes
// name_length: 1 byte (characters + \0)
// Name: 8 bytes
// Score: 1 byte
// Year: 2 bytes
// Month: 1 byte
// Day: 1 byte
// RECORD = 18 BYTES
#pragma pack(push, 1)
typedef struct {
    uint8_t length; // 4 (ID) + 1 (name length byte) + Name field bytes + 1 (score) + 2 (year) + 1 (month) + 1 (day)
    uint32_t breadcrumb; // external fragement following this record
    uint32_t id;
    uint8_t name_length; // number of characters + 1 (null character)
    char* name;
    uint8_t score;
    uint16_t year;
    uint8_t month;
    uint8_t day;
} variable_record;
#pragma pack(pop)

extern const uint32_t ZERO_BREADCRUMB;
extern uint32_t file_head_breadcrumb;

status_t open_VLR_file(void);

status_t add_VLR(
    uint32_t id, const char* name, size_t name_length,
    uint8_t score, uint16_t year, uint8_t month, uint8_t day
);

variable_record* access_VLR(
    uint32_t id,
    long* last_non_deleted_record_breadcrumb_offset,
    uint32_t* last_non_deleted_record_breadcrumb
);

int delete_VLR(uint32_t id);

void print_VLR(const variable_record* r);

void display_all_VLR(void);

int close_VLR_file(void);

#endif
