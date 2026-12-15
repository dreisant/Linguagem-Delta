%option noyywrap
%option yylineno
%option nounput
%option noinput

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"

int erros_lexicos = 0;

/* Atualiza a localizacao (linha) de cada token para as acoes semanticas */
#define YY_USER_ACTION \
    yylloc.first_line = yylloc.last_line = yylineno;

static char *copiar_lexema(const char *s) {
    char *copia = strdup(s);
    if (copia == NULL) {
        fprintf(stderr, "Erro fatal: memoria insuficiente.\n");
        exit(EXIT_FAILURE);
    }
    return copia;
}
%}

DIGITO   [0-9]
LETRA    [a-zA-Z_]
ID_CHAR  [a-zA-Z0-9_]

%%

[ \t\r\n]+              { /* Ignora espacos em branco e quebras de linha */ }
#[^\n]*                 { /* Ignora comentarios de linha unica */ }

"val"                   { return VAL; }
"var"                   { return VAR; }
"int"                   { return INT; }
"float"                 { return FLOAT; }
"if"                    { return IF; }
"else"                  { return ELSE; }
"while"                 { return WHILE; }
"print"                 { return PRINT; }

{DIGITO}+\.{DIGITO}+    { yylval.fval = strtod(yytext, NULL); return NUM_FLOAT; }
{DIGITO}+               { yylval.ival = strtoll(yytext, NULL, 10); return NUM_INT; }
{LETRA}{ID_CHAR}*       { yylval.str = copiar_lexema(yytext); return ID; }

"//"                    { return OP_DIV_INT; }
"=="                    { return OP_IGUAL; }
"!="                    { return OP_DIF; }
"<="                    { return OP_MENOR_IGUAL; }
">="                    { return OP_MAIOR_IGUAL; }

"+"                     { return OP_SOMA; }
"-"                     { return OP_SUB; }
"*"                     { return OP_MULT; }
"/"                     { return OP_DIV_REAL; }
"^"                     { return OP_POT; }
"<"                     { return OP_MENOR; }
">"                     { return OP_MAIOR; }
"="                     { return OP_ATRIB; }

"("                     { return ABRE_PAR; }
")"                     { return FECHA_PAR; }
"{"                     { return ABRE_CHAVE; }
"}"                     { return FECHA_CHAVE; }
":"                     { return DOIS_PONTOS; }
";"                     { return PONTO_VIRGULA; }

.                       {
                            fprintf(stderr, "Erro lexico na linha %d: caractere nao reconhecido '%s'\n",
                                    yylineno, yytext);
                            erros_lexicos++;
                            return ERRO_LEXICO;
                        }

%%
