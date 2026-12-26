#include "bitwriter.h"

static void print_binary_uint8(uint8_t value) {
    for (int i = 7; i >= 0; i--) {
        putchar((value & (uint8_t)(1u << i)) ? '1' : '0');
    }
}

BitWriter create_bit_writer(FILE *file) {
    return (BitWriter){.file = file, .buffer = 0, .size = 0};
}

void bit_writer_write_bit(BitWriter *bit_writer, uint8_t bit) {
    bit_writer->buffer |= (bit << (7 - bit_writer->size));
    bit_writer->size++;

    if (bit_writer->size % 8 == 0) {
        fputc(bit_writer->buffer, bit_writer->file);
        bit_writer->size = 0;
        bit_writer->buffer = 0;
    }
}

void bit_writer_write_byte(BitWriter *bit_writer, uint8_t byte) {
    if (bit_writer->size == 0) {
        fputc(byte, bit_writer->file);
        return;
    }

    bit_writer->buffer |= byte >> bit_writer->size;
    fputc(bit_writer->buffer, bit_writer->file);

    bit_writer->buffer = 0;
    bit_writer->buffer |= byte << (8 - bit_writer->size);
}

void bit_writer_write_bits(BitWriter *bit_writer, uint8_t *code, uint8_t length) {
    for (uint8_t i = 0; i < length; i++) {
        bit_writer_write_bit(bit_writer, code[i]);
    }
}

void bit_writer_flush(BitWriter *bit_writer) {
    if (bit_writer->size > 0) {
        fputc(bit_writer->buffer, bit_writer->file);
        bit_writer->size = 0;
        bit_writer->buffer = 0;
    }
}