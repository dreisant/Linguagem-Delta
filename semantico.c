#include "semantico.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

/*
 * Analise semantica da linguagem Delta.
 *
 * Regras verificadas (conforme a especificacao):
 *   1. '/' sempre produz float.
 *   2. '//' exige operandos int e produz int.
 *   3. Promocao numerica: em +, -, *, ^ com int e float, o resultado e float.
 *   4. Atribuicao: float recebe int (promocao); int nao recebe float (perda de precisao).
 *   5. Constantes (val) nao podem ser reatribuidas.
 *   6. Identificadores devem ser declarados antes do uso e nao podem ser redeclarados.
 * Verificacoes adicionais:
 *   - literais inteiros devem caber em 32 bits com sinal;
 *   - uso de variavel que ainda nao recebeu valor gera um aviso.
 */

typedef struct {
    TabelaSimbolos *tabela;
    ResultadoSemantico resultado;
} Contexto;

static void erro(Contexto *ctx, int linha, const char *formato, ...) {
    va_list args;
    va_start(args, formato);
    fprintf(stderr, "Erro semantico na linha %d: ", linha);
    vfprintf(stderr, formato, args);
    fprintf(stderr, "\n");
    va_end(args);
    ctx->resultado.erros++;
}

static void aviso(Contexto *ctx, int linha, const char *formato, ...) {
    va_list args;
    va_start(args, formato);
    fprintf(stderr, "Aviso na linha %d: ", linha);
    vfprintf(stderr, formato, args);
    fprintf(stderr, "\n");
    va_end(args);
    ctx->resultado.avisos++;
}

static int eh_numerico(TipoDado t) {
    return t == TIPO_INT || t == TIPO_FLOAT;
}

/* ------------------------------------------------------------------ */
/* Expressoes                                                           */
/* ------------------------------------------------------------------ */

static TipoDado analisar_expressao(Contexto *ctx, No *no);

static TipoDado analisar_id(Contexto *ctx, No *no) {
    Simbolo *s = ts_buscar(ctx->tabela, no->nome);
    if (s == NULL) {
        erro(ctx, no->linha, "identificador '%s' nao declarado", no->nome);
        return TIPO_ERRO;
    }
    no->simbolo = s;
    if (!s->inicializado) {
        aviso(ctx, no->linha, "'%s' pode estar sendo usada antes de receber um valor", no->nome);
    }
    return s->tipo;
}

static TipoDado analisar_op_arit(Contexto *ctx, No *no) {
    TipoDado esq = analisar_expressao(ctx, no->filhos[0]);
    TipoDado dir = analisar_expressao(ctx, no->filhos[1]);

    if (esq == TIPO_ERRO || dir == TIPO_ERRO) {
        return TIPO_ERRO;
    }

    switch (no->op) {
        case OPER_DIV_REAL:
            /* Regra 1: a divisao real sempre produz float */
            return TIPO_FLOAT;

        case OPER_DIV_INT:
            /* Regra 2: a divisao inteira exige operandos int */
            if (esq != TIPO_INT || dir != TIPO_INT) {
                erro(ctx, no->linha,
                     "o operador '//' exige operandos do tipo int, mas recebeu %s // %s",
                     ast_nome_tipo(esq), ast_nome_tipo(dir));
                return TIPO_ERRO;
            }
            return TIPO_INT;

        default:
            /* Regra 3: promocao numerica de int para float */
            return (esq == TIPO_FLOAT || dir == TIPO_FLOAT) ? TIPO_FLOAT : TIPO_INT;
    }
}

static TipoDado analisar_op_rel(Contexto *ctx, No *no) {
    TipoDado esq = analisar_expressao(ctx, no->filhos[0]);
    TipoDado dir = analisar_expressao(ctx, no->filhos[1]);
    if (esq == TIPO_ERRO || dir == TIPO_ERRO) {
        return TIPO_ERRO;
    }
    return TIPO_LOGICO;
}

static TipoDado analisar_expr_if(Contexto *ctx, No *no) {
    TipoDado cond = analisar_expressao(ctx, no->filhos[0]);
    TipoDado entao = analisar_expressao(ctx, no->filhos[1]);
    TipoDado senao = analisar_expressao(ctx, no->filhos[2]);

    if (cond == TIPO_ERRO || entao == TIPO_ERRO || senao == TIPO_ERRO) {
        return TIPO_ERRO;
    }
    /* Se um dos ramos for float, o resultado e float (promocao) */
    return (entao == TIPO_FLOAT || senao == TIPO_FLOAT) ? TIPO_FLOAT : TIPO_INT;
}

static TipoDado analisar_expressao(Contexto *ctx, No *no) {
    TipoDado tipo = TIPO_ERRO;

    switch (no->tipo) {
        case NO_NUM_INT:
            if (no->valor_int > INT32_MAX) {
                erro(ctx, no->linha,
                     "o numero inteiro %lld e grande demais para o tipo int (maximo %d)",
                     no->valor_int, INT32_MAX);
                tipo = TIPO_ERRO;
            } else {
                tipo = TIPO_INT;
            }
            break;
        case NO_NUM_FLOAT:
            tipo = TIPO_FLOAT;
            break;
        case NO_ID:
            tipo = analisar_id(ctx, no);
            break;
        case NO_OP_ARIT:
            tipo = analisar_op_arit(ctx, no);
            break;
        case NO_OP_REL:
            tipo = analisar_op_rel(ctx, no);
            break;
        case NO_EXPR_IF:
            tipo = analisar_expr_if(ctx, no);
            break;
        default:
            /* Comandos nao aparecem em posicao de expressao */
            tipo = TIPO_ERRO;
            break;
    }

    no->tipo_expr = tipo;
    return tipo;
}

/* Regra 4: compatibilidade de tipos em atribuicoes e inicializacoes */
static void verificar_atribuicao(Contexto *ctx, int linha, const char *nome,
                                 TipoDado destino, TipoDado valor) {
    if (!eh_numerico(valor)) {
        return; /* erro ja reportado na expressao */
    }
    if (destino == TIPO_INT && valor == TIPO_FLOAT) {
        erro(ctx, linha,
             "perda de precisao: '%s' e do tipo int e nao pode receber um valor float",
             nome);
    }
}

/* ------------------------------------------------------------------ */
/* Comandos                                                             */
/* ------------------------------------------------------------------ */

static void analisar_sentencas(Contexto *ctx, No *lista);

static void analisar_declaracao(Contexto *ctx, No *no) {
    No *init = no->filhos[0];

    /* A expressao de inicializacao e analisada antes de o nome existir:
       'var x: int = x + 1;' usa um 'x' ainda nao declarado. */
    TipoDado tipo_init = TIPO_INDEFINIDO;
    if (init != NULL) {
        tipo_init = analisar_expressao(ctx, init);
    }

    /* Regra 6: unicidade */
    Simbolo *existente = ts_buscar(ctx->tabela, no->nome);
    if (existente != NULL) {
        erro(ctx, no->linha, "identificador '%s' ja foi declarado na linha %d",
             no->nome, existente->linha);
        return;
    }

    if (init != NULL) {
        verificar_atribuicao(ctx, no->linha, no->nome, no->tipo_dado, tipo_init);
    }

    no->simbolo = ts_inserir(ctx->tabela, no->nome, no->tipo_dado,
                             no->tipo == NO_DECL_VAL ? CONSTANTE : MUTAVEL,
                             init != NULL, no->linha);
}

static void analisar_atribuicao(Contexto *ctx, No *no) {
    TipoDado tipo_valor = analisar_expressao(ctx, no->filhos[0]);

    Simbolo *s = ts_buscar(ctx->tabela, no->nome);
    if (s == NULL) {
        /* Regra 6: declaracao previa */
        erro(ctx, no->linha, "identificador '%s' nao declarado", no->nome);
        return;
    }
    no->simbolo = s;

    /* Regra 5: imutabilidade de constantes */
    if (s->mutabilidade == CONSTANTE) {
        erro(ctx, no->linha,
             "'%s' e uma constante (val, declarada na linha %d) e nao pode receber outro valor",
             no->nome, s->linha);
        return;
    }

    verificar_atribuicao(ctx, no->linha, no->nome, s->tipo, tipo_valor);
    s->inicializado = 1;
}

static void analisar_sentenca(Contexto *ctx, No *no) {
    switch (no->tipo) {
        case NO_DECL_VAL:
        case NO_DECL_VAR:
            analisar_declaracao(ctx, no);
            break;
        case NO_ATRIBUICAO:
            analisar_atribuicao(ctx, no);
            break;
        case NO_IF:
            analisar_expressao(ctx, no->filhos[0]);
            analisar_sentencas(ctx, no->filhos[1]->filhos[0]);
            if (no->filhos[2] != NULL) {
                analisar_sentencas(ctx, no->filhos[2]->filhos[0]);
            }
            break;
        case NO_WHILE:
            analisar_expressao(ctx, no->filhos[0]);
            analisar_sentencas(ctx, no->filhos[1]->filhos[0]);
            break;
        case NO_PRINT:
            analisar_expressao(ctx, no->filhos[0]);
            break;
        default:
            break;
    }
}

static void analisar_sentencas(Contexto *ctx, No *lista) {
    for (No *s = lista; s != NULL; s = s->prox) {
        analisar_sentenca(ctx, s);
    }
}

ResultadoSemantico analisar_semantica(No *raiz, TabelaSimbolos *tabela) {
    Contexto ctx;
    ctx.tabela = tabela;
    ctx.resultado.erros = 0;
    ctx.resultado.avisos = 0;

    if (raiz != NULL) {
        analisar_sentencas(&ctx, raiz->filhos[0]);
    }
    return ctx.resultado;
}
