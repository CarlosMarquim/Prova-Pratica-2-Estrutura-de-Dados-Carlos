#include "fila_prioridade.h"
#include "pilha.h"

#define TAM_ATIVO 10 // tamanho máximo do código da ação (com o '\0')
#define AUTONEGOCIACAO -1 // retorno do enviar_ordem quando a ordem fecharia negócio com o próprio investidor

typedef struct Livro {
    char ativo[TAM_ATIVO];      // código da ação, ex.: "PETR4"
    int preco_referencia;       // fechamento do dia anterior, em centavos
    Fila *compras;
    Fila *vendas;
    Pilha *negocios;
    int proximo_id_ordem;       // número que a próxima ordem vai receber
    int proximo_id_negocio;     // número que o próximo negócio vai receber
} Livro;

Livro* criar_livro(const char* ativo, int preco_referencia);
void liberar_livro(Livro* li);

// Funções de ordens (enviar, conferir autonegociação e cancelar)
int enviar_ordem(Livro* li, const char* investidor, char tipo, int preco, int quantidade, int* fechados);
int verificar_autonegociacao(Livro* li, const char* investidor, char tipo, int preco);
int cancelar_ordem(Livro* li, int id, Ordem* ordem_cancelada);

// Funções de consulta
int consultar_cotacao(Livro* li);
int consultar_melhor_preco(Livro* li, char tipo);
int quantidade_ordens(Livro* li, char tipo);
int quantidade_negocios(Livro* li);
const char* consultar_ativo(Livro* li);
int consultar_referencia(Livro* li);

// Funções para copiar as filas e a pilha para vetores (terminal e web)
int copiar_ofertas(Livro* li, char tipo, Ordem* vetor, int max);
int enderecos_ofertas(Livro* li, char tipo, void** vetor, int max);
int copiar_negocios(Livro* li, Negocio* vetor, int max);
int enderecos_negocios(Livro* li, void** vetor, int max);

// Funções de demonstração (exemplo pronto e simulação de pregão)
int carregar_exemplo(Livro* li);
int simular_pregao(Livro* li, int quantidade, int* recusadas);

// Funções auxiliares (usadas dentro do livro.c)
void copiar_texto(char* destino, const char* origem, int tam);
int menor(int a, int b);
Fila* fila_do_tipo(Livro* li, char tipo);
int precos_cruzam(char tipo, int preco_novo, int preco_outro);
int casar_ordens(Livro* li);
int sortear(unsigned int* semente, int limite);
