# Livro de Ofertas: um home broker em C

Simulador do livro de ofertas de uma bolsa de valores, feito em C com estruturas de dados dinâmicas para a Prova Prática 02 de Estrutura de Dados. Roda no terminal e também numa interface web (Flask + ctypes) que usa o mesmo código em C.

- **Aluno:** Carlos Rodrigo Silva Marquim de Araujo
- **Estrutura de dados:** fila de prioridade com uma pilha de apoio
- **Aplicação:** livro de ofertas de um home broker, com casamento automático de ordens

## A ideia

Num home broker, quem quer comprar ou vender uma ação envia uma **ordem** com o preço e a quantidade. A bolsa organiza essas ordens no **livro de ofertas**:

- **Compras:** o maior preço fica na frente.
- **Vendas:** o menor preço fica na frente.
- **Empate de preço:** quem enviou a ordem primeiro fica na frente.

Quando o melhor preço de compra alcança o melhor preço de venda, as duas ordens são **casadas** e viram um **negócio**:

- o negócio sai pelo preço da ordem que já estava no livro (a mais antiga);
- a quantidade negociada é a menor das duas, e o que sobra continua na fila;
- cada negócio vai para o topo de uma **pilha**. O topo é sempre o último negócio, e o preço dele é a cotação atual da ação;
- ninguém negocia com ele mesmo: se a ordem nova fecharia negócio com outra ordem do mesmo investidor, ela é recusada inteira (autonegociação).

Cada ativo tem o seu próprio livro (duas filas e uma pilha só dele). O sistema negocia três: **PETR4**, **BBAS3** e **IVVB11**. Cada livro guarda também um **preço de referência** (o fechamento do dia anterior), que serve de base para a variação do dia e para o exemplo. Os preços de referência são ilustrativos, não são cotações reais.

Para ver as estruturas com muitos nós, a **simulação de pregão** (`simular_pregao`) sorteia centenas de ordens perto da cotação: 3 em cada 4 ficam esperando no livro e 1 em cada 4 é agressiva e costuma fechar negócio. Com 100 ordens o livro fica com uns 70 nós e saem uns 20 negócios. O sorteio usa um gerador próprio com semente tirada do estado do livro, então a mesma sequência de passos gera sempre o mesmo pregão, no Windows ou no Linux.

## Estruturas de dados

| Estrutura | Arquivos | Para que serve no projeto |
|---|---|---|
| Fila de prioridade (lista encadeada ordenada) | `src/fila_prioridade.h` e `.c` | Guardar as ordens de compra e de venda na ordem em que devem ser atendidas |
| Pilha | `src/pilha.h` e `.c` | Guardar o histórico de negócios, com o mais recente no topo |

**Fila de prioridade.** É uma lista encadeada simples (nós `Elemento`) que fica sempre ordenada. Cada ordem nova já entra na posição certa (`enfileirar`), então a primeira da fila é sempre a próxima a ser atendida e a remoção é sempre no início (`desenfileirar`). Para manter o FIFO no empate, uma ordem nova só passa na frente de outra se tiver preço **estritamente** melhor. O mesmo código serve para as duas filas: o campo `tipo` da struct `Fila` diz se a fila é de compra ou de venda. O cancelamento (`remover_por_id`) tira um nó de qualquer posição, ligando o nó anterior ao seguinte.

**Pilha.** Cada negócio fechado é empilhado (`empilhar`) num nó `ElementoPilha`. O topo (`consultar_topo`) é o último negócio e dá a cotação. O `desempilhar` tira o negócio do topo, e o `liberar_pilha` dá `free` em todos os nós.

Toda memória é alocada com `malloc` (um nó por ordem ou negócio) e devolvida com `free`. Os preços são guardados em centavos (`int`), então R$ 38,50 vira `3850` e não existe erro de arredondamento.

## Organização dos arquivos

```
livro-de-ofertas/
├── src/
│   ├── fila_prioridade.h / .c   # fila de prioridade de ordens (lista encadeada ordenada)
│   ├── pilha.h / .c             # pilha de negócios
│   ├── livro.h / .c             # o livro de ofertas: junta as estruturas e casa as ordens
│   └── main.c                   # menu do terminal
├── testes/                      # testes automáticos de cada módulo
├── web/
│   ├── app.py                   # servidor Flask que chama o C com ctypes
│   ├── templates/index.html     # página do home broker
│   └── static/                  # estilo (CSS) e lógica da página (JavaScript)
├── compilar.bat                 # compila tudo no Windows
└── compilar.sh                  # compila tudo no Linux / macOS
```

## Como compilar e rodar

Precisa do **gcc**. Para a interface web, também do **Python 3** com **Flask**.

### Programa do terminal

Windows (PowerShell ou cmd, na pasta do projeto):

```
.\compilar.bat
.\livro.exe
```

Linux / macOS:

```
sh compilar.sh
./livro
```

Ou compilando direto com o gcc:

```
gcc -Wall -Wextra -std=c99 -o livro src/main.c src/livro.c src/fila_prioridade.c src/pilha.c
```

No menu, a opção **7 (Carregar exemplo)** monta um livro pronto para testar. A opção **6** mostra os nós com os endereços de memória e os ponteiros `prox`. A opção **8** troca o ativo (o livro aberto) e a **9** simula um pregão com quantas ordens você quiser.

### Interface web

O `compilar.bat` (ou `compilar.sh`) também gera a biblioteca `web/liblivro.dll` (Windows) ou `web/liblivro.so` (Linux / macOS). Depois:

```
pip install -r web/requirements.txt
python web/app.py
```

E abra **http://127.0.0.1:5000** no navegador.

> No Windows, pare o servidor (Ctrl+C) antes de compilar de novo: o Windows não deixa sobrescrever uma DLL que está em uso.

### Testes

```
gcc -Wall -Wextra -std=c99 -o teste_fila testes/teste_fila.c src/fila_prioridade.c
gcc -Wall -Wextra -std=c99 -o teste_pilha testes/teste_pilha.c src/pilha.c
gcc -Wall -Wextra -std=c99 -o teste_livro testes/teste_livro.c src/livro.c src/fila_prioridade.c src/pilha.c
```

Rode cada um (`.\teste_fila.exe` no Windows, `./teste_fila` no Linux). Todos devem terminar com `Todos os testes passaram.`

## Como o C conversa com o Python

1. O mesmo código de `src/` (menos o `main.c`) é compilado como **biblioteca compartilhada** com `gcc -shared`.
2. O `web/app.py` abre a biblioteca com `ctypes.CDLL` e declara os tipos de cada função (`argtypes` e `restype`). As structs `Ordem` e `Negocio` são espelhadas em Python com `ctypes.Structure`, campo por campo.
3. Cada rota do Flask chama uma função do C. Para receber valores de volta, o Python passa ponteiros: `ctypes.byref(...)` para um `int*` ou uma `Ordem*`, e vetores `(Ordem * 200)()` para as funções que copiam a fila.
4. O Python **não guarda uma cópia** do livro: depois de cada operação ele lê o estado direto das estruturas do C e devolve em JSON. A página só desenha o que o C respondeu, inclusive os endereços reais dos nós na seção **Memória**.
5. O servidor guarda só o endereço (`Livro*`) do livro de cada ativo, num dicionário. A página diz qual ativo está aberto em cada pedido (`?ativo=BBAS3` ou o campo `ativo` do JSON).
