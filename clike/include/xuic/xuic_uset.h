#ifndef XUIC_USET_H
#define XUIC_USET_H

/**
 * @file xuic_uset.h
 * @brief XUIC character-set algebra (ICU uset.h counterpart).
 *
 * A set is an ordered list of closed 64-bit ranges, so it covers the whole
 * Unicodoid value space, not just Unicode scalars.
 */

#include "xuic/xuic_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Opaque set instance. */
typedef struct xuic_uset xuic_uset_t;

/** Create an empty set. */
xuic_uset_t* xuic_uset_open(xuic_status_t* status);

/** Release a set. */
void xuic_uset_close(xuic_uset_t* set);

/** Add one value. */
xuic_status_t xuic_uset_add(xuic_uset_t* set, uint64_t value);

/** Add a closed range [start, end]. */
xuic_status_t xuic_uset_add_range(xuic_uset_t* set, uint64_t start, uint64_t end);

/** Remove one value. */
xuic_status_t xuic_uset_remove(xuic_uset_t* set, uint64_t value);

/** Remove a closed range. */
xuic_status_t xuic_uset_remove_range(xuic_uset_t* set, uint64_t start, uint64_t end);

/** Membership test. */
bool xuic_uset_contains(const xuic_uset_t* set, uint64_t value);

/** Number of values in the set (ranges expanded; 0 on overflow). */
uint64_t xuic_uset_size(const xuic_uset_t* set);

/** Number of stored ranges. */
size_t xuic_uset_range_count(const xuic_uset_t* set);

/** Range at @p index, or false when out of range. */
bool xuic_uset_range_at(const xuic_uset_t* set, size_t index, uint64_t* start, uint64_t* end);

/** Complement within [start, end]. */
xuic_status_t xuic_uset_complement(xuic_uset_t* set, uint64_t start, uint64_t end);

/** Intersect with another set. */
xuic_status_t xuic_uset_intersect(xuic_uset_t* set, const xuic_uset_t* other);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_USET_H */
