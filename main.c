#include <stdio.h>
#include <stdlib.h>

#include "ast.h"
#include "semantico.h"
#include "tabela_simbolos.h"

/* Definidos pelo Flex (lexer.l) e pelo Bison (parser.y) */
extern FILE *yyin;
extern int yyparse(void);
extern int yylex_destroy(void);
extern int erros_lexicos;
extern int erros_sintaticos;
extern No *raiz_ast;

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

    /* Fases 1 e 2: analise lexica e sintatica (constroi a AST) */
    int resultado = yyparse();

    if (abriu_arquivo) {
        fclose(yyin);
    }
    yylex_destroy();

    if (resultado != 0 || erros_lexicos > 0 || erros_sintaticos > 0) {
        ast_liberar(raiz_ast);
        fprintf(stderr, "Analise encerrada com falhas (%d erro(s) lexico(s), %d erro(s) sintatico(s)).\n",
                erros_lexicos, erros_sintaticos);
        return 1;
    }

    /* Fase 3: analise semantica (tabela de simbolos e verificacao de tipos) */
    TabelaSimbolos *tabela = ts_criar();
    ResultadoSemantico sem = analisar_semantica(raiz_ast, tabela);

    if (sem.erros > 0) {
        fprintf(stderr, "Analise encerrada com falhas (%d erro(s) semantico(s), %d aviso(s)).\n",
                sem.erros, sem.avisos);
        ts_liberar(tabela);
        ast_liberar(raiz_ast);
        return 1;
    }

    printf("Analise lexica, sintatica e semantica concluida com sucesso (%d aviso(s)).\n\n",
           sem.avisos);
    printf("=== Arvore Sintatica Abstrata (AST) anotada com tipos ===\n");
    ast_imprimir(stdout, raiz_ast);
    printf("\n=== Tabela de Simbolos ===\n");
    ts_imprimir(stdout, tabela);

    ts_liberar(tabela);
    ast_liberar(raiz_ast);
    return 0;
}
