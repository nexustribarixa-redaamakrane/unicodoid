#ifndef XUIC_UREGEX_H
#define XUIC_UREGEX_H

/** @file xuic_uregex.h  XUIC regular-expression service (ICU uregex.h counterpart). */

#include "xuic/xuic_core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xuic_uregex xuic_uregex_t;

/**
 * @brief Open a pattern.
 *
 * The current engine supports UTS #18 property escapes (`\p{...}`,
 * `\P{...}`) over a Unicodoid system's character values.  Full pattern
 * compilation is a planned extension.
 */
xuic_uregex_t* xuic_uregex_open(const char* pattern, xuic_status_t* status);

/** Release a pattern. */
void xuic_uregex_close(xuic_uregex_t* regex);

/** Pattern text. */
const char* xuic_uregex_pattern(const xuic_uregex_t* regex);

/**
 * @brief Test one character value against the pattern.
 *
 * The value is mapped through the system's Unicode profile.  Values outside
 * the profile yield XUIC_ERR_NOT_FOUND.
 */
bool xuic_uregex_matches(
    const xuic_uregex_t* regex,
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UREGEX_H */
