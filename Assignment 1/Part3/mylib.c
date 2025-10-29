#include <sys/mman.h>
#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>

#define ALIGN8(x) (((x) + 7) & ~7)
#define MIN_SPLIT_SIZE 24
#define CHUNK_SIZE (4 * 1024 * 1024)

typedef struct FreeBlock {
    size_t size;
    struct FreeBlock* next;
    struct FreeBlock* prev;
} FreeBlock;

static FreeBlock* free_list_head = NULL;

// Get size from allocated block
static inline size_t* get_block_size_ptr(void* user_ptr) {
    return (size_t*)((char*)user_ptr - sizeof(size_t));
}

// Allocate memory via mmap
void* request_memory_from_os(size_t size) {
    size_t total_size = ALIGN8(size + sizeof(size_t));
    size_t mmap_size = ((total_size + CHUNK_SIZE - 1) / CHUNK_SIZE) * CHUNK_SIZE;

    void* block = mmap(NULL, mmap_size, PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (block == MAP_FAILED) return NULL;

    FreeBlock* new_block = (FreeBlock*)block;
    new_block->size = mmap_size;
    new_block->next = free_list_head;
    new_block->prev = NULL;
    if (free_list_head) free_list_head->prev = new_block;
    free_list_head = new_block;

    return block;
}

// Remove block from free list
void remove_from_free_list(FreeBlock* block) {
    if (block->prev) block->prev->next = block->next;
    else free_list_head = block->next;

    if (block->next) block->next->prev = block->prev;
}

// Add block to free list head
void add_to_free_list(FreeBlock* block) {
    block->next = free_list_head;
    block->prev = NULL;
    if (free_list_head) free_list_head->prev = block;
    free_list_head = block;
}

// memalloc implementation
void* memalloc(unsigned long size) {
    if (size == 0) return NULL;

    size_t total_size = ALIGN8(size + sizeof(size_t));

    FreeBlock* curr = free_list_head;
    while (curr) {
        if (curr->size >= total_size) {
            size_t leftover = curr->size - total_size;

            if (leftover >= MIN_SPLIT_SIZE + sizeof(FreeBlock)) {
                // Split block
                FreeBlock* split = (FreeBlock*)((char*)curr + total_size);
                split->size = leftover;
                remove_from_free_list(curr);
                add_to_free_list(split);

                curr->size = total_size;
            } else {
                total_size = curr->size;
                remove_from_free_list(curr);
            }

            *(size_t*)curr = total_size;
            return (char*)curr + sizeof(size_t);
        }
        curr = curr->next;
    }

    // No suitable block found, request new memory
    void* new_mem = request_memory_from_os(total_size);
    if (!new_mem) return NULL;

    return memalloc(size); // retry with free list now updated
}

// memfree implementation
int memfree(void* ptr) {
    if (!ptr) return -1;

    size_t* size_ptr = get_block_size_ptr(ptr);
    size_t size = *size_ptr;
    FreeBlock* block = (FreeBlock*)size_ptr;
    block->size = size;

    char* block_start = (char*)block;
    char* block_end = block_start + size;

    FreeBlock* curr = free_list_head;
    FreeBlock* left = NULL;
    FreeBlock* right = NULL;

    while (curr) {
        char* curr_start = (char*)curr;
        char* curr_end = curr_start + curr->size;

        if (curr_end == block_start) left = curr;
        if (curr_start == block_end) right = curr;

        curr = curr->next;
    }

    if (!left && !right) {
        add_to_free_list(block); // Case 1
    } else if (!left && right) {
        remove_from_free_list(right); // Case 2
        block->size += right->size;
        add_to_free_list(block);
    } else if (left && !right) {
        remove_from_free_list(left); // Case 3
        left->size += block->size;
        add_to_free_list(left);
    } else {
        // Case 4: coalesce left + block + right
        remove_from_free_list(left);
        remove_from_free_list(right);
        left->size += block->size + right->size;
        add_to_free_list(left);
    }

    return 0;
}
