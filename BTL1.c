#include "BTL1.h"

ASTNode *create_node_at(NodeType type, int line, int column) {
    ASTNode *node = (ASTNode *)calloc(1, sizeof(*node));
    if (!node) {
        fprintf(stderr, "Fatal: out of memory while creating AST node.\n");
        exit(EXIT_FAILURE);
    }
    node->type = type;
    node->line = line > 0 ? line : 1;
    node->column = column > 0 ? column : 1;
    node->symbol_id = -1;
    node->inferred_type = TYPE_UNKNOWN;
    return node;
}

ASTNode *create_node(NodeType type) {
    return create_node_at(type, 1, 1);
}

static void print_indent(int indent) {
    for (int i = 0; i < indent; ++i) printf("  ");
}

void print_ast(ASTNode *node, int indent) {
    for (ASTNode *curr = node; curr; curr = curr->next) {
        print_indent(indent);
        switch (curr->type) {
        case NODE_PROGRAM:
            printf("Program [%d:%d]\n", curr->line, curr->column);
            print_ast(curr->left, indent + 1);
            break;
        case NODE_STMT_LIST:
            print_ast(curr->left, indent);
            break;
        case NODE_DECL:
            printf("Declaration (type=%s, name=%s) [%d:%d]\n",
                   curr->op_or_name ? curr->op_or_name : "?",
                   curr->left && curr->left->op_or_name ? curr->left->op_or_name : "?",
                   curr->line, curr->column);
            if (curr->right) {
                print_indent(indent + 1); printf("Initializer:\n");
                print_ast(curr->right, indent + 2);
            }
            break;
        case NODE_ASSIGN:
            printf("Assignment (name=%s) [%d:%d]\n",
                   curr->op_or_name ? curr->op_or_name : "?", curr->line, curr->column);
            print_ast(curr->left, indent + 1);
            break;
        case NODE_IF:
            printf("If [%d:%d]\n", curr->line, curr->column);
            print_indent(indent + 1); printf("Condition:\n");
            print_ast(curr->cond, indent + 2);
            print_indent(indent + 1); printf("Then:\n");
            print_ast(curr->left, indent + 2);
            if (curr->else_stmt) {
                print_indent(indent + 1); printf("Else:\n");
                print_ast(curr->else_stmt, indent + 2);
            }
            break;
        case NODE_DO_WHILE:
            printf("Do-while [%d:%d]\n", curr->line, curr->column);
            print_indent(indent + 1); printf("Body:\n");
            print_ast(curr->left, indent + 2);
            print_indent(indent + 1); printf("Condition:\n");
            print_ast(curr->cond, indent + 2);
            break;
        case NODE_FOR:
            printf("For [%d:%d]\n", curr->line, curr->column);
            print_indent(indent + 1); printf("Init:\n"); print_ast(curr->left, indent + 2);
            print_indent(indent + 1); printf("Condition:\n"); print_ast(curr->cond, indent + 2);
            print_indent(indent + 1); printf("Step:\n"); print_ast(curr->step, indent + 2);
            print_indent(indent + 1); printf("Body:\n"); print_ast(curr->right, indent + 2);
            break;
        case NODE_PRINT:
            printf("Print [%d:%d]\n", curr->line, curr->column);
            print_ast(curr->left, indent + 1);
            break;
        case NODE_BIN_OP:
            printf("BinaryOp (%s) [%d:%d]\n",
                   curr->op_or_name ? curr->op_or_name : "?", curr->line, curr->column);
            print_ast(curr->left, indent + 1);
            print_ast(curr->right, indent + 1);
            break;
        case NODE_ID:
            printf("Identifier (%s, symbol=%d) [%d:%d]\n",
                   curr->op_or_name ? curr->op_or_name : "?", curr->symbol_id,
                   curr->line, curr->column);
            break;
        case NODE_NUM:
            printf("Integer (%d) [%d:%d]\n", curr->int_val, curr->line, curr->column);
            break;
        case NODE_BOOL:
            printf("Boolean (%s) [%d:%d]\n", curr->int_val ? "true" : "false",
                   curr->line, curr->column);
            break;
        case NODE_STRING_LITERAL:
            printf("String (%s) [%d:%d]\n", curr->str_val ? curr->str_val : "",
                   curr->line, curr->column);
            break;
        case NODE_BLOCK:
            printf("Block [%d:%d]\n", curr->line, curr->column);
            print_ast(curr->left, indent + 1);
            break;
        }
    }
}

void free_ast(ASTNode *node) {
    if (!node) return;
    free(node->op_or_name);
    free(node->str_val);
    free_ast(node->left);
    free_ast(node->right);
    free_ast(node->next);
    free_ast(node->cond);
    free_ast(node->else_stmt);
    free_ast(node->step);
    free(node);
}
