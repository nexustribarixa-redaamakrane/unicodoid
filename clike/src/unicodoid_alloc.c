#include "unicodoid/unicodoid_alloc.h"

#include <string.h>

#ifndef UNICODOID_NO_LIBC_ALLOC
#include <stdlib.h>

static void* unicodoid_default_alloc(void* user, size_t size) {
    (void)user;
    return malloc(size);
}

static void* unicodoid_default_realloc(void* user, void* pointer, size_t size) {
    (void)user;
    return realloc(pointer, size);
}

static void unicodoid_default_free(void* user, void* pointer) {
    (void)user;
    free(pointer);
}
#else
/* No C library allocator is referenced in this build. */
static void* unicodoid_default_alloc(void* user, size_t size) {
    (void)user;
    (void)size;
    return NULL;
}

static void* unicodoid_default_realloc(void* user, void* pointer, size_t size) {
    (void)user;
    (void)pointer;
    (void)size;
    return NULL;
}

static void unicodoid_default_free(void* user, void* pointer) {
    (void)user;
    (void)pointer;
}
#endif

static const unicodoid_allocator_t s_default_allocator = {
    unicodoid_default_alloc,
    unicodoid_default_realloc,
    unicodoid_default_free,
    NULL
};

static const unicodoid_allocator_t* s_allocator = &s_default_allocator;

void unicodoid_set_allocator(const unicodoid_allocator_t* allocator) {
    s_allocator = allocator ? allocator : &s_default_allocator;
}

const unicodoid_allocator_t* unicodoid_get_allocator(void) {
    return s_allocator;
}

void* unicodoid_malloc(size_t size) {
    return s_allocator->alloc(s_allocator->user, size);
}

void* unicodoid_calloc(size_t count, size_t size) {
    if (count != 0 && size > ((size_t)-1) / count) return NULL;
    size_t total = count * size;
    void* pointer = s_allocator->alloc(s_allocator->user, total);
    if (pointer) memset(pointer, 0, total);
    return pointer;
}

void* unicodoid_realloc(void* pointer, size_t size) {
    return s_allocator->realloc(s_allocator->user, pointer, size);
}

void unicodoid_free(void* pointer) {
    if (pointer) s_allocator->free(s_allocator->user, pointer);
}
