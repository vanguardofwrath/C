#include <stdlib.h>
#include <string.h>

#include "bitbuffer.h"

#define INITIAL_BIT_BUFFER_CAPACITY 256

BitBuffer create_bit_buffer() {
    uint64_t capacity = INITIAL_BIT_BUFFER_CAPACITY / 8;

    BitBuffer bit_buffer = {
        .data = malloc(capacity),
        .capacity = capacity,
        .size = 0
    };

    if (!bit_buffer.data) {
        return (BitBuffer){0};
    }

    return bit_buffer;
}

static bool bit_buffer_resize(BitBuffer *bit_buffer, uint64_t new_size) {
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

    bit_buffer->size = new_size;
    return true;
}

void bit_buffer_set_bit(BitBuffer *bit_buffer, uint64_t bit_index, uint8_t bit) {
    if(bit_index >= bit_buffer->size && !bit_buffer_resize(bit_buffer, bit_index + 1)) {
        return;
    }

    uint64_t index = bit_buffer->size / 8;
    uint64_t offset = 7 - (bit_index % 8);

    bit_buffer->data[index] = (bit_buffer->data[index] & ~(1 << offset)) | (bit << offset);
}

void bit_buffer_push_bit(BitBuffer *bit_buffer, uint8_t bit) {
    uint64_t index = bit_buffer->size / 8;
    uint64_t offset = bit_buffer->size % 8;

    if(!bit_buffer_resize(bit_buffer, bit_buffer->size + 1)) {
        return;
    }

    if (offset == 0) {
        bit_buffer->data[index] = 0;
    }

    bit_buffer->data[index] |= (bit << (7 - offset));
}

void bit_buffer_push_byte(BitBuffer *bit_buffer, uint8_t byte) {
    uint64_t index = bit_buffer->size / 8;
    uint64_t offset = bit_buffer->size % 8;

    if(!bit_buffer_resize(bit_buffer, bit_buffer->size + 8)) {
        return;
    }

    if (offset != 0) {
        bit_buffer->data[index] |= byte >> offset;
        bit_buffer->data[index + 1] = byte << (8 - offset);
    }
    else {
        bit_buffer->data[index] = byte;
    }
}

uint64_t bit_buffer_write(BitBuffer *bit_buffer, FILE *file) {
    return fwrite(bit_buffer->data, (bit_buffer->size + 7)/8, 1, file);
}

void bit_buffer_copy(BitBuffer *from_buffer, BitBuffer *to_buffer) {
    if(!bit_buffer_resize(to_buffer, from_buffer->size)) {
        return;
    }

    memcpy(to_buffer->data, from_buffer->data, (from_buffer->size + 7)/8);
}

void bit_buffer_print(BitBuffer *bit_buffer) {
    for (uint64_t i = 0; i < bit_buffer->size; i++) {
        uint64_t index = i / 8;
        uint8_t offset = i % 8;

        uint8_t bit = (bit_buffer->data[index] >> (7 - offset)) & 1u;
        putchar(bit ? '1' : '0');

        if ((i + 1) % 8 == 0 && (i + 1) < bit_buffer->size) {
            putchar(' ');
        }
    }

    putchar('\n');
}

void bit_buffer_clear(BitBuffer *bit_buffer) {
    bit_buffer->size = 0;
}

void free_bit_buffer(BitBuffer *bit_buffer) {
    free(bit_buffer->data);
    free(bit_buffer);
}

BitBufferArray create_bit_buffer_array(uint64_t capacity) {
    BitBufferArray bit_buffer_array = {
        .buffers = malloc(sizeof(BitBuffer) * capacity),
        .capacity = capacity,
    };

    if (!bit_buffer_array.buffers) {
        return (BitBufferArray){0};
    }

    for (uint64_t i = 0; i < capacity; i++) {
        bit_buffer_array.buffers[i] = create_bit_buffer();
    }

    return bit_buffer_array;
}

BitBuffer *bit_buffer_array_get(BitBufferArray *bit_buffer_array, uint64_t index) {
    if (index >= bit_buffer_array->capacity) {
        return NULL;
    }

    return &bit_buffer_array->buffers[index];
}

void free_bit_buffer_array(BitBufferArray *bit_buffer_array) {
    for (int i = 0; i < bit_buffer_array->capacity; i++) {
        free_bit_buffer(&bit_buffer_array->buffers[i]);
    }
    free(bit_buffer_array->buffers);
}