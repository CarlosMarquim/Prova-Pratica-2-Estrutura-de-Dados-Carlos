#include "pilha.h"

Pilha* criar_pilha() {
    Pilha* p = (Pilha*) malloc(sizeof(Pilha));
    if (p != NULL) {
        p->topo = NULL;
        p->tamanho = 0;
    }
    return p;
}

int empilhar(Pilha* p, Negocio negocio) {

    if (p == NULL) return 0;

    ElementoPilha* no = (ElementoPilha*) malloc(sizeof(ElementoPilha));
    if (no == NULL) return 0;

    no->negocio = negocio;
    no->prox = p->topo; // o novo nó aponta para o antigo topo
    p->topo = no;       // e passa a ser o topo
    p->tamanho++;

    return 1;
}

int desempilhar(Pilha* p, Negocio* negocio_removido) {

    if (p == NULL || p->topo == NULL) return 0;

    ElementoPilha* no = p->topo;
    if (negocio_removido != NULL)
        *negocio_removido = no->negocio;
    p->topo = no->prox; // o de baixo vira o topo
    free(no);
    p->tamanho--;

    return 1;
}

void liberar_pilha(Pilha* p) {
    if (p != NULL) {
        ElementoPilha* no;
        while (p->topo != NULL) {
            no = p->topo;
            p->topo = p->topo->prox;
            free(no);
        }
        free(p);
    }
}

int consultar_topo(Pilha* p, Negocio* topo) {
    if (p == NULL || p->topo == NULL) return 0;
    if (topo != NULL)
        *topo = p->topo->negocio;
    return 1;
}

int pilha_vazia(Pilha* p) {
    if (p == NULL) return 1;
    return p->topo == NULL;
}

int tamanho_pilha(Pilha* p) {
    if (p == NULL) return 0;
    return p->tamanho;
}

int copiar_pilha(Pilha* p, Negocio* vetor, int max) {
    if (p == NULL || vetor == NULL) return 0;

    int i = 0;
    ElementoPilha *atual = p->topo;
    while (atual != NULL && i < max) {
        vetor[i] = atual->negocio;
        i++;
        atual = atual->prox;
    }
    return i;
}

int enderecos_pilha(Pilha* p, void** vetor, int max) {
    if (p == NULL || vetor == NULL) return 0;

    int i = 0;
    ElementoPilha *atual = p->topo;
    while (atual != NULL && i < max) {
        vetor[i] = (void*) atual; // guarda o endereço do nó, não o conteúdo
        i++;
        atual = atual->prox;
    }
    return i;
}
