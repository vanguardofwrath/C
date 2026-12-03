#include "bitreader.h"

BitReader create_bit_reader(FILE *file) {
    return (BitReader){.file = file, .byte = 0, .pos = 0};
}

uint8_t bit_reader_read(BitReader *bit_reader) {
    if (bit_reader->pos == 8) {
        bit_reader->byte = fgetc(bit_reader->file);
        bit_reader->pos = 0;
    }

    return (bit_reader->byte >> (7 - bit_reader->pos++)) & 1;
}