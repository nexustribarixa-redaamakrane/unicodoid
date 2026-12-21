#ifndef XUIC_UIDNA_H
#define XUIC_UIDNA_H

/** @file xuic_uidna.h  XUIC IDNA processing (ICU uidna.h counterpart). */

#include "xuic/xuic_core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xuic_uidna xuic_uidna_t;

/** Result of analysing one label. */
typedef struct xuic_uidna_info {
    size_t mapped_length; /**< Scalars after mapping + normalization */
    bool valid;           /**< Label passes UTS #46 validation */
    bool all_ascii;       /**< Mapped label is ASCII-only */
} xuic_uidna_info_t;

/** Open an IDNA processor. */
xuic_uidna_t* xuic_uidna_open(xuic_status_t* status);

/** Release an IDNA processor. */
void xuic_uidna_close(xuic_uidna_t* idna);

/** UTS #46 disposition of one scalar (DISALLOWED beyond U+10FFFF). */
int xuic_uidna_disposition(const xuic_uidna_t* idna, uint32_t cp);

/** Map and normalize a label (UTS #46 steps 4-6). */
xuic_status_t xuic_uidna_map_label(
    const xuic_uidna_t* idna,
    const uint32_t* in, size_t in_len,
    uint32_t* out, size_t cap, size_t* out_len);

/** Analyse a label: mapped length, validity and ASCII-ness. */
xuic_status_t xuic_uidna_label_info(
    const xuic_uidna_t* idna,
    const uint32_t* label, size_t label_len,
    xuic_uidna_info_t* out);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UIDNA_H */
