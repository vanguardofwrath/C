#ifndef BIT_BUFFER_H
#define BIT_BUFFER_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define BIT_BUFFER_CAPACITY 255;

typedef struct {
    uint8_t *data;
    uint64_t size;
    uint64_t capacity;
} BitBuffer;

typedef struct {
    BitBuffer *buffers;
    uint64_t capacity;
} BitBufferArray;

BitBuffer create_bit_buffer();
void bit_buffer_set_bit(BitBuffer *bit_buffer, uint64_t index, uint8_t bit);
void bit_buffer_push_bit(BitBuffer *bit_buffer, uint8_t bit);
void bit_buffer_push_byte(BitBuffer *bit_buffer, uint8_t byte);
uint64_t bit_buffer_write(BitBuffer *bit_buffer, FILE *file);
void bit_buffer_copy(BitBuffer *from_buffer, BitBuffer *to_buffer);
void bit_buffer_clear(BitBuffer *bit_buffer);
void bit_buffer_print(BitBuffer *bit_buffer);
void free_bit_buffer(BitBuffer *bit_buffer);

BitBufferArray create_bit_buffer_array(uint64_t capacity);
BitBuffer *bit_buffer_array_get(BitBufferArray *bit_buffer_array, uint64_t index);
void free_bit_buffer_array(BitBufferArray *bit_buffer_array);

#endif 