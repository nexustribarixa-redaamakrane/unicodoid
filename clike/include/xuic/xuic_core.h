#ifndef XUIC_CORE_H
#define XUIC_CORE_H

/**
 * @file xuic_core.h
 * @brief XUIC core: status model, versioning and the extensible service registry.
 *
 * XUIC is the Unicodoid counterpart of ICU.  Every service is parameterized
 * by a Unicodoid encoding system, and applications may register their own
 * service factories (the "eXtensible" part).
 */

#include "unicodoid/unicodoid.h"

#ifdef __cplusplus
extern "C" {
#endif

#define XUIC_VERSION_MAJOR 0
#define XUIC_VERSION_MINOR 1
#define XUIC_VERSION_PATCH 0
#define XUIC_VERSION_STRING "0.1.0"

/** Status codes, in the spirit of ICU's UErrorCode. */
typedef enum xuic_status {
    XUIC_OK                   = 0,
    XUIC_ERR_INVALID_ARG      = -1,
    XUIC_ERR_BUFFER_TOO_SMALL = -2,
    XUIC_ERR_UNSUPPORTED     = -3,
    XUIC_ERR_NOT_FOUND       = -4,
    XUIC_ERR_ALLOCATION      = -5,
    XUIC_ERR_INTERNAL        = -6
} xuic_status_t;

/** Stable name for a status code. */
const char* xuic_status_name(xuic_status_t status);

/** XUIC version string. */
const char* xuic_version(void);

/** Service families, mirroring ICU's module families. */
typedef enum xuic_service_kind {
    XUIC_SERVICE_PROPERTY = 0,   /* ICU uchar.h  */
    XUIC_SERVICE_NORMALIZER,     /* ICU unorm2.h */
    XUIC_SERVICE_CONVERTER,      /* ICU ucnv.h   */
    XUIC_SERVICE_COLLATOR,       /* ICU ucol.h   */
    XUIC_SERVICE_BREAK_ITERATOR, /* ICU ubrk.h   */
    XUIC_SERVICE_SET,            /* ICU uset.h   */
    XUIC_SERVICE_KIND_COUNT
} xuic_service_kind_t;

/** Stable name for a service family. */
const char* xuic_service_kind_name(xuic_service_kind_t kind);

/**
 * @brief Service factory.
 *
 * @param system  Encoding system the service operates on.
 * @param options Service-specific options (may be NULL).
 * @param status  Set on failure.
 */
typedef void* (*xuic_service_factory_t)(
    const unicodoid_system_t* system,
    const void* options,
    xuic_status_t* status);

/**
 * @brief Register a factory for a service id.
 *
 * A later registration for the same (kind, id) replaces the earlier one.
 * Returns XUIC_ERR_INVALID_ARG for NULL arguments or XUIC_ERR_UNSUPPORTED
 * when the registry is full.
 */
xuic_status_t xuic_register_service(
    xuic_service_kind_t kind,
    const char* id,
    xuic_service_factory_t factory);

/**
 * @brief Open a service by id, or the built-in default of its family.
 *
 * The returned handle is owned by the caller and must be released with the
 * family's close function (or xuic_close_service when the family has none).
 */
void* xuic_open_service(
    xuic_service_kind_t kind,
    const char* id,
    const unicodoid_system_t* system,
    const void* options,
    xuic_status_t* status);

/** Release a service handle opened through the registry. */
void xuic_close_service(xuic_service_kind_t kind, void* service);

/** Remove every user registration (built-in defaults remain). */
void xuic_registry_reset(void);

/** Number of registered factories (excluding built-in defaults). */
size_t xuic_registered_count(void);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_CORE_H */
