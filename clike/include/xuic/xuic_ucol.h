#ifndef XUIC_UCOL_H
#define XUIC_UCOL_H

/** @file xuic_ucol.h  XUIC collation service (ICU ucol.h counterpart). */

#include "xuic/xuic_core.h"

#include "unicodoid/unicodoid_collation.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xuic_ucol xuic_ucol_t;

/** Open a collator for a system (requires a Unicode profile). */
xuic_ucol_t* xuic_ucol_open(
    const unicodoid_system_t* system,
    const unicodoid_collation_options_t* options,
    xuic_status_t* status);

/** Release a collator. */
void xuic_ucol_close(xuic_ucol_t* collator);

/** Compare two encoded buffers: <0, 0 or >0. */
int32_t xuic_ucol_compare(
    const xuic_ucol_t* collator,
    const void* a, size_t a_len,
    const void* b, size_t b_len,
    xuic_status_t* status);

/** Binary sort key.  On XUIC_ERR_BUFFER_TOO_SMALL, out_len is the requirement. */
xuic_status_t xuic_ucol_sort_key(
    const xuic_ucol_t* collator,
    const void* in, size_t in_len,
    uint8_t* out, size_t cap, size_t* out_len);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UCOL_H */
