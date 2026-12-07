%{
#define _POSIX_C_SOURCE 200809L
#include "BTL1.h"
#include "BTL1.tab.h"
#include "diag.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int lexical_error_count = 0;
int line_num = 1; /* kept for compatibility; parser diagnostics use yylloc */
static int scan_line = 1;
static int scan_column = 1;
static int comment_line = 1;
static int comment_column = 1;

static void update_token_location(const char *text, int length) {
    yylloc.first_line = scan_line;
    yylloc.first_column = scan_column;
    yylloc.last_line = scan_line;
    yylloc.last_column = scan_column;

    for (int i = 0; i < length; ++i) {
        yylloc.last_line = scan_line;
        yylloc.last_column = scan_column;
        if (text[i] == '\r') {
            if (i + 1 < length && text[i + 1] == '\n') ++i;
            ++scan_line;
            scan_column = 1;
        } else if (text[i] == '\n') {
            ++scan_line;
            scan_column = 1;
        } else {
            ++scan_column;
        }
    }
    line_num = scan_line;
}

static void lexical_error(int line, int column, const char *message) {
    ++lexical_error_count;
    fprintf(stderr, "Lexical error at line %d, column %d: %s\n",
            line, column, message);
    diag_add("LEX", line, "%s", message);
}

#define YY_USER_ACTION update_token_location(yytext, yyleng);
%}

%option noyywrap
%x COMMENT

ID       [a-zA-Z]+[0-9]*
NUM      [0-9]+
STRING   \"([^\"\\\r\n]|\\.)*\"

%%

<INITIAL>"//"[^\r\n]*       { /* single-line comment */ }
<INITIAL>"/*"               {
                                  comment_line = yylloc.first_line;
                                  comment_column = yylloc.first_column;
                                  BEGIN(COMMENT);
                              }
<COMMENT>"*/"                { BEGIN(INITIAL); }
<COMMENT>[^*\r\n]+            { /* comment content */ }
<COMMENT>\*+[^*/\r\n]*        { /* comment content */ }
<COMMENT>(\r\n|\n|\r)         { /* newline */ }
<COMMENT><<EOF>>              {
                                  lexical_error(comment_line, comment_column,
                                                "unterminated block comment");
                                  BEGIN(INITIAL);
                                  yylloc.first_line = scan_line;
                                  yylloc.first_column = scan_column;
                                  yylloc.last_line = scan_line;
                                  yylloc.last_column = scan_column;
                                  return LEX_ERROR;
                              }

<INITIAL>(\r\n|\n|\r)         { /* newline */ }
<INITIAL>[ \t\f]+             { /* whitespace */ }

"long"[ \t]+"long"         { return LONG_TOK; }
"begin"                      { return BEGIN_TOK; }
"end"                        { return END_TOK; }
"int"                        { return INT_TOK; }
"bool"                       { return BOOL_TOK; }
"string"|"str"               { return STRING_TOK; }
"if"                         { return IF_TOK; }
"then"                       { return THEN_TOK; }
"else"                       { return ELSE_TOK; }
"do"                         { return DO_TOK; }
"while"                      { return WHILE_TOK; }
"for"                        { return FOR_TOK; }
"print"                      { return PRINT_TOK; }
"true"                       { return TRUE_TOK; }
"false"                      { return FALSE_TOK; }

">="                         { return GE; }
"=="                         { return EQ; }
"<="                         { return LE; }
"!="                         { return NE; }
">"                          { return '>'; }
"<"                          { return '<'; }
"="                          { return '='; }
"+"                          { return '+'; }
"-"                          { return '-'; }
"*"                          { return '*'; }
"/"                          { return '/'; }
"%"                          { return '%'; }
"("                          { return '('; }
")"                          { return ')'; }
"{"                          { return '{'; }
"}"                          { return '}'; }
";"                          { return ';'; }

{NUM}                        { yylval.num_val = atoi(yytext); return NUM; }
{ID}                         { yylval.str_val = strdup(yytext); return ID; }
{STRING}                     {
                                  size_t len = (size_t)yyleng;
                                  char *value = (char *)malloc(len - 1);
                                  if (!value) {
                                      fprintf(stderr, "Fatal: out of memory in lexer.\n");
                                      exit(EXIT_FAILURE);
                                  }
                                  memcpy(value, yytext + 1, len - 2);
                                  value[len - 2] = '\0';
                                  yylval.str_val = value;
                                  return STRING_LITERAL;
                              }
\"([^\"\\\r\n]|\\.)*       {
                                  lexical_error(yylloc.first_line,
                                                yylloc.first_column,
                                                "unterminated string literal");
                                  return LEX_ERROR;
                              }
\"                          {
                                  lexical_error(yylloc.first_line,
                                                yylloc.first_column,
                                                "invalid or unterminated string literal");
                                  return LEX_ERROR;
                              }

<INITIAL><<EOF>>              {
                                  yylloc.first_line = scan_line;
                                  yylloc.first_column = scan_column;
                                  yylloc.last_line = scan_line;
                                  yylloc.last_column = scan_column;
                                  return 0;
                              }

[\x80-\xFF]+                {
                                  lexical_error(yylloc.first_line, yylloc.first_column,
                                                "invalid non-ASCII character");
                                  return LEX_ERROR;
                              }
                              
.                            {
                                  char message[96];
                                  snprintf(message, sizeof(message),
                                           "invalid character '%s'", yytext);
                                  lexical_error(yylloc.first_line,
                                                yylloc.first_column, message);
                                  return LEX_ERROR;
                              }

%%
