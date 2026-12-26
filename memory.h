#ifndef PFORGE_MEMORY_H
#define PFORGE_MEMORY_H

/* 
 * This file's intended purpose is to handle much of 
 * pforge's memory management functionality. It also includes
 * AST node handling, since they constitute much of the memory functions
 * , all nodes are stored in memory as an ASTNode;
*/

#include "common.h"
#include "Token.h"
/* Use an arena to allocate memory */

typedef struct {
    unsigned char* buffer;  /* large memory chunk */
    int *next_block;        /* next block pointer */
    size_t offset;          /* current offset in chunk */
    size_t capacity;        /* size of chunk */
} Arena;

/*
 * Our next_block should be max(default_size, required_size) to avoid frequent reallocations.
 * The arena_alloc function will check if the current offset + required size exceeds the capacity.
 * arena_destroy walks the list and frees every block. The arena_reset function resets the offset to 0, effectively "freeing" all allocations made so far.
 * The arena neeeds to track the first block (for freeing) and the current block (for allocation). 
 * The next_block pointer in the Arena struct is used to link blocks together.
 * A block needs a link to the next block, a capacity, and an offset. 
 * The first block is allocated with the initial capacity, and subsequent blocks are allocated with double the previous block's capacity.
 * The arena_alloc function will check if the current offset + required size exceeds the capacity. 
 * If it does, it will allocate a new block with double the previous block's capacity and link it to
*/

/*
 * For this language we'll use an AST that groups fields under packets,
 * with the AST’s arena owning the nodes, arrays, and any copied strings:
*/

typedef struct {
    TokenType type;
    const char* name;      // Name of the packet or field
    bool is_array;         // Indicates if this node represents an array
    size_t array_size;     // Size of the array if is_array is true

    bool has_value;        // Indicates if this node has child nodes
    TokenType value_kind;  // Type of the value if has_value is true

    union {
        uint64_t number;
        const char *string;

    }value;

    int line;
    int column;
}AstNode;

typedef struct {
    const char* name;      // Name of the packet or field
    AstNode* fields;       // Pointer to the first field node
    size_t field_count;    // Number of fields in the packet
} Astacket;

typedef struct {
    AstNode* nodes;        // Pointer to the first AST node
    size_t node_count;     // Number of AST nodes
    Arena arena;           // Arena for memory management
} Ast;

void arena_init(Arena* arena, size_t initial_capacity);
void* arena_alloc(Arena* arena, size_t size);
void arena_reset(Arena* arena);
#endif //PFORGE_MEMORY_H
