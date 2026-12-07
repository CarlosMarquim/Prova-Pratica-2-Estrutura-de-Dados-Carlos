"""
app.py — Interface web do Livro de Ofertas (desafio extra: C + Python).

Cada ativo (PETR4, BBAS3, IVVB11) tem o seu livro de ofertas (duas filas de
prioridade e uma pilha), que roda inteiro em C, compilado como biblioteca
compartilhada:
    Windows:        liblivro.dll
    Linux / macOS:  liblivro.so

O Python só carrega a biblioteca com ctypes, chama as funções do C e devolve o
resultado em JSON para a página. Não existe uma cópia do livro em Python: toda
resposta é lida das estruturas do C na hora (o C é a única fonte da verdade).

Como rodar (na pasta do projeto):
    compilar.bat            (Windows)   ou   sh compilar.sh   (Linux/macOS)
    python web/app.py
    abrir http://127.0.0.1:5000
"""
import atexit
import ctypes
import os
import sys
import threading

from flask import Flask, jsonify, render_template, request

PASTA = os.path.dirname(os.path.abspath(__file__))
TAM_NOME = 30          # igual ao TAM_NOME do fila_prioridade.h
MAX_ITENS = 200        # quantas ordens/negócios a página recebe de cada vez
AUTONEGOCIACAO = -1  # igual ao AUTONEGOCIACAO do livro.h

# Ativos negociados: código -> preço de referência em centavos (a mesma tabela
# do main.c; valores ilustrativos). Cada um ganha o seu livro no C.
ATIVOS = {"PETR4": 3850, "BBAS3": 2150, "IVVB11": 38900}


# ── Estruturas do C espelhadas em Python ─────────────────────────────────────
# Os campos precisam estar na mesma ordem e com os mesmos tipos das structs
# do C, porque o ctypes lê a memória byte a byte.

class Ordem(ctypes.Structure):
    """Mesmo formato da struct Ordem (fila_prioridade.h)."""
    _fields_ = [
        ("id",         ctypes.c_int),
        ("investidor", ctypes.c_char * TAM_NOME),
        ("tipo",       ctypes.c_char),
        ("preco",      ctypes.c_int),        # centavos
        ("quantidade", ctypes.c_int),
    ]


class Negocio(ctypes.Structure):
    """Mesmo formato da struct Negocio (pilha.h)."""
    _fields_ = [
        ("id",         ctypes.c_int),
        ("id_compra",  ctypes.c_int),
        ("id_venda",   ctypes.c_int),
        ("comprador",  ctypes.c_char * TAM_NOME),
        ("vendedor",   ctypes.c_char * TAM_NOME),
        ("preco",      ctypes.c_int),        # centavos
        ("quantidade", ctypes.c_int),
    ]


# ── Carregar a biblioteca compartilhada ──────────────────────────────────────

def carregar_biblioteca():
    """Abre a liblivro (.dll ou .so) que fica nesta pasta, ou explica como gerar."""
    nome = "liblivro.dll" if os.name == "nt" else "liblivro.so"
    caminho = os.path.join(PASTA, nome)
    if not os.path.exists(caminho):
        sys.exit(
            f"Biblioteca {nome} não encontrada em {PASTA}.\n"
            "Compile primeiro, na pasta do projeto:\n"
            "  Windows:       compilar.bat\n"
            "  Linux / macOS: sh compilar.sh"
        )
    return ctypes.CDLL(caminho)


lib = carregar_biblioteca()

# Por padrão o ctypes acha que toda função recebe e devolve int. Declarar
# argtypes e restype evita erros, principalmente com ponteiros de 64 bits.
P_ORDEM = ctypes.POINTER(Ordem)
P_NEGOCIO = ctypes.POINTER(Negocio)
P_ENDERECO = ctypes.POINTER(ctypes.c_void_p)

lib.criar_livro.restype = ctypes.c_void_p  # Livro*
lib.criar_livro.argtypes = [ctypes.c_char_p, ctypes.c_int]

lib.liberar_livro.restype = None
lib.liberar_livro.argtypes = [ctypes.c_void_p]

lib.enviar_ordem.restype = ctypes.c_int  # id da ordem, -1 se autonegociação, 0 se erro
lib.enviar_ordem.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char,
                             ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_int)]

lib.verificar_autonegociacao.restype = ctypes.c_int  # id da ordem do próprio investidor, ou 0
lib.verificar_autonegociacao.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char, ctypes.c_int]

lib.cancelar_ordem.restype = ctypes.c_int  # 1 = cancelou, 0 = não achou
lib.cancelar_ordem.argtypes = [ctypes.c_void_p, ctypes.c_int, P_ORDEM]

lib.consultar_cotacao.restype = ctypes.c_int
lib.consultar_cotacao.argtypes = [ctypes.c_void_p]

lib.consultar_melhor_preco.restype = ctypes.c_int
lib.consultar_melhor_preco.argtypes = [ctypes.c_void_p, ctypes.c_char]

lib.quantidade_ordens.restype = ctypes.c_int
lib.quantidade_ordens.argtypes = [ctypes.c_void_p, ctypes.c_char]

lib.quantidade_negocios.restype = ctypes.c_int
lib.quantidade_negocios.argtypes = [ctypes.c_void_p]

lib.copiar_ofertas.restype = ctypes.c_int
lib.copiar_ofertas.argtypes = [ctypes.c_void_p, ctypes.c_char, P_ORDEM, ctypes.c_int]

lib.enderecos_ofertas.restype = ctypes.c_int
lib.enderecos_ofertas.argtypes = [ctypes.c_void_p, ctypes.c_char, P_ENDERECO, ctypes.c_int]

lib.copiar_negocios.restype = ctypes.c_int
lib.copiar_negocios.argtypes = [ctypes.c_void_p, P_NEGOCIO, ctypes.c_int]

lib.enderecos_negocios.restype = ctypes.c_int
lib.enderecos_negocios.argtypes = [ctypes.c_void_p, P_ENDERECO, ctypes.c_int]

lib.consultar_ativo.restype = ctypes.c_char_p
lib.consultar_ativo.argtypes = [ctypes.c_void_p]

lib.consultar_referencia.restype = ctypes.c_int
lib.consultar_referencia.argtypes = [ctypes.c_void_p]

lib.carregar_exemplo.restype = ctypes.c_int
lib.carregar_exemplo.argtypes = [ctypes.c_void_p]

lib.simular_pregao.restype = ctypes.c_int  # quantas ordens foram aceitas
lib.simular_pregao.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.POINTER(ctypes.c_int)]


# ── Os livros que ficam vivos enquanto o servidor roda (um por ativo) ────────

def novo_livro(codigo):
    """Pede ao C um livro vazio para o ativo e devolve o endereço dele (Livro*)."""
    livro = lib.criar_livro(codigo.encode(), ATIVOS[codigo])
    if not livro:
        sys.exit("Erro: o C não conseguiu alocar o livro de ofertas.")
    return livro


livros = {codigo: novo_livro(codigo) for codigo in ATIVOS}

# O Flask atende várias requisições ao mesmo tempo (threads), mas os livros em
# C não foram feitos para ser mexidos por duas threads juntas. A trava garante
# uma operação de cada vez.
trava = threading.Lock()


@atexit.register
def liberar_livros():
    """Quando o servidor fecha, devolve a memória de cada livro com o liberar_livro do C."""
    for livro in livros.values():
        lib.liberar_livro(livro)
    livros.clear()


def reiniciar_livro(codigo):
    """Libera o livro de um ativo e cria um vazio no lugar."""
    lib.liberar_livro(livros[codigo])
    livros[codigo] = novo_livro(codigo)


# ── Conversões C -> Python ───────────────────────────────────────────────────

def texto(dados):
    """Converte os bytes de um char[] do C em str."""
    return dados.decode("utf-8", errors="replace")


def endereco(valor):
    """Formata um endereço de memória (int) como 0x..., ou None para NULL."""
    return f"0x{valor:012X}" if valor else None


def nome_para_c(nome):
    """Codifica o nome em UTF-8 e corta para caber no char[TAM_NOME] sem quebrar acentos."""
    dados = nome.encode("utf-8")[:TAM_NOME - 1]
    return dados.decode("utf-8", errors="ignore").encode("utf-8")


def ordem_para_dict(ordem):
    """Transforma uma struct Ordem em dicionário (vira JSON)."""
    return {
        "id": ordem.id,
        "investidor": texto(ordem.investidor),
        "tipo": texto(ordem.tipo),
        "preco": ordem.preco,
        "quantidade": ordem.quantidade,
    }


def negocio_para_dict(negocio):
    """Transforma uma struct Negocio em dicionário (vira JSON)."""
    return {
        "id": negocio.id,
        "id_compra": negocio.id_compra,
        "id_venda": negocio.id_venda,
        "comprador": texto(negocio.comprador),
        "vendedor": texto(negocio.vendedor),
        "preco": negocio.preco,
        "quantidade": negocio.quantidade,
    }


def com_enderecos(itens, enderecos):
    """Junta a cada item o endereço do nó dele e o prox (endereço do nó seguinte)."""
    for i, item in enumerate(itens):
        item["endereco"] = endereco(enderecos[i])
        item["prox"] = endereco(enderecos[i + 1]) if i + 1 < len(itens) else None
    return itens


def ler_fila(livro, tipo):
    """Pede ao C as ordens de uma fila (em ordem de prioridade) e os endereços dos nós."""
    ordens = (Ordem * MAX_ITENS)()
    enderecos = (ctypes.c_void_p * MAX_ITENS)()
    n = lib.copiar_ofertas(livro, tipo, ordens, MAX_ITENS)
    lib.enderecos_ofertas(livro, tipo, enderecos, MAX_ITENS)
    return com_enderecos([ordem_para_dict(ordens[i]) for i in range(n)], enderecos)


def ler_negocios(livro, maximo=MAX_ITENS):
    """Pede ao C os negócios da pilha, do topo (mais recente) para a base."""
    negocios = (Negocio * maximo)()
    enderecos = (ctypes.c_void_p * maximo)()
    n = lib.copiar_negocios(livro, negocios, maximo)
    lib.enderecos_negocios(livro, enderecos, maximo)
    return com_enderecos([negocio_para_dict(negocios[i]) for i in range(n)], enderecos)


def resumo_ativos():
    """Cotação e referência de todos os ativos (para a barra de ativos da página)."""
    return [{"ativo": codigo,
             "cotacao": lib.consultar_cotacao(livro),
             "referencia": lib.consultar_referencia(livro)}
            for codigo, livro in livros.items()]


def ler_estado(codigo):
    """Monta o retrato completo do livro de um ativo, lido direto das estruturas do C."""
    livro = livros[codigo]
    total_negocios = lib.quantidade_negocios(livro)
    # Lê a pilha inteira para somar o volume; a página recebe só os mais recentes.
    negocios = ler_negocios(livro, max(total_negocios, 1))
    return {
        "ativo": texto(lib.consultar_ativo(livro)),
        "ativos": resumo_ativos(),
        "referencia": lib.consultar_referencia(livro),
        "cotacao": lib.consultar_cotacao(livro),
        "melhor_compra": lib.consultar_melhor_preco(livro, b"C"),
        "melhor_venda": lib.consultar_melhor_preco(livro, b"V"),
        "total_compras": lib.quantidade_ordens(livro, b"C"),
        "total_vendas": lib.quantidade_ordens(livro, b"V"),
        "total_negocios": total_negocios,
        "volume": sum(n["preco"] * n["quantidade"] for n in negocios),        # centavos
        "acoes_negociadas": sum(n["quantidade"] for n in negocios),
        "compras": ler_fila(livro, b"C"),
        "vendas": ler_fila(livro, b"V"),
        "negocios": negocios[:MAX_ITENS],
    }


def erro(mensagem, status=400):
    """Resposta de erro padrão: {ok: false, erro: ...}."""
    return jsonify(ok=False, erro=mensagem), status


def inteiro(valor):
    """Converte para int, ou devolve None se não for um número inteiro."""
    if isinstance(valor, bool):
        return None
    try:
        return int(valor)
    except (TypeError, ValueError):
        return None


def ativo_pedido(dados):
    """Código do ativo pedido (o primeiro da tabela, se não veio nenhum), ou None se não existe."""
    codigo = str(dados.get("ativo") or next(iter(ATIVOS))).strip().upper()
    if codigo not in livros:
        return None
    return codigo


def erro_ativo():
    """Resposta para um ativo que não está na tabela."""
    return erro(f"Ativo desconhecido. Os ativos são: {', '.join(ATIVOS)}.", 404)


# ── Rotas ────────────────────────────────────────────────────────────────────

app = Flask(__name__)


@app.route("/")
def pagina_inicial():
    """Página do home broker."""
    return render_template("index.html")


@app.route("/api/estado")
def rota_estado():
    """Estado atual do livro de um ativo (?ativo=PETR4): filas, pilha, cotação."""
    codigo = ativo_pedido(request.args)
    if codigo is None:
        return erro_ativo()
    with trava:
        return jsonify(ok=True, estado=ler_estado(codigo))


@app.route("/api/ordem", methods=["POST"])
def rota_ordem():
    """Recebe {ativo, tipo, investidor, preco (centavos), quantidade} e envia a ordem para o C."""
    dados = request.get_json(silent=True) or {}
    codigo = ativo_pedido(dados)
    if codigo is None:
        return erro_ativo()
    tipo = str(dados.get("tipo", "")).upper()
    investidor = str(dados.get("investidor", "")).strip()
    preco = inteiro(dados.get("preco"))
    quantidade = inteiro(dados.get("quantidade"))

    if tipo not in ("C", "V"):
        return erro("O tipo da ordem deve ser C (compra) ou V (venda).")
    if not investidor:
        return erro("Informe o nome do investidor.")
    if preco is None or not 1 <= preco <= 999_999_999:
        return erro("Preço inválido.")
    if quantidade is None or not 1 <= quantidade <= 1_000_000_000:
        return erro("Quantidade inválida.")

    with trava:
        livro = livros[codigo]
        nome = nome_para_c(investidor)
        fechados = ctypes.c_int(0)
        # byref passa o endereço de 'fechados': o C escreve nele (int *fechados)
        id_ordem = lib.enviar_ordem(livro, nome, tipo.encode(),
                                    preco, quantidade, ctypes.byref(fechados))
        if id_ordem == AUTONEGOCIACAO:
            # O C recusou: pergunta a ele qual ordem do mesmo investidor seria a contraparte
            conflito = lib.verificar_autonegociacao(livro, nome, tipo.encode(), preco)
            return erro(f"Ordem recusada: ela fecharia negócio com a ordem #{conflito}, que também "
                        f"é de {investidor}. Ninguém pode negociar com ele mesmo (autonegociação).",
                        409)
        if id_ordem == 0:
            return erro("O C recusou a ordem (dados inválidos ou falta de memória).", 500)

        # Os 'fechados' negócios do topo da pilha são os desta ordem; inverte
        # para mostrar na ordem em que aconteceram.
        novos = ler_negocios(livro, fechados.value)[::-1] if fechados.value > 0 else []
        return jsonify(ok=True, id=id_ordem, fechados=fechados.value,
                       negocios_novos=novos, estado=ler_estado(codigo))


@app.route("/api/cancelar", methods=["POST"])
def rota_cancelar():
    """Recebe {ativo, id} e cancela a ordem (remove o nó de qualquer posição da fila)."""
    dados = request.get_json(silent=True) or {}
    codigo = ativo_pedido(dados)
    if codigo is None:
        return erro_ativo()
    id_ordem = inteiro(dados.get("id"))
    if id_ordem is None or id_ordem <= 0:
        return erro("Número de ordem inválido.")

    with trava:
        cancelada = Ordem()
        if not lib.cancelar_ordem(livros[codigo], id_ordem, ctypes.byref(cancelada)):
            return erro(f"A ordem #{id_ordem} não está no livro.", 404)
        return jsonify(ok=True, ordem=ordem_para_dict(cancelada), estado=ler_estado(codigo))


@app.route("/api/exemplo", methods=["POST"])
def rota_exemplo():
    """Recebe {ativo}: recomeça o livro desse ativo já com as ordens de exemplo."""
    dados = request.get_json(silent=True) or {}
    codigo = ativo_pedido(dados)
    if codigo is None:
        return erro_ativo()
    with trava:
        reiniciar_livro(codigo)
        if not lib.carregar_exemplo(livros[codigo]):
            return erro("Não foi possível carregar o exemplo.", 500)
        return jsonify(ok=True, estado=ler_estado(codigo))


@app.route("/api/simular", methods=["POST"])
def rota_simular():
    """Recebe {ativo, quantidade}: o C sorteia essa quantidade de ordens e envia ao livro."""
    dados = request.get_json(silent=True) or {}
    codigo = ativo_pedido(dados)
    if codigo is None:
        return erro_ativo()
    quantidade = inteiro(dados.get("quantidade", 100))
    if quantidade is None or not 1 <= quantidade <= 1000:
        return erro("A simulação aceita de 1 a 1.000 ordens por vez.")

    with trava:
        livro = livros[codigo]
        negocios_antes = lib.quantidade_negocios(livro)
        recusadas = ctypes.c_int(0)
        aceitas = lib.simular_pregao(livro, quantidade, ctypes.byref(recusadas))
        return jsonify(ok=True, sorteadas=quantidade, aceitas=aceitas, recusadas=recusadas.value,
                       fechados=lib.quantidade_negocios(livro) - negocios_antes,
                       estado=ler_estado(codigo))


@app.route("/api/reiniciar", methods=["POST"])
def rota_reiniciar():
    """Novo pregão: libera todos os livros (free em tudo) e cria livros vazios."""
    dados = request.get_json(silent=True) or {}
    codigo = ativo_pedido(dados)
    if codigo is None:
        return erro_ativo()
    with trava:
        for cada in ATIVOS:
            reiniciar_livro(cada)
        return jsonify(ok=True, estado=ler_estado(codigo))


if __name__ == "__main__":
    print("Livro de Ofertas rodando em http://127.0.0.1:5000  (Ctrl+C para parar)")
    app.run(host="127.0.0.1", port=5000, debug=False)
