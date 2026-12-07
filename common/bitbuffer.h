#ifndef BIT_BUFFER_H
#define BIT_BUFFER_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t *data;
    uint64_t size;
    uint64_t capacity;
} BitBuffer;

BitBuffer create_bit_buffer();
bool bit_buffer_push_bit(BitBuffer *bit_buffer, uint8_t bit);
bool bit_buffer_push_byte(BitBuffer *bit_buffer, uint8_t byte);
bool bit_buffer_copy(BitBuffer *bit_buffer, BitBuffer* other_buffer);
bool bit_buffer_write(BitBuffer *bit_buffer, FILE *file);
void bit_buffer_clear(BitBuffer *bit_buffer);
void bit_buffer_print(BitBuffer *bit_buffer);
void bit_buffer_free(BitBuffer *bit_buffer);

#endif 