#ifndef AST_H
#define AST_H

#include "1_lexer.h"
#include "..\00-Common\util.h"

typedef enum {
    ND_NUM,      /* value */
    ND_VAR,      /* name */
    ND_BINOP,    /* op, lhs, rhs */
    ND_UNARY,    /* op, lhs */
    ND_ASSIGN,   /* lhs (variable), rhs (value) */
    ND_CALL,     /* name, list = arguments */
    ND_RETURN,   /* lhs = value */
    ND_IF,       /* cond, then, els (may be NULL) */
    ND_WHILE,    /* cond, then = body */
    ND_BLOCK,    /* list = statements */
    ND_DECL,     /* name, init (may be NULL) */
    ND_EXPR,     /* lhs = expression statement */
    ND_FUNC      /* name, params (char*), then = body block */
} NodeKind;

typedef struct Node Node;

struct Node {
    NodeKind kind;
    int line;

    int value;          /* ND_NUM */
    char *name;         /* ND_VAR, ND_CALL, ND_DECL, ND_FUNC */
    TokenKind op;       /* ND_BINOP, ND_UNARY */

    Node *lhs, *rhs;
    Node *cond, *then, *els;
    Node *init;

    Vec list;           /* block statements or call arguments (Node*) */
    Vec params;         /* function parameter names (char*) */
};

#endif
