#include <stdlib.h>
#include "Token.h"
#include "common.h"
#include "memory.h"

#define ARENA_DEFAULT_CAPACITY 1024
#define ARENA_ALIGNMENT alignof(max_align_t)

/*
 *  We use arena allocation method to improve
 *  cache locality and performance in general.
 *  This will also be of much benefit when it comes to
 *  building the emmiters of the hex dumps.
 */

 /*
  * For this language we'll use an AST that groups fields under packets,
  * with the AST’s arena owning the nodes, arrays, and any copied strings:
 */

/* Takes the role of padding, if size is 13, it rounds it up to 16 for 64bit alignment*/
/* TODO: add a check for value as it assumes that value is aalways lss than size*/
static size_t align_up(size_t value, size_t align){
    size_t mask = align - 1;
    return (value + mask) & ~mask;
}


 void *arena_init(size_t capacity){
    /*
     * Still undefined behaviour, from the condition of if capacity is greater than capacity.
     * TODO: add check for capacity > ARENA_DEFAULT_CAPACITY
    */
    if (capacity < ARENA_DEFAULT_CAPACITY){
        capacity = ARENA_DEFAULT_CAPACITY;
    }

    Arena *arena = malloc(sizeof(Arena) + capacity);
    if (arena == NULL) {
        fprintf(stderr, "Failed to allocate memory for arena.\n");
        exit(EXIT_FAILURE);
    }

    arena->next = NULL;
    arena->capacity = capacity;
    arena->offset = 0;
    return arena;

 }

void *arena_extend(Arena **head, size_t min_size) {
    size_t prev_cap = (*head) ? (*head)->capacity : ARENA_DEFAULT_CAPACITY;
    size_t new_cap = prev_cap * 2; /* double the size of the new block */

    if (new_cap < min_size){
        new_cap = align_up(min_size, ARENA_ALIGNMENT);
    }

    Arena *block = malloc(sizeof(Arena) + new_cap);
    if (block == NULL){
        fprintf(stderr, "Failed to allocate memory for arena block.\n");
        exit(EXIT_FAILURE);
    }
    
    block->capacity = new_cap;
    block->offset = 0;
    block->next = *head; /* Prepend so *head always points to the active block */
    *head = block;

    return block->buffer;
}


void *arena_alloc(Arena **head, size_t size) {
    if (*head == NULL) {
        *head = arena_init(ARENA_DEFAULT_CAPACITY);
    }

    size_t aligned_size = align_up(size, ARENA_ALIGNMENT);
    Arena *curr = *head;

    if (curr->offset + aligned_size > curr->capacity) {
        arena_extend(head, aligned_size);
        curr = *head;
    }

    void *ptr = curr->buffer + curr->offset;
    curr->offset += aligned_size;
    return ptr;
}

void arena_free_all(Arena **head) {
    Arena *curr = *head;
    while (curr != NULL) {
        Arena *next = curr->next;
        free(curr);
        curr = next;
    }
    *head = NULL;
}
