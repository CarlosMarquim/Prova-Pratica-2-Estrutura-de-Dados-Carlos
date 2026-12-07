#include <stdio.h>
#include <stdlib.h>

#ifndef TAM_NOME
#define TAM_NOME 30
#endif

// Negócio: o encontro de uma ordem de compra com uma ordem de venda
typedef struct Negocio {
    int id;
    int id_compra;              // número da ordem de compra que participou
    int id_venda;               // número da ordem de venda que participou
    char comprador[TAM_NOME];
    char vendedor[TAM_NOME];
    int preco;                  // preço por ação, em centavos
    int quantidade;             // quantidade de ações negociadas
} Negocio;

typedef struct ElementoPilha {
    Negocio negocio;
    struct ElementoPilha *prox;
} ElementoPilha;

typedef struct Pilha {
    ElementoPilha *topo;
    int tamanho;            // quantidade de negócios na pilha
} Pilha;

// Funções de Pilha (implementadas no pilha.c)
Pilha* criar_pilha();
int empilhar(Pilha* p, Negocio negocio);
int desempilhar(Pilha* p, Negocio* negocio_removido);
void liberar_pilha(Pilha* p);

// Funções de consulta
int consultar_topo(Pilha* p, Negocio* topo);
int pilha_vazia(Pilha* p);
int tamanho_pilha(Pilha* p);

// Funções para copiar a pilha para vetores (usadas para mostrar a pilha no terminal e na web)
int copiar_pilha(Pilha* p, Negocio* vetor, int max);
int enderecos_pilha(Pilha* p, void** vetor, int max);
