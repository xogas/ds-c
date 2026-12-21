#include <stddef.h>
#include <stdio.h>

#include "ds-c/status.h"
#include "ds-c/string.h"
#include "ds-c/string_view.h"

static int finish(ds_string *s, int code) {
    ds_string_free(s);
    return code;
}

int main(void) {
    ds_string s;
    ds_string_init(&s, nullptr);

    if (ds_string_assign(&s, "hello", 5) != DS_OK) {
        return finish(&s, 1);
    }
    if (ds_string_append(&s, ", ", 2) != DS_OK) {
        return finish(&s, 1);
    }
    if (ds_string_append(&s, "binary-safe \0 world", 19) != DS_OK) {
        return finish(&s, 1);
    }
    if (ds_string_insert(&s, 5, " big", 4) != DS_OK) {
        return finish(&s, 1);
    }
    ds_string_truncate(&s, 7);

    printf("len=%zu cap=%zu:", ds_string_len(&s), ds_string_cap(&s));
    for (size_t i = 0; i < ds_string_len(&s); i++) {
        unsigned char c = (unsigned char)*ds_string_cat(&s, i);
        printf(" %02x", c);
    }
    printf("\n");

    char bang = '!';
    if (ds_string_append(&s, &bang, 1) != DS_OK) {
        return finish(&s, 1);
    }

    ds_string_view v = ds_string_view_of(&s);
    ds_string_view head = ds_string_view_slice(v, 0, 9);
    printf(
        "front=%d starts=%d ends=%d\n",
        head.data[0] == 'h',
        ds_string_view_starts_with(v, ds_string_view_from_cstr("hello")),
        ds_string_view_ends_with(v, ds_string_view_from_cstr("!"))
    );

    return finish(&s, 0);
}
