#define _FILE_OFFSET_BITS 64

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "modules/minheap.h"
#include "modules/bitwriter.h"

#define POSSIBLE_BYTE_VALUES_COUNT 256
#define BYTES_TO_READ_PER_CHUNK 1024
#define COMPRESSED_TO_CONCAT "_compressed.bin"

int64_t get_file_size(FILE *file) {
    if (fseeko(file, 0, SEEK_END) == 0) {
        return 0;
    }

    int64_t size = ftello(file);
    fseeko(file, 0, SEEK_SET);
    return size;
}

typedef struct {
    uint64_t code;
    uint32_t length;
} HuffmanCode;

void map_huffman_codes(MinHeapNode *node, uint64_t code, uint32_t length, HuffmanCode *code_map) {
    if (min_heap_node_is_leaf(node)) {
        code_map[node->byte].code = code;
        code_map[node->byte].length = length;
        return;
    }

    map_huffman_codes(node->left, code << 1, length + 1, code_map);
    map_huffman_codes(node->right, (code << 1) | 1, length + 1, code_map);
}

MinHeapNode *generate_huffman_tree(char *file_buffer, int64_t size) {
    MinHeap *min_heap = create_min_heap();
    if (!min_heap) {
        return NULL;
    }

    uint64_t frequency_map[POSSIBLE_BYTE_VALUES_COUNT] = {0};
    for (uint64_t i = 0; i < size; i++) {
        frequency_map[file_buffer[i]]++;
    }

    for (uint32_t i = 0; i < POSSIBLE_BYTE_VALUES_COUNT; i++) {
        if (frequency_map[i] > 0) {
            MinHeapNode *min_heap_node = create_min_heap_node(i, frequency_map[i]);
            if (!min_heap_node) {
                free_min_heap(min_heap);
                return NULL;
            }

            min_heap_insert(min_heap, min_heap_node);
        }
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

void prepend_huffman_tree(FILE *compressed_file, MinHeapNode *node, BitWriter *bit_writer) {
    if (min_heap_node_is_leaf(node)) {
        bit_writer_flush(bit_writer);
        fputc(node->byte, compressed_file);
        return;
    }

    bit_writer_write(bit_writer, 0, 1);

    prepend_huffman_tree(compressed_file, node->left, bit_writer);
    prepend_huffman_tree(compressed_file, node->right, bit_writer);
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

    int64_t file_size = get_file_size(file);
    if (file_size <= 0) {
        printf("Failed to get file size!\n");
        fclose(file);
        return EXIT_FAILURE;
    }

    char *file_buffer = malloc(file_size);
    if (!file_buffer) {
        printf("Failed to allocated memory for buffer!");
        fclose(file);
        return EXIT_FAILURE;
    }

    if(fread(file_buffer, 1, file_size, file) < file_size) {
        printf("Failed to read file!");
        free(file_buffer);
        fclose(file);
        return EXIT_FAILURE;
    }

    MinHeapNode *huffman_tree = generate_huffman_tree(file_buffer, file_size);
    if (!huffman_tree) {
        printf("Failed to generate huffman tree!");
        free(file_buffer);
        fclose(file);
        return EXIT_FAILURE;
    }

    HuffmanCode code_map[POSSIBLE_BYTE_VALUES_COUNT] = {0};
    map_huffman_codes(huffman_tree, 0, 0, code_map);

    FILE *compressed_file = fopen("compressed.bin", "ab+");
    if (!compressed_file) {
        printf("Failed to create compressed file!");
        free_min_heap_node(huffman_tree);
        free(file_buffer);
        fclose(file);
        return EXIT_FAILURE;
    }
    
    BitWriter bit_writer = create_bit_writer(compressed_file);

    prepend_huffman_tree(compressed_file, huffman_tree, &bit_writer);

    for (uint64_t i = 0; i < file_size; i++) {
        HuffmanCode prefix_code = code_map[file_buffer[i]];
        bit_writer_write(&bit_writer, prefix_code.code, prefix_code.length);
    }

    bit_writer_flush(&bit_writer);
    fclose(compressed_file);

    free_min_heap_node(huffman_tree);
    free(file_buffer);
    fclose(file);
    return EXIT_SUCCESS;
}