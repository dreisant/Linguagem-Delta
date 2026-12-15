#include "tabela_simbolos.h"

#include <stdlib.h>
#include <string.h>

static void *alocar(size_t tamanho) {
    void *p = malloc(tamanho);
    if (p == NULL) {
        fprintf(stderr, "Erro fatal: memoria insuficiente para a tabela de simbolos.\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

TabelaSimbolos *ts_criar(void) {
    TabelaSimbolos *tabela = alocar(sizeof(TabelaSimbolos));
    tabela->itens = NULL;
    tabela->quantidade = 0;
    tabela->capacidade = 0;
    return tabela;
}

void ts_liberar(TabelaSimbolos *tabela) {
    if (tabela == NULL) {
        return;
    }
    for (int i = 0; i < tabela->quantidade; i++) {
        free(tabela->itens[i]->nome);
        free(tabela->itens[i]);
    }
    free(tabela->itens);
    free(tabela);
}

Simbolo *ts_buscar(const TabelaSimbolos *tabela, const char *nome) {
    for (int i = 0; i < tabela->quantidade; i++) {
        if (strcmp(tabela->itens[i]->nome, nome) == 0) {
            return tabela->itens[i];
        }
    }
    return NULL;
}

Simbolo *ts_inserir(TabelaSimbolos *tabela, const char *nome, TipoDado tipo,
                    Mutabilidade mutabilidade, int inicializado, int linha) {
    if (tabela->quantidade == tabela->capacidade) {
        int nova = tabela->capacidade == 0 ? 16 : tabela->capacidade * 2;
        Simbolo **itens = realloc(tabela->itens, (size_t)nova * sizeof(Simbolo *));
        if (itens == NULL) {
            fprintf(stderr, "Erro fatal: memoria insuficiente para a tabela de simbolos.\n");
            exit(EXIT_FAILURE);
        }
        tabela->itens = itens;
        tabela->capacidade = nova;
    }

    Simbolo *s = alocar(sizeof(Simbolo));
    memset(s, 0, sizeof(Simbolo));
    s->nome = alocar(strlen(nome) + 1);
    strcpy(s->nome, nome);
    s->tipo = tipo;
    s->mutabilidade = mutabilidade;
    s->inicializado = inicializado;
    s->linha = linha;

    tabela->itens[tabela->quantidade++] = s;
    return s;
}

void ts_imprimir(FILE *saida, const TabelaSimbolos *tabela, int mostrar_valores) {
    if (tabela->quantidade == 0) {
        fprintf(saida, "(tabela vazia)\n");
        return;
    }

    /* Largura da coluna de nomes ajustada ao maior identificador */
    int largura = 4;
    for (int i = 0; i < tabela->quantidade; i++) {
        int n = (int)strlen(tabela->itens[i]->nome);
        if (n > largura) {
            largura = n;
        }
    }

    fprintf(saida, "%-*s  %-6s  %-12s  %-12s  %-5s",
            largura, "nome", "tipo", "mutabilidade", "inicializado", "linha");
    if (mostrar_valores) {
        fprintf(saida, "  valor");
    }
    fprintf(saida, "\n");

    for (int i = 0; i < tabela->quantidade; i++) {
        const Simbolo *s = tabela->itens[i];
        fprintf(saida, "%-*s  %-6s  %-12s  %-12s  %-5d",
                largura, s->nome, ast_nome_tipo(s->tipo),
                s->mutabilidade == CONSTANTE ? "CONSTANTE" : "MUTAVEL",
                s->inicializado ? "sim" : "nao", s->linha);
        if (mostrar_valores) {
            if (!s->tem_valor) {
                fprintf(saida, "  (sem valor)");
            } else if (s->tipo == TIPO_INT) {
                fprintf(saida, "  %d", s->valor_int);
            } else {
                char buf[64];
                ast_formatar_float(buf, sizeof(buf), s->valor_float);
                fprintf(saida, "  %s", buf);
            }
        }
        fprintf(saida, "\n");
    }
}
