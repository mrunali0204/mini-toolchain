#ifndef PARSER_H
#define PARSER_H

#include "3_ast.h"

/* Returns a Vec of Node* (each is an ND_FUNC). */
Vec parse_program(Vec *tokens);

void ast_print(const Node *n, int indent);
void ast_free(Node *n);
void program_free(Vec *funcs);

#endif
