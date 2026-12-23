#ifndef DS_C_STATUS_H
#define DS_C_STATUS_H

/*
 * Shared status codes for ds and adt. Codes describe failures that can arise
 * across containers or layers; structure-specific results use the container's
 * own return values.
 */
typedef enum ds_status {
    /* Operation succeeded. */
    DS_OK = 0,
    /* Allocation failed; caller state is unchanged. */
    DS_ERR_NOMEM,
    /* Requested size exceeds max addressable capacity. */
    DS_ERR_OVERFLOW,
} ds_status;

#endif /* DS_C_STATUS_H */
