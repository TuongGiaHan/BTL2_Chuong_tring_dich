#define _POSIX_C_SOURCE 200809L
#include "semantic.h"
#include "diag.h"

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>


typedef struct Symbol {
    char *name;
    ValueType type;
    int id;
    int scope_id;
    int declaration_line;
    int declaration_column;
    struct Symbol *next;
} Symbol;

typedef struct Scope {
    int id;
    struct Scope *parent;
    Symbol *symbols;
} Scope;

typedef struct ScopeRecord {
    Scope *scope;
    struct ScopeRecord *next;
} ScopeRecord;

static Scope *current_scope;
static ScopeRecord *scope_records;
static int next_scope_id;
static int next_symbol_id;
static int semantic_error_count;

static const char *type_name(ValueType type) {
    switch (type) {
        case TYPE_INT: return "int";
        case TYPE_LONG: return "long long";
        case TYPE_BOOL: return "bool";
        case TYPE_STRING: return "string";
        default: return "unknown";
    }
}

static void report_error(const ASTNode *node, const char *format, ...) {
    char message[512];
    va_list args;
    int line = node && node->line>0?node->line:1;
    int column = node && node->column>0?node->column:1;
    ++semantic_error_count;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    fprintf(stderr, "Semantic error at line %d, column %d: %s\n", line, column, message);
    diag_add("SEM", line, "%s", message);
}

static void free_symbol_list(Symbol *symbol) {
    while (symbol) {
        Symbol *next = symbol->next;
        free(symbol->name);
        free(symbol);
        symbol = next;
    }
}

static void reset_table(void) {
    ScopeRecord *record = scope_records;
    while (record) {
        ScopeRecord *next = record->next;
        free_symbol_list(record->scope->symbols);
        free(record->scope);
        free(record);
        record = next;
    }
    scope_records = NULL;
    current_scope = NULL;
    next_scope_id = 0;
    next_symbol_id = 1;
}

static Scope *enter_scope(void) {
    Scope *scope = (Scope *)calloc(1, sizeof(*scope));
    ScopeRecord *record = (ScopeRecord *)malloc(sizeof(*record));
    if (!scope || !record) {
        free(scope);
        free(record);
        fprintf(stderr, "Fatal: out of memory in semantic analyzer.\n");
        exit(EXIT_FAILURE);
    }
    scope->id = next_scope_id++;
    scope->parent = current_scope;
    record->scope = scope;
    record->next = scope_records;
    scope_records = record;
    current_scope = scope;
    return scope;
}

static void leave_scope(void) {
    if (current_scope) current_scope = current_scope->parent;
}

static Symbol *find_in_scope(Scope *scope, const char *name) {
    if (!scope || !name) return NULL;
    for (Symbol *symbol = scope->symbols; symbol; symbol = symbol->next)
        if (strcmp(symbol->name, name) == 0) return symbol;
    return NULL;
}

static Symbol *lookup(const char *name) {
    for (Scope *scope = current_scope; scope; scope = scope->parent) {
        Symbol *symbol = find_in_scope(scope, name);
        if (symbol) return symbol;
    }
    return NULL;
}

static Symbol *insert_symbol(const char *name, ValueType type,
                            const ASTNode *declaration) {
    Symbol *symbol = (Symbol *)calloc(1, sizeof(*symbol));
    if (!symbol) {
        fprintf(stderr, "Fatal: out of memory in semantic analyzer.\n");
        exit(EXIT_FAILURE);
    }
    symbol->name = strdup(name);
    if (!symbol->name) {
        free(symbol);
        fprintf(stderr, "Fatal: out of memory in semantic analyzer.\n");
        exit(EXIT_FAILURE);
    }
    symbol->type = type;
    symbol->id = next_symbol_id++;
    symbol->scope_id = current_scope ? current_scope->id : -1;
    symbol->declaration_line = declaration ? declaration->line : 1;
    symbol->declaration_column = declaration ? declaration->column : 1;
    symbol->next = current_scope->symbols;
    current_scope->symbols = symbol;
    return symbol;
}

static ValueType type_from_name(const char *name) {
    if (!name) return TYPE_UNKNOWN;
    if (strcmp(name, "int") == 0) return TYPE_INT;
    if (strcmp(name, "long") == 0 || strcmp(name, "long long") == 0) return TYPE_LONG;
    if (strcmp(name, "bool") == 0) return TYPE_BOOL;
    if (strcmp(name, "string") == 0) return TYPE_STRING;
    return TYPE_UNKNOWN;
}

static int numeric(ValueType type) {
    return type == TYPE_INT || type == TYPE_LONG;
}

static int assignable(ValueType target, ValueType source) {
    return target == source || (target == TYPE_LONG && source == TYPE_INT);
}

static ValueType analyze_expression(ASTNode *node);
static void analyze_statement(ASTNode *node);

static ValueType analyze_expression(ASTNode *node) {
    if (!node) return TYPE_UNKNOWN;

    switch (node->type) {
        case NODE_ID: {
            Symbol *symbol = lookup(node->op_or_name);
            if (!symbol) {
                report_error(node, "variable '%s' has not been declared.",
                            node->op_or_name ? node->op_or_name : "<missing>");
                node->symbol_id = -1;
                node->inferred_type = TYPE_UNKNOWN;
                return TYPE_UNKNOWN;
            }
            node->symbol_id = symbol->id;
            node->inferred_type = symbol->type;
            return symbol->type;
        }
        case NODE_NUM:
            node->inferred_type = TYPE_INT;
            return TYPE_INT;
        case NODE_BOOL:
            node->inferred_type = TYPE_BOOL;
            return TYPE_BOOL;
        case NODE_STRING_LITERAL:
            node->inferred_type = TYPE_STRING;
            return TYPE_STRING;
        case NODE_BIN_OP: {
            ValueType left = analyze_expression(node->left);
            ValueType right = analyze_expression(node->right);
            const char *op = node->op_or_name ? node->op_or_name : "?";
            if (left == TYPE_UNKNOWN || right == TYPE_UNKNOWN) {
                node->inferred_type = TYPE_UNKNOWN;
                return TYPE_UNKNOWN;
            }

            if (!strcmp(op, "+") || !strcmp(op, "-") || !strcmp(op, "*") ||
                !strcmp(op, "/") || !strcmp(op, "%")) {
                if (!numeric(left) || !numeric(right)) {
                    report_error(node, "operator '%s' requires numeric operands; got %s and %s.",
                                op, type_name(left), type_name(right));
                    node->inferred_type = TYPE_UNKNOWN;
                    return TYPE_UNKNOWN;
                }
                node->inferred_type = (left == TYPE_LONG || right == TYPE_LONG)
                                      ? TYPE_LONG : TYPE_INT;
                return node->inferred_type;
            }

            if (!strcmp(op, "<") || !strcmp(op, ">") || !strcmp(op, "<=") ||
                !strcmp(op, ">=")) {
                if (!numeric(left) || !numeric(right)) {
                    report_error(node, "relational operator '%s' requires numeric operands; got %s and %s.",
                                op, type_name(left), type_name(right));
                    node->inferred_type = TYPE_UNKNOWN;
                    return TYPE_UNKNOWN;
                }
                node->inferred_type = TYPE_BOOL;
                return TYPE_BOOL;
            }

            if (!strcmp(op, "==") || !strcmp(op, "!=")) {
                int compatible = left == right || (numeric(left) && numeric(right));
                if (!compatible) {
                    report_error(node, "operator '%s' cannot compare %s with %s.",
                                op, type_name(left), type_name(right));
                    node->inferred_type = TYPE_UNKNOWN;
                    return TYPE_UNKNOWN;
                }
                node->inferred_type = TYPE_BOOL;
                return TYPE_BOOL;
            }

            report_error(node, "unsupported binary operator '%s'.", op);
            node->inferred_type = TYPE_UNKNOWN;
            return TYPE_UNKNOWN;
        }
        default:
            report_error(node, "invalid expression node.");
            node->inferred_type = TYPE_UNKNOWN;
            return TYPE_UNKNOWN;
    }
}

static void check_condition(ASTNode *node, const char *construct) {
    ValueType type = analyze_expression(node);
    if (type != TYPE_UNKNOWN && type != TYPE_BOOL)
        report_error(node, "%s condition must be bool; got %s.",
                    construct, type_name(type));
}

static void analyze_statement_list(ASTNode *list) {
    for (ASTNode *entry = list; entry; entry = entry->next) {
        if (entry->type == NODE_STMT_LIST)
            analyze_statement(entry->left);
        else
            analyze_statement(entry);
    }
}

static void analyze_statement(ASTNode *node) {
    if (!node) return;

    switch (node->type) {
        case NODE_PROGRAM:
            analyze_statement_list(node->left);
            break;
        case NODE_STMT_LIST:
            analyze_statement_list(node);
            break;
        case NODE_BLOCK:
            enter_scope();
            analyze_statement_list(node->left);
            leave_scope();
            break;
        case NODE_DECL: {
            const char *name = node->left ? node->left->op_or_name : NULL;
            ValueType declared = type_from_name(node->op_or_name);
            if (!name) {
                report_error(node, "declaration is missing its identifier.");
                if (node->right) (void)analyze_expression(node->right);
                break;
            }
            if (declared == TYPE_UNKNOWN) {
                report_error(node, "unsupported declared type '%s'.",
                            node->op_or_name ? node->op_or_name : "<missing>");
                if (node->right) (void)analyze_expression(node->right);
                break;
            }
            if (find_in_scope(current_scope, name)) {
                report_error(node->left, "duplicate declaration of '%s' in scope %d.",
                            name, current_scope->id);
                if (node->right) (void)analyze_expression(node->right);
                break;
            }

            /* The declared name is visible in its initializer. */
            Symbol *symbol = insert_symbol(name, declared, node->left);
            node->symbol_id = symbol->id;
            node->inferred_type = declared;
            node->left->symbol_id = symbol->id;
            node->left->inferred_type = declared;

            if (node->right) {
                ValueType source = analyze_expression(node->right);
                if (source != TYPE_UNKNOWN && !assignable(declared, source))
                    report_error(node, "initializer of '%s' has type %s; declared type is %s.",
                                name, type_name(source), type_name(declared));
            }
            break;
        }
        case NODE_ASSIGN: {
            /* Analyze RHS even if the LHS is undeclared, to collect more errors. */
            ValueType source = analyze_expression(node->left);
            Symbol *symbol = lookup(node->op_or_name);
            if (!symbol) {
                report_error(node, "assignment to undeclared variable '%s'.",
                            node->op_or_name ? node->op_or_name : "<missing>");
                break;
            }
            node->symbol_id = symbol->id;
            node->inferred_type = symbol->type;
            if (source != TYPE_UNKNOWN && !assignable(symbol->type, source))
                report_error(node, "cannot assign %s to '%s' of type %s.",
                            type_name(source), symbol->name, type_name(symbol->type));
            break;
        }
        case NODE_IF:
            check_condition(node->cond, "if");
            analyze_statement(node->left);
            analyze_statement(node->else_stmt);
            break;
        case NODE_DO_WHILE:
            analyze_statement(node->left);
            check_condition(node->cond, "do-while");
            break;
        case NODE_FOR:
            enter_scope(); /* for-init declaration is visible through condition, step, body */
            analyze_statement(node->left);
            check_condition(node->cond, "for");
            analyze_statement(node->step);
            analyze_statement(node->right);
            leave_scope();
            break;
        case NODE_PRINT: {
            ValueType type = analyze_expression(node->left);
            if (type != TYPE_UNKNOWN && type != TYPE_INT && type != TYPE_LONG &&
                type != TYPE_BOOL && type != TYPE_STRING)
                report_error(node, "print does not support values of type %s.", type_name(type));
            break;
        }
        default:
            report_error(node, "unexpected node in statement position.");
            break;
    }
}

int semantic_analyze(ASTNode *root) {
    reset_table();
    semantic_error_count = 0;
    if (!root) {
        fprintf(stderr, "Semantic analysis skipped: AST is empty.\n");
        return 1;
    }
    enter_scope(); /* global scope */
    analyze_statement(root);
    leave_scope();
    return semantic_error_count;
}

void semantic_print_symbol_table(void) {
    printf("\nSYMBOL TABLE\n");
    printf("%-8s %-16s %-10s %-8s %-12s %-12s\n",
           "ID", "Name", "Type", "Scope", "DeclLine", "DeclColumn");
    for (ScopeRecord *record = scope_records; record; record = record->next) {
        for (Symbol *symbol = record->scope->symbols; symbol; symbol = symbol->next) {
            printf("%-8d %-16s %-10s %-8d %-12d %-12d\n",
                   symbol->id, symbol->name, type_name(symbol->type),
                   symbol->scope_id, symbol->declaration_line,
                   symbol->declaration_column);
        }
    }
}

static int compare_symbol_ids(const void *a, const void *b) {
    const Symbol *x = *(const Symbol *const *)a, *y = *(const Symbol *const *)b;
    return x->id - y->id;
}

/* Symbol table as a JSON array (ordered by id); kept even when semantic analysis failed. */
void semantic_write_symbols_json(FILE *out) {
    size_t count = 0, n = 0;
    for (ScopeRecord *r = scope_records; r; r = r->next)
        for (Symbol *sy = r->scope->symbols; sy; sy = sy->next) ++count;
    if (count == 0) { fputs("[]", out); return; }
    Symbol **all = (Symbol **)malloc(count * sizeof(*all));
    if (!all) { fputs("[]", out); return; }
    for (ScopeRecord *r = scope_records; r; r = r->next)
        for (Symbol *sy = r->scope->symbols; sy; sy = sy->next) all[n++] = sy;
    qsort(all, n, sizeof(*all), compare_symbol_ids);
    fputs("[", out);
    for (size_t i = 0; i < n; ++i) {
        fprintf(out, "%s\n    {\"id\": \"v%d\", \"name\": ", i ? "," : "", all[i]->id);
        json_write_string(out, all[i]->name);
        fprintf(out, ", \"type\": \"%s\", \"scope\": \"S%d\", \"line\": %d}",
                type_name(all[i]->type), all[i]->scope_id, all[i]->declaration_line);
    }
    fputs("\n  ]", out);
    free(all);
}