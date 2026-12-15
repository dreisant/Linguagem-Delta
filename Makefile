CC = gcc
CFLAGS = -Wall -Wextra
LDLIBS = -lm
FLEX = flex
BISON = bison
TARGET = delta

SRCS = main.c parser.tab.c lex.yy.c ast.c tabela_simbolos.c semantico.c interpretador.c
HDRS = ast.h tabela_simbolos.h semantico.h interpretador.h

# Programas validos: a saida deve ser igual a tests/saidas/<nome>.out
VALIDOS = teste_valido teste_completo exemplo_matematica

# Programas invalidos: devem terminar com erro (codigo de saida diferente de 0)
INVALIDOS = erro_lexico erro_sintatico_op erro_sintatico_paren \
            erro_semantico_val erro_semantico_nao_declarado \
            erro_semantico_tipos erro_semantico_redeclaracao \
            erro_execucao_div_zero erro_execucao_sem_valor

.PHONY: all test clean

all: $(TARGET)

parser.tab.c parser.tab.h: parser.y
	$(BISON) -d -v parser.y

lex.yy.c: lexer.l parser.tab.h
	$(FLEX) lexer.l

$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS) $(LDLIBS)

test: $(TARGET)
	@echo "=== Testes validos (saida comparada com tests/saidas/) ==="
	@for t in $(VALIDOS); do \
		./$(TARGET) tests/$$t.dt | diff -u tests/saidas/$$t.out - || exit 1; \
		echo "ok   $$t"; \
	done
	@echo "=== Testes invalidos (devem falhar) ==="
	@for t in $(INVALIDOS); do \
		if ./$(TARGET) tests/$$t.dt > /dev/null 2>&1; then \
			echo "FALHOU $$t (deveria dar erro)"; exit 1; \
		fi; \
		echo "ok   $$t"; \
	done
	@echo "=== Todos os testes passaram ==="

clean:
	rm -f $(TARGET) $(TARGET).exe lex.yy.c parser.tab.c parser.tab.h parser.output
