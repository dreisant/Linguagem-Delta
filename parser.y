%code requires {
#include "ast.h"
}

%{
#include <stdio.h>
#include <stdlib.h>

#include "ast.h"

extern int yylex(void);
extern int yylineno;
extern char *yytext;
extern FILE *yyin;
extern int erros_lexicos;

int erros_sintaticos = 0;

/* Raiz da AST construida pelas acoes semanticas */
No *raiz_ast = NULL;

void yyerror(const char *s);
%}

%define parse.error verbose
%locations

%union {
    No *no;
    char *str;
    long ival;
    double fval;
    TipoDado tipo;
    Operador op;
}

%token VAL "val"
%token VAR "var"
%token INT "int"
%token FLOAT "float"
%token IF "if"
%token ELSE "else"
%token WHILE "while"
%token PRINT "print"

%token <str>  ID "identificador"
%token <ival> NUM_INT "numero inteiro"
%token <fval> NUM_FLOAT "numero float"

%token OP_SOMA "+"
%token OP_SUB "-"
%token OP_MULT "*"
%token OP_DIV_REAL "/"
%token OP_DIV_INT "//"
%token OP_POT "^"

%token OP_IGUAL "=="
%token OP_DIF "!="
%token OP_MENOR "<"
%token OP_MENOR_IGUAL "<="
%token OP_MAIOR ">"
%token OP_MAIOR_IGUAL ">="

%token OP_ATRIB "="

%token ABRE_PAR "("
%token FECHA_PAR ")"
%token ABRE_CHAVE "{"
%token FECHA_CHAVE "}"
%token DOIS_PONTOS ":"
%token PONTO_VIRGULA ";"

%token ERRO_LEXICO "caractere invalido"

/* 'programa' nao tem tipo: o Bison chamaria o %destructor sobre o simbolo
   inicial ao aceitar a entrada; a raiz e entregue via raiz_ast. */
%type <no> lista_sentencas sentenca
%type <no> declaracao atribuicao bloco
%type <no> comando_condicional comando_repeticao comando_impressao
%type <no> expressao_relacional expressao expressao_if
%type <no> expressao_arit termo fator_potencia fator
%type <tipo> tipo
%type <op> op_relacional

/* Libera valores descartados durante a recuperacao/abandono por erro */
%destructor { free($$); } <str>
%destructor { ast_liberar($$); } <no>

%start programa

%%

programa
    : lista_sentencas
        { raiz_ast = ast_programa($1, @1.first_line); }
    ;

lista_sentencas
    : lista_sentencas sentenca
        { $$ = ast_lista_append($1, $2); }
    | sentenca
        { $$ = $1; }
    ;

sentenca
    : declaracao            { $$ = $1; }
    | atribuicao            { $$ = $1; }
    | comando_condicional   { $$ = $1; }
    | comando_repeticao     { $$ = $1; }
    | comando_impressao     { $$ = $1; }
    ;

declaracao
    : VAL ID DOIS_PONTOS tipo OP_ATRIB expressao PONTO_VIRGULA
        { $$ = ast_declaracao(NO_DECL_VAL, $2, $4, $6, @1.first_line); }
    | VAR ID DOIS_PONTOS tipo OP_ATRIB expressao PONTO_VIRGULA
        { $$ = ast_declaracao(NO_DECL_VAR, $2, $4, $6, @1.first_line); }
    | VAR ID DOIS_PONTOS tipo PONTO_VIRGULA
        { $$ = ast_declaracao(NO_DECL_VAR, $2, $4, NULL, @1.first_line); }
    ;

tipo
    : INT       { $$ = TIPO_INT; }
    | FLOAT     { $$ = TIPO_FLOAT; }
    ;

atribuicao
    : ID OP_ATRIB expressao PONTO_VIRGULA
        { $$ = ast_atribuicao($1, $3, @1.first_line); }
    ;

bloco
    : ABRE_CHAVE lista_sentencas FECHA_CHAVE
        { $$ = ast_bloco($2, @1.first_line); }
    ;

comando_condicional
    : IF ABRE_PAR expressao_relacional FECHA_PAR bloco
        { $$ = ast_if($3, $5, NULL, @1.first_line); }
    | IF ABRE_PAR expressao_relacional FECHA_PAR bloco ELSE bloco
        { $$ = ast_if($3, $5, $7, @1.first_line); }
    ;

comando_repeticao
    : WHILE ABRE_PAR expressao_relacional FECHA_PAR bloco
        { $$ = ast_while($3, $5, @1.first_line); }
    ;

comando_impressao
    : PRINT ABRE_PAR expressao FECHA_PAR PONTO_VIRGULA
        { $$ = ast_print($3, @1.first_line); }
    ;

expressao_relacional
    : expressao op_relacional expressao
        { $$ = ast_op_rel($2, $1, $3, @2.first_line); }
    ;

op_relacional
    : OP_IGUAL          { $$ = OPER_IGUAL; }
    | OP_DIF            { $$ = OPER_DIF; }
    | OP_MENOR          { $$ = OPER_MENOR; }
    | OP_MENOR_IGUAL    { $$ = OPER_MENOR_IGUAL; }
    | OP_MAIOR          { $$ = OPER_MAIOR; }
    | OP_MAIOR_IGUAL    { $$ = OPER_MAIOR_IGUAL; }
    ;

expressao
    : expressao_if      { $$ = $1; }
    | expressao_arit    { $$ = $1; }
    ;

expressao_if
    : IF ABRE_PAR expressao_relacional FECHA_PAR expressao ELSE expressao
        { $$ = ast_expr_if($3, $5, $7, @1.first_line); }
    ;

expressao_arit
    : expressao_arit OP_SOMA termo
        { $$ = ast_op_arit(OPER_SOMA, $1, $3, @2.first_line); }
    | expressao_arit OP_SUB termo
        { $$ = ast_op_arit(OPER_SUB, $1, $3, @2.first_line); }
    | termo
        { $$ = $1; }
    ;

termo
    : termo OP_MULT fator_potencia
        { $$ = ast_op_arit(OPER_MULT, $1, $3, @2.first_line); }
    | termo OP_DIV_REAL fator_potencia
        { $$ = ast_op_arit(OPER_DIV_REAL, $1, $3, @2.first_line); }
    | termo OP_DIV_INT fator_potencia
        { $$ = ast_op_arit(OPER_DIV_INT, $1, $3, @2.first_line); }
    | fator_potencia
        { $$ = $1; }
    ;

fator_potencia
    : fator OP_POT fator_potencia
        { $$ = ast_op_arit(OPER_POT, $1, $3, @2.first_line); }
    | fator
        { $$ = $1; }
    ;

fator
    : ID
        { $$ = ast_id($1, @1.first_line); }
    | NUM_INT
        { $$ = ast_num_int($1, @1.first_line); }
    | NUM_FLOAT
        { $$ = ast_num_float($1, @1.first_line); }
    | ABRE_PAR expressao FECHA_PAR
        { $$ = $2; /* parenteses so agrupam: nao geram no na AST */ }
    ;

%%

void yyerror(const char *s) {
    erros_sintaticos++;
    const char *token_atual = (yytext != NULL && yytext[0] != '\0') ? yytext : "EOF";
    fprintf(stderr, "Erro sintatico na linha %d (proximo a '%s'): %s\n",
            yylineno, token_atual, s);
}

int main(int argc, char **argv) {
    int abriu_arquivo = 0;

    if (argc > 1) {
        yyin = fopen(argv[1], "r");
        if (yyin == NULL) {
            perror(argv[1]);
            return 1;
        }
        abriu_arquivo = 1;
    } else {
        yyin = stdin;
    }

    int resultado = yyparse();

    if (abriu_arquivo && yyin != NULL) {
        fclose(yyin);
    }

    if (resultado == 0 && erros_lexicos == 0 && erros_sintaticos == 0) {
        printf("Analise lexica e sintatica concluida com sucesso.\n\n");
        printf("=== Arvore Sintatica Abstrata (AST) ===\n");
        ast_imprimir(stdout, raiz_ast);
        ast_liberar(raiz_ast);
        return 0;
    }

    ast_liberar(raiz_ast);
    fprintf(stderr, "Analise encerrada com falhas (%d erro(s) lexico(s), %d erro(s) sintatico(s)).\n",
            erros_lexicos, erros_sintaticos);
    return 1;
}
