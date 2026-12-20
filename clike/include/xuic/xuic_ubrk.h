#ifndef XUIC_UBRK_H
#define XUIC_UBRK_H

/** @file xuic_ubrk.h  XUIC break iteration service (ICU ubrk.h counterpart). */

#include "xuic/xuic_core.h"

#include "unicodoid/unicodoid_segmentation.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xuic_ubrk xuic_ubrk_t;

/** Open a segmenter over @p text (the text must outlive the iterator). */
xuic_ubrk_t* xuic_ubrk_open(
    const unicodoid_system_t* system,
    unicodoid_boundary_type_t type,
    const void* text, size_t text_len,
    xuic_status_t* status);

/** Release an iterator. */
void xuic_ubrk_close(xuic_ubrk_t* iterator);

/** Advance to the next segment; false at the end. */
bool xuic_ubrk_next(xuic_ubrk_t* iterator, unicodoid_segment_t* out_segment);

/** Boundary type of the iterator. */
unicodoid_boundary_type_t xuic_ubrk_type(const xuic_ubrk_t* iterator);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UBRK_H */
