#include "2_parser.h"
#include "..\00-Common\util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Vec *toks;
static size_t pos;

/* ---------- token helpers ---------- */

static Token *cur(void) { return toks->data[pos]; }
static int at(TokenKind k) { return cur()->kind == k; }

static int accept(TokenKind k) {
    if (!at(k)) return 0;
    if (k != TK_EOF) pos++;
    return 1;
}

static void expect(TokenKind k) {
    if (!accept(k))
        die("line %d: expected '%s' but found '%s'",
            cur()->line, token_name(k), token_name(cur()->kind));
}

static char *expect_ident(void) {
    if (!at(TK_IDENT))
        die("line %d: expected identifier but found '%s'",
            cur()->line, token_name(cur()->kind));
    return xstrdup(((Token *)toks->data[pos++])->text);
}

/* ---------- node helpers ---------- */

static Node *new_node(NodeKind kind, int line) {
    Node *n = xcalloc(1, sizeof(Node));
    n->kind = kind;
    n->line = line;
    return n;
}

static Node *new_binop(TokenKind op, Node *lhs, Node *rhs, int line) {
    Node *n = new_node(ND_BINOP, line);
    n->op = op;
    n->lhs = lhs;
    n->rhs = rhs;
    return n;
}

/* ---------- expressions ---------- */

static Node *expr(void);
static Node *stmt(void);

static Node *primary(void) {
    int line = cur()->line;

    if (at(TK_NUM)) {
        Node *n = new_node(ND_NUM, line);
        n->value = cur()->value;
        pos++;
        return n;
    }

    if (at(TK_IDENT)) {
        char *name = expect_ident();
        if (accept(TK_LPAREN)) {
            Node *n = new_node(ND_CALL, line);
            n->name = name;
            if (!at(TK_RPAREN)) {
                do { vec_push(&n->list, expr()); } while (accept(TK_COMMA));
            }
            expect(TK_RPAREN);
            return n;
        }
        Node *n = new_node(ND_VAR, line);
        n->name = name;
        return n;
    }

    if (accept(TK_LPAREN)) {
        Node *n = expr();
        expect(TK_RPAREN);
        return n;
    }

    die("line %d: unexpected '%s' in expression", line, token_name(cur()->kind));
    return NULL;
}

static Node *unary(void) {
    int line = cur()->line;
    if (accept(TK_PLUS)) return unary();
    if (at(TK_MINUS) || at(TK_NOT)) {
        Node *n = new_node(ND_UNARY, line);
        n->op = cur()->kind;
        pos++;
        n->lhs = unary();
        return n;
    }
    return primary();
}

static Node *mul(void) {
    Node *n = unary();
    for (;;) {
        int line = cur()->line;
        if (at(TK_STAR) || at(TK_SLASH)) {
            TokenKind op = cur()->kind;
            pos++;
            n = new_binop(op, n, unary(), line);
        } else return n;
    }
}

static Node *add(void) {
    Node *n = mul();
    for (;;) {
        int line = cur()->line;
        if (at(TK_PLUS) || at(TK_MINUS)) {
            TokenKind op = cur()->kind;
            pos++;
            n = new_binop(op, n, mul(), line);
        } else return n;
    }
}

static Node *relational(void) {
    Node *n = add();
    for (;;) {
        int line = cur()->line;
        if (at(TK_LT) || at(TK_LE) || at(TK_GT) || at(TK_GE)) {
            TokenKind op = cur()->kind;
            pos++;
            n = new_binop(op, n, add(), line);
        } else return n;
    }
}

static Node *equality(void) {
    Node *n = relational();
    for (;;) {
        int line = cur()->line;
        if (at(TK_EQ) || at(TK_NE)) {
            TokenKind op = cur()->kind;
            pos++;
            n = new_binop(op, n, relational(), line);
        } else return n;
    }
}

static Node *expr(void) {
    Node *n = equality();
    if (at(TK_ASSIGN)) {
        int line = cur()->line;
        if (n->kind != ND_VAR)
            die("line %d: left side of '=' must be a variable", line);
        pos++;
        Node *a = new_node(ND_ASSIGN, line);
        a->lhs = n;
        a->rhs = expr();
        return a;
    }
    return n;
}

/* ---------- statements ---------- */

static Node *block(void) {
    Node *n = new_node(ND_BLOCK, cur()->line);
    expect(TK_LBRACE);
    while (!at(TK_RBRACE) && !at(TK_EOF)) vec_push(&n->list, stmt());
    expect(TK_RBRACE);
    return n;
}

static Node *stmt(void) {
    int line = cur()->line;

    if (at(TK_LBRACE)) return block();

    if (accept(TK_RETURN)) {
        Node *n = new_node(ND_RETURN, line);
        n->lhs = expr();
        expect(TK_SEMI);
        return n;
    }

    if (accept(TK_IF)) {
        Node *n = new_node(ND_IF, line);
        expect(TK_LPAREN);
        n->cond = expr();
        expect(TK_RPAREN);
        n->then = stmt();
        if (accept(TK_ELSE)) n->els = stmt();
        return n;
    }

    if (accept(TK_WHILE)) {
        Node *n = new_node(ND_WHILE, line);
        expect(TK_LPAREN);
        n->cond = expr();
        expect(TK_RPAREN);
        n->then = stmt();
        return n;
    }

    if (accept(TK_INT)) {
        Node *n = new_node(ND_DECL, line);
        n->name = expect_ident();
        if (accept(TK_ASSIGN)) n->init = expr();
        expect(TK_SEMI);
        return n;
    }

    Node *n = new_node(ND_EXPR, line);
    n->lhs = expr();
    expect(TK_SEMI);
    return n;
}

/* ---------- functions and program ---------- */

static Node *function(void) {
    Node *f = new_node(ND_FUNC, cur()->line);
    expect(TK_INT);
    f->name = expect_ident();
    expect(TK_LPAREN);
    if (!at(TK_RPAREN)) {
        do {
            expect(TK_INT);
            vec_push(&f->params, expect_ident());
        } while (accept(TK_COMMA));
    }
    expect(TK_RPAREN);
    f->then = block();
    return f;
}

Vec parse_program(Vec *tokens) {
    toks = tokens;
    pos = 0;
    Vec funcs;
    vec_init(&funcs);
    while (!at(TK_EOF)) vec_push(&funcs, function());
    return funcs;
}

/* ---------- printing ---------- */

static void pad(int indent) {
    for (int i = 0; i < indent * 2; i++) putchar(' ');
}

void ast_print(const Node *n, int indent) {
    if (!n) return;
    pad(indent);

    switch (n->kind) {
    case ND_NUM:    printf("Num %d\n", n->value); break;
    case ND_VAR:    printf("Var %s\n", n->name); break;
    case ND_BINOP:
        printf("BinOp %s\n", token_name(n->op));
        ast_print(n->lhs, indent + 1);
        ast_print(n->rhs, indent + 1);
        break;
    case ND_UNARY:
        printf("Unary %s\n", token_name(n->op));
        ast_print(n->lhs, indent + 1);
        break;
    case ND_ASSIGN:
        printf("Assign\n");
        ast_print(n->lhs, indent + 1);
        ast_print(n->rhs, indent + 1);
        break;
    case ND_CALL:
        printf("Call %s\n", n->name);
        for (size_t i = 0; i < n->list.len; i++) ast_print(n->list.data[i], indent + 1);
        break;
    case ND_RETURN:
        printf("Return\n");
        ast_print(n->lhs, indent + 1);
        break;
    case ND_IF:
        printf("If\n");
        ast_print(n->cond, indent + 1);
        ast_print(n->then, indent + 1);
        if (n->els) {
            pad(indent);
            printf("Else\n");
            ast_print(n->els, indent + 1);
        }
        break;
    case ND_WHILE:
        printf("While\n");
        ast_print(n->cond, indent + 1);
        ast_print(n->then, indent + 1);
        break;
    case ND_BLOCK:
        printf("Block\n");
        for (size_t i = 0; i < n->list.len; i++) ast_print(n->list.data[i], indent + 1);
        break;
    case ND_DECL:
        printf("Decl %s\n", n->name);
        ast_print(n->init, indent + 1);
        break;
    case ND_EXPR:
        printf("ExprStmt\n");
        ast_print(n->lhs, indent + 1);
        break;
    case ND_FUNC:
        printf("Func %s(", n->name);
        for (size_t i = 0; i < n->params.len; i++)
            printf("%s%s", i ? ", " : "", (char *)n->params.data[i]);
        printf(")\n");
        ast_print(n->then, indent + 1);
        break;
    }
}

/* ---------- freeing ---------- */

void ast_free(Node *n) {
    if (!n) return;
    ast_free(n->lhs);
    ast_free(n->rhs);
    ast_free(n->cond);
    ast_free(n->then);
    ast_free(n->els);
    ast_free(n->init);
    for (size_t i = 0; i < n->list.len; i++) ast_free(n->list.data[i]);
    vec_free(&n->list);
    for (size_t i = 0; i < n->params.len; i++) free(n->params.data[i]);
    vec_free(&n->params);
    free(n->name);
    free(n);
}

void program_free(Vec *funcs) {
    for (size_t i = 0; i < funcs->len; i++) ast_free(funcs->data[i]);
    vec_free(funcs);
}
