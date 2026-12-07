#ifndef TAC_H
#define TAC_H

#include "BTL1.h"
#include <stdio.h>

typedef struct TACInstruction {
    char *op;
    char *arg1;
    char *arg2;
    char *result;
    ValueType result_type; /* type of temporary/destination when applicable */
    struct TACInstruction *next;
} TACInstruction;

typedef struct TACSymbol {
    int symbol_id;
    char *source_name;
    ValueType type;
    struct TACSymbol *next;
} TACSymbol;

typedef struct {
    TACInstruction *head;
    TACInstruction *tail;
    TACSymbol *symbols;
    TACSymbol *symbols_tail;
    int next_temp;
    int next_label;
    int error_count;
} TACProgram;

void tac_init(TACProgram *program);
void tac_free(TACProgram *program);
int tac_generate(ASTNode *root, TACProgram *program);
void tac_print(const TACProgram *program, FILE *out);
int tac_export(const TACProgram *program, const char *path);
void tac_write_json(const TACProgram *program, FILE *out);

#endif
