/**
 * Allocator hook test: the SDK must route every allocation through
 * unicodoid_alloc.h, and a caller-installed allocator must be used.
 */

#include "unicodoid/unicodoid.h"
#include "unicodoid/unicodoid_alloc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_allocs = 0;
static int g_frees = 0;
static int g_failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            ++g_failures;                                                    \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
        }                                                                    \
    } while (0)

static void* counting_alloc(void* user, size_t size) {
    (void)user;
    ++g_allocs;
    return malloc(size);
}

static void* counting_realloc(void* user, void* pointer, size_t size) {
    (void)user;
    if (!pointer) ++g_allocs;
    return realloc(pointer, size);
}

static void counting_free(void* user, void* pointer) {
    (void)user;
    if (pointer) ++g_frees;
    free(pointer);
}

int main(void) {
    unicodoid_allocator_t hooks = { counting_alloc, counting_realloc, counting_free, NULL };

    CHECK(unicodoid_get_allocator() != &hooks);
    unicodoid_set_allocator(&hooks);
    CHECK(unicodoid_get_allocator() == &hooks);

    const unicodoid_system_t* sys = unicodoid_system_get_utf8();
    unicodoid_string_t str;
    CHECK(unicodoid_string_init(&str, sys, 8) == UNICODOID_OK);
    CHECK(unicodoid_string_append_char(&str, 0x1F600) == UNICODOID_OK);
    CHECK(unicodoid_string_append_char(&str, 0x41) == UNICODOID_OK);
    unicodoid_string_free(&str);

    unicodoid_set_allocator(NULL);
    CHECK(unicodoid_get_allocator() != &hooks);
    CHECK(g_allocs > 0);
    CHECK(g_frees > 0);
    CHECK(g_allocs == g_frees);

    /* calloc zeroes through the installed allocator. */
    unicodoid_set_allocator(&hooks);
    unsigned char* zeroed = (unsigned char*)unicodoid_calloc(16, 1);
    CHECK(zeroed != NULL);
    if (zeroed) {
        for (int i = 0; i < 16; ++i) CHECK(zeroed[i] == 0);
        unicodoid_free(zeroed);
    }
    /* Overflowing calloc fails instead of wrapping. */
    CHECK(unicodoid_calloc(((size_t)-1) / 2, 4) == NULL);
    unicodoid_set_allocator(NULL);

    if (g_failures == 0) {
        printf("alloc: passed (%d allocations, %d frees)\n", g_allocs, g_frees);
        return 0;
    }
    printf("alloc: %d checks FAILED\n", g_failures);
    return 1;
}
