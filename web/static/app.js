/* ==========================================================================
   app.js - lógica da interface do Livro de Ofertas.

   A página não guarda o livro: toda informação vem do servidor Flask
   (/api/...), que lê as estruturas direto do C pela biblioteca liblivro.
   Depois de cada operação o servidor devolve o estado novo e a página
   redesenha tudo.
   ========================================================================== */
"use strict";

/* ---------- Formatação ---------- */

const formatoPreco = new Intl.NumberFormat("pt-BR", { minimumFractionDigits: 2, maximumFractionDigits: 2 });
const formatoInteiro = new Intl.NumberFormat("pt-BR");

/** Centavos -> "38,40". */
function preco(centavos) { return formatoPreco.format(centavos / 100); }
/** Centavos -> "R$ 38,40" (ou "--" quando não há preço). */
function reais(centavos) { return centavos > 0 ? "R$ " + preco(centavos) : "--"; }
/** 1000 -> "1.000". */
function inteiro(n) { return formatoInteiro.format(n); }
/** "compra"/"venda" a partir do tipo 'C'/'V'. */
function nomeTipo(tipo) { return tipo === "C" ? "compra" : "venda"; }

/**
 * Variação da cotação em relação ao preço de referência (o fechamento do dia
 * anterior), como nos home brokers. Devolve o texto longo ("▲ 0,10 (0,26%)"),
 * o curto ("▲ 0,26%") e a classe de cor.
 */
function variacao(cotacao, referencia) {
  if (!(cotacao > 0) || !(referencia > 0)) return { longo: "", curto: "", classe: "igual" };
  const diferenca = cotacao - referencia;
  const percentual = formatoPreco.format(Math.abs(diferenca / referencia) * 100) + "%";
  if (diferenca > 0) return { longo: "▲ " + preco(diferenca) + " (" + percentual + ")", curto: "▲ " + percentual, classe: "sobe" };
  if (diferenca < 0) return { longo: "▼ " + preco(-diferenca) + " (" + percentual + ")", curto: "▼ " + percentual, classe: "desce" };
  return { longo: "= sem variação", curto: "0,00%", classe: "igual" };
}

/* ---------- Pequenos ajudantes de DOM ---------- */

const $ = (id) => document.getElementById(id);

/**
 * Cria um elemento HTML. Textos viram nós de texto (nunca innerHTML), então
 * nomes digitados pelo usuário não conseguem injetar HTML na página.
 */
function el(tag, atributos, ...filhos) {
  const elemento = document.createElement(tag);
  for (const [nome, valor] of Object.entries(atributos || {})) {
    if (valor === null || valor === undefined || valor === false) continue;
    if (nome === "class") elemento.className = valor;
    else if (nome === "dataset") Object.assign(elemento.dataset, valor);
    else if (nome === "style") elemento.style.cssText = valor;
    else if (nome.startsWith("on")) elemento.addEventListener(nome.slice(2), valor);
    else elemento.setAttribute(nome, valor === true ? "" : valor);
  }
  for (const filho of filhos) {
    if (filho === null || filho === undefined || filho === false) continue;
    elemento.append(filho instanceof Node ? filho : document.createTextNode(String(filho)));
  }
  return elemento;
}

/** Igual ao el(), mas para elementos SVG (gráfico). */
function svg(tag, atributos, texto) {
  const elemento = document.createElementNS("http://www.w3.org/2000/svg", tag);
  for (const [nome, valor] of Object.entries(atributos || {})) elemento.setAttribute(nome, valor);
  if (texto !== undefined) elemento.textContent = texto;
  return elemento;
}

/** Reinicia uma animação de CSS num elemento que já existe na página. */
function reanimar(elemento, classe) {
  elemento.classList.remove(classe);
  void elemento.offsetWidth;  // força o navegador a "esquecer" a animação anterior
  elemento.classList.add(classe);
}

/* ---------- Comunicação com o servidor ---------- */

/** GET (sem dados) ou POST com JSON. Devolve o JSON ou lança um Error com a mensagem. */
async function chamar(url, dados) {
  const opcoes = dados === undefined ? {} : {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(dados),
  };
  let resposta;
  try {
    resposta = await fetch(url, opcoes);
  } catch (erro) {
    throw new Error("Sem conexão com o servidor. Ele está rodando? (python web/app.py)");
  }
  let json = null;
  try { json = await resposta.json(); } catch (erro) { /* resposta sem JSON */ }
  if (!resposta.ok || !json || !json.ok) {
    throw new Error((json && json.erro) || "Erro " + resposta.status + " no servidor.");
  }
  esconderAviso();
  return json;
}

function mostrarAviso(mensagem) { const a = $("aviso"); a.textContent = mensagem; a.hidden = false; }
function esconderAviso() { $("aviso").hidden = true; }

/* ---------- Estado da página ---------- */

let estadoAtual = null;   // último estado recebido do C
let ativoAtual = null;    // código do ativo cujo livro está aberto (ex.: "PETR4")
let lado = "C";           // lado escolhido na boleta

/** Redesenha tudo a partir de um estado novo, comparando com o anterior para destacar mudanças. */
function desenhar(novo) {
  const anterior = estadoAtual;
  estadoAtual = novo;
  ativoAtual = novo.ativo;
  localStorage.setItem("ativo", novo.ativo);
  $("preco").placeholder = preco(novo.referencia);
  desenharAtivos(novo);
  desenharResumo(novo, anterior);
  desenharLivro(novo, anterior);
  desenharNegocios(novo, anterior);
  desenharGrafico(novo.negocios);
  desenharMemoria(novo, anterior);
}

/* ---------- Barra de ativos ---------- */

function desenharAtivos(estado) {
  const barra = $("ativos");
  // A barra é redesenhada: guarda qual botão tinha o foco do teclado para devolver depois.
  const focado = barra.contains(document.activeElement) ? document.activeElement.dataset.ativo : null;
  barra.textContent = "";

  estado.ativos.forEach((a) => {
    const v = variacao(a.cotacao, a.referencia);
    const aberto = a.ativo === estado.ativo;
    const botao = el("button", {
      type: "button",
      class: "ativo-botao",
      dataset: { ativo: a.ativo },
      "aria-pressed": aberto ? "true" : "false",
      onclick: () => trocarAtivo(a.ativo),
    },
      el("span", { class: "ativo-codigo" }, a.ativo),
      el("span", { class: "ativo-preco" }, a.cotacao > 0 ? preco(a.cotacao) : "--"),
      v.curto ? el("span", { class: "ativo-variacao " + v.classe }, v.curto) : null);
    barra.append(botao);
    if (a.ativo === focado) botao.focus();
  });
}

/** Abre o livro de outro ativo (cada ativo tem o seu livro no C). */
async function trocarAtivo(codigo) {
  if (codigo === ativoAtual) return;
  try {
    const resposta = await chamar("/api/estado?ativo=" + encodeURIComponent(codigo));
    estadoAtual = null;  // outro livro: não há o que comparar com o anterior
    desenhar(resposta.estado);
    $("preco").value = "";
    marcarErro("preco", "");
    mostrarResultado(false, el("p", null, el("strong", null, "Livro do " + codigo + " aberto."),
      " Cada ativo tem o seu próprio livro no C: duas filas de prioridade e uma pilha só dele."));
  } catch (erro) {
    mostrarAviso(erro.message);
  }
}

/* ---------- Faixa de cotação ---------- */

function desenharResumo(estado, anterior) {
  $("ativo").textContent = estado.ativo;

  const cotacao = $("cotacao");
  cotacao.textContent = reais(estado.cotacao);
  if (anterior && anterior.cotacao !== estado.cotacao) reanimar(cotacao, "mudou");

  // Variação do dia: a cotação comparada com o preço de referência
  const v = variacao(estado.cotacao, estado.referencia);
  const caixaVariacao = $("variacao");
  caixaVariacao.className = "variacao " + v.classe;
  caixaVariacao.textContent = v.longo;
  caixaVariacao.title = v.longo ? "Comparada com o preço de referência, " + reais(estado.referencia) : "";
  $("referencia").textContent = reais(estado.referencia);

  $("melhor-compra").textContent = reais(estado.melhor_compra);
  $("melhor-venda").textContent = reais(estado.melhor_venda);
  $("spread").textContent = estado.melhor_compra > 0 && estado.melhor_venda > 0
    ? reais(estado.melhor_venda - estado.melhor_compra) : "--";
  $("volume").textContent = estado.volume > 0 ? reais(estado.volume) : "--";
  $("qtd-negocios").textContent = inteiro(estado.total_negocios);
}

/* ---------- Livro de ofertas (as duas filas de prioridade) ---------- */

function desenharLivro(estado, anterior) {
  const maior = Math.max(1, ...estado.compras.map(o => o.quantidade), ...estado.vendas.map(o => o.quantidade));
  desenharFila($("fila-compra"), estado.compras, estado.total_compras, anterior && anterior.compras, maior);
  desenharFila($("fila-venda"), estado.vendas, estado.total_vendas, anterior && anterior.vendas, maior);

  $("contagem-livro").textContent =
    inteiro(estado.total_compras) + (estado.total_compras === 1 ? " compra, " : " compras, ") +
    inteiro(estado.total_vendas) + (estado.total_vendas === 1 ? " venda" : " vendas");
  $("livro-vazio").hidden = estado.total_compras + estado.total_vendas > 0;
}

function desenharFila(lista, ordens, total, ordensAntes, maiorQuantidade) {
  const antes = new Map((ordensAntes || []).map(o => [o.id, o.quantidade]));
  lista.textContent = "";

  ordens.forEach((ordem, i) => {
    let classe = "linha-livro";
    if (i === 0) classe += " primeira";
    if (ordensAntes && !antes.has(ordem.id)) classe += " entrou";
    else if (ordensAntes && antes.get(ordem.id) !== ordem.quantidade) classe += " mudou";

    const oposto = ordem.tipo === "C" ? "V" : "C";
    const largura = Math.round((ordem.quantidade / maiorQuantidade) * 100);

    const linha = el("li", {
      class: classe,
      dataset: { id: ordem.id },
      title: "Clique para preencher a boleta com uma " + nomeTipo(oposto) + " a " + reais(ordem.preco),
      onclick: () => usarPreco(ordem.preco, oposto),
      onmouseenter: () => ligarNo(ordem.id, ordem.tipo, true),
      onmouseleave: () => ligarNo(ordem.id, ordem.tipo, false),
    },
      el("span", { class: "pos" }, (i + 1) + "º"),
      el("span", { class: "nome" }, ordem.investidor, el("small", null, "#" + ordem.id)),
      el("span", { class: "num" }, inteiro(ordem.quantidade)),
      el("span", { class: "num preco" }, preco(ordem.preco)),
      el("button", {
        type: "button",
        class: "cancelar",
        "aria-label": "Cancelar a ordem #" + ordem.id + " de " + ordem.investidor,
        title: "Cancelar a ordem #" + ordem.id,
        onclick: (evento) => { evento.stopPropagation(); cancelarOrdem(ordem.id); },
      }, "×"),
      el("span", { class: "profundidade", style: "width:" + largura + "%", "aria-hidden": "true" })
    );
    lista.append(linha);
  });

  if (total > ordens.length) {
    lista.append(el("li", { class: "vazio" }, "e mais " + inteiro(total - ordens.length) + " ordens"));
  }
}

/** Preenche a boleta com o preço clicado no livro e o lado oposto (para fechar negócio). */
function usarPreco(centavos, tipo) {
  escolherLado(tipo);
  $("preco").value = preco(centavos);
  $("quantidade").focus();
}

/* ---------- Negócios (pilha) ---------- */

function desenharNegocios(estado, anterior) {
  const pilha = $("pilha");
  const ultimoIdAntes = anterior && anterior.negocios.length ? anterior.negocios[0].id : 0;
  pilha.textContent = "";

  estado.negocios.forEach((negocio, i) => {
    let classe = "negocio";
    if (i === 0) classe += " topo-pilha";
    if (anterior && negocio.id > ultimoIdAntes) classe += " novo";

    pilha.append(el("li", { class: classe },
      el("span", { class: "marcador" }, i === 0 ? "topo" : "#" + negocio.id),
      el("span", { class: "partes" },
        negocio.comprador, el("span", null, " comprou de "), negocio.vendedor),
      el("span", { class: "valores" },
        el("strong", null, reais(negocio.preco)),
        el("span", null, inteiro(negocio.quantidade) + " ações, #" + negocio.id))
    ));
  });

  if (estado.total_negocios > estado.negocios.length) {
    pilha.append(el("li", { class: "vazio" },
      "e mais " + inteiro(estado.total_negocios - estado.negocios.length) + " negócios mais antigos"));
  }
  $("pilha-vazia").hidden = estado.negocios.length > 0;
}

/* ---------- Gráfico de preços (linha em degraus, SVG puro) ---------- */

let pontosGrafico = [];   // negócios em ordem cronológica, usados pela mira

function desenharGrafico(negociosTopoPrimeiro) {
  const area = $("grafico-area");
  const dica = $("dica-grafico");
  area.textContent = "";
  dica.hidden = true;

  const pontos = negociosTopoPrimeiro.slice().reverse();  // do mais antigo ao mais recente
  pontosGrafico = pontos;
  const largura = Math.max(200, area.clientWidth);
  const altura = Math.max(100, area.clientHeight);
  const m = { esq: 46, dir: 50, cima: 10, baixo: 22 };

  const grafico = svg("svg", { viewBox: "0 0 " + largura + " " + altura, role: "img" });

  if (pontos.length === 0) {
    grafico.setAttribute("aria-label", "Sem negócios para mostrar no gráfico");
    grafico.append(svg("line", { class: "linha-grade", x1: 0, x2: largura, y1: altura - m.baixo, y2: altura - m.baixo }));
    grafico.append(svg("text", { class: "vazio-grafico", x: largura / 2, y: altura / 2, "text-anchor": "middle" },
      "O gráfico aparece com o primeiro negócio"));
    area.append(grafico);
    return;
  }

  // Escala vertical arredondada para valores "redondos" (5, 10, 20, 50 centavos...)
  const precos = pontos.map(p => p.preco);
  let minimo = Math.min(...precos);
  let maximo = Math.max(...precos);
  if (minimo === maximo) { minimo -= 10; maximo += 10; }
  const degraus = [1, 2, 5, 10, 20, 25, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 50000, 100000];
  const degrau = degraus.find(d => (maximo - minimo) / d <= 3) || 100000;
  minimo = Math.max(0, Math.floor(minimo / degrau) * degrau - (minimo % degrau === 0 ? degrau : 0));
  maximo = Math.ceil(maximo / degrau) * degrau + (maximo % degrau === 0 ? degrau : 0);

  const larguraUtil = largura - m.esq - m.dir;
  const alturaUtil = altura - m.cima - m.baixo;
  const passo = pontos.length > 1 ? larguraUtil / (pontos.length - 1) : 0;
  const x = (i) => pontos.length > 1 ? m.esq + i * passo : m.esq + larguraUtil / 2;
  const y = (v) => m.cima + ((maximo - v) * alturaUtil) / (maximo - minimo);

  // Linhas de grade e rótulos do eixo, um a cada degrau
  for (let v = minimo; v <= maximo; v += degrau) {
    grafico.append(svg("line", { class: "linha-grade", x1: m.esq, x2: largura - m.dir, y1: y(v), y2: y(v) }));
    grafico.append(svg("text", { class: "eixo", x: m.esq - 6, y: y(v) + 4, "text-anchor": "end" }, preco(v)));
  }
  grafico.append(svg("text", { class: "eixo", x: x(0), y: altura - 4, "text-anchor": pontos.length > 1 ? "start" : "middle" },
    "#" + pontos[0].id));
  if (pontos.length > 1) {
    grafico.append(svg("text", { class: "eixo", x: x(pontos.length - 1), y: altura - 4, "text-anchor": "end" },
      "#" + pontos[pontos.length - 1].id));
  }

  // Linha em degraus: o preço fica parado até o próximo negócio
  let caminho = "M" + x(0) + " " + y(pontos[0].preco);
  for (let i = 1; i < pontos.length; i++) caminho += " H" + x(i) + " V" + y(pontos[i].preco);
  if (pontos.length > 1) {
    const fundo = altura - m.baixo;
    grafico.append(svg("path", { class: "area-preco", d: caminho + " V" + fundo + " H" + x(0) + " Z" }));
    grafico.append(svg("path", { class: "linha-preco", d: caminho }));
  }

  // Ponto e rótulo do último preço (a cotação)
  const ultimo = pontos[pontos.length - 1];
  grafico.append(svg("circle", { class: "ponto-final", cx: x(pontos.length - 1), cy: y(ultimo.preco), r: 4.5 }));
  grafico.append(svg("text", { class: "rotulo-final", x: x(pontos.length - 1) + 9, y: y(ultimo.preco) + 4 }, preco(ultimo.preco)));

  grafico.setAttribute("aria-label", "Preço de " + pontos.length + " negócios, de " + reais(Math.min(...precos)) +
    " a " + reais(Math.max(...precos)) + ". Último: " + reais(ultimo.preco) + ". Use as setas para percorrer.");
  grafico.setAttribute("tabindex", "0");

  // Mira: linha vertical que acompanha o mouse (ou as setas do teclado)
  const mira = svg("line", { class: "mira", y1: m.cima, y2: altura - m.baixo, visibility: "hidden" });
  const pontoMira = svg("circle", { class: "ponto-mira", r: 4.5, visibility: "hidden" });
  grafico.append(mira, pontoMira);
  let indiceMira = pontos.length - 1;

  function mostrarMira(i) {
    indiceMira = Math.max(0, Math.min(pontos.length - 1, i));
    const p = pontos[indiceMira];
    mira.setAttribute("x1", x(indiceMira)); mira.setAttribute("x2", x(indiceMira));
    mira.setAttribute("visibility", "visible");
    pontoMira.setAttribute("cx", x(indiceMira)); pontoMira.setAttribute("cy", y(p.preco));
    pontoMira.setAttribute("visibility", "visible");

    dica.textContent = "";
    dica.append(el("strong", null, reais(p.preco)),
      el("span", null, "Negócio #" + p.id + ": " + inteiro(p.quantidade) + " ações"));
    dica.hidden = false;
    const larguraDica = dica.offsetWidth;
    const posicao = Math.min(Math.max(x(indiceMira) - larguraDica / 2, 0), largura - larguraDica);
    dica.style.left = posicao + "px";
  }
  function esconderMira() {
    mira.setAttribute("visibility", "hidden");
    pontoMira.setAttribute("visibility", "hidden");
    dica.hidden = true;
  }

  grafico.addEventListener("pointermove", (evento) => {
    const caixa = grafico.getBoundingClientRect();
    const px = ((evento.clientX - caixa.left) / caixa.width) * largura;
    mostrarMira(pontos.length > 1 ? Math.round((px - m.esq) / passo) : 0);
  });
  grafico.addEventListener("pointerleave", esconderMira);
  grafico.addEventListener("blur", esconderMira);
  grafico.addEventListener("focus", () => mostrarMira(indiceMira));
  grafico.addEventListener("keydown", (evento) => {
    if (evento.key === "ArrowLeft") { mostrarMira(indiceMira - 1); evento.preventDefault(); }
    else if (evento.key === "ArrowRight") { mostrarMira(indiceMira + 1); evento.preventDefault(); }
    else if (evento.key === "Escape") esconderMira();
  });

  area.append(grafico);
}

/* ---------- Memória: nós, endereços e ponteiros ---------- */

const MAX_NOS = 40;  // quantos nós desenhar por estrutura

function desenharMemoria(estado, anterior) {
  desenharEstrutura($("memoria-compra"), "C", "Fila de compra",
    "Fila { inicio, tipo = 'C', tamanho = " + estado.total_compras + " }",
    "inicio", estado.compras, anterior && anterior.compras, estado.total_compras);
  desenharEstrutura($("memoria-venda"), "V", "Fila de venda",
    "Fila { inicio, tipo = 'V', tamanho = " + estado.total_vendas + " }",
    "inicio", estado.vendas, anterior && anterior.vendas, estado.total_vendas);
  desenharEstrutura($("memoria-pilha"), "N", "Pilha de negócios",
    "Pilha { topo, tamanho = " + estado.total_negocios + " }",
    "topo", estado.negocios, anterior && anterior.negocios, estado.total_negocios);
}

function desenharEstrutura(caixa, tipo, titulo, descritor, nomeRaiz, itens, itensAntes, total) {
  const idsAntes = new Set((itensAntes || []).map(item => item.id));
  caixa.textContent = "";
  caixa.dataset.tipo = tipo;

  caixa.append(el("div", { class: "estrutura-cabeca" },
    el("strong", null, titulo),
    el("span", { class: "descritor" }, descritor)));

  const trilha = el("div", { class: "trilha" });
  const primeiro = itens.length ? itens[0].endereco : "NULL";
  trilha.append(el("div", { class: "raiz", title: nomeRaiz + " = " + primeiro }, nomeRaiz), seta());

  itens.slice(0, MAX_NOS).forEach((item) => {
    let classe = "no";
    if (itensAntes && !idsAntes.has(item.id)) classe += " entrou";

    let dados, valor;
    if (tipo === "N") {
      dados = el("div", { class: "no-dados" }, el("b", null, "Negócio #" + item.id));
      valor = el("div", { class: "no-valor" }, inteiro(item.quantidade) + " x " + reais(item.preco));
    } else {
      dados = el("div", { class: "no-dados" }, el("b", null, "#" + item.id), " " + item.investidor);
      valor = el("div", { class: "no-valor" }, inteiro(item.quantidade) + " x " + reais(item.preco));
    }

    const prox = el("div", {
      class: item.prox ? "no-prox" : "no-prox nulo-prox",
      title: item.prox ? "Aponta para o nó em " + item.prox : "Último nó: prox = NULL",
      onmouseenter: () => apontar(trilha, item.prox, true),
      onmouseleave: () => apontar(trilha, item.prox, false),
    }, "prox: " + (item.prox || "NULL"));

    trilha.append(el("div", { class: classe, dataset: { endereco: item.endereco, id: item.id } },
      el("div", { class: "no-endereco" }, item.endereco), dados, valor, prox), seta());
  });

  if (total > MAX_NOS) {
    trilha.append(el("span", { class: "mais-nos" }, "e mais " + inteiro(total - MAX_NOS) + " nós"), seta());
  }
  trilha.append(el("div", { class: "nulo", dataset: { endereco: "NULL" } }, "NULL"));
  caixa.append(trilha);
}

function seta() { return el("span", { class: "seta", "aria-hidden": "true" }); }

/** Destaca o nó cujo endereço é o valor do prox (segue o ponteiro). */
function apontar(trilha, endereco, ligar) {
  const alvo = trilha.querySelector('[data-endereco="' + (endereco || "NULL") + '"]');
  if (alvo) alvo.classList.toggle("apontado", ligar);
}

/** Liga a linha do livro ao nó correspondente na memória (pelo id da ordem). */
function ligarNo(id, tipo, ligar) {
  const caixa = tipo === "C" ? $("memoria-compra") : $("memoria-venda");
  const no = caixa.querySelector('.no[data-id="' + id + '"]');
  if (no) no.classList.toggle("ligado", ligar);
}

/* ---------- Painel de resultado ---------- */

function mostrarResultado(erro, ...partes) {
  const caixa = $("resultado");
  caixa.textContent = "";
  caixa.classList.toggle("erro", erro);
  caixa.append(...partes);
}

/** Posição (1º, 2º...) de uma ordem na fila, ou 0 se ela não está mais no livro. */
function posicaoNaFila(id, tipo) {
  const fila = tipo === "C" ? estadoAtual.compras : estadoAtual.vendas;
  return fila.findIndex(o => o.id === id) + 1;
}

/* ---------- Boleta ---------- */

function escolherLado(novo) {
  lado = novo;
  document.querySelectorAll(".lado").forEach((botao) => {
    const ativo = botao.dataset.lado === novo;
    botao.classList.toggle("ativo", ativo);
    botao.setAttribute("aria-checked", ativo ? "true" : "false");
  });
  const enviar = $("botao-enviar");
  enviar.textContent = novo === "C" ? "Enviar compra" : "Enviar venda";
  enviar.classList.toggle("compra", novo === "C");
  enviar.classList.toggle("venda", novo === "V");
}

/** "38,50", "38.5", "R$ 38" -> centavos (3850). Devolve null se o texto não for um preço. */
function lerPreco(texto) {
  const partes = /^\s*(?:R\$\s*)?(\d{1,7})?(?:[.,](\d{1,2}))?\s*$/.exec(texto);
  if (!partes || (partes[1] === undefined && partes[2] === undefined)) return null;
  const reaisInteiros = parseInt(partes[1] || "0", 10);
  const centavos = partes[2] === undefined ? 0 : parseInt(partes[2].padEnd(2, "0"), 10);
  return reaisInteiros * 100 + centavos;
}

function marcarErro(campo, mensagem) {
  $(campo).setAttribute("aria-invalid", mensagem ? "true" : "false");
  $("erro-" + campo).textContent = mensagem || "";
}

async function enviarOrdem(evento) {
  evento.preventDefault();
  const investidor = $("investidor").value.trim();
  const centavos = lerPreco($("preco").value);
  const quantidade = Number($("quantidade").value);

  marcarErro("investidor", investidor ? "" : "Digite o nome de quem está enviando a ordem.");
  marcarErro("preco", centavos && centavos > 0 ? ""
    : "Use um preço como " + preco(estadoAtual ? estadoAtual.referencia : 3850) + " (vírgula só para os centavos).");
  marcarErro("quantidade", Number.isInteger(quantidade) && quantidade >= 1 && quantidade <= 1e9
    ? "" : "A quantidade deve ser um número inteiro maior que zero.");
  const comErro = document.querySelector('.boleta [aria-invalid="true"]');
  if (comErro) { comErro.focus(); return; }

  const botao = $("botao-enviar");
  botao.disabled = true;
  try {
    const resposta = await chamar("/api/ordem", { ativo: ativoAtual, tipo: lado, investidor, preco: centavos, quantidade });
    desenhar(resposta.estado);
    resultadoDaOrdem(resposta, lado, investidor, centavos, quantidade);
  } catch (erro) {
    mostrarResultado(true, el("p", null, erro.message));
  } finally {
    botao.disabled = false;
  }
}

function resultadoDaOrdem(resposta, tipo, investidor, centavos, quantidade) {
  const partes = [el("p", null, el("strong", null, "Ordem #" + resposta.id),
    " registrada: " + investidor + " quer " + (tipo === "C" ? "comprar " : "vender ") +
    inteiro(quantidade) + " ações a " + reais(centavos) + ".")];
  const posicao = posicaoNaFila(resposta.id, tipo);

  if (resposta.fechados === 0) {
    partes.push(el("p", null, "Nenhum negócio fechado: a ordem entrou na fila de " + nomeTipo(tipo) +
      " na posição " + posicao + "º."));
  } else {
    partes.push(el("p", null, el("strong", null,
      resposta.fechados + (resposta.fechados === 1 ? " negócio fechado:" : " negócios fechados:"))));
    partes.push(el("ul", null, ...resposta.negocios_novos.map(n =>
      el("li", null, n.comprador + " comprou " + inteiro(n.quantidade) + " de " + n.vendedor + " a " + reais(n.preco)))));
    if (posicao > 0) {
      const restante = (tipo === "C" ? estadoAtual.compras : estadoAtual.vendas)[posicao - 1].quantidade;
      partes.push(el("p", null, "Sobraram " + inteiro(restante) + " ações esperando na fila (posição " + posicao + "º)."));
    } else {
      partes.push(el("p", null, "A ordem foi executada por completo e não ficou no livro."));
    }
  }
  mostrarResultado(false, ...partes);
}

async function cancelarOrdem(id) {
  try {
    const resposta = await chamar("/api/cancelar", { ativo: ativoAtual, id });
    desenhar(resposta.estado);
    const o = resposta.ordem;
    mostrarResultado(false,
      el("p", null, el("strong", null, "Ordem #" + o.id + " cancelada"),
        ": " + nomeTipo(o.tipo) + " de " + inteiro(o.quantidade) + " ações a " + reais(o.preco) + " (" + o.investidor + ")."),
      el("p", null, "O nó saiu da lista encadeada e foi liberado com free."));
  } catch (erro) {
    mostrarResultado(true, el("p", null, erro.message));
  }
}

async function carregarExemplo() {
  try {
    const resposta = await chamar("/api/exemplo", { ativo: ativoAtual });
    desenhar(resposta.estado);
    mostrarResultado(false,
      el("p", null, el("strong", null, "Exemplo carregado no " + resposta.estado.ativo + ":"),
        " 10 ordens enviadas e " + resposta.estado.total_negocios + " negócios fechados."),
      el("p", null, "Repare em Bruno e Diego: os dois vendiam a " + reais(resposta.estado.referencia + 10) +
        ", mas Bruno chegou antes e vendeu primeiro."));
  } catch (erro) {
    mostrarResultado(true, el("p", null, erro.message));
  }
}

async function simularPregao(evento) {
  const botao = evento.currentTarget;
  botao.disabled = true;
  try {
    const resposta = await chamar("/api/simular", { ativo: ativoAtual, quantidade: 100 });
    desenhar(resposta.estado);
    const e = resposta.estado;
    mostrarResultado(false,
      el("p", null, el("strong", null, "Pregão simulado no " + e.ativo + ":"),
        " o C sorteou " + inteiro(resposta.sorteadas) + " ordens."),
      el("ul", null,
        el("li", null, inteiro(resposta.aceitas) + " aceitas e " + inteiro(resposta.recusadas) +
          " recusadas por autonegociação"),
        el("li", null, inteiro(resposta.fechados) + " negócios fechados; cotação agora " + reais(e.cotacao)),
        el("li", null, "o livro tem " + inteiro(e.total_compras) + " compras e " +
          inteiro(e.total_vendas) + " vendas esperando")),
      el("p", null, "Cada clique sorteia mais 100 ordens: as filas crescem e a seção Memória mostra os nós."));
  } catch (erro) {
    mostrarResultado(true, el("p", null, erro.message));
  } finally {
    botao.disabled = false;
  }
}

async function novoPregao() {
  try {
    const resposta = await chamar("/api/reiniciar", { ativo: ativoAtual });
    desenhar(resposta.estado);
    mostrarResultado(false, el("p", null, el("strong", null, "Pregão novo."),
      " Os livros de todos os ativos foram liberados da memória (free em todos os nós) e livros vazios foram criados."));
  } catch (erro) {
    mostrarResultado(true, el("p", null, erro.message));
  }
}

/* ---------- Tema claro / escuro ---------- */

function temaEscuroAtivo() {
  const escolhido = document.documentElement.dataset.theme;
  if (escolhido) return escolhido === "escuro";
  return window.matchMedia("(prefers-color-scheme: dark)").matches;
}

function atualizarBotaoTema() {
  $("botao-tema").textContent = temaEscuroAtivo() ? "Tema claro" : "Tema escuro";
}

function trocarTema() {
  const novo = temaEscuroAtivo() ? "claro" : "escuro";
  document.documentElement.dataset.theme = novo;
  localStorage.setItem("tema", novo);
  atualizarBotaoTema();
}

/* ---------- Início ---------- */

function iniciar() {
  document.querySelectorAll(".lado").forEach(b => b.addEventListener("click", () => escolherLado(b.dataset.lado)));
  document.querySelectorAll(".atalho").forEach(b => b.addEventListener("click", () => {
    $("quantidade").value = b.dataset.qtd;
    marcarErro("quantidade", "");
  }));
  ["investidor", "preco", "quantidade"].forEach(campo =>
    $(campo).addEventListener("input", () => marcarErro(campo, "")));
  $("form-ordem").addEventListener("submit", enviarOrdem);
  $("botao-exemplo").addEventListener("click", carregarExemplo);
  $("botao-exemplo-vazio").addEventListener("click", carregarExemplo);
  $("botao-simular").addEventListener("click", simularPregao);
  $("botao-simular-vazio").addEventListener("click", simularPregao);
  $("botao-reiniciar").addEventListener("click", novoPregao);
  $("botao-tema").addEventListener("click", trocarTema);
  window.matchMedia("(prefers-color-scheme: dark)").addEventListener("change", atualizarBotaoTema);
  atualizarBotaoTema();

  // Redesenha o gráfico quando a largura do painel muda
  let larguraAnterior = 0;
  new ResizeObserver((entradas) => {
    const largura = Math.round(entradas[0].contentRect.width);
    if (estadoAtual && largura !== larguraAnterior) desenharGrafico(estadoAtual.negocios);
    larguraAnterior = largura;
  }).observe($("grafico-area"));

  // Abre o último ativo usado; se ele não existir mais, o servidor abre o primeiro.
  const salvo = localStorage.getItem("ativo") || "";
  chamar("/api/estado?ativo=" + encodeURIComponent(salvo))
    .catch(() => chamar("/api/estado"))
    .then(resposta => desenhar(resposta.estado))
    .catch(erro => mostrarAviso(erro.message));
}

iniciar();
