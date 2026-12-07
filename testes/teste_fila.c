#include "../src/fila_prioridade.h"

int falhas = 0; // quantos testes falharam

void verificar(int condicao, const char* descricao) {
    if (condicao) {
        printf("  [OK]     %s\n", descricao);
    } else {
        printf("  [FALHOU] %s\n", descricao);
        falhas++;
    }
}

Ordem montar_ordem(int id, char tipo, int preco, int quantidade) {
    Ordem o;
    o.id = id;
    sprintf(o.investidor, "Investidor %d", id);
    o.tipo = tipo;
    o.preco = preco;
    o.quantidade = quantidade;
    return o;
}

int ordem_dos_ids(Fila* fi, int* esperado, int n) {
    Ordem copia[20];
    int copiados = copiar_fila(fi, copia, 20);
    if (copiados != n) return 0;
    for (int i = 0; i < n; i++) {
        if (copia[i].id != esperado[i]) return 0;
    }
    return 1;
}

int main() {
    printf("Testes da fila de prioridade\n");

    verificar(criar_fila('X') == NULL, "tipo invalido nao cria a fila");

    Fila* compras = criar_fila(COMPRA);
    verificar(compras != NULL, "cria a fila de compra");
    verificar(fila_vazia(compras) && tamanho_fila(compras) == 0, "fila nova comeca vazia");
    verificar(consultar_primeira(compras) == NULL, "fila vazia nao tem primeira ordem");
    verificar(desenfileirar(compras, NULL) == 0, "desenfileirar de fila vazia devolve 0");

    enfileirar(compras, montar_ordem(1, COMPRA, 3850, 100));
    enfileirar(compras, montar_ordem(2, COMPRA, 3900, 100)); // melhor: vai para o inicio
    enfileirar(compras, montar_ordem(3, COMPRA, 3800, 100)); // pior: vai para o fim
    enfileirar(compras, montar_ordem(4, COMPRA, 3850, 100)); // empata com a 1: fica atras dela
    int esperado_compra[] = {2, 1, 4, 3};
    verificar(ordem_dos_ids(compras, esperado_compra, 4), "compra: maior preco na frente e FIFO no empate");
    verificar(tamanho_fila(compras) == 4, "tamanho = 4 depois de 4 insercoes");

    // consultar_primeira devolve um ponteiro para dentro do no: da para alterar a ordem
    Ordem* primeira = consultar_primeira(compras);
    verificar(primeira != NULL && primeira->id == 2, "a primeira ordem e a de maior preco");
    primeira->quantidade = 40;
    verificar(consultar_primeira(compras)->quantidade == 40, "alterar pelo ponteiro muda a ordem dentro da fila");

    // enderecos_fila: o primeiro endereco e o inicio da lista
    void* enderecos[20];
    int n = enderecos_fila(compras, enderecos, 20);
    verificar(n == 4 && enderecos[0] == (void*) compras->inicio, "enderecos dos nos comecam no inicio");
    verificar(enderecos[1] == (void*) compras->inicio->prox, "o 2o endereco e o prox do 1o no");

    Ordem ordem_removida;
    verificar(desenfileirar(compras, &ordem_removida) && ordem_removida.id == 2, "desenfileirar tira a ordem do inicio");
    verificar(tamanho_fila(compras) == 3, "tamanho = 3 depois de remover");

    // Cancelamentos: meio, inexistente, fim e inicio
    verificar(remover_por_id(compras, 4, &ordem_removida) && ordem_removida.id == 4, "remove pelo id uma ordem do meio");
    int esperado_meio[] = {1, 3};
    verificar(ordem_dos_ids(compras, esperado_meio, 2), "a lista continua ligada depois de tirar o meio");
    verificar(remover_por_id(compras, 99, NULL) == 0, "id inexistente devolve 0");
    verificar(remover_por_id(compras, 3, NULL) == 1, "remove pelo id a ultima ordem");
    verificar(remover_por_id(compras, 1, NULL) == 1, "remove pelo id a primeira ordem");
    verificar(fila_vazia(compras) && compras->inicio == NULL, "depois de tudo a fila fica vazia");
    liberar_fila(compras);

    Fila* vendas = criar_fila(VENDA);
    enfileirar(vendas, montar_ordem(1, VENDA, 3900, 100));
    enfileirar(vendas, montar_ordem(2, VENDA, 3850, 100));
    enfileirar(vendas, montar_ordem(3, VENDA, 3850, 100));
    enfileirar(vendas, montar_ordem(4, VENDA, 3950, 100));
    int esperado_venda[] = {2, 3, 1, 4};
    verificar(ordem_dos_ids(vendas, esperado_venda, 4), "venda: menor preco na frente e FIFO no empate");
    liberar_fila(vendas);

    liberar_fila(NULL);
    verificar(1, "liberar NULL nao quebra o programa");

    if (falhas == 0)
        printf("Todos os testes passaram.\n");
    else
        printf("%d teste(s) falharam.\n", falhas);
    return falhas;
}
