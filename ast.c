#include "ast.h"

#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Criacao de nos                                                       */
/* ------------------------------------------------------------------ */

static No *novo_no(TipoNo tipo, int linha) {
    No *no = calloc(1, sizeof(No));
    if (no == NULL) {
        fprintf(stderr, "Erro fatal: memoria insuficiente para criar no da AST.\n");
        exit(EXIT_FAILURE);
    }
    no->tipo = tipo;
    no->linha = linha;
    return no;
}

No *ast_programa(No *sentencas, int linha) {
    No *no = novo_no(NO_PROGRAMA, linha);
    no->filhos[0] = sentencas;
    return no;
}

No *ast_bloco(No *sentencas, int linha) {
    No *no = novo_no(NO_BLOCO, linha);
    no->filhos[0] = sentencas;
    return no;
}

No *ast_declaracao(TipoNo tipo, char *nome, TipoDado tipo_dado, No *init, int linha) {
    No *no = novo_no(tipo, linha);
    no->nome = nome;
    no->tipo_dado = tipo_dado;
    no->filhos[0] = init;
    return no;
}

No *ast_atribuicao(char *nome, No *expr, int linha) {
    No *no = novo_no(NO_ATRIBUICAO, linha);
    no->nome = nome;
    no->filhos[0] = expr;
    return no;
}

No *ast_if(No *cond, No *entao, No *senao, int linha) {
    No *no = novo_no(NO_IF, linha);
    no->filhos[0] = cond;
    no->filhos[1] = entao;
    no->filhos[2] = senao;
    return no;
}

No *ast_while(No *cond, No *corpo, int linha) {
    No *no = novo_no(NO_WHILE, linha);
    no->filhos[0] = cond;
    no->filhos[1] = corpo;
    return no;
}

No *ast_print(No *expr, int linha) {
    No *no = novo_no(NO_PRINT, linha);
    no->filhos[0] = expr;
    return no;
}

No *ast_expr_if(No *cond, No *entao, No *senao, int linha) {
    No *no = novo_no(NO_EXPR_IF, linha);
    no->filhos[0] = cond;
    no->filhos[1] = entao;
    no->filhos[2] = senao;
    return no;
}

No *ast_op_arit(Operador op, No *esq, No *dir, int linha) {
    No *no = novo_no(NO_OP_ARIT, linha);
    no->op = op;
    no->filhos[0] = esq;
    no->filhos[1] = dir;
    return no;
}

No *ast_op_rel(Operador op, No *esq, No *dir, int linha) {
    No *no = novo_no(NO_OP_REL, linha);
    no->op = op;
    no->filhos[0] = esq;
    no->filhos[1] = dir;
    return no;
}

No *ast_id(char *nome, int linha) {
    No *no = novo_no(NO_ID, linha);
    no->nome = nome;
    return no;
}

No *ast_num_int(long long valor, int linha) {
    No *no = novo_no(NO_NUM_INT, linha);
    no->valor_int = valor;
    return no;
}

No *ast_num_float(double valor, int linha) {
    No *no = novo_no(NO_NUM_FLOAT, linha);
    no->valor_float = valor;
    return no;
}

No *ast_lista_append(No *lista, No *novo) {
    if (lista == NULL) {
        return novo;
    }
    No *atual = lista;
    while (atual->prox != NULL) {
        atual = atual->prox;
    }
    atual->prox = novo;
    return lista;
}

/* ------------------------------------------------------------------ */
/* Impressao                                                            */
/* ------------------------------------------------------------------ */

const char *ast_nome_tipo(TipoDado t) {
    switch (t) {
        case TIPO_INT:        return "int";
        case TIPO_FLOAT:      return "float";
        case TIPO_LOGICO:     return "logico";
        case TIPO_ERRO:       return "erro";
        case TIPO_INDEFINIDO: return "indefinido";
    }
    return "?";
}

const char *ast_simbolo_operador(Operador op) {
    switch (op) {
        case OPER_SOMA:        return "+";
        case OPER_SUB:         return "-";
        case OPER_MULT:        return "*";
        case OPER_DIV_REAL:    return "/";
        case OPER_DIV_INT:     return "//";
        case OPER_POT:         return "^";
        case OPER_IGUAL:       return "==";
        case OPER_DIF:         return "!=";
        case OPER_MENOR:       return "<";
        case OPER_MENOR_IGUAL: return "<=";
        case OPER_MAIOR:       return ">";
        case OPER_MAIOR_IGUAL: return ">=";
    }
    return "?";
}

void ast_formatar_float(char *buf, size_t tam, double v) {
    snprintf(buf, tam, "%.15g", v);
    if (strchr(buf, '.') == NULL && strchr(buf, 'e') == NULL &&
        strchr(buf, 'n') == NULL && strchr(buf, 'i') == NULL &&
        strlen(buf) + 3 <= tam) {
        strcat(buf, ".0");
    }
}

static void imprimir_float(FILE *saida, double v) {
    char buf[64];
    ast_formatar_float(buf, sizeof(buf), v);
    fputs(buf, saida);
}

/* Imprime o rotulo (uma linha) de um no */
static void imprimir_rotulo(FILE *saida, const No *no) {
    switch (no->tipo) {
        case NO_PROGRAMA:
            fprintf(saida, "Programa");
            break;
        case NO_BLOCO:
            fprintf(saida, "Bloco");
            break;
        case NO_DECL_VAL:
            fprintf(saida, "DeclaracaoVal %s : %s", no->nome, ast_nome_tipo(no->tipo_dado));
            break;
        case NO_DECL_VAR:
            fprintf(saida, "DeclaracaoVar %s : %s", no->nome, ast_nome_tipo(no->tipo_dado));
            break;
        case NO_ATRIBUICAO:
            fprintf(saida, "Atribuicao %s", no->nome);
            break;
        case NO_IF:
            fprintf(saida, "If");
            break;
        case NO_WHILE:
            fprintf(saida, "While");
            break;
        case NO_PRINT:
            fprintf(saida, "Print");
            break;
        case NO_EXPR_IF:
            fprintf(saida, "ExprIf");
            break;
        case NO_OP_ARIT:
            fprintf(saida, "OpAritmetico '%s'", ast_simbolo_operador(no->op));
            break;
        case NO_OP_REL:
            fprintf(saida, "OpRelacional '%s'", ast_simbolo_operador(no->op));
            break;
        case NO_ID:
            fprintf(saida, "Id %s", no->nome);
            break;
        case NO_NUM_INT:
            fprintf(saida, "Int %lld", no->valor_int);
            break;
        case NO_NUM_FLOAT:
            fprintf(saida, "Float ");
            imprimir_float(saida, no->valor_float);
            break;
    }
    /* Tipo anotado pela analise semantica (apenas em expressoes) */
    if (no->tipo_expr != TIPO_INDEFINIDO) {
        fprintf(saida, " -> %s", ast_nome_tipo(no->tipo_expr));
    }
    fprintf(saida, "  (linha %d)\n", no->linha);
}

/* Rotulos descritivos para os filhos de nos com papeis fixos */
static const char *papel_filho(const No *pai, int i) {
    switch (pai->tipo) {
        case NO_IF:
        case NO_EXPR_IF:
            return i == 0 ? "condicao" : (i == 1 ? "entao" : "senao");
        case NO_WHILE:
            return i == 0 ? "condicao" : "corpo";
        case NO_DECL_VAL:
        case NO_DECL_VAR:
            return "valor";
        default:
            return NULL;
    }
}

typedef struct {
    const No *no;
    const char *papel;
} FilhoImpressao;

static void imprimir_rec(FILE *saida, const No *no, const char *papel,
                         const char *prefixo, int ultimo, int raiz) {
    if (!raiz) {
        fprintf(saida, "%s%s", prefixo, ultimo ? "`-- " : "|-- ");
    }
    if (papel != NULL) {
        fprintf(saida, "[%s] ", papel);
    }
    imprimir_rotulo(saida, no);

    /* Monta a lista de filhos a imprimir */
    FilhoImpressao filhos[AST_MAX_FILHOS];
    int n = 0;
    const No *lista = NULL;

    if (no->tipo == NO_PROGRAMA || no->tipo == NO_BLOCO) {
        lista = no->filhos[0];
    } else {
        for (int i = 0; i < AST_MAX_FILHOS; i++) {
            if (no->filhos[i] != NULL) {
                filhos[n].no = no->filhos[i];
                filhos[n].papel = papel_filho(no, i);
                n++;
            }
        }
    }

    /* Prefixo usado pelos filhos */
    size_t tam = strlen(prefixo) + 8;
    char *novo_prefixo = malloc(tam);
    if (novo_prefixo == NULL) {
        return;
    }
    snprintf(novo_prefixo, tam, "%s%s", prefixo, raiz ? "" : (ultimo ? "    " : "|   "));

    if (lista != NULL) {
        for (const No *s = lista; s != NULL; s = s->prox) {
            imprimir_rec(saida, s, NULL, novo_prefixo, s->prox == NULL, 0);
        }
    } else {
        for (int i = 0; i < n; i++) {
            imprimir_rec(saida, filhos[i].no, filhos[i].papel, novo_prefixo, i == n - 1, 0);
        }
    }

    free(novo_prefixo);
}

void ast_imprimir(FILE *saida, const No *raiz) {
    if (raiz == NULL) {
        fprintf(saida, "(AST vazia)\n");
        return;
    }
    imprimir_rec(saida, raiz, NULL, "", 1, 1);
}

/* ------------------------------------------------------------------ */
/* Liberacao de memoria                                                 */
/* ------------------------------------------------------------------ */

void ast_liberar(No *no) {
    while (no != NULL) {
        No *prox = no->prox;
        for (int i = 0; i < AST_MAX_FILHOS; i++) {
            ast_liberar(no->filhos[i]);
        }
        free(no->nome);
        free(no);
        no = prox;
    }
}
