#ifndef AST_H
#define AST_H

#include <stddef.h>
#include <stdio.h>

/* Tipos de nos da Arvore Sintatica Abstrata (AST) da linguagem Delta */
typedef enum {
    /* Estrutura e comandos */
    NO_PROGRAMA,        /* lista de sentencas do programa */
    NO_BLOCO,           /* lista de sentencas entre { } */
    NO_DECL_VAL,        /* val id : tipo = expr ;          */
    NO_DECL_VAR,        /* var id : tipo [= expr] ;        */
    NO_ATRIBUICAO,      /* id = expr ;                     */
    NO_IF,              /* if (rel) bloco [else bloco]     */
    NO_WHILE,           /* while (rel) bloco               */
    NO_PRINT,           /* print(expr) ;                   */

    /* Expressoes */
    NO_EXPR_IF,         /* if (rel) expr else expr         */
    NO_OP_ARIT,         /* + - * / // ^                    */
    NO_OP_REL,          /* == != < <= > >=                 */
    NO_ID,              /* uso de identificador            */
    NO_NUM_INT,         /* literal inteiro                 */
    NO_NUM_FLOAT        /* literal de ponto flutuante      */
} TipoNo;

/*
 * Tipos de dados.
 * Apenas TIPO_INT e TIPO_FLOAT podem ser declarados; os demais sao usados
 * pela analise semantica para anotar as expressoes da AST.
 */
typedef enum {
    TIPO_INDEFINIDO,    /* expressao ainda nao analisada           */
    TIPO_INT,
    TIPO_FLOAT,
    TIPO_LOGICO,        /* resultado de expressao relacional        */
    TIPO_ERRO           /* expressao com erro semantico (evita erros em cascata) */
} TipoDado;

/* Operadores aritmeticos e relacionais */
typedef enum {
    OPER_SOMA,
    OPER_SUB,
    OPER_MULT,
    OPER_DIV_REAL,
    OPER_DIV_INT,
    OPER_POT,
    OPER_IGUAL,
    OPER_DIF,
    OPER_MENOR,
    OPER_MENOR_IGUAL,
    OPER_MAIOR,
    OPER_MAIOR_IGUAL
} Operador;

#define AST_MAX_FILHOS 3

struct Simbolo;  /* definido em tabela_simbolos.h */

/*
 * No generico da AST.
 *
 * Uso dos campos por tipo de no:
 *   NO_PROGRAMA / NO_BLOCO : filhos[0] = primeira sentenca (encadeadas por 'prox')
 *   NO_DECL_VAL / NO_DECL_VAR : nome, tipo_dado, filhos[0] = inicializacao (ou NULL)
 *   NO_ATRIBUICAO          : nome, filhos[0] = expressao
 *   NO_IF                  : filhos[0] = condicao, [1] = bloco then, [2] = bloco else (ou NULL)
 *   NO_WHILE               : filhos[0] = condicao, [1] = bloco
 *   NO_PRINT               : filhos[0] = expressao
 *   NO_EXPR_IF             : filhos[0] = condicao, [1] = expr then, [2] = expr else
 *   NO_OP_ARIT / NO_OP_REL : op, filhos[0] = esquerda, [1] = direita
 *   NO_ID                  : nome
 *   NO_NUM_INT             : valor_int
 *   NO_NUM_FLOAT           : valor_float
 *
 * Campos preenchidos pela analise semantica:
 *   tipo_expr : tipo resultante de cada expressao
 *   simbolo   : entrada da tabela de simbolos (declaracoes, atribuicoes e NO_ID)
 */
typedef struct No {
    TipoNo tipo;
    int linha;

    char *nome;
    TipoDado tipo_dado;
    Operador op;
    long long valor_int;
    double valor_float;

    TipoDado tipo_expr;
    struct Simbolo *simbolo;

    struct No *filhos[AST_MAX_FILHOS];
    struct No *prox;    /* proxima sentenca em uma lista */
} No;

/* Construtores */
No *ast_programa(No *sentencas, int linha);
No *ast_bloco(No *sentencas, int linha);
No *ast_declaracao(TipoNo tipo, char *nome, TipoDado tipo_dado, No *init, int linha);
No *ast_atribuicao(char *nome, No *expr, int linha);
No *ast_if(No *cond, No *entao, No *senao, int linha);
No *ast_while(No *cond, No *corpo, int linha);
No *ast_print(No *expr, int linha);
No *ast_expr_if(No *cond, No *entao, No *senao, int linha);
No *ast_op_arit(Operador op, No *esq, No *dir, int linha);
No *ast_op_rel(Operador op, No *esq, No *dir, int linha);
No *ast_id(char *nome, int linha);
No *ast_num_int(long long valor, int linha);
No *ast_num_float(double valor, int linha);

/* Acrescenta 'novo' ao final da lista encadeada iniciada em 'lista'; retorna o inicio */
No *ast_lista_append(No *lista, No *novo);

/* Utilitarios */
const char *ast_nome_tipo(TipoDado t);
const char *ast_simbolo_operador(Operador op);
/* Escreve um float sempre com parte fracionaria visivel (ex.: 2 -> "2.0") */
void ast_formatar_float(char *buf, size_t tam, double v);

/* Impressao em formato de arvore e liberacao de memoria */
void ast_imprimir(FILE *saida, const No *raiz);
void ast_liberar(No *raiz);

#endif /* AST_H */
