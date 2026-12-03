#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "modules/bitreader.h"
#include "modules/minheap.h"

MinHeapNode *reconstruct_huffman_tree(FILE *file, BitReader *bit_reader) {
    
}

int main(int argc, char **argv) {
    if (argc != 2) {
        return EXIT_FAILURE;
    }

    const char *path_to_file = argv[1];

    FILE *to_decompress = fopen(path_to_file, "rb");
    if (!to_decompress) {
        return EXIT_FAILURE;
    }

    BitReader bit_reader = create_bit_reader(to_decompress);


    return EXIT_SUCCESS;
}