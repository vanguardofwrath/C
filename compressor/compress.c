#define _FILE_OFFSET_BITS 64

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "modules/minheap.h"
#include "modules/bitwriter.h"

#define POSSIBLE_BYTE_VALUES_COUNT 256

int64_t get_file_size(FILE *file) {
    if (fseeko(file, 0, SEEK_END) == -1) {
        return 0;
    }

    int64_t size = ftello(file);
    fseeko(file, 0, SEEK_SET);
    return size;
}

MinHeapNode *construct_huffman_tree(char *buffer, int64_t size) {
    // This creates a list capable of storing values 0 through 256 so we can map a byte to a frequency.
    uint64_t frequency_map[POSSIBLE_BYTE_VALUES_COUNT] = {0};
    for (uint64_t i = 0; i < size; i++) {
        frequency_map[buffer[i]]++;
    }

    MinHeap *min_heap = create_min_heap();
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

typedef struct {
    uint64_t code;
    uint32_t length;
} HuffmanCode;

void map_huffman_codes(MinHeapNode *node, uint64_t code, uint32_t length, HuffmanCode *code_map) {
    if (min_heap_node_is_leaf(node)) {
        for (int i = 0; i < length; i++) {
            printf("%d", (code >> i) & 1);
        }
        printf("\n");
        code_map[node->byte].code = code;
        code_map[node->byte].length = length;
        return;
    }

    map_huffman_codes(node->left, code << 1, length + 1, code_map);
    map_huffman_codes(node->right, (code << 1) | 1, length + 1, code_map);
}

void write_huffman_header(MinHeapNode *node, BitWriter *bit_writer) {
    if (min_heap_node_is_leaf(node)) {
        bit_writer_write(bit_writer, 1, 1);
        bit_writer_write(bit_writer, node->byte, 8);
        return;
    }

    bit_writer_write(bit_writer, 0, 1);

    write_huffman_header(node->left, bit_writer);
    write_huffman_header(node->right, bit_writer);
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

    char *buffer = malloc(size);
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

    MinHeapNode *huffman_tree = construct_huffman_tree(buffer, size);
    if (!huffman_tree) {
        printf("Failed to generate huffman tree!");
        free(buffer);
        return EXIT_FAILURE;
    }

    HuffmanCode code_map[POSSIBLE_BYTE_VALUES_COUNT] = {0};
    map_huffman_codes(huffman_tree, 0, 0, code_map);

    FILE *compressed_file = fopen("compressed.bin", "wb");
    if (!compressed_file) {
        printf("Failed to create compressed file!");
        free_min_heap_node(huffman_tree);
        free(buffer);
        return EXIT_FAILURE;
    }
    
    BitWriter bit_writer = create_bit_writer(compressed_file);

    write_huffman_header(huffman_tree, &bit_writer);

    for (uint64_t i = 0; i < size; i++) {
        HuffmanCode prefix_code = code_map[buffer[i]];
        bit_writer_write(&bit_writer, prefix_code.code, prefix_code.length);
    }

    bit_writer_flush(&bit_writer);
    fclose(compressed_file);

    free_min_heap_node(huffman_tree);
    free(buffer);
    return EXIT_SUCCESS;
}