#ifndef PP_H
#define PP_H

/* Preprocess the file at `path`. Returns a malloc'd string. Caller frees. */
char *pp_run(const char *path);

#endif
