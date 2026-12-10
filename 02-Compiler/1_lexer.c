#include "1_lexer.h"
#include "..\00-Common\util.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static Token *new_token(Vec *out, TokenKind kind, int line) {
    Token *t = xcalloc(1, sizeof(Token));
    t->kind = kind;
    t->line = line;
    vec_push(out, t);
    return t;
}

static TokenKind keyword_kind(const char *s) {
    if (strcmp(s, "int") == 0)    return TK_INT;
    if (strcmp(s, "return") == 0) return TK_RETURN;
    if (strcmp(s, "if") == 0)     return TK_IF;
    if (strcmp(s, "else") == 0)   return TK_ELSE;
    if (strcmp(s, "while") == 0)  return TK_WHILE;
    return TK_IDENT;
}

Vec lex(const char *src) {
    Vec out;
    vec_init(&out);
    const char *p = src;
    int line = 1;

    while (*p) {
        if (*p == '\n') { line++; p++; continue; }
        if (isspace((unsigned char)*p)) { p++; continue; }

        /* number */
        if (isdigit((unsigned char)*p)) {
            Token *t = new_token(&out, TK_NUM, line);
            char *end;
            t->value = (int)strtol(p, &end, 10);
            p = end;
            continue;
        }

        /* identifier or keyword */
        if (isalpha((unsigned char)*p) || *p == '_') {
            const char *start = p;
            while (isalnum((unsigned char)*p) || *p == '_') p++;
            size_t n = (size_t)(p - start);
            char *word = xmalloc(n + 1);
            memcpy(word, start, n);
            word[n] = '\0';

            TokenKind k = keyword_kind(word);
            Token *t = new_token(&out, k, line);
            if (k == TK_IDENT) t->text = word;
            else free(word);
            continue;
        }

        /* two-character operators */
        if (p[0] == '=' && p[1] == '=') { new_token(&out, TK_EQ, line); p += 2; continue; }
        if (p[0] == '!' && p[1] == '=') { new_token(&out, TK_NE, line); p += 2; continue; }
        if (p[0] == '<' && p[1] == '=') { new_token(&out, TK_LE, line); p += 2; continue; }
        if (p[0] == '>' && p[1] == '=') { new_token(&out, TK_GE, line); p += 2; continue; }

        /* single-character tokens */
        TokenKind k;
        switch (*p) {
            case '(': k = TK_LPAREN; break;
            case ')': k = TK_RPAREN; break;
            case '{': k = TK_LBRACE; break;
            case '}': k = TK_RBRACE; break;
            case ';': k = TK_SEMI;   break;
            case ',': k = TK_COMMA;  break;
            case '=': k = TK_ASSIGN; break;
            case '+': k = TK_PLUS;   break;
            case '-': k = TK_MINUS;  break;
            case '*': k = TK_STAR;   break;
            case '/': k = TK_SLASH;  break;
            case '<': k = TK_LT;     break;
            case '>': k = TK_GT;     break;
            case '!': k = TK_NOT;    break;
            default:
                die("line %d: unexpected character '%c'", line, *p);
                return out; /* not reached */
        }
        new_token(&out, k, line);
        p++;
    }

    new_token(&out, TK_EOF, line);
    return out;
}

const char *token_name(TokenKind k) {
    switch (k) {
        case TK_EOF:    return "EOF";
        case TK_NUM:    return "NUM";
        case TK_IDENT:  return "IDENT";
        case TK_INT:    return "INT";
        case TK_RETURN: return "RETURN";
        case TK_IF:     return "IF";
        case TK_ELSE:   return "ELSE";
        case TK_WHILE:  return "WHILE";
        case TK_LPAREN: return "(";
        case TK_RPAREN: return ")";
        case TK_LBRACE: return "{";
        case TK_RBRACE: return "}";
        case TK_SEMI:   return ";";
        case TK_COMMA:  return ",";
        case TK_ASSIGN: return "=";
        case TK_PLUS:   return "+";
        case TK_MINUS:  return "-";
        case TK_STAR:   return "*";
        case TK_SLASH:  return "/";
        case TK_LT:     return "<";
        case TK_GT:     return ">";
        case TK_LE:     return "<=";
        case TK_GE:     return ">=";
        case TK_EQ:     return "==";
        case TK_NE:     return "!=";
        case TK_NOT:    return "!";
    }
    return "?";
}

void tokens_free(Vec *tokens) {
    for (size_t i = 0; i < tokens->len; i++) {
        Token *t = tokens->data[i];
        free(t->text);
        free(t);
    }
    vec_free(tokens);
}
