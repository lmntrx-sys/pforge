#include <assert.h>
#include <stdalign.h>
#include <stdint.h>

#include "../src/memory.h"

static void test_initial_capacity_and_alignment(void) {
    Arena *arena = arena_init(2048);
    assert(arena != NULL);
    assert(arena->capacity >= 1024);

    unsigned char *first = arena_alloc(&arena, 1);
    uint64_t *second = arena_alloc(&arena, sizeof(*second));
    assert((uintptr_t)first % alignof(max_align_t) == 0);
    assert((uintptr_t)second % alignof(max_align_t) == 0);

    *second = UINT64_C(0x123456789abcdef0);
    assert(*second == UINT64_C(0x123456789abcdef0));

    arena_destroy(&arena);
    assert(arena == NULL);
}

static void test_growth_preserves_allocations(void) {
    Arena *arena = NULL;
    unsigned char *first = arena_alloc(&arena, 16);
    for (size_t i = 0; i < 16; ++i) {
        first[i] = (unsigned char)i;
    }

    unsigned char *large = arena_alloc(&arena, 4097);
    assert(arena->next != NULL);
    assert(arena->capacity >= 4097);
    assert((uintptr_t)large % alignof(max_align_t) == 0);

    for (size_t i = 0; i < 16; ++i) {
        assert(first[i] == (unsigned char)i);
    }

    arena_destroy(&arena);
    assert(arena == NULL);
}

int main(void) {
    test_initial_capacity_and_alignment();
    test_growth_preserves_allocations();
    return 0;
}