#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>

/* Print "error: ..." to stderr and exit(1). */
void die(const char *fmt, ...);

/* Print "warning: ..." to stderr. */
void warn(const char *fmt, ...);

/* malloc/realloc/strdup that never return NULL (they die instead). */
void *xmalloc(size_t size);
void *xcalloc(size_t n, size_t size);
void *xrealloc(void *ptr, size_t size);
char *xstrdup(const char *s);

/* Read a whole file into a NUL-terminated buffer. Caller frees. */
char *read_file(const char *path, size_t *out_len);

/* Write a buffer to a file. Dies on failure. */
void write_file(const char *path, const void *data, size_t len);

#endif
