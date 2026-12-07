#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "BTL1.h"

int semantic_analyze(ASTNode *root);
void semantic_print_symbol_table(void);
void semantic_write_symbols_json(FILE *out);

#endif
