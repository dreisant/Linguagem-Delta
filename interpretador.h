#ifndef INTERPRETADOR_H
#define INTERPRETADOR_H

#include <stdio.h>

#include "ast.h"

/*
 * Executa um programa Delta percorrendo a AST ja verificada pela analise
 * semantica. Os valores das variaveis ficam na propria tabela de simbolos
 * (escopo global unico). A saida dos comandos print vai para 'saida'.
 *
 * Retorna 0 se o programa terminou normalmente, ou 1 se houve erro de
 * execucao (mensagem impressa em stderr).
 */
int interpretar(No *raiz, FILE *saida);

#endif /* INTERPRETADOR_H */
