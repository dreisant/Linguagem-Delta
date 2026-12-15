#ifndef TABELA_SIMBOLOS_H
#define TABELA_SIMBOLOS_H

#include <stdio.h>

#include "ast.h"

/* Mutabilidade de um identificador: val -> CONSTANTE, var -> MUTAVEL */
typedef enum {
    CONSTANTE,
    MUTAVEL
} Mutabilidade;

/* Entrada da tabela de simbolos */
typedef struct Simbolo {
    char *nome;                 /* nome do identificador                     */
    TipoDado tipo;              /* int ou float                              */
    Mutabilidade mutabilidade;  /* CONSTANTE (val) ou MUTAVEL (var)          */
    int inicializado;           /* ja recebeu valor (na ordem do programa)?  */
    int linha;                  /* linha da declaracao                       */

    /* Memoria do programa durante a execucao (interpretador) */
    int tem_valor;              /* ja recebeu valor em tempo de execucao?    */
    int valor_int;              /* valor atual, se tipo == TIPO_INT          */
    double valor_float;         /* valor atual, se tipo == TIPO_FLOAT        */
} Simbolo;

/*
 * Tabela de simbolos linear de escopo global unico (conforme a especificacao).
 * Os simbolos ficam em um vetor dinamico, na ordem de declaracao.
 */
typedef struct {
    Simbolo **itens;
    int quantidade;
    int capacidade;
} TabelaSimbolos;

TabelaSimbolos *ts_criar(void);
void ts_liberar(TabelaSimbolos *tabela);

/* Retorna o simbolo com o nome dado, ou NULL se nao existir */
Simbolo *ts_buscar(const TabelaSimbolos *tabela, const char *nome);

/* Insere um novo simbolo (o nome e copiado). Nao verifica duplicidade. */
Simbolo *ts_inserir(TabelaSimbolos *tabela, const char *nome, TipoDado tipo,
                    Mutabilidade mutabilidade, int inicializado, int linha);

/* Imprime a tabela; com mostrar_valores != 0, inclui o valor atual de cada simbolo */
void ts_imprimir(FILE *saida, const TabelaSimbolos *tabela, int mostrar_valores);

#endif /* TABELA_SIMBOLOS_H */
