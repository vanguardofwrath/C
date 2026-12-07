#define _FILE_OFFSET_BITS 64

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "common/bitbuffer.h"
#include "modules/minheap.h"

#define POSSIBLE_BYTE_VALUES_COUNT 256

int64_t get_file_size(FILE *file) {
    if (fseeko(file, 0, SEEK_END) == -1) {
        return 0;
    }

    int64_t size = ftello(file);
    fseeko(file, 0, SEEK_SET);
    return size;
}

MinHeapNode *construct_huffman_tree(uint8_t *buffer, int64_t size) {
    uint64_t frequency_map[POSSIBLE_BYTE_VALUES_COUNT] = {0};
    for (uint64_t i = 0; i < size; i++) {
        frequency_map[buffer[i]]++;
    }

    MinHeap *min_heap = create_min_heap(POSSIBLE_BYTE_VALUES_COUNT);
    if (!min_heap) {
        return NULL;
    }

    for (uint32_t i = 0; i < POSSIBLE_BYTE_VALUES_COUNT; i++) {
        if (frequency_map[i] == 0) {
            continue;
        }

        MinHeapNode *node = create_min_heap_node(i, frequency_map[i]);
        if (!node) {
            free_min_heap(min_heap);
            return NULL;
        }

        min_heap_insert(min_heap, node);
    }

    while(min_heap->length > 1) {
        MinHeapNode *node1 = min_heap_extract_min(min_heap);
        MinHeapNode *node2 = min_heap_extract_min(min_heap);

        MinHeapNode *merged = create_min_heap_node('\0', node1->frequency + node2->frequency);
        if (!merged) {
            free_min_heap(min_heap);
            return NULL;
        }

        merged->left = node1;
        merged->right = node2;
        min_heap_insert(min_heap, merged);
    }

    MinHeapNode *root = min_heap_extract_min(min_heap);
    free_min_heap(min_heap);
    return root;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        printf("Not enough arguments!\n");
        return EXIT_FAILURE;
    }

    const char *path_to_file = argv[1];

    FILE *to_compress = fopen(path_to_file, "rb");
    if (!to_compress) {
        printf("Failed to open file!\n");
        return EXIT_FAILURE;
    }

    int64_t size = get_file_size(to_compress);
    if (size == 0) {
        printf("Failed to get file size!\n");
        fclose(to_compress);
        return EXIT_FAILURE;
    }

    uint8_t *buffer = malloc(size);
    if (!buffer) {
        printf("Failed to allocated memory for buffer!");
        fclose(to_compress);
        return EXIT_FAILURE;
    }

    if(fread(buffer, 1, size, to_compress) < size) {
        printf("Failed to read file!");
        free(buffer);
        fclose(to_compress);
        return EXIT_FAILURE;
    }

    fclose(to_compress);

    MinHeapNode *root = construct_huffman_tree(buffer, size);
    if (!root) {
        printf("Failed to generate huffman tree!");
        free(buffer);
        return EXIT_FAILURE;
    }

    BitBuffer bit_buffer = create_bit_buffer();
    bit_buffer_push_bit(&bit_buffer, 1);

    bit_buffer_print(&bit_buffer);

    free_min_heap_node(root);
    free(buffer);

    return EXIT_SUCCESS;
}