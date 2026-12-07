#!/bin/sh
# Compila o Livro de Ofertas no Linux ou macOS.
#   ./livro            -> programa do terminal
#   web/liblivro.so    -> biblioteca usada pela interface web (Python + ctypes)
set -e
gcc -Wall -Wextra -std=c99 -o livro src/main.c src/livro.c src/fila_prioridade.c src/pilha.c
gcc -Wall -Wextra -std=c99 -shared -fPIC -o web/liblivro.so src/livro.c src/fila_prioridade.c src/pilha.c
echo "Pronto: ./livro e web/liblivro.so gerados."
