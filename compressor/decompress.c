#include <stdio.h>
#include <stdlib.h>

#include "modules/bitwriter.h"
#include "modules/bitreader.h"
#include "modules/minheap.h"

MinHeapNode *reconstruct_huffman_tree() {
    
}

int main(int argc, char **argv) {
    if (argc != 2) {
        return EXIT_FAILURE;
    }

    FILE *compressed = fopen(argv[1], "rb");
    if (!compressed) {
        return EXIT_FAILURE;
    }

    FILE *decompressed = fopen("decompressed.bin", "wb");
    if (!decompressed) {
        fclose(compressed);
        return EXIT_FAILURE;
    }

    BitReader bit_reader = create_bit_reader(compressed);

    for (int i = 0; i < 7; i++) {
        uint8_t bit = bit_reader_read_bit(&bit_reader);
    }

    return EXIT_SUCCESS;
}