#include "tac.h"
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "diag.h"

static char *fmt(const char *format, ...) {
    va_list args;
    va_start(args, format);
    va_list copy;
    va_copy(copy, args);
    int n = vsnprintf(NULL, 0, format, copy);
    va_end(copy);
    if (n < 0) { va_end(args); return NULL; }
    char *s = (char *)malloc((size_t)n + 1);
    if (s) vsnprintf(s, (size_t)n + 1, format, args);
    va_end(args);
    return s;
}

static char *dupstr(const char *s) { return s ? strdup(s) : NULL; }

void tac_init(TACProgram *p) {
    if (!p) return;
    memset(p, 0, sizeof(*p));
}

static void emit(TACProgram *p, const char *op, const char *a1,
                 const char *a2, const char *res) {
    TACInstruction *i = (TACInstruction *)calloc(1, sizeof(*i));
    if (!i) { fprintf(stderr, "TAC: out of memory.\n"); exit(EXIT_FAILURE); }
    i->op = dupstr(op); i->arg1 = dupstr(a1); i->arg2 = dupstr(a2); i->result = dupstr(res);
    if (!i->op || (a1 && !i->arg1) || (a2 && !i->arg2) || (res && !i->result)) {
        fprintf(stderr, "TAC: out of memory.\n"); exit(EXIT_FAILURE);
    }
    if (p->tail) p->tail->next = i; else p->head = i;
    p->tail = i;
}

static char *new_temp(TACProgram *p) { return fmt("t%d", ++p->next_temp); }
static char *new_label(TACProgram *p) { return fmt("L%d", p->next_label++); }
static char *var_name(int id) { return id > 0 ? fmt("v%d", id) : NULL; }

static const char *type_name(ValueType type) {
    switch (type) {
        case TYPE_INT: return "int";
        case TYPE_LONG: return "long";
        case TYPE_BOOL: return "bool";
        case TYPE_STRING: return "string";
        default: return "unknown";
    }
}

static void register_symbol(TACProgram *p, const ASTNode *decl) {
    if (!decl || decl->symbol_id <= 0 || !decl->left) return;
    for (TACSymbol *s = p->symbols; s; s = s->next)
        if (s->symbol_id == decl->symbol_id) return;
    TACSymbol *s = (TACSymbol *)calloc(1, sizeof(*s));
    if (!s) { fprintf(stderr, "TAC: out of memory.\n"); exit(EXIT_FAILURE); }
    s->symbol_id = decl->symbol_id;
    s->source_name = dupstr(decl->left->op_or_name);
    s->type = decl->inferred_type;
    if (p->symbols_tail) p->symbols_tail->next = s; else p->symbols = s;
    p->symbols_tail = s;
}

static char *escape_string(const char *s) {
    if (!s) return dupstr("\"\"");
    size_t cap = strlen(s) * 2 + 3, n = 0;
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    out[n++] = '"';
    for (const unsigned char *p = (const unsigned char *)s; *p; ++p) {
        if (*p == '\\' || *p == '"') { out[n++] = '\\'; out[n++] = (char)*p; }
        else if (*p == '\n') { out[n++] = '\\'; out[n++] = 'n'; }
        else if (*p == '\t') { out[n++] = '\\'; out[n++] = 't'; }
        else if (*p == '\r') { out[n++] = '\\'; out[n++] = 'r'; }
        else out[n++] = (char)*p;
    }
    out[n++] = '"'; out[n] = '\0';
    return out;
}

static char *gen_expr(ASTNode *n, TACProgram *p);
static void gen_stmt(ASTNode *n, TACProgram *p);

static char *gen_expr(ASTNode *n, TACProgram *p) {
    if (!n) return NULL;
    switch (n->type) {
        case NODE_ID:
            return var_name(n->symbol_id);
        case NODE_NUM:
            return fmt("%d", n->int_val);
        case NODE_BOOL:
            return fmt("%d", n->int_val ? 1 : 0);
        case NODE_STRING_LITERAL:
            return escape_string(n->str_val);
        case NODE_BIN_OP: {
            char *left = gen_expr(n->left, p);
            char *right = gen_expr(n->right, p);
            char *temp = new_temp(p);
            if (!left || !right || !temp) {
                if (!p->error_count) {
                     diag_add("TAC", n->line, "cannot generate operands of '%s'", n->op_or_name ? n->op_or_name : "?");
                      ++p->error_count;
                    }
                free(left); free(right); free(temp); return NULL;
            }
            emit(p, n->op_or_name ? n->op_or_name : "?", left, right, temp);
            p->tail->result_type = n->inferred_type;
            free(left); free(right);
            return temp;
        }
        default:
            fprintf(stderr, "TAC error at %d:%d: invalid expression node.\n", n->line, n->column);
            diag_add("TAC", n->line, "invalid expression node %d", (int)n->type);
            ++p->error_count;
            return NULL;
    }
}

static void gen_stmt_list(ASTNode *list, TACProgram *p) {
    for (ASTNode *entry = list; entry; entry = entry->next) {
        if (entry->type == NODE_STMT_LIST) gen_stmt(entry->left, p);
        else gen_stmt(entry, p);
    }
}

static void gen_stmt(ASTNode *n, TACProgram *p) {
    if (!n) return;
    switch (n->type) {
        case NODE_PROGRAM:
        case NODE_STMT_LIST:
            gen_stmt_list(n->left, p); break;
        case NODE_BLOCK:
            gen_stmt_list(n->left, p); break;
        case NODE_DECL:
            register_symbol(p, n);
            if (n->right) {
                char *value = gen_expr(n->right, p);
                char *dest = var_name(n->symbol_id);
                if (value && dest) { emit(p, "=", value, NULL, dest); p->tail->result_type = n->inferred_type; }
                free(value); free(dest);
            }
            break;
        case NODE_ASSIGN: {
            char *value = gen_expr(n->left, p);
            char *dest = var_name(n->symbol_id);
            if (value && dest) { emit(p, "=", value, NULL, dest); p->tail->result_type = n->inferred_type; }
            free(value); free(dest);
            break;
        }
        case NODE_PRINT: {
            char *value = gen_expr(n->left, p);
            if (value) emit(p, "print", value, NULL, NULL);
            free(value); break;
        }
        case NODE_IF: {
            char *cond = gen_expr(n->cond, p);
            char *else_label = new_label(p);
            char *end_label = n->else_stmt ? new_label(p) : NULL;
            if (cond && else_label) emit(p, "ifFalse", cond, NULL, else_label);
            free(cond);
            gen_stmt(n->left, p);
            if (n->else_stmt) {
                emit(p, "goto", NULL, NULL, end_label);
                emit(p, "label", NULL, NULL, else_label);
                gen_stmt(n->else_stmt, p);
                emit(p, "label", NULL, NULL, end_label);
            } else emit(p, "label", NULL, NULL, else_label);
            free(else_label); free(end_label); break;
        }
        case NODE_DO_WHILE: {
            char *begin = new_label(p), *end = new_label(p);
            emit(p, "label", NULL, NULL, begin);
            gen_stmt(n->left, p);
            char *cond = gen_expr(n->cond, p);
            if (cond) emit(p, "if", cond, NULL, begin);
            emit(p, "label", NULL, NULL, end);
            free(begin); free(end); free(cond); break;
        }
        case NODE_FOR: {
            gen_stmt(n->left, p);
            char *begin = new_label(p), *end = new_label(p);
            emit(p, "label", NULL, NULL, begin);
            char *cond = gen_expr(n->cond, p);
            if (cond) emit(p, "ifFalse", cond, NULL, end);
            free(cond);
            gen_stmt(n->right, p);
            gen_stmt(n->step, p);
            emit(p, "goto", NULL, NULL, begin);
            emit(p, "label", NULL, NULL, end);
            free(begin); free(end); break;
        }
        default:
            fprintf(stderr, "TAC error at %d:%d: unsupported statement node %d.\n",
                    n->line, n->column, (int)n->type);
            diag_add("TAC", n->line, "unsupported statement node %d", (int)n->type);
            ++p->error_count;
            break;
    }
}

int tac_generate(ASTNode *root, TACProgram *p) {
    if (!root || !p) return 0;
    tac_init(p);
    gen_stmt(root, p);
    return p->error_count == 0;
}

void tac_print(const TACProgram *p, FILE *out) {
    if (!p || !out) return;
    for (const TACInstruction *i = p->head; i; i = i->next) {
        if (!strcmp(i->op, "label")) fprintf(out, "%s:\n", i->result ? i->result : "L?");
        else if (!strcmp(i->op, "goto")) fprintf(out, "  goto %s\n", i->result ? i->result : "L?");
        else if (!strcmp(i->op, "ifFalse")) fprintf(out, "  ifFalse %s goto %s\n", i->arg1 ? i->arg1 : "?", i->result ? i->result : "L?");
        else if (!strcmp(i->op, "if")) fprintf(out, "  if %s goto %s\n", i->arg1 ? i->arg1 : "?", i->result ? i->result : "L?");
        else if (!strcmp(i->op, "print")) fprintf(out, "  print %s\n", i->arg1 ? i->arg1 : "?");
        else if (!strcmp(i->op, "=")) fprintf(out, "  %s = %s\n", i->result ? i->result : "?", i->arg1 ? i->arg1 : "?");
        else fprintf(out, "  %s = %s %s %s\n", i->result ? i->result : "?", i->arg1 ? i->arg1 : "?", i->op, i->arg2 ? i->arg2 : "?");
    }
}

int tac_export(const TACProgram *p, const char *path) {
    if (!p || !path) return 0;
    FILE *f = fopen(path, "w");
    if (!f) { perror("Cannot create TAC file"); return 0; }
    fprintf(f, "# Three-Address Code (TAC) - Quadruple-based\n");
    fprintf(f, "# Internal variable IDs and types (same-name variables have distinct IDs):\n");
    for (const TACSymbol *s = p->symbols; s; s = s->next)
        fprintf(f, "# v%d : %s (%s)\n", s->symbol_id,
                s->source_name ? s->source_name : "<unnamed>", type_name(s->type));
    fprintf(f, "# Quadruple convention: (op, arg1, arg2, result); result types are retained internally.\n");
    tac_print(p, f);
    int ok = fclose(f) == 0;
    return ok;
}

void tac_free(TACProgram *p) {
    if (!p) return;
    TACInstruction *i = p->head;
    while (i) {
        TACInstruction *next = i->next;
        free(i->op); free(i->arg1); free(i->arg2); free(i->result); free(i);
        i = next;
    }
    TACSymbol *s = p->symbols;
    while (s) { TACSymbol *next = s->next; free(s->source_name); free(s); s = next; }
    memset(p, 0, sizeof(*p));
}

static const char *json_op_name(const char *op) {
    static const char *const map[][2] = {
        {"=", "ASSIGN"}, {"+", "ADD"}, {"-", "SUB"}, {"*", "MUL"}, {"/", "DIV"}, {"%", "MOD"},
        {"<", "LT"}, {"<=", "LE"}, {">", "GT"}, {">=", "GE"}, {"==", "EQ"}, {"!=", "NE"},
        {"label", "LABEL"}, {"goto", "GOTO"}, {"if", "IF"}, {"ifFalse", "IFFALSE"}, {"print", "PRINT"}};
    for (size_t k = 0; k < sizeof(map) / sizeof(map[0]); ++k)
        if (op && !strcmp(op, map[k][0])) return map[k][1];
    return op ? op : "?";
}

/* Integer literals become JSON numbers; names, labels and quoted strings become JSON strings. */
static void json_operand(FILE *out, const char *s) {
    if (!s) { fputs("null", out); return; }
    const char *p = s + (*s == '-');
    int digits = *p != '\0';
    for (const char *q = p; *q; ++q) if (*q < '0' || *q > '9') digits = 0;
    if (digits) fputs(s, out); else json_write_string(out, s);
}

void tac_write_json(const TACProgram *p, FILE *out) {
    if (!p || !p->head) { fputs("[]", out); return; }
    fputs("[", out);
    for (const TACInstruction *i = p->head; i; i = i->next) {
        fputs(i == p->head ? "\n    [" : ",\n    [", out);
        json_write_string(out, json_op_name(i->op)); fputs(", ", out);
        json_operand(out, i->arg1); fputs(", ", out);
        json_operand(out, i->arg2); fputs(", ", out);
        json_operand(out, i->result); fputs("]", out);
    }
    fputs("\n  ]", out);
}