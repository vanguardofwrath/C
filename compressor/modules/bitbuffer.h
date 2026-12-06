#ifndef BIT_BUFFER_H
#define BIT_BUFFER_H

#include <stdio.h>
#include <stdint.h>

typedef struct {
    uint8_t *data;
    uint64_t size;
    uint64_t capacity;
} BitBuffer;

BitBuffer *create_bit_buffer();
void bit_buffer_append_bit(BitBuffer *bit_buffer, uint8_t bit);
void bit_buffer_write_to(BitBuffer *bit_buffer, FILE *file);
void bit_buffer_free(BitBuffer *bit_buffer);

#endif 