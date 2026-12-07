#include "../src/livro.h"

#define MAX_TESTE 500 // tamanho dos vetores usados para conferir livros grandes

int falhas = 0; // quantos testes falharam

void verificar(int condicao, const char* descricao) {
    if (condicao) {
        printf("  [OK]     %s\n", descricao);
    } else {
        printf("  [FALHOU] %s\n", descricao);
        falhas++;
    }
}

int fila_em_ordem(Livro* li, char tipo) {
    Ordem ordens[MAX_TESTE];
    int n = copiar_ofertas(li, tipo, ordens, MAX_TESTE);
    for (int i = 1; i < n; i++) {
        int preco_melhor;
        if (tipo == COMPRA)
            preco_melhor = ordens[i - 1].preco > ordens[i].preco;
        else
            preco_melhor = ordens[i - 1].preco < ordens[i].preco;
        int empate_fifo = ordens[i - 1].preco == ordens[i].preco && ordens[i - 1].id < ordens[i].id;
        if (!preco_melhor && !empate_fifo) return 0;
    }
    return 1;
}

int main() {
    printf("Testes do livro de ofertas\n");

    Livro* li = criar_livro("PETR4", 3850);
    int fechados;
    Negocio ultimo;
    Negocio negocios[20];

    verificar(li != NULL && strcmp(consultar_ativo(li), "PETR4") == 0, "cria o livro da PETR4");
    verificar(consultar_cotacao(li) == 0, "sem negocios a cotacao e 0");

    // Dados inválidos não entram
    verificar(enviar_ordem(li, "Ana", 'X', 3850, 100, NULL) == 0, "tipo invalido e recusado");
    verificar(enviar_ordem(li, "Ana", COMPRA, 0, 100, NULL) == 0, "preco zero e recusado");
    verificar(enviar_ordem(li, "Ana", COMPRA, 3850, -5, NULL) == 0, "quantidade negativa e recusada");
    verificar(enviar_ordem(li, "", COMPRA, 3850, 100, NULL) == 0, "nome vazio e recusado");

    // Ordens que não se cruzam ficam esperando
    int id_bruno = enviar_ordem(li, "Bruno", VENDA, 3860, 300, &fechados);
    verificar(id_bruno == 1 && fechados == 0, "venda sem compra fica no livro");
    int id_ana = enviar_ordem(li, "Ana", COMPRA, 3840, 200, &fechados);
    verificar(id_ana == 2 && fechados == 0, "compra abaixo da venda nao fecha negocio");
    verificar(consultar_melhor_preco(li, COMPRA) == 3840 && consultar_melhor_preco(li, VENDA) == 3860,
              "melhor compra 38,40 e melhor venda 38,60");

    // Compra que cruza: paga o preço da venda que já estava no livro
    enviar_ordem(li, "Igor", COMPRA, 3870, 100, &fechados);
    verificar(fechados == 1, "compra a 38,70 fecha 1 negocio");
    verificar(consultar_topo(li->negocios, &ultimo) && ultimo.preco == 3860 && ultimo.quantidade == 100,
              "o negocio sai pelo preco da ordem mais antiga (38,60)");
    verificar(strcmp(ultimo.comprador, "Igor") == 0 && strcmp(ultimo.vendedor, "Bruno") == 0,
              "comprador Igor e vendedor Bruno");
    verificar(consultar_primeira(li->vendas)->quantidade == 200, "sobram 200 acoes do Bruno no livro");
    verificar(quantidade_ordens(li, COMPRA) == 1, "a compra do Igor foi toda executada e saiu da fila");
    verificar(consultar_cotacao(li) == 3860, "a cotacao vira 38,60");

    // Venda que cruza: recebe o preço da compra que já estava no livro
    enviar_ordem(li, "Julia", VENDA, 3800, 50, &fechados);
    verificar(fechados == 1 && consultar_cotacao(li) == 3840, "venda a 38,00 sai pelo preco da Ana (38,40)");
    verificar(consultar_primeira(li->compras)->quantidade == 150, "sobram 150 acoes da Ana");

    // Uma ordem grande fecha vários negócios em sequência
    enviar_ordem(li, "Carla", VENDA, 3875, 100, NULL);
    enviar_ordem(li, "Karen", COMPRA, 3900, 250, &fechados);
    verificar(fechados == 2, "compra de 250 fecha 2 negocios (Bruno e Carla)");
    int n = copiar_negocios(li, negocios, 20);
    verificar(n == 4 && negocios[0].preco == 3875 && negocios[0].quantidade == 50
              && negocios[1].preco == 3860 && negocios[1].quantidade == 200,
              "pilha: topo = Carla 50 a 38,75; abaixo = Bruno 200 a 38,60");
    verificar(quantidade_ordens(li, VENDA) == 1 && consultar_primeira(li->vendas)->quantidade == 50,
              "sobram 50 acoes da Carla");

    // Cancelamento
    Ordem ordem_cancelada;
    verificar(cancelar_ordem(li, id_ana, &ordem_cancelada) && ordem_cancelada.quantidade == 150,
              "cancela a ordem da Ana (150 restantes)");
    verificar(cancelar_ordem(li, id_ana, NULL) == 0, "cancelar de novo devolve 0");
    verificar(quantidade_ordens(li, COMPRA) == 0, "fila de compra ficou vazia");
    liberar_livro(li);

    // Autonegociação: ninguém fecha negócio com ele mesmo
    li = criar_livro("PETR4", 3850);
    int id_carlos = enviar_ordem(li, "Carlos", COMPRA, 4178, 500, &fechados);
    verificar(id_carlos == 1 && fechados == 0, "Carlos compra a 41,78");
    verificar(enviar_ordem(li, "Carlos", VENDA, 4354, 400, &fechados) == 2 && fechados == 0,
              "Carlos pode vender acima da propria compra (nao cruza)");
    verificar(enviar_ordem(li, "Carlos", VENDA, 4100, 100, &fechados) == AUTONEGOCIACAO
              && fechados == 0, "venda do Carlos que cruzaria com a compra dele e recusada");
    verificar(verificar_autonegociacao(li, "Carlos", VENDA, 4100) == id_carlos,
              "a busca aponta a ordem 1 (a compra do Carlos)");
    verificar(quantidade_ordens(li, VENDA) == 1 && quantidade_negocios(li) == 0,
              "a ordem recusada nao entrou e nenhum negocio saiu");
    verificar(verificar_autonegociacao(li, "Carlos", VENDA, 4200) == 0,
              "venda acima da compra nao e autonegociacao");
    verificar(enviar_ordem(li, "Ana", VENDA, 4100, 100, &fechados) == 3 && fechados == 1,
              "Ana vende para o Carlos (id 3: a recusada nao gastou numero)");
    liberar_livro(li);

    // Exemplo da apresentação: FIFO no empate de preço
    li = criar_livro("PETR4", 3850);
    verificar(carregar_exemplo(li) == 1, "carrega o exemplo");
    n = copiar_negocios(li, negocios, 20);
    verificar(n == 3, "o exemplo gera 3 negocios");
    verificar(strcmp(negocios[2].vendedor, "Bruno") == 0 && negocios[2].quantidade == 300
              && strcmp(negocios[1].vendedor, "Diego") == 0 && negocios[1].quantidade == 50,
              "Bruno (que chegou antes) vende primeiro que Diego no mesmo preco");
    verificar(consultar_cotacao(li) == 3840 && quantidade_ordens(li, COMPRA) == 4
              && quantidade_ordens(li, VENDA) == 3, "livro do exemplo: cotacao 38,40, 4 compras e 3 vendas");

    // Vários ativos: cada um tem o seu livro, com as suas filas e a sua pilha
    verificar(criar_livro("BBAS3", 0) == NULL, "preco de referencia zero e recusado");
    Livro* bbas3 = criar_livro("BBAS3", 2150);
    verificar(bbas3 != NULL && consultar_referencia(bbas3) == 2150, "cria o livro da BBAS3 com referencia 21,50");
    verificar(carregar_exemplo(bbas3) == 1 && consultar_cotacao(bbas3) == 2140,
              "o exemplo segue a referencia: na BBAS3 a cotacao vira 21,40");
    verificar(quantidade_negocios(li) == 3 && quantidade_negocios(bbas3) == 3,
              "os negocios da BBAS3 nao entram na pilha da PETR4");
    verificar(enviar_ordem(bbas3, "Ana", COMPRA, 2200, 100, NULL) > 0 && consultar_cotacao(li) == 3840,
              "uma ordem na BBAS3 nao mexe na cotacao da PETR4");
    liberar_livro(bbas3);
    liberar_livro(li);

    // Simulação de pregão: 300 ordens sorteadas num livro só
    li = criar_livro("PETR4", 3850);
    int recusadas = 0;
    int aceitas = simular_pregao(li, 300, &recusadas);
    verificar(aceitas + recusadas == 300, "simula 300 ordens: cada uma foi aceita ou recusada por autonegociacao");
    verificar(li->proximo_id_ordem == aceitas + 1, "so as ordens aceitas ganharam numero");
    verificar(quantidade_ordens(li, COMPRA) + quantidade_ordens(li, VENDA) > 100 && quantidade_negocios(li) > 20,
              "o livro fica grande (mais de 100 ordens esperando) e saem varios negocios");
    verificar(consultar_melhor_preco(li, COMPRA) < consultar_melhor_preco(li, VENDA),
              "o livro nunca fica cruzado (melhor compra < melhor venda)");
    verificar(fila_em_ordem(li, COMPRA) && fila_em_ordem(li, VENDA),
              "as duas filas continuam em ordem de prioridade (preco e depois chegada)");

    Negocio todos[MAX_TESTE];
    int qtd_negocios = copiar_negocios(li, todos, MAX_TESTE);
    int autonegocios = 0;
    for (int i = 0; i < qtd_negocios; i++)
        if (strcmp(todos[i].comprador, todos[i].vendedor) == 0) autonegocios++;
    verificar(autonegocios == 0, "nenhum negocio da simulacao tem o mesmo comprador e vendedor");

    Livro* repetido = criar_livro("PETR4", 3850);
    simular_pregao(repetido, 300, NULL);
    verificar(consultar_cotacao(repetido) == consultar_cotacao(li) && quantidade_negocios(repetido) == quantidade_negocios(li),
              "a mesma simulacao num livro igual gera o mesmo pregao");
    verificar(simular_pregao(repetido, 0, NULL) == 0 && simular_pregao(NULL, 10, NULL) == 0,
              "simular 0 ordens ou sem livro nao faz nada");
    liberar_livro(repetido);
    liberar_livro(li);

    if (falhas == 0)
        printf("Todos os testes passaram.\n");
    else
        printf("%d teste(s) falharam.\n", falhas);
    return falhas;
}
