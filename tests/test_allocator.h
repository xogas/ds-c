#ifndef DS_C_TEST_ALLOCATOR_H
#define DS_C_TEST_ALLOCATOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/allocator.h"

/* Allocation counters and failure switches; zero-initialize before use. */
typedef struct track_state {
    size_t allocs;
    size_t reallocs;
    size_t frees;
    size_t live_bytes;
    bool fail_alloc;
    bool fail_realloc;
} track_state;

typedef struct track_hdr {
    max_align_t align;
    size_t size;
} track_hdr;

/* Allocates size bytes tracked by non-null ctx; nullptr on failure;
 * caller owns the returned block. */
static inline void *track_alloc(void *ctx, size_t size) {
    track_state *st = ctx;
    if (st->fail_alloc) {
        return nullptr;
    }
    if (size > SIZE_MAX - sizeof(track_hdr)) {
        return nullptr;
    }
    track_hdr *hdr = malloc(sizeof(*hdr) + size);
    if (hdr == nullptr) {
        return nullptr;
    }
    hdr->size = size;
    st->allocs++;
    st->live_bytes += size;
    return hdr + 1;
}

/* Resizes a block from track_alloc (null ptr allocates); ignores old_size;
 * nullptr on failure keeps old block; caller owns returned block. */
static inline void *track_realloc(void *ctx, void *ptr, size_t old_size, size_t new_size) {
    track_state *st = ctx;
    (void)old_size;
    if (st->fail_realloc) {
        return nullptr;
    }
    if (new_size > SIZE_MAX - sizeof(track_hdr)) {
        return nullptr;
    }
    if (ptr == nullptr) {
        return track_alloc(ctx, new_size);
    }
    track_hdr *old_hdr = (track_hdr *)ptr - 1;
    size_t prev_size = old_hdr->size;
    track_hdr *new_hdr = realloc(old_hdr, sizeof(*new_hdr) + new_size);
    if (new_hdr == nullptr) {
        return nullptr;
    }
    new_hdr->size = new_size;
    st->reallocs++;
    st->live_bytes = st->live_bytes - prev_size + new_size;
    return new_hdr + 1;
}

/* Releases a tracked block; nullptr is a no-op; size is ignored. */
static inline void track_free(void *ctx, void *ptr, size_t size) {
    track_state *st = ctx;
    (void)size;
    if (ptr == nullptr) {
        return;
    }
    track_hdr *hdr = (track_hdr *)ptr - 1;
    st->live_bytes -= hdr->size;
    st->frees++;
    free(hdr);
}

/* Returns allocator using caller-owned st (must outlive it);
 * with_realloc=false leaves the realloc callback null. */
static inline ds_allocator make_tracker(track_state *st, bool with_realloc) {
    ds_allocator alloc = {
        .ctx = st,
        .alloc = track_alloc,
        .realloc = with_realloc ? track_realloc : nullptr,
        .free = track_free,
    };
    return alloc;
}

#endif /* DS_C_TEST_ALLOCATOR_H */
