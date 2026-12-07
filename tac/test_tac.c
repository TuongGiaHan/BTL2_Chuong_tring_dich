#include "BTL1.h"
#include "tac.h"
#include "optimize.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ASTNode *node(NodeType t) { return create_node_at(t, 1, 1); }

int main(void) {
    ASTNode *program = node(NODE_PROGRAM);
    ASTNode *list = node(NODE_STMT_LIST);
    ASTNode *assign = node(NODE_ASSIGN);
    ASTNode *sum = node(NODE_BIN_OP);
    ASTNode *a = node(NODE_NUM), *b = node(NODE_NUM);
    ASTNode *print = node(NODE_PRINT), *id = node(NODE_ID);

    sum->op_or_name = strdup("+"); sum->inferred_type = TYPE_INT;
    a->int_val = 2; b->int_val = 3;
    sum->left = a; sum->right = b;
    assign->op_or_name = strdup("x"); assign->symbol_id = 7; assign->inferred_type = TYPE_INT; assign->left = sum;
    id->op_or_name = strdup("x"); id->symbol_id = 7; print->left = id;
    ASTNode *entry2 = node(NODE_STMT_LIST);
    entry2->left = print;
    list->left = assign; list->next = entry2; program->left = list;

    TACProgram tac; tac_init(&tac);
    assert(tac_generate(program, &tac));
    FILE *f = tmpfile(); assert(f);
    tac_print(&tac, f); rewind(f);
    char output[1024] = {0};
    size_t n = fread(output, 1, sizeof(output) - 1, f);
    output[n] = '\0'; fclose(f);

    assert(tac.head && tac.head->result_type == TYPE_INT);
    assert(tac.head->next && tac.head->next->result_type == TYPE_INT);
    assert(strstr(output, "t0 = 2 + 3") != NULL);
    assert(strstr(output, "v7 = t0") != NULL);
    assert(strstr(output, "print v7") != NULL);

    tac_optimize(&tac);
    f = tmpfile(); assert(f);
    tac_print(&tac, f); rewind(f);
    memset(output, 0, sizeof(output));
    n = fread(output, 1, sizeof(output) - 1, f);
    output[n] = '\0'; fclose(f);
    assert(strstr(output, "v7 = 5") != NULL);
    assert(strstr(output, "print 5") != NULL);
    /* Verify that constant facts are not carried across a control-flow label. */
    TACProgram flow; tac_init(&flow);
    TACInstruction *f1 = calloc(1, sizeof(*f1));
    TACInstruction *f2 = calloc(1, sizeof(*f2));
    TACInstruction *f3 = calloc(1, sizeof(*f3));
    assert(f1 && f2 && f3);
    f1->op = strdup("="); f1->arg1 = strdup("7"); f1->result = strdup("v7");
    f2->op = strdup("label"); f2->result = strdup("L0");
    f3->op = strdup("="); f3->arg1 = strdup("v7"); f3->result = strdup("v8");
    f1->next = f2; f2->next = f3; flow.head = f1; flow.tail = f3;
    tac_optimize(&flow);
    f = tmpfile(); assert(f); tac_print(&flow, f); rewind(f);
    memset(output, 0, sizeof(output));
    n = fread(output, 1, sizeof(output) - 1, f);
    output[n] = '\0'; fclose(f);
    assert(strstr(output, "v8 = v7") != NULL);
    tac_free(&flow);

    puts("TAC generation and optimization unit test passed.");

    tac_free(&tac); free_ast(program);
    return 0;
}
