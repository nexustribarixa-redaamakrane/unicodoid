#ifndef XUIC_USPOOF_H
#define XUIC_USPOOF_H

/** @file xuic_uspoof.h  XUIC spoof/confusable detection (ICU uspoof.h counterpart). */

#include "xuic/xuic_core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xuic_uspoof xuic_uspoof_t;

/** Open a spoof checker. */
xuic_uspoof_t* xuic_uspoof_open(xuic_status_t* status);

/** Release a spoof checker. */
void xuic_uspoof_close(xuic_uspoof_t* checker);

/**
 * @brief UTS #39 confusable skeleton of a scalar sequence.
 *
 * @return the required number of scalars; writes when @p cap is large enough.
 */
size_t xuic_uspoof_skeleton(
    const xuic_uspoof_t* checker,
    const uint32_t* cps, size_t length,
    uint32_t* out, size_t cap);

/** True when two scalar sequences share a skeleton. */
bool xuic_uspoof_are_confusable(
    const xuic_uspoof_t* checker,
    const uint32_t* a, size_t a_len,
    const uint32_t* b, size_t b_len);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_USPOOF_H */
