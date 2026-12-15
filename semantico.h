#ifndef SEMANTICO_H
#define SEMANTICO_H

#include "ast.h"
#include "tabela_simbolos.h"

/* Resultado da analise semantica */
typedef struct {
    int erros;
    int avisos;
} ResultadoSemantico;

/*
 * Percorre a AST, preenche a tabela de simbolos, anota o tipo de cada
 * expressao (campo tipo_expr) e liga identificadores aos seus simbolos
 * (campo simbolo). Erros e avisos sao impressos em stderr.
 */
ResultadoSemantico analisar_semantica(No *raiz, TabelaSimbolos *tabela);

#endif /* SEMANTICO_H */
