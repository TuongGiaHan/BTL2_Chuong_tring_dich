#ifndef DIAG_H
#define DIAG_H
#include <stdio.h>

/* Error codes required by the assignment: LEX SYN AST SEM TAC JVM OPT OTH.
 * Every phase reports through diag_add(); the .log file is written from this list. */
void diag_reset(void);
void diag_add(const char *code, int line, const char *fmt, ...);   /* line <= 0 -> JSON null */
int  diag_count(void);
/* The first syntax error right after a lexical error is a cascade of it; the parser asks here. */
int  diag_take_lex_cascade(void);

/* Writes s as a JSON string (escapes quotes, control chars, invalid UTF-8 bytes). */
void json_write_string(FILE *f, const char *s);

/* Writes <path> as UTF-8 JSON: {source,status,errors,symbols,tac}.
 * symbols_json / tac_json are ready-made JSON fragments, or NULL -> "null". */
int diag_write_log(const char *path, const char *source,
                   const char *symbols_json, const char *tac_json);
#endif
