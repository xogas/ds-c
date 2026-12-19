#ifndef DS_C_ALLOCATOR_H
#define DS_C_ALLOCATOR_H

#include <stddef.h>

/*
 * Custom allocator interface.
 *
 * alloc and free are required. realloc is optional; when it is nullptr the
 * library falls back to alloc + copy + free.
 *
 * alloc and realloc must return storage aligned for any type whose alignment
 * does not exceed alignof(max_align_t). Supported element types are limited
 * to that alignment. On failure realloc returns nullptr and leaves ptr
 * unchanged; on success it preserves the first min(old_size, new_size) bytes.
 */
typedef struct ds_allocator {
    /* Caller-owned context passed to callbacks; must outlive allocator. */
    void *ctx;
    /* Allocates size bytes; nullptr on failure; required; caller owns. */
    void *(*alloc)(void *ctx, size_t size);
    /* Optional; resizes ptr; nullptr falls back to alloc + copy + free. */
    void *(*realloc)(void *ctx, void *ptr, size_t old_size, size_t new_size);
    /* Releases ptr of size bytes from alloc/realloc; required. */
    void (*free)(void *ctx, void *ptr, size_t size);
} ds_allocator;

/* Returns static malloc-backed allocator; caller must not free. */
const ds_allocator *ds_allocator_default(void);

#endif /* DS_C_ALLOCATOR_H */
