#ifndef BIT_READER_H
#define BIT_READER_H

#include <stdio.h>
#include <stdint.h>

typedef struct {
    FILE *file;
    uint64_t size;
    uint8_t current_byte;
} BitReader;


BitReader create_bit_reader(FILE *file);
int16_t bit_reader_read_bit(BitReader *bit_reader);
int16_t bit_reader_read_byte(BitReader *bit_reader);


#endif
