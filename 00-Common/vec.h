#ifndef VEC_H
#define VEC_H

#include <stddef.h>

/* ---------- Vec: dynamic array of void* ---------- */
typedef struct {
    void **data;
    size_t len;
    size_t cap;
} Vec;

void  vec_init(Vec *v);
void  vec_push(Vec *v, void *item);
void *vec_get(const Vec *v, size_t i);
void *vec_pop(Vec *v);
void  vec_free(Vec *v);   /* frees the array only, not the items */

/* ---------- StrBuf: growable string ---------- */
typedef struct {
    char  *data;
    size_t len;
    size_t cap;
} StrBuf;

void  sb_init(StrBuf *sb);
void  sb_putc(StrBuf *sb, char c);
void  sb_append(StrBuf *sb, const char *s);
void  sb_append_n(StrBuf *sb, const char *s, size_t n);
void  sb_printf(StrBuf *sb, const char *fmt, ...);
char *sb_take(StrBuf *sb);   /* returns the string; caller frees; sb reset */
void  sb_free(StrBuf *sb);

#endif
