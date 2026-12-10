// #include "1_lexer.h"
// #include "..\00-Common\util.h"

// #include <stdio.h>
// #include <stdlib.h>

// int main(int argc, char **argv) {
//     if (argc < 2) {
//         fprintf(stderr, "usage: mcc input.i\n");
//         return 1;
//     }

//     char *src = read_file(argv[1], NULL);
//     Vec tokens = lex(src);

//     for (size_t i = 0; i < tokens.len; i++) {
//         Token *t = tokens.data[i];
//         printf("line %-3d %s", t->line, token_name(t->kind));
//         if (t->kind == TK_NUM)   printf("  %d", t->value);
//         if (t->kind == TK_IDENT) printf("  %s", t->text);
//         printf("\n");
//     }

//     tokens_free(&tokens);
//     free(src);
//     return 0;
// }

#include "1_lexer.h"
#include "2_parser.h"
#include "..\00-Common\util.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: mcc input.i\n");
        return 1;
    }

    char *src = read_file(argv[1], NULL);
    Vec tokens = lex(src);
    Vec funcs = parse_program(&tokens);

    for (size_t i = 0; i < funcs.len; i++) ast_print(funcs.data[i], 0);

    program_free(&funcs);
    tokens_free(&tokens);
    free(src);
    return 0;
}

