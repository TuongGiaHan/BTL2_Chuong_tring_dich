#ifndef OPTIMIZE_H
#define OPTIMIZE_H
#include "tac.h"
/* Conservative straight-line constant propagation and constant folding. */
void tac_optimize(TACProgram *program);
#endif
