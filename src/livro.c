#include "livro.h"

void copiar_texto(char* destino, const char* origem, int tam) {
    strncpy(destino, origem, tam - 1);
    destino[tam - 1] = '\0';
}

int menor(int a, int b) {
    if (a < b) return a;
    return b;
}

Fila* fila_do_tipo(Livro* li, char tipo) {
    if (li == NULL) return NULL;
    if (tipo == COMPRA) return li->compras;
    if (tipo == VENDA) return li->vendas;
    return NULL;
}

int precos_cruzam(char tipo, int preco_novo, int preco_outro) {
    if (tipo == COMPRA)
        return preco_novo >= preco_outro; // a compra paga o que a venda pede
    return preco_outro >= preco_novo;     // a compra do outro lado paga o que a venda pede
}

Livro* criar_livro(const char* ativo, int preco_referencia) {
    if (preco_referencia <= 0) return NULL;

    Livro* li = (Livro*) malloc(sizeof(Livro));
    if (li == NULL) return NULL;

    li->compras = criar_fila(COMPRA);
    li->vendas = criar_fila(VENDA);
    li->negocios = criar_pilha();

    // Se qualquer estrutura falhou, desfaz tudo (as funções de liberar aceitam NULL)
    if (li->compras == NULL || li->vendas == NULL || li->negocios == NULL) {
        liberar_fila(li->compras);
        liberar_fila(li->vendas);
        liberar_pilha(li->negocios);
        free(li);
        return NULL;
    }

    if (ativo == NULL)
        li->ativo[0] = '\0';
    else
        copiar_texto(li->ativo, ativo, TAM_ATIVO);
    li->preco_referencia = preco_referencia;
    li->proximo_id_ordem = 1;
    li->proximo_id_negocio = 1;
    return li;
}

void liberar_livro(Livro* li) {
    if (li != NULL) {
        liberar_fila(li->compras);
        liberar_fila(li->vendas);
        liberar_pilha(li->negocios);
        free(li);
    }
}

int enviar_ordem(Livro* li, const char* investidor, char tipo, int preco, int quantidade, int* fechados) {
    if (fechados != NULL) *fechados = 0;

    Fila* fi = fila_do_tipo(li, tipo);
    if (fi == NULL) return 0; // livro não existe ou tipo inválido
    if (investidor == NULL || investidor[0] == '\0') return 0;
    if (preco <= 0 || quantidade <= 0) return 0;

    Ordem nova_ordem;
    nova_ordem.id = li->proximo_id_ordem;
    copiar_texto(nova_ordem.investidor, investidor, TAM_NOME);
    nova_ordem.tipo = tipo;
    nova_ordem.preco = preco;
    nova_ordem.quantidade = quantidade;

    // Ninguém pode fechar negócio com ele mesmo: se a ordem nova cruzaria com
    // uma ordem do próprio investidor, ela é recusada inteira
    if (verificar_autonegociacao(li, nova_ordem.investidor, tipo, preco) != 0)
        return AUTONEGOCIACAO;

    if (!enfileirar(fi, nova_ordem)) return 0; // faltou memória
    li->proximo_id_ordem++;

    // Antes desta ordem o livro não estava cruzado; se ela cruzou, ela é a
    // primeira da fila dela e o casamento começa por ela
    int quantos = casar_ordens(li);
    if (fechados != NULL) *fechados = quantos;
    return nova_ordem.id;
}

int casar_ordens(Livro* li) {
    int fechados = 0;
    Ordem* compra = consultar_primeira(li->compras);
    Ordem* venda = consultar_primeira(li->vendas);

    // Enquanto existir compra e venda e alguém aceitar pagar o que o outro pede
    while (compra != NULL && venda != NULL && compra->preco >= venda->preco) {
        Negocio negocio;
        negocio.id = li->proximo_id_negocio;
        negocio.id_compra = compra->id;
        negocio.id_venda = venda->id;
        copiar_texto(negocio.comprador, compra->investidor, TAM_NOME);
        copiar_texto(negocio.vendedor, venda->investidor, TAM_NOME);
        negocio.quantidade = menor(compra->quantidade, venda->quantidade);

        // O preço é o da ordem mais antiga (menor id): ela já estava no livro
        if (compra->id < venda->id)
            negocio.preco = compra->preco;
        else
            negocio.preco = venda->preco;

        if (!empilhar(li->negocios, negocio)) break; // faltou memória
        li->proximo_id_negocio++;
        fechados++;

        // Desconta a quantidade negociada das duas ordens, dentro dos nós
        compra->quantidade -= negocio.quantidade;
        venda->quantidade -= negocio.quantidade;

        // Quem zerou sai da fila; quem sobrou continua na frente
        if (compra->quantidade == 0) desenfileirar(li->compras, NULL);
        if (venda->quantidade == 0) desenfileirar(li->vendas, NULL);

        // Os nós podem ter sido liberados: pega de novo as primeiras ordens
        compra = consultar_primeira(li->compras);
        venda = consultar_primeira(li->vendas);
    }
    return fechados;
}

int verificar_autonegociacao(Livro* li, const char* investidor, char tipo, int preco) {
    if (li == NULL || investidor == NULL) return 0;

    // A ordem nova casaria com o outro lado: compra com vendas, venda com compras
    Fila* outro_lado;
    if (tipo == COMPRA)
        outro_lado = li->vendas;
    else if (tipo == VENDA)
        outro_lado = li->compras;
    else
        return 0;

    // A fila está do melhor para o pior preço: quando um preço deixa de
    // cruzar, os seguintes também não cruzam e a busca pode parar
    Elemento *atual = outro_lado->inicio;
    while (atual != NULL && precos_cruzam(tipo, preco, atual->ordem.preco)) {
        if (strcmp(atual->ordem.investidor, investidor) == 0)
            return atual->ordem.id; // achou uma ordem do próprio investidor
        atual = atual->prox;
    }
    return 0;
}

int cancelar_ordem(Livro* li, int id, Ordem* ordem_cancelada) {
    if (li == NULL) return 0;
    // O id é único: se não estiver na fila de compras, procura na de vendas
    if (remover_por_id(li->compras, id, ordem_cancelada)) return 1;
    return remover_por_id(li->vendas, id, ordem_cancelada);
}

int consultar_cotacao(Livro* li) {
    Negocio ultimo;
    if (li == NULL || !consultar_topo(li->negocios, &ultimo)) return 0;
    return ultimo.preco;
}

int consultar_melhor_preco(Livro* li, char tipo) {
    Ordem* primeira = consultar_primeira(fila_do_tipo(li, tipo));
    if (primeira == NULL) return 0;
    return primeira->preco;
}

int quantidade_ordens(Livro* li, char tipo) {
    return tamanho_fila(fila_do_tipo(li, tipo));
}

int quantidade_negocios(Livro* li) {
    if (li == NULL) return 0;
    return tamanho_pilha(li->negocios);
}

const char* consultar_ativo(Livro* li) {
    if (li == NULL) return "";
    return li->ativo;
}

int consultar_referencia(Livro* li) {
    if (li == NULL) return 0;
    return li->preco_referencia;
}

int copiar_ofertas(Livro* li, char tipo, Ordem* vetor, int max) {
    return copiar_fila(fila_do_tipo(li, tipo), vetor, max);
}

int enderecos_ofertas(Livro* li, char tipo, void** vetor, int max) {
    return enderecos_fila(fila_do_tipo(li, tipo), vetor, max);
}

int copiar_negocios(Livro* li, Negocio* vetor, int max) {
    if (li == NULL) return 0;
    return copiar_pilha(li->negocios, vetor, max);
}

int enderecos_negocios(Livro* li, void** vetor, int max) {
    if (li == NULL) return 0;
    return enderecos_pilha(li->negocios, vetor, max);
}

int carregar_exemplo(Livro* li) {
    if (li == NULL) return 0;

    // Os preços são contados a partir da referência (na PETR4, r = 3850 = R$ 38,50)
    int r = li->preco_referencia;

    // Vendas: quem quer vender pede um preço (o menor fica na frente)
    if (enviar_ordem(li, "Bruno", VENDA, r + 10, 300, NULL) <= 0) return 0;
    if (enviar_ordem(li, "Carla", VENDA, r + 25, 200, NULL) <= 0) return 0;
    if (enviar_ordem(li, "Diego", VENDA, r + 10, 100, NULL) <= 0) return 0; // empata com Bruno, fica atrás
    if (enviar_ordem(li, "Elisa", VENDA, r + 50, 500, NULL) <= 0) return 0;

    // Compras: quem quer comprar oferece um preço (o maior fica na frente)
    if (enviar_ordem(li, "Ana", COMPRA, r - 10, 200, NULL) <= 0) return 0;
    if (enviar_ordem(li, "Felipe", COMPRA, r - 30, 400, NULL) <= 0) return 0;
    if (enviar_ordem(li, "Gabriela", COMPRA, r - 10, 100, NULL) <= 0) return 0; // empata com Ana, fica atrás
    if (enviar_ordem(li, "Hugo", COMPRA, r - 50, 300, NULL) <= 0) return 0;

    // Igor paga o preço do Bruno (na PETR4, R$ 38,60): compra os 300 do Bruno e 50 do Diego
    if (enviar_ordem(li, "Igor", COMPRA, r + 10, 350, NULL) <= 0) return 0;
    // Julia vende pelo preço da Ana (na PETR4, R$ 38,40): vende 150 para a Ana (que tinha 200)
    if (enviar_ordem(li, "Julia", VENDA, r - 10, 150, NULL) <= 0) return 0;

    return 1;
}

int sortear(unsigned int* semente, int limite) {
    *semente = *semente * 1103515245u + 12345u;
    return (int) ((*semente / 65536u) % 32768u) % limite;
}

int simular_pregao(Livro* li, int quantidade, int* recusadas) {
    if (recusadas != NULL) *recusadas = 0;
    if (li == NULL || quantidade <= 0) return 0;

    char nomes[][TAM_NOME] = {
        "Ana", "Bruno", "Carla", "Diego", "Elisa", "Felipe", "Gabriela", "Hugo", "Igor", "Julia",
        "Karen", "Lucas", "Marina", "Nicolas", "Olivia", "Paulo", "Renata", "Sergio", "Tatiane", "Vitor"
    };
    int quantidade_nomes = sizeof(nomes) / sizeof(nomes[0]);

    // A semente sai do estado do livro: o mesmo livro, nos mesmos passos, gera o mesmo pregão
    unsigned int semente = (unsigned int) (li->proximo_id_ordem + li->preco_referencia);
    int aceitas = 0;

    for (int i = 0; i < quantidade; i++) {
        // O preço gira em torno da cotação (ou da referência, antes do primeiro negócio)
        int centro = consultar_cotacao(li);
        if (centro == 0) centro = li->preco_referencia;

        char* investidor = nomes[sortear(&semente, quantidade_nomes)];
        char tipo = (sortear(&semente, 2) == 1 ? VENDA : COMPRA);
        int acoes = 100 * (1 + sortear(&semente, 10)); // de 100 a 1.000 ações

        int preco;
        if (sortear(&semente, 100) < 25) { // 1 em cada 4 ordens é agressiva
            // Agressiva: passa até 5 centavos do centro e tende a fechar negócio
            int folga = sortear(&semente, 6);
            preco = (tipo == COMPRA ? centro + folga : centro - folga);
        } else {
            // Passiva: fica de 1 a 30 centavos longe do centro, esperando no livro
            int distancia = 1 + sortear(&semente, 30);
            preco = (tipo == COMPRA ? centro - distancia : centro + distancia);
        }
        if (preco < 1) preco = 1;

        int id = enviar_ordem(li, investidor, tipo, preco, acoes, NULL);
        if (id > 0)
            aceitas++;
        else if (id == AUTONEGOCIACAO && recusadas != NULL)
            (*recusadas)++;
    }
    return aceitas;
}
