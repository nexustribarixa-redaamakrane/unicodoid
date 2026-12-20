#ifndef UNICODOID_ALLOC_H
#define UNICODOID_ALLOC_H

/**
 * @file unicodoid_alloc.h
 * @brief Pluggable memory allocation for kernel and freestanding builds.
 *
 * The Unicodoid C library never calls malloc directly.  Every allocation is
 * routed through this interface, whose default implementation uses the C
 * library when one is available.  A kernel or freestanding application
 * installs its own allocator with unicodoid_set_allocator() and may compile
 * with UNICODOID_NO_LIBC_ALLOC so that no C-library allocator is referenced.
 *
 * The allocator is process-global and is not thread-safe to change while
 * other threads allocate.
 */

#include "unicodoid_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** A memory allocator.  All function pointers must be non-NULL. */
typedef struct unicodoid_allocator {
    void* (*alloc)(void* user, size_t size);
    void* (*realloc)(void* user, void* pointer, size_t size);
    void  (*free)(void* user, void* pointer);
    void* user;
} unicodoid_allocator_t;

/**
 * @brief Install an allocator, or restore the default with NULL.
 *
 * The default uses the C library unless the library was compiled with
 * UNICODOID_NO_LIBC_ALLOC, in which case it fails (returns NULL) until an
 * allocator is installed.
 */
void unicodoid_set_allocator(const unicodoid_allocator_t* allocator);

/** Current allocator (never NULL). */
const unicodoid_allocator_t* unicodoid_get_allocator(void);

/** Allocate @p size bytes, or return NULL. */
void* unicodoid_malloc(size_t size);

/** Allocate zeroed memory for @p count elements of @p size bytes. */
void* unicodoid_calloc(size_t count, size_t size);

/** Resize an allocation; @p pointer may be NULL. */
void* unicodoid_realloc(void* pointer, size_t size);

/** Release an allocation; NULL is ignored. */
void unicodoid_free(void* pointer);

#ifdef __cplusplus
}
#endif

#endif /* UNICODOID_ALLOC_H */
