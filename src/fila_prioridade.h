#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define COMPRA 'C'
#define VENDA 'V'
#define TAM_NOME 30 // tamanho máximo do nome do investidor (com o '\0')

// O preço é guardado em centavos (int) para não ter erro de arredondamento: R$ 38,50 vira 3850
typedef struct Ordem {
    int id;                     // número da ordem: quanto menor, mais antiga
    char investidor[TAM_NOME];
    char tipo;                  // COMPRA ('C') ou VENDA ('V')
    int preco;                  // preço por ação, em centavos
    int quantidade;             // quantidade de ações que ainda falta negociar
} Ordem;

// Elemento ou Nó
typedef struct Elemento {
    Ordem ordem;
    struct Elemento *prox;
} Elemento;

// A fila é uma lista encadeada que fica sempre ordenada pela prioridade:
//   - fila de COMPRA: maior preço primeiro;
//   - fila de VENDA: menor preço primeiro;
//   - preços iguais: quem chegou antes fica na frente (FIFO).
typedef struct Fila {
    Elemento *inicio;   // primeira ordem da fila (a de maior prioridade)
    char tipo;          // COMPRA ou VENDA: define o critério de ordenação
    int tamanho;        // quantidade de ordens na fila
} Fila;

// Funções de Fila (implementadas no fila_prioridade.c)
Fila* criar_fila(char tipo);
int enfileirar(Fila* fi, Ordem nova_ordem);
int desenfileirar(Fila* fi, Ordem* ordem_removida);
void liberar_fila(Fila* fi);

// Função auxiliar: diz se a ordem nova passa na frente de uma ordem da fila
int tem_prioridade(char tipo, int preco_novo, int preco_fila);

// Função para remover uma ordem de qualquer posição (cancelamento)
int remover_por_id(Fila* fi, int id, Ordem* ordem_removida);

// Funções de consulta
Ordem* consultar_primeira(Fila* fi);
int fila_vazia(Fila* fi);
int tamanho_fila(Fila* fi);

// Funções para copiar a fila para vetores (usadas para mostrar a fila no terminal e na web)
int copiar_fila(Fila* fi, Ordem* vetor, int max);
int enderecos_fila(Fila* fi, void** vetor, int max);
