#include "util.h"
#include "vec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

int main(void) {
    /* Vec test */
    Vec v;
    vec_init(&v);
    for (int i = 0; i < 100; i++) vec_push(&v, xstrdup("item"));
    assert(v.len == 100);
    for (size_t i = 0; i < v.len; i++) free(v.data[i]);
    vec_free(&v);

    /* StrBuf test */
    StrBuf sb;
    sb_init(&sb);
    sb_append(&sb, "mov eax, ");
    sb_printf(&sb, "%d", 42);
    sb_putc(&sb, '\n');
    assert(strcmp(sb.data, "mov eax, 42\n") == 0);
    printf("%s", sb.data);
    sb_free(&sb);

    printf("common library OK\n");
    return 0;
}
