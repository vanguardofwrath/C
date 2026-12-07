#include <stdlib.h>
#include <string.h>

#include "bitbuffer.h"

#define INITIAL_BIT_BUFFER_CAPACITY 256 // in bits

BitBuffer create_bit_buffer() {
    uint64_t capacity = INITIAL_BIT_BUFFER_CAPACITY / 8;

    BitBuffer bit_buffer = {};
    bit_buffer.data = malloc(capacity);
    if (!bit_buffer.data) {
        return bit_buffer;
    }

    bit_buffer.capacity = capacity;
    bit_buffer.size = 0;
    return bit_buffer;
}

static bool bit_buffer_ensure_capacity(BitBuffer *bit_buffer, uint64_t new_size) {
    if (new_size > bit_buffer->capacity * 8) {
        uint64_t new_capacity = bit_buffer->capacity * 2;
        while (new_capacity * 8 < new_size) {
            new_capacity *= 2;
        }

        uint8_t *temp = realloc(bit_buffer->data, new_capacity);
        if (!temp) {
            return false;
        }

        bit_buffer->capacity = new_capacity;
        bit_buffer->data = temp;
    }

    return true;
}

bool bit_buffer_push_bit(BitBuffer *bit_buffer, uint8_t bit) {
    uint64_t new_size = bit_buffer->size + 1;
    if(!bit_buffer_ensure_capacity(bit_buffer, new_size)) {
        return false;
    }

    uint64_t index = bit_buffer->size / 8;
    uint64_t offset = bit_buffer->size % 8;

    if (offset == 0) {
        bit_buffer->data[index] = 0;
    }

    bit_buffer->data[index] |= (bit << (7 - offset));
    bit_buffer->size = new_size;
    return true;
}

bool bit_buffer_push_byte(BitBuffer *bit_buffer, uint8_t byte) {
    uint64_t new_size = bit_buffer->size + 8;
    if(!bit_buffer_ensure_capacity(bit_buffer, new_size)) {
        return false;
    }

    uint64_t index = bit_buffer->size / 8;
    uint64_t offset = bit_buffer->size % 8;

    if (offset != 0) {
        bit_buffer->data[index] |= byte >> offset;
        bit_buffer->data[index + 1] = byte << (8 - offset);
    }
    else {
        bit_buffer->data[index] = byte;
    }

    bit_buffer->size = new_size;
    return true;
}

bool bit_buffer_copy(BitBuffer *bit_buffer, BitBuffer *other_buffer) {
    if(!bit_buffer_ensure_capacity(other_buffer, bit_buffer->size)) {
        return false;
    }

    memcpy(other_buffer->data, bit_buffer->data, (bit_buffer->size + 7) / 8);
    other_buffer->size = bit_buffer->size;
    return true;
}

bool bit_buffer_write(BitBuffer *bit_buffer, FILE *file) {
    if (bit_buffer->size == 0) {
        return false;
    }

    for (int i = 0; i <= bit_buffer->size / 8; i++) {
        fputc(bit_buffer->data[i], file);
    }

    return true;
}

void bit_buffer_clear(BitBuffer *bit_buffer) {
    bit_buffer->size = 0;
}

void bit_buffer_print(BitBuffer *bit_buffer) {
    for (uint64_t i = 0; i < bit_buffer->size; i++) {
        uint64_t index = i / 8;
        uint64_t offset = i % 8;

        uint8_t bit = (bit_buffer->data[index] >> (7 - offset)) & 1;

        printf("%u", bit);

        if ((i + 1) % 8 == 0 && i + 1 < bit_buffer->size) {
            printf(", ");
        }
        else if ((i + 1) % 4 == 0 && i + 1 < bit_buffer->size) {
            printf(" ");
        }
    }

    printf("\n");
}

void bit_buffer_free(BitBuffer *bit_buffer) {
    free(bit_buffer->data);
    free(bit_buffer);
}