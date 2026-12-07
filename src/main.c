#include "livro.h"

#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_EXIBIR 100      // quantas ordens/negócios cabem nos vetores de exibição
#define TAM_LINHA 64        // tamanho do texto lido do teclado
#define FIM_DA_ENTRADA -2   // valor devolvido quando o teclado/arquivo de entrada acabou
#define QTD_ATIVOS 3        // quantos ativos (livros) o programa abre
#define MAX_SIMULACAO 5000  // maior quantidade de ordens numa simulação

// Cores do terminal (códigos ANSI)
#define COR_VERDE    "\033[32m"
#define COR_VERMELHA "\033[31m"
#define COR_AMARELA  "\033[33m"
#define COR_CINZA    "\033[90m"
#define NEGRITO      "\033[1m"
#define NORMAL       "\033[0m"

void preparar_terminal() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); // acentos (o código-fonte está em UTF-8)
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
    HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    if (GetConsoleMode(saida, &modo))
        SetConsoleMode(saida, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING); // cores
#endif
}

int ler_linha(const char* mensagem, char* texto, int tam) {
    printf("%s", mensagem);
    if (fgets(texto, tam, stdin) == NULL) {
        texto[0] = '\0';
        return 0;
    }

    // Procura o fim da linha e corta ali (no Linux pode vir um '\r' antes)
    int i = 0;
    while (texto[i] != '\0' && texto[i] != '\n' && texto[i] != '\r')
        i++;

    if (texto[i] == '\0') {
        // A linha era maior que o vetor: descarta o resto até o '\n'
        int c = getchar();
        while (c != '\n' && c != EOF)
            c = getchar();
    }
    texto[i] = '\0';
    return 1;
}

int texto_para_inteiro(const char* texto) {
    int i = 0, valor = 0, digitos = 0;
    while (texto[i] == ' ') i++;
    while (texto[i] >= '0' && texto[i] <= '9') {
        if (digitos == 9) return -1; // grande demais para um int
        valor = valor * 10 + (texto[i] - '0');
        digitos++;
        i++;
    }
    while (texto[i] == ' ') i++;
    if (digitos == 0 || texto[i] != '\0') return -1;
    return valor;
}

int texto_para_centavos(const char* texto) {
    int i = 0, reais = 0, centavos = 0, digitos = 0, casas = 0;
    while (texto[i] == ' ') i++;

    // Parte dos reais
    while (texto[i] >= '0' && texto[i] <= '9') {
        if (digitos == 7) return -1; // mais de R$ 9.999.999: não aceita
        reais = reais * 10 + (texto[i] - '0');
        digitos++;
        i++;
    }

    // Parte dos centavos, depois da vírgula ou do ponto
    if (texto[i] == ',' || texto[i] == '.') {
        i++;
        while (texto[i] >= '0' && texto[i] <= '9') {
            if (casas == 2) return -1; // mais de duas casas decimais
            centavos = centavos * 10 + (texto[i] - '0');
            casas++;
            i++;
        }
        if (casas == 1) centavos = centavos * 10; // "38,5" vale 38,50
    }

    while (texto[i] == ' ') i++;
    if (texto[i] != '\0' || (digitos == 0 && casas == 0)) return -1;
    return reais * 100 + centavos;
}

int ler_inteiro(const char* mensagem) {
    char texto[TAM_LINHA];
    if (!ler_linha(mensagem, texto, TAM_LINHA)) return FIM_DA_ENTRADA;
    return texto_para_inteiro(texto);
}

void formatar_preco(int centavos, char* saida) {
    if (centavos <= 0)
        sprintf(saida, "---");
    else
        sprintf(saida, "R$ %d,%02d", centavos / 100, centavos % 100);
}

void mostrar_cabecalho(Livro** livros, int atual) {
    Livro* li = livros[atual];
    char cotacao[20], compra[20], venda[20];
    formatar_preco(consultar_cotacao(li), cotacao);
    formatar_preco(consultar_melhor_preco(li, COMPRA), compra);
    formatar_preco(consultar_melhor_preco(li, VENDA), venda);

    printf("\n==================================================================\n");
    printf("  " NEGRITO "LIVRO DE OFERTAS" NORMAL "  |  Ativo: " NEGRITO "%s" NORMAL
           "  |  Cotação: " COR_AMARELA NEGRITO "%s" NORMAL "\n", consultar_ativo(li), cotacao);
    printf("  Melhor compra: " COR_VERDE "%s" NORMAL "   Melhor venda: " COR_VERMELHA "%s" NORMAL
           "   Negócios: %d\n", compra, venda, quantidade_negocios(li));

    // Uma linha com todos os ativos; o aberto aparece entre colchetes
    printf("  " COR_CINZA "Ativos:" NORMAL);
    for (int i = 0; i < QTD_ATIVOS; i++) {
        formatar_preco(consultar_cotacao(livros[i]), cotacao);
        if (i == atual)
            printf("  " NEGRITO "[%s %s]" NORMAL, consultar_ativo(livros[i]), cotacao);
        else
            printf("  %s %s", consultar_ativo(livros[i]), cotacao);
    }
    printf("\n==================================================================\n");
}

void mostrar_menu() {
    printf("  1 - Enviar ordem de " COR_VERDE "COMPRA" NORMAL "\n");
    printf("  2 - Enviar ordem de " COR_VERMELHA "VENDA" NORMAL "\n");
    printf("  3 - Ver o livro de ofertas (filas de prioridade)\n");
    printf("  4 - Ver os negócios fechados (pilha)\n");
    printf("  5 - Cancelar uma ordem\n");
    printf("  6 - Ver a memória (nós e ponteiros)\n");
    printf("  7 - Carregar exemplo\n");
    printf("  8 - Trocar de ativo\n");
    printf("  9 - Simular pregão (muitas ordens sorteadas)\n");
    printf("  0 - Sair\n");
}

void mostrar_ultimos_negocios(Livro* li, int n) {
    Negocio negocios[MAX_EXIBIR];
    char preco[20];

    if (n > MAX_EXIBIR) {
        printf("     (mostrando só os %d últimos de %d)\n", MAX_EXIBIR, n);
        n = MAX_EXIBIR;
    }
    int copiados = copiar_negocios(li, negocios, n);

    for (int i = copiados - 1; i >= 0; i--) {
        formatar_preco(negocios[i].preco, preco);
        printf("     Negócio #%d: %s comprou %d de %s a %s\n", negocios[i].id,
               negocios[i].comprador, negocios[i].quantidade, negocios[i].vendedor, preco);
    }
}

void opcao_enviar_ordem(Livro* li, char tipo) {
    char investidor[TAM_NOME], texto[TAM_LINHA], preco_txt[20], mensagem[TAM_LINHA];

    if (tipo == COMPRA)
        printf("\n  --- Nova ordem de " COR_VERDE "COMPRA" NORMAL " de %s ---\n", consultar_ativo(li));
    else
        printf("\n  --- Nova ordem de " COR_VERMELHA "VENDA" NORMAL " de %s ---\n", consultar_ativo(li));

    if (!ler_linha("  Investidor: ", investidor, TAM_NOME) || investidor[0] == '\0') {
        printf("  Nome vazio: ordem não enviada.\n");
        return;
    }

    // O exemplo de preço é a referência do ativo (cada ação tem uma faixa de preço)
    int referencia = consultar_referencia(li);
    sprintf(mensagem, "  Preço por ação (referência: %d,%02d): ", referencia / 100, referencia % 100);
    ler_linha(mensagem, texto, TAM_LINHA);
    int preco = texto_para_centavos(texto);
    if (preco <= 0) {
        printf("  Preço inválido: ordem não enviada.\n");
        return;
    }

    int quantidade = ler_inteiro("  Quantidade de ações: ");
    if (quantidade <= 0) {
        printf("  Quantidade inválida: ordem não enviada.\n");
        return;
    }

    int fechados = 0;
    int id = enviar_ordem(li, investidor, tipo, preco, quantidade, &fechados);
    if (id == AUTONEGOCIACAO) {
        printf("\n  " COR_VERMELHA "Ordem recusada:" NORMAL " ela fecharia negócio com a ordem #%d,"
               " que também é de %s.\n", verificar_autonegociacao(li, investidor, tipo, preco), investidor);
        printf("  Ninguém pode negociar com ele mesmo (autonegociação)."
               " Cancele aquela ordem ou mude o preço.\n");
        return;
    }
    if (id == 0) {
        printf("  Erro: não foi possível registrar a ordem.\n");
        return;
    }

    formatar_preco(preco, preco_txt);
    printf("\n  Ordem #%d registrada: %s quer %s %d ações a %s.\n", id, investidor,
           (tipo == COMPRA ? "comprar" : "vender"), quantidade, preco_txt);

    if (fechados == 0) {
        printf("  Nenhum negócio fechado: a ordem ficou esperando no livro.\n");
        return;
    }

    printf("  " COR_AMARELA "%d negócio(s) fechado(s):" NORMAL "\n", fechados);
    mostrar_ultimos_negocios(li, fechados);

    // Se sobrou uma parte, a ordem é a primeira da fila dela: ela fechou negócio
    // porque tinha o melhor preço do livro
    Ordem primeira;
    if (copiar_ofertas(li, tipo, &primeira, 1) == 1 && primeira.id == id)
        printf("  Sobraram %d ações da ordem #%d esperando no livro.\n", primeira.quantidade, id);
    else
        printf("  A ordem #%d foi executada por completo.\n", id);
}

void opcao_ver_livro(Livro* li) {
    Ordem compras[MAX_EXIBIR], vendas[MAX_EXIBIR];
    char preco[20];
    int nc = copiar_ofertas(li, COMPRA, compras, MAX_EXIBIR);
    int nv = copiar_ofertas(li, VENDA, vendas, MAX_EXIBIR);

    printf("\n  " COR_VERDE "%-36s" NORMAL "| " COR_VERMELHA "%s" NORMAL "\n",
           "COMPRA (maior preço primeiro)", "VENDA (menor preço primeiro)");
    printf("  %-6s%-12s%6s%12s | %-11s%6s  %-12s%s\n",
           "Ordem", "Investidor", "Qtd", "Preço", "Preço", "Qtd", "Investidor", "Ordem");
    printf("  ------------------------------------------------------------------\n");

    if (nc == 0 && nv == 0)
        printf("  (livro vazio)\n");

    int linhas = (nc > nv ? nc : nv);
    for (int i = 0; i < linhas; i++) {
        printf("  ");
        if (i < nc) {
            formatar_preco(compras[i].preco, preco);
            printf("#%-5d%-12.12s%6d" COR_VERDE "%11s" NORMAL, compras[i].id,
                   compras[i].investidor, compras[i].quantidade, preco);
        } else {
            printf("%35s", "");
        }
        printf(" | ");
        if (i < nv) {
            formatar_preco(vendas[i].preco, preco);
            printf(COR_VERMELHA "%-10s" NORMAL "%6d  %-12.12s#%d", preco,
                   vendas[i].quantidade, vendas[i].investidor, vendas[i].id);
        }
        printf("\n");
    }

    int total_compras = quantidade_ordens(li, COMPRA);
    int total_vendas = quantidade_ordens(li, VENDA);
    if (total_compras > nc || total_vendas > nv)
        printf("  ... mostrando as %d primeiras de cada lado (o livro tem %d compras e %d vendas)\n",
               MAX_EXIBIR, total_compras, total_vendas);

    int melhor_compra = consultar_melhor_preco(li, COMPRA);
    int melhor_venda = consultar_melhor_preco(li, VENDA);
    if (melhor_compra > 0 && melhor_venda > 0) {
        formatar_preco(melhor_venda - melhor_compra, preco);
        printf("\n  Spread (diferença entre a melhor venda e a melhor compra): %s\n", preco);
    }
}

void opcao_ver_negocios(Livro* li) {
    Negocio negocios[MAX_EXIBIR];
    char preco[20];
    int n = copiar_negocios(li, negocios, MAX_EXIBIR);

    printf("\n  " NEGRITO "PILHA DE NEGÓCIOS" NORMAL " (%d no total, o topo é o mais recente)\n",
           quantidade_negocios(li));
    if (n == 0) {
        printf("  (nenhum negócio fechado ainda)\n");
        return;
    }

    printf("         %-10s%-12s%-12s%6s%13s\n", "Negócio", "Comprador", "Vendedor", "Qtd", "Preço");
    for (int i = 0; i < n; i++) {
        formatar_preco(negocios[i].preco, preco);
        printf("%s#%-8d%-12.12s%-12.12s%6d" COR_AMARELA "%12s" NORMAL "\n", (i == 0 ? "  topo > " : "         "),
               negocios[i].id, negocios[i].comprador, negocios[i].vendedor, negocios[i].quantidade, preco);
    }
    if (quantidade_negocios(li) > n)
        printf("         ... e mais %d negócios mais antigos\n", quantidade_negocios(li) - n);
}

void opcao_cancelar(Livro* li) {
    Ordem ordem_cancelada;
    char preco[20];

    int id = ler_inteiro("\n  Número da ordem a cancelar (veja na opção 3): ");
    if (id <= 0) {
        printf("  Número inválido.\n");
        return;
    }
    if (!cancelar_ordem(li, id, &ordem_cancelada)) {
        printf("  A ordem #%d não está no livro (já foi executada ou não existe).\n", id);
        return;
    }
    formatar_preco(ordem_cancelada.preco, preco);
    printf("  Ordem #%d de %s cancelada (%s de %d ações a %s). O nó foi liberado com free.\n",
           ordem_cancelada.id, ordem_cancelada.investidor, (ordem_cancelada.tipo == COMPRA ? "compra" : "venda"),
           ordem_cancelada.quantidade, preco);
}

void mostrar_fila_na_memoria(Livro* li, char tipo) {
    Ordem ordens[MAX_EXIBIR];
    void* enderecos[MAX_EXIBIR + 1]; // um a mais: o prox do último nó mostrado
    char preco[20];
    int n = copiar_ofertas(li, tipo, ordens, MAX_EXIBIR);
    int qtd_enderecos = enderecos_ofertas(li, tipo, enderecos, MAX_EXIBIR + 1);

    if (tipo == COMPRA)
        printf("\n  " COR_VERDE "FILA DE COMPRA" NORMAL " (tamanho = %d)\n", quantidade_ordens(li, tipo));
    else
        printf("\n  " COR_VERMELHA "FILA DE VENDA" NORMAL " (tamanho = %d)\n", quantidade_ordens(li, tipo));

    if (n == 0) {
        printf("  inicio -> NULL\n");
        return;
    }
    printf("  inicio -> %p\n", enderecos[0]);
    for (int i = 0; i < n; i++) {
        formatar_preco(ordens[i].preco, preco);
        printf("    [%p]  #%-4d%-10.10s%5d x %-10s prox -> ", enderecos[i], ordens[i].id,
               ordens[i].investidor, ordens[i].quantidade, preco);
        if (i + 1 < qtd_enderecos)
            printf("%p\n", enderecos[i + 1]); // o prox aponta para o próximo nó
        else
            printf("NULL\n");
    }
    if (qtd_enderecos > n)
        printf("    ... e mais %d nós\n", quantidade_ordens(li, tipo) - n);
}

void opcao_ver_memoria(Livro* li) {
    Negocio negocios[MAX_EXIBIR];
    void* enderecos[MAX_EXIBIR + 1]; // um a mais: o prox do último nó mostrado
    char preco[20];

    printf("\n  " COR_CINZA "Cada [endereço] é um nó criado com malloc. O prox de um nó guarda"
           " o endereço do nó seguinte." NORMAL "\n");
    mostrar_fila_na_memoria(li, COMPRA);
    mostrar_fila_na_memoria(li, VENDA);

    int n = copiar_negocios(li, negocios, MAX_EXIBIR);
    int qtd_enderecos = enderecos_negocios(li, enderecos, MAX_EXIBIR + 1);
    printf("\n  " COR_AMARELA "PILHA DE NEGÓCIOS" NORMAL " (tamanho = %d)\n", quantidade_negocios(li));
    if (n == 0) {
        printf("  topo -> NULL\n");
        return;
    }
    printf("  topo -> %p\n", enderecos[0]);
    for (int i = 0; i < n; i++) {
        formatar_preco(negocios[i].preco, preco);
        printf("    [%p]  #%-4d%5d x %-10s prox -> ", enderecos[i], negocios[i].id,
               negocios[i].quantidade, preco);
        if (i + 1 < qtd_enderecos)
            printf("%p\n", enderecos[i + 1]);
        else
            printf("NULL\n");
    }
    if (qtd_enderecos > n)
        printf("    ... e mais %d nós\n", quantidade_negocios(li) - n);
}

void opcao_carregar_exemplo(Livro* li) {
    if (!carregar_exemplo(li)) {
        printf("\n  Erro ao carregar o exemplo.\n");
        return;
    }
    printf("\n  Exemplo carregado: 10 ordens enviadas, algumas já viraram negócio.\n");
    opcao_ver_livro(li);
}

void opcao_simular(Livro* li) {
    int quantidade = ler_inteiro("\n  Quantas ordens sortear? (ex.: 100): ");
    if (quantidade < 1 || quantidade > MAX_SIMULACAO) {
        printf("  Quantidade inválida: use de 1 a %d.\n", MAX_SIMULACAO);
        return;
    }

    int negocios_antes = quantidade_negocios(li);
    int recusadas = 0;
    int aceitas = simular_pregao(li, quantidade, &recusadas);

    char cotacao[20];
    formatar_preco(consultar_cotacao(li), cotacao);
    printf("\n  " NEGRITO "Pregão simulado no %s:" NORMAL " %d ordens sorteadas.\n", consultar_ativo(li), quantidade);
    printf("  Aceitas: %d   Recusadas por autonegociação: %d\n", aceitas, recusadas);
    printf("  Negócios fechados: %d   Cotação agora: " COR_AMARELA "%s" NORMAL "\n",
           quantidade_negocios(li) - negocios_antes, cotacao);
    printf("  O livro tem %d compras e %d vendas esperando. Veja na opção 3 (livro) e na 6 (memória).\n",
           quantidade_ordens(li, COMPRA), quantidade_ordens(li, VENDA));
}

int opcao_trocar_ativo(Livro** livros, int atual) {
    char cotacao[20], referencia[20];

    printf("\n  Cada ativo tem o seu próprio livro (duas filas e uma pilha só dele):\n");
    for (int i = 0; i < QTD_ATIVOS; i++) {
        Livro* li = livros[i];
        formatar_preco(consultar_cotacao(li), cotacao);
        formatar_preco(consultar_referencia(li), referencia);
        printf("    %d - %-7s cotação %-10s referência %-10s ordens: %d  negócios: %d\n", i + 1,
               consultar_ativo(li), cotacao, referencia,
               quantidade_ordens(li, COMPRA) + quantidade_ordens(li, VENDA), quantidade_negocios(li));
    }

    int escolha = ler_inteiro("  Número do ativo: ");
    if (escolha < 1 || escolha > QTD_ATIVOS) {
        printf("  Opção inválida: o livro do %s continua aberto.\n", consultar_ativo(livros[atual]));
        return atual;
    }
    printf("  Livro do %s aberto.\n", consultar_ativo(livros[escolha - 1]));
    return escolha - 1;
}

int main() {
    preparar_terminal();

    // Ativos negociados e o preço de referência de cada um, em centavos (valores ilustrativos)
    char codigos[QTD_ATIVOS][TAM_ATIVO] = {"PETR4", "BBAS3", "IVVB11"};
    int referencias[QTD_ATIVOS] = {3850, 2150, 38900};

    Livro* livros[QTD_ATIVOS]; // vetor de ponteiros: cada posição guarda o livro de um ativo
    for (int i = 0; i < QTD_ATIVOS; i++) {
        livros[i] = criar_livro(codigos[i], referencias[i]);
        if (livros[i] == NULL) {
            printf("Erro: memória insuficiente para criar os livros.\n");
            for (int j = 0; j < i; j++)
                liberar_livro(livros[j]); // desfaz os que já tinham sido criados
            return 1;
        }
    }
    int atual = 0; // posição do livro aberto (começa na PETR4)

    int opcao;
    do {
        Livro* livro = livros[atual];
        mostrar_cabecalho(livros, atual);
        mostrar_menu();
        opcao = ler_inteiro("  Escolha uma opção: ");

        switch (opcao) {
            case 1: opcao_enviar_ordem(livro, COMPRA); break;
            case 2: opcao_enviar_ordem(livro, VENDA); break;
            case 3: opcao_ver_livro(livro); break;
            case 4: opcao_ver_negocios(livro); break;
            case 5: opcao_cancelar(livro); break;
            case 6: opcao_ver_memoria(livro); break;
            case 7: opcao_carregar_exemplo(livro); break;
            case 8: atual = opcao_trocar_ativo(livros, atual); break;
            case 9: opcao_simular(livro); break;
            case 0: break;
            case FIM_DA_ENTRADA: opcao = 0; break; // a entrada acabou: sai
            default: printf("\n  Opção inválida.\n");
        }
    } while (opcao != 0);

    for (int i = 0; i < QTD_ATIVOS; i++)
        liberar_livro(livros[i]);
    printf("\n  Os livros foram liberados da memória. Até a próxima!\n");

    return 0;
}
