#include "bitbuffer.h"

#define INITIAL_BIT_BUFFER_CAPACITY 256

BitBuffer *create_bit_buffer() {
    BitBuffer *bit_buffer = malloc(sizeof(BitBuffer));
    if (!bit_buffer) {
        return NULL;
    }

    bit_buffer->capacity = INITIAL_BIT_BUFFER_CAPACITY / 8;
    bit_buffer->data = malloc(bit_buffer->capacity);
    if (!bit_buffer->data) {
        free(bit_buffer);
        return NULL;
    }

    bit_buffer->size = 0;
    return bit_buffer;
}

void bit_buffer_append_bit(BitBuffer *bit_buffer, uint8_t bit) {
    if (bit_buffer->size == bit_buffer->capacity * 8) {
        uint64_t new_capacity = bit_buffer->capacity * 2;

        uint8_t *temp = malloc(new_capacity);
        if (!temp) {
            return;
        }

        bit_buffer->capacity = new_capacity;
        bit_buffer->data = temp;
    }

    uint64_t index = bit_buffer->size / 8;
    bit_buffer->data[index] = (bit_buffer->data[index] << 1) | bit;
    bit_buffer->size++;
}

void bit_buffer_append_byte(BitBuffer *bit_buffer, uint8_t byte) {

    bit_buffer->size += 8;
}

void bit_buffer_write_to(BitBuffer *bit_buffer, FILE *file) {
    uint64_t last_index = bit_buffer->size / 8;
    for (uint64_t i = last_index; i >= 1; i--) {
        fputc(bit_buffer->data[i], file);
        bit_buffer->size -= 8;
    }

    if (bit_buffer->size > 0) {
        fputc(bit_buffer->data[0] << (8 - bit_buffer->size), file);
        bit_buffer->size = 0;
    }
}

void bit_buffer_free(BitBuffer *bit_buffer) {
    free(bit_buffer->data);
    free(bit_buffer);
}