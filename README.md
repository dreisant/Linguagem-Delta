# Linguagem Delta

**Delta** (extensão `.dt`) é uma linguagem de programação imperativa, estruturada em blocos e de tipagem estática explícita, criada para o estudo da matemática, principalmente por crianças e adolescentes. Por isso, aposta na simplicidade: poucas palavras reservadas, operadores próximos da notação matemática (como `^` para potência) e nenhuma cerimônia sintática de orientação a objetos, para que o foco fique nos cálculos e no raciocínio, e não na linguagem.

## Principais Características

- **Imutabilidade declarativa nativa**: distinção explícita entre constantes imutáveis (`val`) e variáveis mutáveis (`var`).
- **Potenciação nativa (`^`)**: operador próprio com maior precedência e associatividade à direita.
- **Divisão semântica dupla**:
  - `/` — divisão real, que produz resultado em ponto flutuante (`float`) mesmo entre operandos inteiros.
  - `//` — divisão inteira, restrita a operandos `int` com truncamento do resultado.
- **Condicional orientado a expressões**: além da forma tradicional com blocos, `if (...) <expr> else <expr>` pode ser usado como expressão que retorna valor.
- **Tipagem estática e escopo global**: variáveis e constantes são declaradas explicitamente com tipo `int` (32 bits com sinal) ou `float` (IEEE 754), com promoção segura de `int` para `float`.
- **Comentários sem colisão**: comentários de linha única iniciam com `#`, evitando conflito léxico com o operador `//`.

## Exemplo de Código

```text
# Cálculo numérico e controle de fluxo em Delta

val base: float = 2.0;
val expoente: int = 3;

var passo: int = 2;
var contagem: int;
var divReal: float;
var divInteira: int;
var resultado: float;

divInteira = 7 // passo;
divReal = 7 / passo;
resultado = (base ^ expoente * 10.0) / 4 - (divReal + 1.0);

print(divInteira);
print(divReal);
print(resultado);

if (resultado > 10.0) {
    contagem = divInteira;
    while (contagem > 0) {
        print(contagem);
        contagem = contagem - 1;
    }
} else {
    print(0);
}
```

## Referência Rápida da Sintaxe

- **Palavras reservadas**: `val`, `var`, `int`, `float`, `if`, `else`, `while`, `print`
- **Identificadores**: `[a-zA-Z_][a-zA-Z0-9_]*`
- **Literais**: inteiros (`[0-9]+`) e ponto flutuante (`[0-9]+\.[0-9]+`)
- **Delimitadores**: `(`, `)`, `{`, `}`, `:`, `;`
- **Precedência e associatividade dos operadores** (da maior para a menor):

| Nível | Operadores | Associatividade | Descrição |
| :---: | :--- | :--- | :--- |
| 1 | `^` | Direita | Potenciação |
| 2 | `*`, `/`, `//` | Esquerda | Multiplicação, divisão real e divisão inteira |
| 3 | `+`, `-` | Esquerda | Adição e subtração |
| 4 | `==`, `!=`, `<`, `<=`, `>`, `>=` | Não associativos | Operadores relacionais |

## Estrutura do Projeto

| Caminho | Descrição |
| :--- | :--- |
| `lexer.l` | Analisador léxico em Flex (reconhecimento de tokens, comentários `#`, contagem de linhas e detecção de caracteres inválidos). |
| `parser.y` | Analisador sintático LALR(1) em Bison com gramática livre de conflitos, mensagens de erro detalhadas e ações semânticas que constroem a AST. |
| `ast.h` / `ast.c` | Definição dos nós da Árvore Sintática Abstrata (AST), construtores, impressão em formato de árvore e liberação de memória. |
| `tabela_simbolos.h` / `tabela_simbolos.c` | Tabela de símbolos linear de escopo global (nome, tipo, mutabilidade, inicializado e linha da declaração). |
| `semantico.h` / `semantico.c` | Análise semântica: preenche a tabela de símbolos, verifica as regras de tipos e anota a AST. |
| `main.c` | Ponto de entrada: executa as fases do compilador em sequência. |
| `Makefile` | Regras de compilação, testes e limpeza para ambientes Unix-like (`flex`, `bison`, `gcc`). |
| `tests/` | Programas `.dt` válidos e casos inválidos (erros léxicos, sintáticos e semânticos) para validação da linguagem. |

## Compilação e Uso

### Linux / macOS / WSL / MSYS2

```bash
make
./delta tests/teste_valido.dt
```

Para executar a suíte de testes ou limpar os arquivos gerados:

```bash
make test
make clean
```

Também é possível ler código diretamente pela entrada padrão (`stdin`):

```bash
./delta < tests/teste_valido.dt
```

### Windows (WinFlexBison + MinGW/GCC)

```powershell
win_bison -d -v parser.y
win_flex lexer.l
gcc -Wall -Wextra -o delta.exe main.c parser.tab.c lex.yy.c ast.c tabela_simbolos.c semantico.c
.\delta.exe tests\teste_valido.dt
```

## Árvore Sintática Abstrata (AST)

Durante a análise sintática, as ações semânticas do Bison constroem a AST. Se o programa também passar pela análise semântica, a árvore é impressa na saída padrão, já com o tipo de cada expressão, seguida da tabela de símbolos. Parênteses apenas agrupam e não geram nós; a precedência e a associatividade ficam codificadas na forma da árvore. Exemplo para `resultado_pot = 2 ^ 3 ^ 2;`:

```text
|-- Atribuicao resultado_pot  (linha 12)
|   `-- OpAritmetico '^' -> int  (linha 12)
|       |-- Int 2 -> int  (linha 12)
|       `-- OpAritmetico '^' -> int  (linha 12)
|           |-- Int 3 -> int  (linha 12)
|           `-- Int 2 -> int  (linha 12)
```

Tipos de nós: `Programa`, `Bloco`, `DeclaracaoVal`, `DeclaracaoVar`, `Atribuicao`, `If`, `While`, `Print`, `ExprIf`, `OpAritmetico`, `OpRelacional`, `Id`, `Int` e `Float`. Em caso de erro léxico ou sintático, a AST não é impressa e a memória já alocada é liberada (`%destructor`).

## Análise Semântica

Depois da análise sintática, um percurso pela AST preenche a **tabela de símbolos** e verifica as regras da linguagem. Cada expressão da AST recebe o seu tipo (`-> int`, `-> float` ou `-> logico`), que é mostrado na impressão da árvore.

A tabela de símbolos tem escopo global único e guarda, para cada identificador: `nome`, `tipo` (`int` ou `float`), `mutabilidade` (`CONSTANTE` para `val`, `MUTAVEL` para `var`), `inicializado` e a linha da declaração.

| Regra | Exemplo com erro | Mensagem |
| :--- | :--- | :--- |
| Identificador deve ser declarado antes do uso | `total = total + bonus;` | `identificador 'bonus' nao declarado` |
| Um nome não pode ser declarado duas vezes | `var x: int; var x: float;` | `identificador 'x' ja foi declarado na linha N` |
| Constantes (`val`) não podem receber outro valor | `taxaFixa = 0.20;` | `'taxaFixa' e uma constante (val, ...) e nao pode receber outro valor` |
| `int` não recebe `float` (perda de precisão) | `inteiro = 7 / 2;` | `perda de precisao: 'inteiro' e do tipo int ...` |
| `//` só aceita operandos `int` | `inteiro // 2.5` | `o operador '//' exige operandos do tipo int ...` |
| Literais inteiros cabem em 32 bits | `99999999999` | `o numero inteiro ... e grande demais para o tipo int` |

Regras de tipos das expressões:

- `/` sempre produz `float`; `//` produz `int`.
- Em `+`, `-`, `*` e `^`, se um operando for `float`, o resultado é `float` (o `int` é promovido); caso contrário, é `int`.
- No `if` usado como expressão, o resultado é `float` se algum dos ramos for `float`.
- Uma variável `float` pode receber um valor `int`.

Usar uma variável que ainda não recebeu valor gera um **aviso** (não impede a compilação), por exemplo: `Aviso na linha 2: 'a' pode estar sendo usada antes de receber um valor`.

Todos os erros semânticos do programa são listados de uma vez, sem erros em cascata (uma expressão com erro não gera novos erros nas expressões que a contêm). Se houver erro, o programa termina com código de saída `1`.

## Licença

Este projeto está licenciado sob a licença **MIT** — veja o arquivo [LICENSE](LICENSE) para mais detalhes.
