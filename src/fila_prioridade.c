#include "fila_prioridade.h"

Fila* criar_fila(char tipo) {
    if (tipo != COMPRA && tipo != VENDA) return NULL;

    Fila* fi = (Fila*) malloc(sizeof(Fila));
    if (fi != NULL) {
        fi->inicio = NULL;
        fi->tipo = tipo;
        fi->tamanho = 0;
    }
    return fi;
}

int tem_prioridade(char tipo, int preco_novo, int preco_fila) {
    if (tipo == COMPRA)
        return preco_novo > preco_fila; // compra: maior preço na frente
    return preco_novo < preco_fila;     // venda: menor preço na frente
}

int enfileirar(Fila* fi, Ordem nova_ordem) {
    if (fi == NULL) return 0;

    Elemento* novo_elemento = (Elemento*) malloc(sizeof(Elemento));
    if (novo_elemento == NULL) return 0;

    novo_elemento->ordem = nova_ordem;
    novo_elemento->prox = NULL;

    if (fi->inicio == NULL || tem_prioridade(fi->tipo, nova_ordem.preco, fi->inicio->ordem.preco)) {
        // Fila vazia ou a ordem nova é a melhor de todas: entra no início
        novo_elemento->prox = fi->inicio;
        fi->inicio = novo_elemento;
    } else {
        // Navega até o último nó que continua na frente da ordem nova
        Elemento *aux = fi->inicio;
        while (aux->prox != NULL && !tem_prioridade(fi->tipo, nova_ordem.preco, aux->prox->ordem.preco)) {
            aux = aux->prox;
        }
        novo_elemento->prox = aux->prox; // o novo aponta para quem vinha depois do aux
        aux->prox = novo_elemento;       // e o aux passa a apontar para o novo
    }
    fi->tamanho++;

    return 1; // 1 - Ok | 0 - inserção falhou
}

int desenfileirar(Fila* fi, Ordem* ordem_removida) {
    if (fi == NULL || fi->inicio == NULL) return 0;

    Elemento *no = fi->inicio;
    fi->inicio = no->prox;
    if (ordem_removida != NULL)
        *ordem_removida = no->ordem;
    free(no);
    fi->tamanho--;

    return 1; // 1 - Ok | 0 - remoção falhou
}

void liberar_fila(Fila* fi) {
    if (fi != NULL) {
        Elemento* no;
        while (fi->inicio != NULL) {
            no = fi->inicio;
            fi->inicio = fi->inicio->prox;
            free(no);
        }
        free(fi);
    }
}

int remover_por_id(Fila* fi, int id, Ordem* ordem_removida) {
    if (fi == NULL) return 0;

    // Percorre a lista com dois ponteiros: o atual e o anterior a ele
    Elemento *anterior = NULL;
    Elemento *atual = fi->inicio;
    while (atual != NULL && atual->ordem.id != id) {
        anterior = atual;
        atual = atual->prox;
    }
    if (atual == NULL) return 0; // chegou ao fim sem achar o id

    if (anterior == NULL)
        fi->inicio = atual->prox;    // era o primeiro: o início pula ele
    else
        anterior->prox = atual->prox; // estava no meio ou no fim: o anterior pula ele

    if (ordem_removida != NULL)
        *ordem_removida = atual->ordem;
    free(atual);
    fi->tamanho--;

    return 1; // 1 - Ok | 0 - remoção falhou
}

Ordem* consultar_primeira(Fila* fi) {
    if (fi == NULL || fi->inicio == NULL) return NULL;
    return &(fi->inicio->ordem); // endereço da ordem que está dentro do nó
}

int fila_vazia(Fila* fi) {
    if (fi == NULL) return 1;
    return fi->inicio == NULL;
}

int tamanho_fila(Fila* fi) {
    if (fi == NULL) return 0;
    return fi->tamanho;
}

int copiar_fila(Fila* fi, Ordem* vetor, int max) {
    if (fi == NULL || vetor == NULL) return 0;

    int i = 0;
    Elemento *atual = fi->inicio;
    while (atual != NULL && i < max) {
        vetor[i] = atual->ordem;
        i++;
        atual = atual->prox;
    }
    return i;
}

int enderecos_fila(Fila* fi, void** vetor, int max) {
    if (fi == NULL || vetor == NULL) return 0;

    int i = 0;
    Elemento *atual = fi->inicio;
    while (atual != NULL && i < max) {
        vetor[i] = (void*) atual; // guarda o endereço do nó, não o conteúdo
        i++;
        atual = atual->prox;
    }
    return i;
}
