#include "xuic/xuic_core.h"

#include "xuic/xuic_unorm2.h"

#include <stddef.h>
#include <string.h>

#define XUIC_MAX_SERVICES 64

typedef struct xuic_service_entry {
    xuic_service_kind_t kind;
    const char* id;
    xuic_service_factory_t factory;
} xuic_service_entry_t;

static xuic_service_entry_t s_services[XUIC_MAX_SERVICES];
static size_t s_service_count = 0;

const char* xuic_version(void) {
    return XUIC_VERSION_STRING;
}

const char* xuic_status_name(xuic_status_t status) {
    switch (status) {
        case XUIC_OK: return "ok";
        case XUIC_ERR_INVALID_ARG: return "invalid argument";
        case XUIC_ERR_BUFFER_TOO_SMALL: return "buffer too small";
        case XUIC_ERR_UNSUPPORTED: return "unsupported";
        case XUIC_ERR_NOT_FOUND: return "not found";
        case XUIC_ERR_ALLOCATION: return "allocation failed";
        case XUIC_ERR_INTERNAL: return "internal error";
        default: return "unknown";
    }
}

const char* xuic_service_kind_name(xuic_service_kind_t kind) {
    switch (kind) {
        case XUIC_SERVICE_PROPERTY: return "property";
        case XUIC_SERVICE_NORMALIZER: return "normalizer";
        case XUIC_SERVICE_CONVERTER: return "converter";
        case XUIC_SERVICE_COLLATOR: return "collator";
        case XUIC_SERVICE_BREAK_ITERATOR: return "break_iterator";
        case XUIC_SERVICE_SET: return "set";
        default: return "unknown";
    }
}

xuic_status_t xuic_register_service(
    xuic_service_kind_t kind,
    const char* id,
    xuic_service_factory_t factory
) {
    if (!id || !factory) return XUIC_ERR_INVALID_ARG;
    if ((int)kind < 0 || kind >= XUIC_SERVICE_KIND_COUNT) return XUIC_ERR_INVALID_ARG;
    for (size_t i = 0; i < s_service_count; ++i) {
        if (s_services[i].kind == kind && strcmp(s_services[i].id, id) == 0) {
            s_services[i].factory = factory; /* replace */
            return XUIC_OK;
        }
    }
    if (s_service_count >= XUIC_MAX_SERVICES) return XUIC_ERR_UNSUPPORTED;
    s_services[s_service_count].kind = kind;
    s_services[s_service_count].id = id;
    s_services[s_service_count].factory = factory;
    ++s_service_count;
    return XUIC_OK;
}

/* Built-in defaults, equivalent to ICU's singleton instances. */
static void* xuic_default_factory(
    xuic_service_kind_t kind,
    const unicodoid_system_t* system,
    const void* options,
    xuic_status_t* status
) {
    switch (kind) {
        case XUIC_SERVICE_NORMALIZER: {
            const xuic_unorm2_options_t* opts = (const xuic_unorm2_options_t*)options;
            if (!opts) {
                *status = XUIC_ERR_INVALID_ARG;
                return NULL;
            }
            return xuic_unorm2_open(system, opts->form, status);
        }
        case XUIC_SERVICE_PROPERTY:
            /* The property API is stateless: the handle is the system. */
            *status = XUIC_OK;
            return (void*)system;
        default:
            *status = XUIC_ERR_UNSUPPORTED;
            return NULL;
    }
}

void* xuic_open_service(
    xuic_service_kind_t kind,
    const char* id,
    const unicodoid_system_t* system,
    const void* options,
    xuic_status_t* status
) {
    if (!status || !system) return NULL;
    *status = XUIC_OK;
    if ((int)kind < 0 || kind >= XUIC_SERVICE_KIND_COUNT) {
        *status = XUIC_ERR_INVALID_ARG;
        return NULL;
    }
    if (id) {
        for (size_t i = 0; i < s_service_count; ++i) {
            if (s_services[i].kind == kind && strcmp(s_services[i].id, id) == 0) {
                return s_services[i].factory(system, options, status);
            }
        }
    }
    return xuic_default_factory(kind, system, options, status);
}

void xuic_close_service(xuic_service_kind_t kind, void* service) {
    if (!service) return;
    if (kind == XUIC_SERVICE_NORMALIZER) {
        xuic_unorm2_close((xuic_unorm2_t*)service);
    }
    /* Other families have stateless handles or their own close functions. */
}

void xuic_registry_reset(void) {
    s_service_count = 0;
}

size_t xuic_registered_count(void) {
    return s_service_count;
}
