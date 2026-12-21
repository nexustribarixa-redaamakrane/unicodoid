#ifndef XUIC_UTRANS_H
#define XUIC_UTRANS_H

/** @file xuic_utrans.h  XUIC transliteration (ICU utrans.h counterpart). */

#include "xuic/xuic_core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xuic_utrans xuic_utrans_t;

/**
 * @brief Open a transliterator by id.
 *
 * "Any-Null" is the identity transliterator.  Other ids are application
 * defined: open a named instance and add rules to it.
 */
xuic_utrans_t* xuic_utrans_open(const char* id, xuic_status_t* status);

/** Release a transliterator. */
void xuic_utrans_close(xuic_utrans_t* transliterator);

/** Identifier of the transliterator. */
const char* xuic_utrans_id(const xuic_utrans_t* transliterator);

/** Add a rule: one source scalar becomes a sequence of target scalars. */
xuic_status_t xuic_utrans_add_rule(
    xuic_utrans_t* transliterator,
    uint32_t from,
    const uint32_t* to,
    size_t to_len);

/** Number of rules (excluding identity behaviour). */
size_t xuic_utrans_rule_count(const xuic_utrans_t* transliterator);

/**
 * @brief Transliterate a scalar sequence.
 *
 * On XUIC_ERR_BUFFER_TOO_SMALL, @p out_len receives the required length.
 */
xuic_status_t xuic_utrans_transliterate(
    xuic_utrans_t* transliterator,
    const uint32_t* in,
    size_t in_len,
    uint32_t* out,
    size_t cap,
    size_t* out_len);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UTRANS_H */
