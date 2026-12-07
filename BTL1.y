%{
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BTL1.h"
#include "semantic.h"
#include "tac.h"
#include "jasmin.h"
#include "optimize.h"

extern int yylex(void);
extern int lexical_error_count;
extern FILE *yyin;
void yyerror(const char *message);

ASTNode *root = NULL;
int syntax_error_count = 0;
%}

%locations
%define parse.error verbose

%union {
    int num_val;
    char *str_val;
    struct ASTNode *node;
}

%token BEGIN_TOK END_TOK INT_TOK BOOL_TOK STRING_TOK LONG_TOK
%token IF_TOK THEN_TOK ELSE_TOK DO_TOK WHILE_TOK FOR_TOK PRINT_TOK
%token TRUE_TOK FALSE_TOK LEX_ERROR
%token GE LE EQ NE
%token <num_val> NUM
%token <str_val> ID STRING_LITERAL

%type <node> ChuongTr ThanCT CLenh KhaiBao GanBien
%type <node> LenhIF LenhWhile LenhFor LenhPrint TToan
%type <node> Sosanh Pheptoan So factor KieuID

%nonassoc THEN_TOK
%nonassoc ELSE_TOK

%%

ChuongTr:
    BEGIN_TOK ThanCT END_TOK {
        root = create_node_at(NODE_PROGRAM, @1.first_line, @1.first_column);
        root->left = $2;
    }
;

ThanCT:
    ThanCT CLenh {
        if ($2) {
            if (!$1) {
                $$ = create_node_at(NODE_STMT_LIST, @2.first_line, @2.first_column);
                $$->left = $2;
            } else {
                ASTNode *tail = $1;
                while (tail->next) tail = tail->next;
                ASTNode *entry = create_node_at(NODE_STMT_LIST,
                                              @2.first_line, @2.first_column);
                entry->left = $2;
                tail->next = entry;
                $$ = $1;
            }
        } else {
            $$ = $1;
        }
    }
    | %empty { $$ = NULL; }
;

CLenh:
    KhaiBao ';'       { $$ = $1; }
    | GanBien ';'     { $$ = $1; }
    | LenhIF          { $$ = $1; }
    | LenhWhile       { $$ = $1; }
    | LenhFor         { $$ = $1; }
    | LenhPrint ';'   { $$ = $1; }
    | '{' ThanCT '}'  {
        $$ = create_node_at(NODE_BLOCK, @1.first_line, @1.first_column);
        $$->left = $2;
    }
    | LEX_ERROR       { $$ = NULL; }
    | error ';'       { yyerrok; $$ = NULL; }
    | error '}'       { yyerrok; $$ = NULL; }
;

KieuID:
    INT_TOK {
        $$ = create_node_at(NODE_ID, @1.first_line, @1.first_column);
        $$->op_or_name = strdup("int");
    }
    | BOOL_TOK {
        $$ = create_node_at(NODE_ID, @1.first_line, @1.first_column);
        $$->op_or_name = strdup("bool");
    }
    | STRING_TOK {
        $$ = create_node_at(NODE_ID, @1.first_line, @1.first_column);
        $$->op_or_name = strdup("string");
    }
    | LONG_TOK {
        $$ = create_node_at(NODE_ID, @1.first_line, @1.first_column);
        $$->op_or_name = strdup("long");
    }
;

KhaiBao:
    KieuID ID {
        $$ = create_node_at(NODE_DECL, @1.first_line, @1.first_column);
        $$->op_or_name = $1->op_or_name;
        $1->op_or_name = NULL;
        $$->left = create_node_at(NODE_ID, @2.first_line, @2.first_column);
        $$->left->op_or_name = $2;
        free($1);
    }
    | KieuID ID '=' TToan {
        $$ = create_node_at(NODE_DECL, @1.first_line, @1.first_column);
        $$->op_or_name = $1->op_or_name;
        $1->op_or_name = NULL;
        $$->left = create_node_at(NODE_ID, @2.first_line, @2.first_column);
        $$->left->op_or_name = $2;
        $$->right = $4;
        free($1);
    }
;

GanBien:
    ID '=' TToan {
        $$ = create_node_at(NODE_ASSIGN, @1.first_line, @1.first_column);
        $$->op_or_name = $1;
        $$->left = $3;
    }
;

LenhIF:
    IF_TOK '(' TToan ')' THEN_TOK CLenh %prec THEN_TOK {
        $$ = create_node_at(NODE_IF, @1.first_line, @1.first_column);
        $$->cond = $3;
        $$->left = $6;
    }
    | IF_TOK '(' TToan ')' THEN_TOK CLenh ELSE_TOK CLenh {
        $$ = create_node_at(NODE_IF, @1.first_line, @1.first_column);
        $$->cond = $3;
        $$->left = $6;
        $$->else_stmt = $8;
    }
;

LenhWhile:
    DO_TOK CLenh WHILE_TOK '(' TToan ')' ';' {
        $$ = create_node_at(NODE_DO_WHILE, @1.first_line, @1.first_column);
        $$->left = $2;
        $$->cond = $5;
    }
;

LenhFor:
    FOR_TOK '(' KhaiBao ';' TToan ';' GanBien ')' CLenh {
        $$ = create_node_at(NODE_FOR, @1.first_line, @1.first_column);
        $$->left = $3;
        $$->cond = $5;
        $$->step = $7;
        $$->right = $9;
    }
;

LenhPrint:
    PRINT_TOK '(' TToan ')' {
        $$ = create_node_at(NODE_PRINT, @1.first_line, @1.first_column);
        $$->left = $3;
    }
;

TToan: Sosanh { $$ = $1; };

Sosanh:
    Pheptoan '>' Pheptoan {
        $$ = create_node_at(NODE_BIN_OP, @2.first_line, @2.first_column);
        $$->op_or_name = strdup(">"); $$->left = $1; $$->right = $3;
    }
    | Pheptoan GE Pheptoan {
        $$ = create_node_at(NODE_BIN_OP, @2.first_line, @2.first_column);
        $$->op_or_name = strdup(">="); $$->left = $1; $$->right = $3;
    }
    | Pheptoan EQ Pheptoan {
        $$ = create_node_at(NODE_BIN_OP, @2.first_line, @2.first_column);
        $$->op_or_name = strdup("=="); $$->left = $1; $$->right = $3;
    }
    | Pheptoan '<' Pheptoan {
        $$ = create_node_at(NODE_BIN_OP, @2.first_line, @2.first_column);
        $$->op_or_name = strdup("<"); $$->left = $1; $$->right = $3;
    }
    | Pheptoan LE Pheptoan {
        $$ = create_node_at(NODE_BIN_OP, @2.first_line, @2.first_column);
        $$->op_or_name = strdup("<="); $$->left = $1; $$->right = $3;
    }
    | Pheptoan NE Pheptoan {
        $$ = create_node_at(NODE_BIN_OP, @2.first_line, @2.first_column);
        $$->op_or_name = strdup("!="); $$->left = $1; $$->right = $3;
    }
    | Pheptoan { $$ = $1; }
;

Pheptoan:
    Pheptoan '+' So {
        $$ = create_node_at(NODE_BIN_OP, @2.first_line, @2.first_column);
        $$->op_or_name = strdup("+"); $$->left = $1; $$->right = $3;
    }
    | Pheptoan '-' So {
        $$ = create_node_at(NODE_BIN_OP, @2.first_line, @2.first_column);
        $$->op_or_name = strdup("-"); $$->left = $1; $$->right = $3;
    }
    | So { $$ = $1; }
;

So:
    So '*' factor {
        $$ = create_node_at(NODE_BIN_OP, @2.first_line, @2.first_column);
        $$->op_or_name = strdup("*"); $$->left = $1; $$->right = $3;
    }
    | So '/' factor {
        $$ = create_node_at(NODE_BIN_OP, @2.first_line, @2.first_column);
        $$->op_or_name = strdup("/"); $$->left = $1; $$->right = $3;
    }
    | So '%' factor {
        $$ = create_node_at(NODE_BIN_OP, @2.first_line, @2.first_column);
        $$->op_or_name = strdup("%"); $$->left = $1; $$->right = $3;
    }
    | factor { $$ = $1; }
;

factor:
    ID {
        $$ = create_node_at(NODE_ID, @1.first_line, @1.first_column);
        $$->op_or_name = $1;
    }
    | NUM {
        $$ = create_node_at(NODE_NUM, @1.first_line, @1.first_column);
        $$->int_val = $1;
    }
    | STRING_LITERAL {
        $$ = create_node_at(NODE_STRING_LITERAL, @1.first_line, @1.first_column);
        $$->str_val = $1;
    }
    | TRUE_TOK {
        $$ = create_node_at(NODE_BOOL, @1.first_line, @1.first_column);
        $$->int_val = 1;
    }
    | FALSE_TOK {
        $$ = create_node_at(NODE_BOOL, @1.first_line, @1.first_column);
        $$->int_val = 0;
    }
    | LEX_ERROR { $$ = NULL; }
    | '(' TToan ')' { $$ = $2; }
;

%%

void yyerror(const char *message) {
    if (yychar == LEX_ERROR) return; /* lexer already emitted a lexical diagnostic */
    ++syntax_error_count;
    fprintf(stderr, "Syntax error at line %d, column %d: %s\n",
            yylloc.first_line, yylloc.first_column, message);
}

int main(int argc, char **argv) {
    if (argc != 2 && argc != 3) {
        fprintf(stderr, "Usage: %s <source.upl> [output.tac]\n  Generates TAC and Jasmin (.j); assemble .j with Jasmin to obtain .class.\n", argv[0]);
        return EXIT_FAILURE;
    }

    yyin = fopen(argv[1], "r");
    if (!yyin) {
        perror("Cannot open source file");
        return EXIT_FAILURE;
    }

    root = NULL;
    lexical_error_count = 0;
    syntax_error_count = 0;
    int parse_status = yyparse();
    fclose(yyin);

    if (parse_status != 0 || lexical_error_count || syntax_error_count) {
        fprintf(stderr, "\nParsing failed: %d lexical error(s), %d syntax error(s).\n",
                lexical_error_count, syntax_error_count);
        free_ast(root);
        return EXIT_FAILURE;
    }

    printf("Syntax analysis: success.\n\nAST:\n");
    print_ast(root, 0);

    int semantic_errors = semantic_analyze(root);
    if (semantic_errors == 0) {
        printf("\nSemantic analysis: success.\n");
        semantic_print_symbol_table();

        TACProgram tac;
        tac_init(&tac);
        if (!tac_generate(root, &tac)) {
            fprintf(stderr, "TAC generation failed.\n");
            tac_free(&tac);
            free_ast(root);
            return EXIT_FAILURE;
        }

        char *default_path = NULL;
        const char *tac_path = NULL;
        if (argc == 3) tac_path = argv[2];
        else {
            size_t len = strlen(argv[1]);
            default_path = (char *)malloc(len + 5);
            if (!default_path) {
                fprintf(stderr, "Out of memory while creating TAC output path.\n");
                tac_free(&tac); free_ast(root); return EXIT_FAILURE;
            }
            snprintf(default_path, len + 5, "%s.tac", argv[1]);
            tac_path = default_path;
        }

        /* Save the raw TAC for the optional optimization comparison in the report. */
        size_t before_len = strlen(tac_path) + 8;
        char *before_path = (char *)malloc(before_len);
        if (!before_path) {
            fprintf(stderr, "Out of memory while creating pre-optimization TAC path.\n");
            free(default_path); tac_free(&tac); free_ast(root); return EXIT_FAILURE;
        }
        snprintf(before_path, before_len, "%s.before", tac_path);
        if (!tac_export(&tac, before_path)) {
            fprintf(stderr, "Could not export pre-optimization TAC to '%s'.\n", before_path);
            free(before_path); free(default_path); tac_free(&tac); free_ast(root);
            return EXIT_FAILURE;
        }
        free(before_path);

        tac_optimize(&tac);
        printf("\nTAC after optimization (constant propagation/folding):\n");
        tac_print(&tac, stdout);
        if (!tac_export(&tac, tac_path)) {
            fprintf(stderr, "Could not export TAC to '%s'.\n", tac_path);
            free(default_path); tac_free(&tac); free_ast(root);
            return EXIT_FAILURE;
        }
        printf("\nTAC exported to: %s\n", tac_path);

        size_t jlen = strlen(argv[1]) + 3;
        char *jasmin_path = (char *)malloc(jlen);
        if (!jasmin_path) {
            fprintf(stderr, "Out of memory while creating Jasmin output path.\n");
            free(default_path); tac_free(&tac); free_ast(root); return EXIT_FAILURE;
        }
        snprintf(jasmin_path, jlen, "%s.j", argv[1]);
        if (!jasmin_generate(&tac, jasmin_path, "UPLProgram")) {
            fprintf(stderr, "Jasmin generation failed.\n");
            free(jasmin_path); free(default_path); tac_free(&tac); free_ast(root);
            return EXIT_FAILURE;
        }
        printf("Jasmin exported to: %s\n", jasmin_path);
        free(jasmin_path);
        free(default_path);
        tac_free(&tac);
    } else {
        fprintf(stderr, "\nSemantic analysis failed: %d error(s). TAC generation skipped.\n", semantic_errors);
    }

    free_ast(root);
    return semantic_errors ? EXIT_FAILURE : EXIT_SUCCESS;
}
