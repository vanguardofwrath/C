#ifndef BIT_READER_H
#define BIT_READER_H

#include <stdio.h>
#include <stdint.h>

typedef struct {
    FILE* file;
    uint32_t byte;
    uint8_t pos;
} BitReader;

BitReader create_bit_reader(FILE *file);
uint8_t bit_reader_read(BitReader *bit_reader);

#endif