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
#include "diag.h"
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>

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
    if (diag_take_lex_cascade()) return; /* avoid cascading errors after a lexical error */
    ++syntax_error_count;
    fprintf(stderr, "Syntax error at line %d, column %d: %s\n",
            yylloc.first_line, yylloc.first_column, message);
    diag_add("SYN", yylloc.first_line, "%s", message);
}

/* Name part of the path, without directories. */
static const char *path_basename(const char *path) {
    const char *slash = strrchr(path, '/');
    const char *back = strrchr(path, '\\');
    if (back && (!slash || back > slash)) slash = back;
    return slash ? slash + 1 : path;
}

/* "dir/test01.upl" + ".tac" -> "dir/test01.tac" (replaces the extension of the file name). */
static char *derive_path(const char *input, const char *ext) {
    const char *name = path_basename(input);
    const char *dot = strrchr(name, '.');
    size_t stem = (dot && dot != name) ? (size_t)(dot - input) : strlen(input);
    size_t ext_len = strlen(ext);
    char *out = (char *)malloc(stem + ext_len + 1);
    if (!out) return NULL;
    memcpy(out, input, stem);
    memcpy(out + stem, ext, ext_len + 1);
    return out;
}

/* "dir/test01.upl" -> "test01" (JVM class name). */
static char *derive_class_name(const char *input) {
    const char *name = path_basename(input);
    const char *dot = strrchr(name, '.');
    size_t len = (dot && dot != name) ? (size_t)(dot - name) : strlen(name);
    char *out = (char *)malloc(len + 1);
    if (!out) return NULL;
    memcpy(out, name, len);
    out[len] = '\0';
    return out;
}

static int valid_class_name(const char *name) {
    if (!name || !*name) return 0;
    for (const char *p = name; *p; ++p)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
              (*p >= '0' && *p <= '9') || *p == '_' || *p == '$' || *p == '-')) return 0;
    return 1;
}

/* Runs "jasmin -d <dir> <file.j>" without a shell. $UPL_JASMIN overrides the executable. */
static int run_jasmin(const char *jasmin_file, const char *out_dir) {
    const char *exe = getenv("UPL_JASMIN");
    if (!exe || !*exe) exe = "jasmin";
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) { dup2(devnull, STDOUT_FILENO); close(devnull); }
        execlp(exe, exe, "-d", out_dir, jasmin_file, (char *)NULL);
        _exit(127);
    }
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) return -1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

/* Fragment writers use open_memstream so the raw TAC survives the optimizer. */
static char *capture_symbols_json(void) {
    char *buf = NULL; size_t size = 0;
    FILE *m = open_memstream(&buf, &size);
    if (!m) return NULL;
    semantic_write_symbols_json(m);
    fclose(m);
    return buf;
}

static char *capture_tac_json(const TACProgram *tac) {
    char *buf = NULL; size_t size = 0;
    FILE *m = open_memstream(&buf, &size);
    if (!m) return NULL;
    tac_write_json(tac, m);
    fclose(m);
    return buf;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <source.upl>\n"
                        "  Writes <name>.tac, <name>.j, <name>.class and <name>.log next to the source.\n",
                argv[0]);
        return EXIT_FAILURE;
    }
    const char *input = argv[1];
    char *tac_path = derive_path(input, ".tac");
    char *opt_path = derive_path(input, ".opt.tac");
    char *j_path = derive_path(input, ".j");
    char *log_path = derive_path(input, ".log");
    char *class_path = derive_path(input, ".class");
    char *class_name = derive_class_name(input);
    char *out_dir = NULL;                             /* directory of the source file */
    {
        const char *name = path_basename(input);
        size_t dir_len = (size_t)(name - input);
        out_dir = (char *)malloc(dir_len + 2);
        if (out_dir) {
            if (dir_len == 0) strcpy(out_dir, ".");
            else { memcpy(out_dir, input, dir_len); out_dir[dir_len] = '\0'; }
        }
    }

    char *symbols_json = NULL;
    char *tac_json = NULL;
    int ok_paths = tac_path && opt_path && j_path && log_path && class_path && class_name && out_dir;
    diag_reset();

    if (!ok_paths) {
        diag_add("OTH", 0, "out of memory while building output file names");
    } else if (!strcmp(tac_path, input) || !strcmp(j_path, input) ||
               !strcmp(log_path, input) || !strcmp(class_path, input) || !strcmp(opt_path, input)) {
        diag_add("OTH", 0, "input file name collides with an output file name");
    } else {
        /* Remove stale outputs so that only files of this compilation remain. */
        remove(tac_path); remove(opt_path); remove(j_path); remove(class_path); remove(log_path);

        yyin = fopen(input, "r");
        if (!yyin) {
            perror("Cannot open source file");
            diag_add("OTH", 0, "cannot open source file '%s'", input);
        } else {
            root = NULL;
            lexical_error_count = 0;
            syntax_error_count = 0;
            int parse_status = yyparse();
            fclose(yyin);

            if (parse_status != 0 || lexical_error_count || syntax_error_count) {
                fprintf(stderr, "\nParsing failed: %d lexical error(s), %d syntax error(s).\n",
                        lexical_error_count, syntax_error_count);
                if (diag_count() == 0) diag_add("SYN", 0, "parsing failed");
            } else if (!root) {
                diag_add("AST", 0, "AST construction produced no program node");
            } else {
                printf("Syntax analysis: success.\n\nAST:\n");
                print_ast(root, 0);

                int semantic_errors = semantic_analyze(root);
                symbols_json = capture_symbols_json();   /* kept even when semantic analysis fails */
                if (semantic_errors != 0) {
                    if (diag_count() == 0) diag_add("SEM", 0, "semantic analysis failed");
                    fprintf(stderr, "\nSemantic analysis failed: %d error(s). TAC generation skipped.\n",
                            semantic_errors);
                } else {
                    printf("\nSemantic analysis: success.\n");
                    semantic_print_symbol_table();

                    TACProgram tac;
                    tac_init(&tac);
                    if (!tac_generate(root, &tac)) {
                        if (diag_count() == 0) diag_add("TAC", 0, "TAC generation failed");
                        fprintf(stderr, "TAC generation failed.\n");
                    } else {
                        tac_json = capture_tac_json(&tac);          /* raw TAC, as in the log example */
                        if (!tac_export(&tac, tac_path))
                            diag_add("OTH", 0, "cannot write %s", tac_path);

                        tac_optimize(&tac);                          /* optional bonus phase */
                        printf("\nTAC after optimization (constant propagation/folding):\n");
                        tac_print(&tac, stdout);
                        if (!tac_export(&tac, opt_path))
                            diag_add("OPT", 0, "cannot write %s", opt_path);

                        if (!valid_class_name(class_name)) {
                            diag_add("JVM", 0, "'%s' is not usable as a JVM class name", class_name);
                        } else if (!jasmin_generate(&tac, j_path, class_name)) {
                            if (diag_count() == 0) diag_add("JVM", 0, "Jasmin generation failed");
                            fprintf(stderr, "Jasmin generation failed.\n");
                        } else {
                            int rc = run_jasmin(j_path, out_dir);
                            if (rc != 0)
                                diag_add("JVM", 0, rc == 127 ? "cannot run the Jasmin assembler (set UPL_JASMIN or install jasmin)"
                                                              : "Jasmin assembler failed (exit code %d)", rc);
                            else if (access(class_path, F_OK) != 0)
                                diag_add("JVM", 0, "Jasmin did not produce %s", class_path);
                            else printf("Class generated: %s\n", class_path);
                        }
                    }
                    tac_free(&tac);
                }
            }
            free_ast(root);
            root = NULL;
        }
    }

    int failed = diag_count() != 0;
    if (ok_paths && strcmp(log_path, input) != 0) {
        if (!diag_write_log(log_path, path_basename(input), symbols_json, tac_json)) failed = 1;
    }
    free(symbols_json); free(tac_json);
    free(tac_path); free(opt_path); free(j_path); free(log_path);
    free(class_path); free(class_name); free(out_dir);
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
