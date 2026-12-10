#include "pp.h"
#include "util.h"
#include "vec.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_INCLUDE_DEPTH 16
#define MAX_COND_DEPTH    64

/* ---------- macro table ---------- */

typedef struct {
    char *name;
    char *value;
} Macro;

static Vec macros;   /* Vec of Macro* */

static Macro *macro_find(const char *name) {
    for (size_t i = 0; i < macros.len; i++) {
        Macro *m = macros.data[i];
        if (strcmp(m->name, name) == 0) return m;
    }
    return NULL;
}

static void macro_define(const char *name, const char *value) {
    Macro *m = macro_find(name);
    if (m) {
        free(m->value);
        m->value = xstrdup(value);
        return;
    }
    m = xmalloc(sizeof(Macro));
    m->name = xstrdup(name);
    m->value = xstrdup(value);
    vec_push(&macros, m);
}

static void macro_undef(const char *name) {
    for (size_t i = 0; i < macros.len; i++) {
        Macro *m = macros.data[i];
        if (strcmp(m->name, name) == 0) {
            free(m->name);
            free(m->value);
            free(m);
            macros.data[i] = macros.data[macros.len - 1];
            macros.len--;
            return;
        }
    }
}

/* ---------- step 1: strip comments ---------- */
/* Keeps newlines so line structure is preserved. */

static char *strip_comments(const char *src) {
    StrBuf out;
    sb_init(&out);
    const char *p = src;

    while (*p) {
        if (*p == '"' || *p == '\'') {              /* string / char literal */
            char quote = *p;
            sb_putc(&out, *p++);
            while (*p && *p != quote) {
                if (*p == '\\' && p[1]) sb_putc(&out, *p++);
                sb_putc(&out, *p++);
            }
            if (*p) sb_putc(&out, *p++);
        } else if (p[0] == '/' && p[1] == '/') {    /* line comment */
            while (*p && *p != '\n') p++;
        } else if (p[0] == '/' && p[1] == '*') {    /* block comment */
            p += 2;
            while (*p && !(p[0] == '*' && p[1] == '/')) {
                if (*p == '\n') sb_putc(&out, '\n');
                p++;
            }
            if (*p) p += 2;
            sb_putc(&out, ' ');
        } else {
            sb_putc(&out, *p++);
        }
    }
    return sb_take(&out);
}

/* ---------- step 2: expand macros in one line ---------- */

static void expand_line(const char *line, StrBuf *out) {
    const char *p = line;

    while (*p) {
        if (*p == '"' || *p == '\'') {              /* copy literals untouched */
            char quote = *p;
            sb_putc(out, *p++);
            while (*p && *p != quote) {
                if (*p == '\\' && p[1]) sb_putc(out, *p++);
                sb_putc(out, *p++);
            }
            if (*p) sb_putc(out, *p++);
        } else if (isalpha((unsigned char)*p) || *p == '_') {
            const char *start = p;
            while (isalnum((unsigned char)*p) || *p == '_') p++;
            size_t n = (size_t)(p - start);

            char *word = xmalloc(n + 1);
            memcpy(word, start, n);
            word[n] = '\0';

            Macro *m = macro_find(word);
            if (m) sb_append(out, m->value);
            else   sb_append_n(out, start, n);
            free(word);
        } else {
            sb_putc(out, *p++);
        }
    }
}

/* ---------- step 3: process directives ---------- */

static char *skip_ws(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    return s;
}

/* Copies an identifier from *s into buf, advances *s. */
static void read_ident(char **s, char *buf, size_t bufsize) {
    char *p = skip_ws(*s);
    size_t n = 0;
    while ((isalnum((unsigned char)*p) || *p == '_') && n + 1 < bufsize) {
        buf[n++] = *p++;
    }
    buf[n] = '\0';
    *s = p;
}

static void trim_end(char *s) {
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
}

static char *dir_of(const char *path) {
    const char *slash = strrchr(path, '/');
    const char *bslash = strrchr(path, '\\');
    if (bslash && (!slash || bslash > slash)) slash = bslash;
    if (!slash) return xstrdup("");
    size_t n = (size_t)(slash - path) + 1;
    char *d = xmalloc(n + 1);
    memcpy(d, path, n);
    d[n] = '\0';
    return d;
}

static void process_file(const char *path, StrBuf *out, int depth) {
    if (depth > MAX_INCLUDE_DEPTH) die("#include nested too deeply at '%s'", path);

    char *raw = read_file(path, NULL);
    char *src = strip_comments(raw);
    free(raw);

    char *base_dir = dir_of(path);

    /* cond_active[i]: is the block at nesting level i currently emitting?
       cond_taken[i]:  has any branch of this #if group been taken yet? */
    int cond_active[MAX_COND_DEPTH];
    int cond_taken[MAX_COND_DEPTH];
    int cond_depth = 0;

    int lineno = 0;
    char *cursor = src;

    while (*cursor) {
        char *eol = strchr(cursor, '\n');
        size_t len = eol ? (size_t)(eol - cursor) : strlen(cursor);

        char *line = xmalloc(len + 1);
        memcpy(line, cursor, len);
        line[len] = '\0';
        cursor += len;
        if (*cursor == '\n') cursor++;
        lineno++;

        if (len > 0 && line[len - 1] == '\r') line[len - 1] = '\0';

        int active = (cond_depth == 0) || cond_active[cond_depth - 1];
        char *s = skip_ws(line);

        if (*s == '#') {
            s = skip_ws(s + 1);
            char directive[32];
            read_ident(&s, directive, sizeof directive);

            if (strcmp(directive, "ifdef") == 0 || strcmp(directive, "ifndef") == 0) {
                char name[128];
                read_ident(&s, name, sizeof name);
                int defined = macro_find(name) != NULL;
                int cond = (directive[2] == 'd') ? defined : !defined;

                if (cond_depth >= MAX_COND_DEPTH) die("%s:%d: #if nested too deeply", path, lineno);
                cond_active[cond_depth] = active && cond;
                cond_taken[cond_depth] = cond;
                cond_depth++;
            } else if (strcmp(directive, "else") == 0) {
                if (cond_depth == 0) die("%s:%d: #else without #if", path, lineno);
                int parent = (cond_depth == 1) || cond_active[cond_depth - 2];
                cond_active[cond_depth - 1] = parent && !cond_taken[cond_depth - 1];
                cond_taken[cond_depth - 1] = 1;
            } else if (strcmp(directive, "endif") == 0) {
                if (cond_depth == 0) die("%s:%d: #endif without #if", path, lineno);
                cond_depth--;
            } else if (active && strcmp(directive, "define") == 0) {
                char name[128];
                read_ident(&s, name, sizeof name);
                if (name[0] == '\0') die("%s:%d: #define needs a name", path, lineno);
                s = skip_ws(s);
                trim_end(s);
                StrBuf val;
                sb_init(&val);
                expand_line(s, &val);
                macro_define(name, val.data);
                sb_free(&val);
            } else if (active && strcmp(directive, "undef") == 0) {
                char name[128];
                read_ident(&s, name, sizeof name);
                macro_undef(name);
            } else if (active && strcmp(directive, "include") == 0) {
                s = skip_ws(s);
                if (*s != '"') die("%s:%d: only #include \"file\" is supported", path, lineno);
                s++;
                char *end = strchr(s, '"');
                if (!end) die("%s:%d: unterminated #include", path, lineno);
                *end = '\0';

                StrBuf full;
                sb_init(&full);
                sb_append(&full, base_dir);
                sb_append(&full, s);
                process_file(full.data, out, depth + 1);
                sb_free(&full);
            } else if (active) {
                die("%s:%d: unknown directive #%s", path, lineno, directive);
            }
            sb_putc(out, '\n');   /* keep line count stable */
        } else if (active) {
            expand_line(line, out);
            sb_putc(out, '\n');
        } else {
            sb_putc(out, '\n');
        }

        free(line);
    }

    if (cond_depth != 0) die("%s: missing #endif", path);

    free(base_dir);
    free(src);
}

/* ---------- public entry ---------- */

char *pp_run(const char *path) {
    vec_init(&macros);

    StrBuf out;
    sb_init(&out);
    process_file(path, &out, 0);

    for (size_t i = 0; i < macros.len; i++) {
        Macro *m = macros.data[i];
        free(m->name);
        free(m->value);
        free(m);
    }
    vec_free(&macros);

    return sb_take(&out);
}
