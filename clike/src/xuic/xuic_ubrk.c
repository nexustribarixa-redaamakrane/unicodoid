#include "xuic/xuic_ubrk.h"

#include "unicodoid/unicodoid_alloc.h"

struct xuic_ubrk {
    unicodoid_segmenter_t segmenter;
    unicodoid_boundary_type_t type;
};

xuic_ubrk_t* xuic_ubrk_open(
    const unicodoid_system_t* system,
    unicodoid_boundary_type_t type,
    const void* text, size_t text_len,
    xuic_status_t* status
) {
    xuic_ubrk_t* iterator;
    if (!status) return NULL;
    *status = XUIC_OK;
    if (!system || (!text && text_len > 0)) {
        *status = XUIC_ERR_INVALID_ARG;
        return NULL;
    }
    iterator = (xuic_ubrk_t*)unicodoid_malloc(sizeof *iterator);
    if (!iterator) { *status = XUIC_ERR_ALLOCATION; return NULL; }
    if (unicodoid_segmenter_init(&iterator->segmenter, system, text, text_len, type)
            != UNICODOID_OK) {
        unicodoid_free(iterator);
        *status = XUIC_ERR_UNSUPPORTED;
        return NULL;
    }
    iterator->type = type;
    return iterator;
}

void xuic_ubrk_close(xuic_ubrk_t* iterator) {
    if (!iterator) return;
    unicodoid_segmenter_free(&iterator->segmenter);
    unicodoid_free(iterator);
}

bool xuic_ubrk_next(xuic_ubrk_t* iterator, unicodoid_segment_t* out_segment) {
    if (!iterator) return false;
    return unicodoid_segmenter_next(&iterator->segmenter, out_segment);
}

unicodoid_boundary_type_t xuic_ubrk_type(const xuic_ubrk_t* iterator) {
    return iterator ? iterator->type : UNICODOID_BOUNDARY_GRAPHEME;
}
