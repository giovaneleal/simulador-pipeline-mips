# Simulador de Pipeline MIPS (5 Estágios)

> [!NOTE]
> **Trabalho Final — Arquitetura de Computadores**
> - Tiago Vieira da Silva
> - Giovane Alves Leal
> - Isabella Victória Souza dos Santos

Programa em linguagem C que lê um arquivo Assembly MIPS (`.asm`), identifica as instruções, registradores e rótulos, simula a execução em um pipeline de 5 estágios (`IF`, `ID`, `EX`, `MEM`, `WB`), detecta Hazards (`RAW`, `Load-Use` e `Control`) e gera o relatório no terminal e no arquivo `relatorio_simulacao.txt`.

---

## 1. Estrutura do Projeto

- `include/` : cabeçalhos (structs.h, interpretador.h, pipeline.h, relatorio.h)
- `src/` : módulos implementados (main.c, interpretador.c, pipeline.c e relatorio.c)
- `tests/` : dados de teste (`dados_teste.h`), arquivos .asm (tests/casos/) e testes isolados (test_interpretador.c, test_pipeline.c, test_relatorio.c), usados para que cada integrante consiga fazer e testar sua parte sem depender da finalização da parte do outro
- `Makefile` : automação de compilação e execução

---

## 2. Como Compilar e Executar

### Compilação e execução via Makefile (na raiz do projeto)

```bash
make
./simulador tests/casos/programa_teste_pipeline_mips.asm
```

Atalho com arquivo de teste inicial:

```bash
make run
```

Se rodar `./simulador` sem direcionar a um asm, o terminal pede para digitar o caminho do arquivo  

### Compilação manual

```bash
gcc -Wall -Wextra -std=c99 -Iinclude src/main.c src/interpretador.c src/pipeline.c src/relatorio.c -o simulador
```
