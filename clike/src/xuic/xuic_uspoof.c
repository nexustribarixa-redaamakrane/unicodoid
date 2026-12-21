#include "xuic/xuic_uspoof.h"

#include "unicodoid/unicodoid_alloc.h"
#include "unicodoid/uts/uts39_security.h"

struct xuic_uspoof {
    int reserved;
};

xuic_uspoof_t* xuic_uspoof_open(xuic_status_t* status) {
    xuic_uspoof_t* checker = (xuic_uspoof_t*)unicodoid_malloc(sizeof *checker);
    if (!checker) { if (status) *status = XUIC_ERR_ALLOCATION; return NULL; }
    checker->reserved = 0;
    if (status) *status = XUIC_OK;
    return checker;
}

void xuic_uspoof_close(xuic_uspoof_t* checker) {
    unicodoid_free(checker);
}

size_t xuic_uspoof_skeleton(
    const xuic_uspoof_t* checker,
    const uint32_t* cps, size_t length,
    uint32_t* out, size_t cap
) {
    (void)checker;
    if (!cps && length > 0) return 0;
    return unicodoid_uts39_skeleton(cps, length, out, cap);
}

bool xuic_uspoof_are_confusable(
    const xuic_uspoof_t* checker,
    const uint32_t* a, size_t a_len,
    const uint32_t* b, size_t b_len
) {
    (void)checker;
    return unicodoid_uts39_are_confusable(a, a_len, b, b_len);
}
