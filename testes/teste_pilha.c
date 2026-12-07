#include "../src/pilha.h"

int falhas = 0; // quantos testes falharam

void verificar(int condicao, const char* descricao) {
    if (condicao) {
        printf("  [OK]     %s\n", descricao);
    } else {
        printf("  [FALHOU] %s\n", descricao);
        falhas++;
    }
}

Negocio montar_negocio(int id, int preco) {
    Negocio n;
    n.id = id;
    n.id_compra = id * 10;
    n.id_venda = id * 10 + 1;
    sprintf(n.comprador, "Comprador %d", id);
    sprintf(n.vendedor, "Vendedor %d", id);
    n.preco = preco;
    n.quantidade = 100;
    return n;
}

int main() {
    printf("Testes da pilha de negocios\n");

    Pilha* p = criar_pilha();
    Negocio n;
    verificar(p != NULL, "cria a pilha");
    verificar(pilha_vazia(p) && tamanho_pilha(p) == 0, "pilha nova comeca vazia");
    verificar(consultar_topo(p, &n) == 0, "pilha vazia nao tem topo");
    verificar(desempilhar(p, NULL) == 0, "desempilhar pilha vazia devolve 0");

    empilhar(p, montar_negocio(1, 3850));
    empilhar(p, montar_negocio(2, 3860));
    empilhar(p, montar_negocio(3, 3840));
    verificar(tamanho_pilha(p) == 3, "tamanho = 3 depois de empilhar 3");
    verificar(consultar_topo(p, &n) && n.id == 3 && n.preco == 3840, "o topo e o ultimo negocio empilhado");
    verificar(tamanho_pilha(p) == 3, "consultar o topo nao remove");

    Negocio copia[10];
    int copiados = copiar_pilha(p, copia, 10);
    verificar(copiados == 3 && copia[0].id == 3 && copia[1].id == 2 && copia[2].id == 1,
              "copiar vai do topo para a base (3, 2, 1)");

    void* enderecos[10];
    verificar(enderecos_pilha(p, enderecos, 10) == 3 && enderecos[0] == (void*) p->topo,
              "o primeiro endereco e o do topo");

    verificar(desempilhar(p, &n) && n.id == 3, "desempilhar tira o ultimo que entrou (LIFO)");
    verificar(consultar_topo(p, &n) && n.id == 2, "o de baixo vira o topo");
    desempilhar(p, NULL);
    desempilhar(p, NULL);
    verificar(pilha_vazia(p) && p->topo == NULL, "depois de desempilhar 3 a pilha fica vazia");

    empilhar(p, montar_negocio(4, 3900));
    liberar_pilha(p);
    liberar_pilha(NULL);
    verificar(1, "liberar pilha com itens e liberar NULL nao quebra o programa");

    if (falhas == 0)
        printf("Todos os testes passaram.\n");
    else
        printf("%d teste(s) falharam.\n", falhas);
    return falhas;
}
