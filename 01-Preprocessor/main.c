#include "pp.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    const char *in = NULL;
    const char *out = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0) {
            if (i + 1 >= argc) die("-o needs a filename");
            out = argv[++i];
        } else if (!in) {
            in = argv[i];
        } else {
            die("unexpected argument '%s'", argv[i]);
        }
    }

    if (!in) {
        fprintf(stderr, "usage: mpp input.c [-o output.i]\n");
        return 1;
    }

    char *result = pp_run(in);

    if (out) write_file(out, result, strlen(result));
    else     fputs(result, stdout);

    free(result);
    return 0;
}
