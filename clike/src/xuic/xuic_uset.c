#include "xuic/xuic_uset.h"

#include "unicodoid/unicodoid_alloc.h"

#include <string.h>

typedef struct xuic_range {
    uint64_t start;
    uint64_t end;
} xuic_range_t;

struct xuic_uset {
    xuic_range_t* ranges;
    size_t count;
    size_t capacity;
};

static xuic_status_t reserve(xuic_uset_t* set, size_t needed) {
    if (needed <= set->capacity) return XUIC_OK;
    size_t capacity = set->capacity ? set->capacity * 2 : 8;
    xuic_range_t* grown;
    while (capacity < needed) capacity *= 2;
    grown = (xuic_range_t*)unicodoid_realloc(set->ranges, capacity * sizeof *grown);
    if (!grown) return XUIC_ERR_ALLOCATION;
    set->ranges = grown;
    set->capacity = capacity;
    return XUIC_OK;
}

xuic_uset_t* xuic_uset_open(xuic_status_t* status) {
    xuic_uset_t* set = (xuic_uset_t*)unicodoid_malloc(sizeof *set);
    if (!set) {
        if (status) *status = XUIC_ERR_ALLOCATION;
        return NULL;
    }
    set->ranges = NULL;
    set->count = 0;
    set->capacity = 0;
    if (status) *status = XUIC_OK;
    return set;
}

void xuic_uset_close(xuic_uset_t* set) {
    if (!set) return;
    unicodoid_free(set->ranges);
    unicodoid_free(set);
}

xuic_status_t xuic_uset_add_range(xuic_uset_t* set, uint64_t start, uint64_t end) {
    uint64_t lo, hi;
    size_t i = 0, first, merged;
    xuic_status_t st;
    if (!set || start > end) return XUIC_ERR_INVALID_ARG;
    lo = (start == 0) ? 0 : start - 1;
    hi = (end == UINT64_MAX) ? UINT64_MAX : end + 1;

    while (i < set->count && set->ranges[i].end < lo) ++i;
    first = i;
    while (i < set->count && set->ranges[i].start <= hi) {
        if (set->ranges[i].start < start) start = set->ranges[i].start;
        if (set->ranges[i].end > end) end = set->ranges[i].end;
        ++i;
    }
    merged = i - first;
    if (merged == 0) {
        st = reserve(set, set->count + 1);
        if (st != XUIC_OK) return st;
        memmove(&set->ranges[first + 1], &set->ranges[first],
                (set->count - first) * sizeof(set->ranges[0]));
        ++set->count;
        set->ranges[first].start = start;
        set->ranges[first].end = end;
    } else {
        set->ranges[first].start = start;
        set->ranges[first].end = end;
        if (merged > 1) {
            memmove(&set->ranges[first + 1], &set->ranges[first + merged],
                    (set->count - first - merged) * sizeof(set->ranges[0]));
            set->count -= merged - 1;
        }
    }
    return XUIC_OK;
}

xuic_status_t xuic_uset_add(xuic_uset_t* set, uint64_t value) {
    return xuic_uset_add_range(set, value, value);
}

xuic_status_t xuic_uset_remove_range(xuic_uset_t* set, uint64_t start, uint64_t end) {
    size_t i = 0;
    if (!set || start > end) return XUIC_ERR_INVALID_ARG;
    while (i < set->count) {
        xuic_range_t* r = &set->ranges[i];
        if (r->end < start || r->start > end) { ++i; continue; }
        if (r->start < start && r->end > end) {
            xuic_status_t st = reserve(set, set->count + 1);
            if (st != XUIC_OK) return st;
            memmove(&set->ranges[i + 2], &set->ranges[i + 1],
                    (set->count - i - 1) * sizeof(set->ranges[0]));
            set->ranges[i + 1].start = end + 1;
            set->ranges[i + 1].end = r->end;
            r->end = start - 1;
            ++set->count;
            return XUIC_OK;
        }
        if (r->start < start) { r->end = start - 1; ++i; continue; }
        if (r->end > end) { r->start = end + 1; return XUIC_OK; }
        memmove(r, r + 1, (set->count - i - 1) * sizeof(set->ranges[0]));
        --set->count;
    }
    return XUIC_OK;
}

xuic_status_t xuic_uset_remove(xuic_uset_t* set, uint64_t value) {
    return xuic_uset_remove_range(set, value, value);
}

bool xuic_uset_contains(const xuic_uset_t* set, uint64_t value) {
    size_t low = 0;
    size_t high;
    if (!set) return false;
    high = set->count;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        if (value < set->ranges[mid].start) high = mid;
        else if (value > set->ranges[mid].end) low = mid + 1;
        else return true;
    }
    return false;
}

uint64_t xuic_uset_size(const xuic_uset_t* set) {
    uint64_t total = 0;
    if (!set) return 0;
    for (size_t i = 0; i < set->count; ++i) {
        uint64_t span = set->ranges[i].end - set->ranges[i].start;
        if (span == UINT64_MAX || total > UINT64_MAX - span - 1) return 0;
        total += span + 1;
    }
    return total;
}

size_t xuic_uset_range_count(const xuic_uset_t* set) {
    return set ? set->count : 0;
}

bool xuic_uset_range_at(const xuic_uset_t* set, size_t index, uint64_t* start, uint64_t* end) {
    if (!set || index >= set->count) return false;
    if (start) *start = set->ranges[index].start;
    if (end) *end = set->ranges[index].end;
    return true;
}

xuic_status_t xuic_uset_complement(xuic_uset_t* set, uint64_t start, uint64_t end) {
    xuic_uset_t* inside = NULL;
    xuic_status_t st = XUIC_OK;
    if (!set || start > end) return XUIC_ERR_INVALID_ARG;
    inside = xuic_uset_open(&st);
    if (!inside) return st;
    st = xuic_uset_add_range(inside, start, end);
    if (st == XUIC_OK) st = xuic_uset_intersect(set, inside);
    xuic_uset_close(inside);
    if (st != XUIC_OK) return st;

    /* Rebuild as [start,end] minus the old set. */
    {
        size_t count = set->count;
        xuic_range_t* old = set->ranges;
        set->ranges = NULL;
        set->count = 0;
        set->capacity = 0;
        uint64_t cursor = start;
        for (size_t i = 0; i < count; ++i) {
            if (old[i].start > cursor) {
                st = xuic_uset_add_range(set, cursor, old[i].start - 1);
                if (st != XUIC_OK) break;
            }
            if (old[i].end >= cursor) {
                cursor = (old[i].end == UINT64_MAX) ? UINT64_MAX : old[i].end + 1;
            }
            if (cursor > end) break;
        }
        if (st == XUIC_OK && cursor <= end) st = xuic_uset_add_range(set, cursor, end);
        unicodoid_free(old);
    }
    return st;
}

xuic_status_t xuic_uset_intersect(xuic_uset_t* set, const xuic_uset_t* other) {
    xuic_uset_t* result = NULL;
    xuic_status_t st;
    size_t a, b;
    if (!set || !other) return XUIC_ERR_INVALID_ARG;
    result = xuic_uset_open(&st);
    if (!result) return st;
    a = 0;
    b = 0;
    while (a < set->count && b < other->count) {
        uint64_t start = set->ranges[a].start > other->ranges[b].start
                             ? set->ranges[a].start : other->ranges[b].start;
        uint64_t end = set->ranges[a].end < other->ranges[b].end
                           ? set->ranges[a].end : other->ranges[b].end;
        if (start <= end) {
            st = xuic_uset_add_range(result, start, end);
            if (st != XUIC_OK) { xuic_uset_close(result); return st; }
        }
        if (set->ranges[a].end < other->ranges[b].end) ++a;
        else ++b;
    }
    unicodoid_free(set->ranges);
    *set = *result;
    unicodoid_free(result);
    return XUIC_OK;
}
