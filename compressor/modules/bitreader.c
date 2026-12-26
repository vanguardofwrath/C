#include "bitreader.h"

BitReader create_bit_reader(FILE *file) {
    return (BitReader){.file = file, .size = 0, .current_byte = fgetc(file)};
}

int16_t bit_reader_read_bit(BitReader *bit_reader) {
    bit_reader->size = bit_reader->size % 8;
    printf("%d\n", bit_reader->size);
    int16_t bit = (bit_reader->current_byte >> (7 - bit_reader->size++)) & (0xFF - 1);

    return bit;
}

int16_t bit_reader_read_byte(BitReader *bit_reader) {

}