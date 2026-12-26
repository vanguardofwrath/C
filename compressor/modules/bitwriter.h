#ifndef BIT_WRITER_H
#define BIT_WRITER_H

#include <stdio.h>
#include <stdint.h>

typedef struct {
    FILE *file;
    uint8_t buffer;
    uint8_t size;
} BitWriter;

BitWriter create_bit_writer(FILE *file);
void bit_writer_write_bit(BitWriter *bit_writer, uint8_t bit);
void bit_writer_write_byte(BitWriter *bit_writer, uint8_t byte);
void bit_writer_write_bits(BitWriter *bit_writer, uint8_t* code, uint8_t length);
void bit_writer_flush(BitWriter *bit_writer);


#endif