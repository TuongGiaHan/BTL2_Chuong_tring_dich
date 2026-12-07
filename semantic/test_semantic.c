#include "BTL1.h"
#include "semantic.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static ASTNode *node(NodeType type, int line, int col) {
    return create_node_at(type, line, col);
}
static ASTNode *id(const char *name, int line) {
    ASTNode *n = node(NODE_ID, line, 1); n->op_or_name = strdup(name); return n;
}
static ASTNode *num(int value, int line) {
    ASTNode *n = node(NODE_NUM, line, 1); n->int_val = value; return n;
}
static ASTNode *decl(const char *type, const char *name, ASTNode *init, int line) {
    ASTNode *n = node(NODE_DECL, line, 1);
    n->op_or_name = strdup(type); n->left = id(name, line); n->right = init; return n;
}
static ASTNode *assign(const char *name, ASTNode *rhs, int line) {
    ASTNode *n = node(NODE_ASSIGN, line, 1);
    n->op_or_name = strdup(name); n->left = rhs; return n;
}
static ASTNode *stmt_list(ASTNode *first, ASTNode *second) {
    ASTNode *entry = node(NODE_STMT_LIST, first->line, first->column); entry->left = first;
    if (second) { ASTNode *next = node(NODE_STMT_LIST, second->line, second->column); next->left = second; entry->next = next; }
    return entry;
}

int main(void) {
    /* Valid: outer variable, shadowing in a nested block, then outer use. */
    ASTNode *program = node(NODE_PROGRAM, 1, 1);
    ASTNode *outer = decl("int", "x", num(1, 1), 1);
    ASTNode *inner = node(NODE_BLOCK, 2, 1);
    inner->left = stmt_list(decl("bool", "x", NULL, 2), NULL);
    ASTNode *print_outer = node(NODE_PRINT, 3, 1); print_outer->left = id("x", 3);
    program->left = stmt_list(outer, inner);
    ASTNode *tail = program->left; while (tail->next) tail = tail->next;
    ASTNode *entry = node(NODE_STMT_LIST, 3, 1); entry->left = print_outer; tail->next = entry;
    assert(semantic_analyze(program) == 0);
    assert(outer->symbol_id > 0);
    assert(inner->left->left->symbol_id > 0);
    assert(outer->symbol_id != inner->left->left->symbol_id);
    assert(print_outer->left->symbol_id == outer->symbol_id);
    free_ast(program);

    /* Invalid: duplicate in same scope, undeclared RHS, and type mismatch. */
    program = node(NODE_PROGRAM, 1, 1);
    ASTNode *d1 = decl("int", "a", NULL, 1);
    ASTNode *d2 = decl("int", "a", id("missing", 2), 2);
    ASTNode *bad_assign = assign("a", node(NODE_BOOL, 3, 1), 3);
    bad_assign->left->int_val = 1;
    ASTNode *bad_if = node(NODE_IF, 4, 1);
    bad_if->cond = id("a", 4);
    bad_if->left = node(NODE_PRINT, 4, 8);
    bad_if->left->left = id("a", 4);
    program->left = stmt_list(d1, d2);
    tail = program->left; while (tail->next) tail = tail->next;
    entry = node(NODE_STMT_LIST, 3, 1); entry->left = bad_assign; tail->next = entry;
    tail = entry;
    entry = node(NODE_STMT_LIST, 4, 1); entry->left = bad_if; tail->next = entry;
    assert(semantic_analyze(program) >= 4);
    assert(d1->symbol_id > 0);
    assert(d2->symbol_id == -1); /* duplicate declaration is not inserted */
    free_ast(program);

    puts("Semantic analyzer unit tests passed.");
    return 0;
}
