#ifndef LEXER_H
#define LEXER_H

#include "..\00-Common\vec.h"

typedef enum {
    TK_EOF,
    TK_NUM,
    TK_IDENT,

    /* keywords */
    TK_INT, TK_RETURN, TK_IF, TK_ELSE, TK_WHILE,

    /* punctuation */
    TK_LPAREN, TK_RPAREN, TK_LBRACE, TK_RBRACE, TK_SEMI, TK_COMMA,

    /* operators */
    TK_ASSIGN, TK_PLUS, TK_MINUS, TK_STAR, TK_SLASH,
    TK_LT, TK_GT, TK_LE, TK_GE, TK_EQ, TK_NE, TK_NOT
} TokenKind;

typedef struct {
    TokenKind kind;
    char *text;     /* identifier name (or NULL for other tokens) */
    int   value;    /* number value for TK_NUM */
    int   line;
} Token;

/* Convert source text to a Vec of Token*. Last token is always TK_EOF. */
Vec lex(const char *src);

const char *token_name(TokenKind k);
void tokens_free(Vec *tokens);

#endif
