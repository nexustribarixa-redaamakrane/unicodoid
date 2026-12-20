#ifndef XUIC_URES_H
#define XUIC_URES_H

/** @file xuic_ures.h  XUIC resource bundle service (ICU ures.h counterpart). */

#include "xuic/xuic_core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xuic_ures xuic_ures_t;

/** Resource value kinds. */
typedef enum xuic_ures_type {
    XUIC_URES_NONE = 0,
    XUIC_URES_STRING,
    XUIC_URES_INT
} xuic_ures_type_t;

/** Create an empty bundle. */
xuic_ures_t* xuic_ures_open(xuic_status_t* status);

/** Release a bundle. */
void xuic_ures_close(xuic_ures_t* bundle);

/** Set a string entry (the string is copied). */
xuic_status_t xuic_ures_put_string(xuic_ures_t* bundle, const char* key, const char* value);

/** Set an integer entry. */
xuic_status_t xuic_ures_put_int(xuic_ures_t* bundle, const char* key, int64_t value);

/** Kind of an entry (XUIC_URES_NONE when absent). */
xuic_ures_type_t xuic_ures_type(const xuic_ures_t* bundle, const char* key);

/** String entry, or @p fallback when absent or not a string. */
const char* xuic_ures_get_string(const xuic_ures_t* bundle, const char* key, const char* fallback);

/** Integer entry; false when absent or not an integer. */
bool xuic_ures_get_int(const xuic_ures_t* bundle, const char* key, int64_t* out);

/** Number of entries. */
size_t xuic_ures_count(const xuic_ures_t* bundle);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_URES_H */
