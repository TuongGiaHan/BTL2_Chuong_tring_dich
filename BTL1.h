#ifndef BTL1_H
#define BTL1_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    NODE_PROGRAM, NODE_STMT_LIST, NODE_DECL, NODE_ASSIGN,
    NODE_IF, NODE_DO_WHILE, NODE_FOR, NODE_PRINT,
    NODE_BIN_OP, NODE_ID, NODE_NUM, NODE_BLOCK, NODE_STRING_LITERAL,
    NODE_BOOL
} NodeType;

typedef enum {
    TYPE_UNKNOWN = 0, TYPE_INT, TYPE_LONG, TYPE_BOOL, TYPE_STRING
} ValueType;

typedef struct ASTNode {
    NodeType type;
    char *op_or_name;
    int int_val;
    char *str_val;
    int line;                 /* 1-based source line */
    int column;               /* 1-based source column */
    int symbol_id;            /* set during semantic analysis */
    ValueType inferred_type;  /* set during semantic analysis */
    struct ASTNode *left;
    struct ASTNode *right;
    struct ASTNode *next;
    struct ASTNode *cond;
    struct ASTNode *else_stmt;
    struct ASTNode *step;
} ASTNode;

ASTNode *create_node(NodeType type);
ASTNode *create_node_at(NodeType type, int line, int column);
void print_ast(ASTNode *node, int indent);
void free_ast(ASTNode *node);

#endif
