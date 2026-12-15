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

void ts_imprimir(FILE *saida, const TabelaSimbolos *tabela);

#endif /* TABELA_SIMBOLOS_H */
