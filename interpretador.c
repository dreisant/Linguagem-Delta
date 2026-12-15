#include "interpretador.h"

#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>

#include "tabela_simbolos.h"

/*
 * Interpretador da linguagem Delta.
 *
 * Percorre a AST recursivamente em pos-ordem: primeiro avalia os filhos de
 * uma expressao e depois aplica o operador. Os tipos ja foram verificados e
 * anotados pela analise semantica (campo tipo_expr), entao aqui so ocorrem
 * erros que dependem dos valores, como divisao por zero.
 */

/* Valor produzido pela avaliacao de uma expressao */
typedef struct {
    TipoDado tipo;      /* TIPO_INT, TIPO_FLOAT ou TIPO_LOGICO */
    int i;              /* usado por TIPO_INT e TIPO_LOGICO (0 ou 1) */
    double f;           /* usado por TIPO_FLOAT */
} Valor;

static FILE *saida_programa;
static jmp_buf ponto_de_erro;

/* Reporta um erro de execucao e interrompe o programa */
static void erro_execucao(int linha, const char *formato, ...) {
    va_list args;
    fflush(saida_programa);
    va_start(args, formato);
    fprintf(stderr, "Erro de execucao na linha %d: ", linha);
    vfprintf(stderr, formato, args);
    fprintf(stderr, "\n");
    va_end(args);
    longjmp(ponto_de_erro, 1);
}

/* ------------------------------------------------------------------ */
/* Valores                                                              */
/* ------------------------------------------------------------------ */

static Valor valor_int(int i) {
    Valor v;
    v.tipo = TIPO_INT;
    v.i = i;
    v.f = 0.0;
    return v;
}

static Valor valor_float(double f) {
    Valor v;
    v.tipo = TIPO_FLOAT;
    v.i = 0;
    v.f = f;
    return v;
}

static Valor valor_logico(int b) {
    Valor v;
    v.tipo = TIPO_LOGICO;
    v.i = b ? 1 : 0;
    v.f = 0.0;
    return v;
}

static double como_float(Valor v) {
    return v.tipo == TIPO_FLOAT ? v.f : (double)v.i;
}

/* Converte um valor para o tipo estatico esperado (promocao int -> float) */
static Valor converter(Valor v, TipoDado destino) {
    if (destino == TIPO_FLOAT && v.tipo == TIPO_INT) {
        return valor_float((double)v.i);
    }
    return v;
}

/* Garante que um resultado inteiro cabe em 32 bits com sinal */
static Valor checar_int(long long r, int linha) {
    if (r > INT32_MAX || r < INT32_MIN) {
        erro_execucao(linha, "o resultado %lld nao cabe no tipo int (de %d a %d)",
                      r, INT32_MIN, INT32_MAX);
    }
    return valor_int((int)r);
}

/* Garante que um resultado de ponto flutuante e um numero finito */
static Valor checar_float(double r, int linha) {
    if (isnan(r)) {
        erro_execucao(linha, "a operacao nao tem resultado entre os numeros reais");
    }
    if (isinf(r)) {
        erro_execucao(linha, "o resultado e grande demais para o tipo float");
    }
    return valor_float(r);
}

/* Potencia inteira por quadrados sucessivos, com verificacao de estouro */
static Valor potencia_int(long long base, long long exp, int linha) {
    if (exp < 0) {
        erro_execucao(linha,
                      "potencia de inteiros com expoente negativo (%lld); use uma base float (ex.: 2.0 em vez de 2)",
                      exp);
    }
    long long resultado = 1;
    while (exp > 0) {
        if (exp & 1) {
            resultado *= base;
            if (resultado > INT32_MAX || resultado < INT32_MIN) {
                checar_int(resultado, linha);
            }
        }
        exp >>= 1;
        if (exp > 0) {
            base *= base;
            if (base > INT32_MAX) {
                erro_execucao(linha, "o resultado da potencia nao cabe no tipo int");
            }
        }
    }
    return valor_int((int)resultado);
}

/* ------------------------------------------------------------------ */
/* Avaliacao de expressoes                                              */
/* ------------------------------------------------------------------ */

static Valor avaliar(No *no);

static Valor avaliar_op_arit(No *no) {
    Valor a = avaliar(no->filhos[0]);
    Valor b = avaliar(no->filhos[1]);
    int linha = no->linha;

    if (no->op == OPER_DIV_REAL) {
        double divisor = como_float(b);
        if (divisor == 0.0) {
            erro_execucao(linha, "divisao por zero");
        }
        return checar_float(como_float(a) / divisor, linha);
    }

    if (no->op == OPER_DIV_INT) {
        if (b.i == 0) {
            erro_execucao(linha, "divisao inteira por zero");
        }
        /* Divisao inteira com truncamento (em direcao ao zero) */
        return checar_int((long long)a.i / b.i, linha);
    }

    if (no->tipo_expr == TIPO_INT) {
        long long x = a.i;
        long long y = b.i;
        switch (no->op) {
            case OPER_SOMA: return checar_int(x + y, linha);
            case OPER_SUB:  return checar_int(x - y, linha);
            case OPER_MULT: return checar_int(x * y, linha);
            case OPER_POT:  return potencia_int(x, y, linha);
            default: break;
        }
    } else {
        double x = como_float(a);
        double y = como_float(b);
        switch (no->op) {
            case OPER_SOMA: return checar_float(x + y, linha);
            case OPER_SUB:  return checar_float(x - y, linha);
            case OPER_MULT: return checar_float(x * y, linha);
            case OPER_POT:
                if (x == 0.0 && y < 0.0) {
                    erro_execucao(linha, "zero elevado a expoente negativo (divisao por zero)");
                }
                return checar_float(pow(x, y), linha);
            default: break;
        }
    }

    erro_execucao(linha, "operador aritmetico desconhecido");
    return valor_int(0);
}

static Valor avaliar_op_rel(No *no) {
    Valor a = avaliar(no->filhos[0]);
    Valor b = avaliar(no->filhos[1]);

    if (a.tipo == TIPO_INT && b.tipo == TIPO_INT) {
        int x = a.i, y = b.i;
        switch (no->op) {
            case OPER_IGUAL:       return valor_logico(x == y);
            case OPER_DIF:         return valor_logico(x != y);
            case OPER_MENOR:       return valor_logico(x < y);
            case OPER_MENOR_IGUAL: return valor_logico(x <= y);
            case OPER_MAIOR:       return valor_logico(x > y);
            case OPER_MAIOR_IGUAL: return valor_logico(x >= y);
            default: break;
        }
    } else {
        /* Comparacao mista: o int e promovido para float */
        double x = como_float(a), y = como_float(b);
        switch (no->op) {
            case OPER_IGUAL:       return valor_logico(x == y);
            case OPER_DIF:         return valor_logico(x != y);
            case OPER_MENOR:       return valor_logico(x < y);
            case OPER_MENOR_IGUAL: return valor_logico(x <= y);
            case OPER_MAIOR:       return valor_logico(x > y);
            case OPER_MAIOR_IGUAL: return valor_logico(x >= y);
            default: break;
        }
    }

    erro_execucao(no->linha, "operador relacional desconhecido");
    return valor_logico(0);
}

static Valor avaliar_id(No *no) {
    Simbolo *s = no->simbolo;
    if (!s->tem_valor) {
        erro_execucao(no->linha, "'%s' foi usada antes de receber um valor", s->nome);
    }
    return s->tipo == TIPO_INT ? valor_int(s->valor_int) : valor_float(s->valor_float);
}

static Valor avaliar(No *no) {
    Valor v;
    switch (no->tipo) {
        case NO_NUM_INT:
            return valor_int((int)no->valor_int);
        case NO_NUM_FLOAT:
            return valor_float(no->valor_float);
        case NO_ID:
            return avaliar_id(no);
        case NO_OP_ARIT:
            return avaliar_op_arit(no);
        case NO_OP_REL:
            return avaliar_op_rel(no);
        case NO_EXPR_IF:
            /* Avalia apenas o ramo escolhido; o resultado segue o tipo
               estatico da expressao (int promovido se o outro ramo for float) */
            v = avaliar(no->filhos[0]).i ? avaliar(no->filhos[1]) : avaliar(no->filhos[2]);
            return converter(v, no->tipo_expr);
        default:
            erro_execucao(no->linha, "no inesperado em uma expressao");
            return valor_int(0);
    }
}

/* ------------------------------------------------------------------ */
/* Execucao de comandos                                                 */
/* ------------------------------------------------------------------ */

static void executar_lista(No *lista);

static void guardar(Simbolo *s, Valor v) {
    v = converter(v, s->tipo);
    if (s->tipo == TIPO_INT) {
        s->valor_int = v.i;
    } else {
        s->valor_float = v.f;
    }
    s->tem_valor = 1;
}

static void imprimir_valor(Valor v) {
    if (v.tipo == TIPO_FLOAT) {
        char buf[64];
        ast_formatar_float(buf, sizeof(buf), v.f);
        fprintf(saida_programa, "%s\n", buf);
    } else {
        fprintf(saida_programa, "%d\n", v.i);
    }
}

static void executar(No *no) {
    switch (no->tipo) {
        case NO_DECL_VAL:
        case NO_DECL_VAR:
            if (no->filhos[0] != NULL) {
                guardar(no->simbolo, avaliar(no->filhos[0]));
            }
            break;

        case NO_ATRIBUICAO:
            guardar(no->simbolo, avaliar(no->filhos[0]));
            break;

        case NO_IF:
            if (avaliar(no->filhos[0]).i) {
                executar_lista(no->filhos[1]->filhos[0]);
            } else if (no->filhos[2] != NULL) {
                executar_lista(no->filhos[2]->filhos[0]);
            }
            break;

        case NO_WHILE:
            while (avaliar(no->filhos[0]).i) {
                executar_lista(no->filhos[1]->filhos[0]);
            }
            break;

        case NO_PRINT:
            imprimir_valor(avaliar(no->filhos[0]));
            break;

        default:
            erro_execucao(no->linha, "comando inesperado");
    }
}

static void executar_lista(No *lista) {
    for (No *s = lista; s != NULL; s = s->prox) {
        executar(s);
    }
}

int interpretar(No *raiz, FILE *saida) {
    saida_programa = saida;
    if (setjmp(ponto_de_erro) != 0) {
        return 1;
    }
    if (raiz != NULL) {
        executar_lista(raiz->filhos[0]);
    }
    fflush(saida_programa);
    return 0;
}
