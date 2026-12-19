#include <stddef.h>
#include <stdlib.h>

#include "ds-c/allocator.h"

static void *default_alloc(void *ctx, size_t size) {
    (void)ctx;
    return malloc(size);
}

static void *default_realloc(void *ctx, void *ptr, size_t old_size, size_t new_size) {
    (void)ctx;
    (void)old_size;
    return realloc(ptr, new_size);
}

static void default_free(void *ctx, void *ptr, size_t size) {
    (void)ctx;
    (void)size;
    free(ptr);
}

static const ds_allocator default_allocator = {
    .ctx = nullptr,
    .alloc = default_alloc,
    .realloc = default_realloc,
    .free = default_free,
};

const ds_allocator *ds_allocator_default(void) {
    return &default_allocator;
}
