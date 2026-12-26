#define _FILE_OFFSET_BITS 64

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "modules/bitwriter.h"
#include "modules/minheap.h"

#define POSSIBLE_BYTE_VALUES_COUNT 256
#define MAX_HUFFMAN_CODE_LENGTH 255

uint8_t *read_file(const char *path, uint64_t *out_size) {
    FILE *file = fopen(path, "rb");
    if (!file) {
        return NULL;
    }

    if (fseeko(file, 0, SEEK_END) == -1) {
        fclose(file);
        return NULL;
    }

    int64_t size = ftello(file);
    if (fseeko(file, 0, SEEK_SET) == -1) {
        fclose(file);
        return NULL;
    }

    if (size <= 0) {
        fclose(file);
        return NULL;
    }

    uint8_t *buffer = malloc(size);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    if(fread(buffer, 1, size, file) < size) {
        free(buffer);
        fclose(file);
        return NULL;
    }

    *out_size = size;
    return buffer;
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

typedef struct {
    uint8_t code[POSSIBLE_BYTE_VALUES_COUNT];
    uint8_t length;
} HuffmanCode;

void map_huffman_codes(MinHeapNode *node, uint8_t *code_buffer, uint8_t depth, HuffmanCode *code_map) {
    if (min_heap_node_is_leaf(node)) {
        memcpy(&code_map[node->byte].code, code_buffer, depth);
        code_map[node->byte].length = depth;
        return;
    }

    code_buffer[depth] = 0;
    map_huffman_codes(node->left, code_buffer, depth + 1, code_map);

    code_buffer[depth] = 1;
    map_huffman_codes(node->right, code_buffer, depth + 1, code_map);
}

void write_huffman_header(MinHeapNode *node, BitWriter *bit_writer) {
    if (min_heap_node_is_leaf(node)) {
        bit_writer_write_bit(bit_writer, 1);
        bit_writer_write_byte(bit_writer, node->byte);
        return;
    }

    bit_writer_write_bit(bit_writer, 0);
    write_huffman_header(node->left, bit_writer);

    bit_writer_write_bit(bit_writer, 0);
    write_huffman_header(node->right, bit_writer);
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        printf("Not enough arguments!\n");
        return EXIT_FAILURE;
    }

    uint64_t size;
    
    uint8_t *buffer = read_file(argv[1], &size);
    if (!buffer) {
        printf("Failed to read file into memory!");
        return EXIT_FAILURE;
    }

    MinHeapNode *root = construct_huffman_tree(buffer, size);
    if (!root) {
        printf("Failed to generate huffman tree!");
        free(buffer);
        return EXIT_FAILURE;
    }

    HuffmanCode code_map[POSSIBLE_BYTE_VALUES_COUNT] = {0};
    {
        uint8_t code_buffer[POSSIBLE_BYTE_VALUES_COUNT] = {0};
        map_huffman_codes(root, code_buffer, 0, code_map);
    }

    FILE *compressed = fopen("compressed.bin", "wb");
    if (!compressed) {
        free_min_heap_node(root);
        free(buffer);
        return EXIT_FAILURE;
    }

    BitWriter bit_writer = create_bit_writer(compressed);
    write_huffman_header(root, &bit_writer);

    for (uint64_t i = 0; i < size; i++) {
        HuffmanCode huffman_code = code_map[buffer[i]];
        bit_writer_write_bits(&bit_writer, huffman_code.code, huffman_code.length);
    }

    bit_writer_flush(&bit_writer);
    fclose(compressed);

    free_min_heap_node(root);
    free(buffer);

    return EXIT_SUCCESS;
}