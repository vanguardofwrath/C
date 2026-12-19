#define _FILE_OFFSET_BITS 64

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "../common/bitbuffer.h"
#include "modules/minheap.h"

#define POSSIBLE_BYTE_VALUES_COUNT 256
#define MAX_HUFFMAN_CODE_LENGTH 255

int64_t get_file_size(FILE *file) {
    if (fseeko(file, 0, SEEK_END) == -1) {
        return -1;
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
            free_min_heap_node(node1);
            free_min_heap_node(node2);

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

void map_huffman_codes(MinHeapNode *node, BitBuffer *code_buffer, uint8_t depth, BitBufferArray *code_map) {
    if (min_heap_node_is_leaf(node)) {        
        BitBuffer *bit_buffer = bit_buffer_array_get(code_map, node->byte);
        bit_buffer_copy(code_buffer, bit_buffer);
        return;
    }

    bit_buffer_set_bit(code_buffer, depth, 0);
    map_huffman_codes(node->left, code_buffer, depth + 1, code_map);

    bit_buffer_set_bit(code_buffer, depth, 1);
    map_huffman_codes(node->right, code_buffer, depth + 1, code_map);
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        printf("Not enough arguments!\n");
        return EXIT_FAILURE;
    }

    const char *path_to_file = argv[1];

    FILE *file = fopen(path_to_file, "rb");
    if (!file) {
        printf("Failed to open file!\n");
        return EXIT_FAILURE;
    }

    int64_t size = get_file_size(file);
    if (size == -1) {
        printf("Failed to get file size!\n");
        fclose(file);
        return EXIT_FAILURE;
    }

    if (size == 0) {
        printf("File is 0 bytes large! Nothing to compress!\n");
        fclose(file);
        return EXIT_FAILURE;
    }

    uint8_t *buffer = malloc(size);
    if (!buffer) {
        printf("Failed to allocated memory for buffer!");
        fclose(file);
        return EXIT_FAILURE;
    }

    if(fread(buffer, 1, size, file) < size) {
        printf("Failed to read file!");
        free(buffer);
        fclose(file);
        return EXIT_FAILURE;
    }

    fclose(file);

    MinHeapNode *root = construct_huffman_tree(buffer, size);
    if (!root) {
        printf("Failed to generate huffman tree!");
        free(buffer);
        return EXIT_FAILURE;
    }

    BitBufferArray code_map = create_bit_buffer_array(POSSIBLE_BYTE_VALUES_COUNT);
    {
        BitBuffer code_buffer = create_bit_buffer();
        map_huffman_codes(root, &code_buffer, 0, &code_map);
        free_bit_buffer(&code_buffer);
    }

    FILE *compressed = fopen("compressed.bin", "wb");
    if (!compressed) {
        free_min_heap_node(root);
        free(buffer);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < size; i++) {
        BitBuffer *code = bit_buffer_array_get(&code_map, buffer[i]);
        bit_buffer_write(code, compressed);
    }

    fclose(compressed);
    free_bit_buffer_array(&code_map);
    free_min_heap_node(root);
    free(buffer);

    return EXIT_SUCCESS;
}