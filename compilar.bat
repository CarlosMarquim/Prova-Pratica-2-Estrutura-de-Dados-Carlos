@echo off
REM Compila o Livro de Ofertas no Windows (precisa do gcc no PATH).
REM   livro.exe          -> programa do terminal
REM   web\liblivro.dll   -> biblioteca usada pela interface web (Python + ctypes)

gcc -Wall -Wextra -std=c99 -o livro.exe src\main.c src\livro.c src\fila_prioridade.c src\pilha.c
if errorlevel 1 goto erro

gcc -Wall -Wextra -std=c99 -shared -o web\liblivro.dll src\livro.c src\fila_prioridade.c src\pilha.c
if errorlevel 1 goto erro

echo Pronto: livro.exe e web\liblivro.dll gerados.
goto fim

:erro
echo Erro na compilacao. Se o servidor web estiver rodando, pare ele antes (Ctrl+C).

:fim
