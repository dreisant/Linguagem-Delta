#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "interpretador.h"
#include "semantico.h"
#include "tabela_simbolos.h"

/* Definidos pelo Flex (lexer.l) e pelo Bison (parser.y) */
extern FILE *yyin;
extern int yyparse(void);
extern int yylex_destroy(void);
extern int erros_lexicos;
extern int erros_sintaticos;
extern No *raiz_ast;

/* Codigos de saida */
#define SAIDA_OK              0
#define SAIDA_ERRO_COMPILACAO 1   /* erro lexico, sintatico ou semantico */
#define SAIDA_ERRO_EXECUCAO   2   /* erro durante a execucao do programa  */

static void uso(const char *programa) {
    fprintf(stderr,
            "Uso: %s [opcoes] [arquivo.dt]\n"
            "\n"
            "Compila e executa um programa Delta. Sem arquivo, le da entrada padrao.\n"
            "\n"
            "Opcoes:\n"
            "  --ast          mostra a arvore sintatica abstrata (AST) anotada com tipos\n"
            "  --tabela       mostra a tabela de simbolos ao final da execucao\n"
            "  --nao-executar faz apenas as analises (lexica, sintatica e semantica)\n"
            "  -h, --ajuda    mostra esta mensagem\n",
            programa);
}

int main(int argc, char **argv) {
    int mostrar_ast = 0;
    int mostrar_tabela = 0;
    int executar = 1;
    const char *arquivo = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--ast") == 0) {
            mostrar_ast = 1;
        } else if (strcmp(argv[i], "--tabela") == 0) {
            mostrar_tabela = 1;
        } else if (strcmp(argv[i], "--nao-executar") == 0) {
            executar = 0;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--ajuda") == 0) {
            uso(argv[0]);
            return SAIDA_OK;
        } else if (argv[i][0] == '-' && argv[i][1] != '\0') {
            fprintf(stderr, "Opcao desconhecida: %s\n\n", argv[i]);
            uso(argv[0]);
            return SAIDA_ERRO_COMPILACAO;
        } else if (arquivo == NULL) {
            arquivo = argv[i];
        } else {
            fprintf(stderr, "Informe apenas um arquivo.\n\n");
            uso(argv[0]);
            return SAIDA_ERRO_COMPILACAO;
        }
    }

    if (arquivo != NULL) {
        yyin = fopen(arquivo, "r");
        if (yyin == NULL) {
            perror(arquivo);
            return SAIDA_ERRO_COMPILACAO;
        }
    } else {
        yyin = stdin;
    }

    /* Fases 1 e 2: analise lexica e sintatica (constroi a AST) */
    int resultado = yyparse();

    if (arquivo != NULL) {
        fclose(yyin);
    }
    yylex_destroy();

    if (resultado != 0 || erros_lexicos > 0 || erros_sintaticos > 0) {
        ast_liberar(raiz_ast);
        fprintf(stderr, "Analise encerrada com falhas (%d erro(s) lexico(s), %d erro(s) sintatico(s)).\n",
                erros_lexicos, erros_sintaticos);
        return SAIDA_ERRO_COMPILACAO;
    }

    /* Fase 3: analise semantica (tabela de simbolos e verificacao de tipos) */
    TabelaSimbolos *tabela = ts_criar();
    ResultadoSemantico sem = analisar_semantica(raiz_ast, tabela);

    if (sem.erros > 0) {
        fprintf(stderr, "Analise encerrada com falhas (%d erro(s) semantico(s), %d aviso(s)).\n",
                sem.erros, sem.avisos);
        ts_liberar(tabela);
        ast_liberar(raiz_ast);
        return SAIDA_ERRO_COMPILACAO;
    }

    if (mostrar_ast) {
        printf("=== Arvore Sintatica Abstrata (AST) anotada com tipos ===\n");
        ast_imprimir(stdout, raiz_ast);
        printf("\n");
    }

    /* Fase 4: execucao (interpretador da AST) */
    int codigo = SAIDA_OK;
    if (executar) {
        if (mostrar_ast || mostrar_tabela) {
            printf("=== Saida do programa ===\n");
        }
        if (interpretar(raiz_ast, stdout) != 0) {
            codigo = SAIDA_ERRO_EXECUCAO;
        }
    } else {
        printf("Analise lexica, sintatica e semantica concluida com sucesso (%d aviso(s)).\n",
               sem.avisos);
    }

    if (mostrar_tabela) {
        printf("\n=== Tabela de Simbolos ===\n");
        ts_imprimir(stdout, tabela, executar);
    }

    ts_liberar(tabela);
    ast_liberar(raiz_ast);
    return codigo;
}
