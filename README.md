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

### Testes individuais por módulo + limpeza

```bash
make test-interpretador
make test-pipeline
make test-relatorio
make clean
```

---

## 3. Estruturas de Dados (`include/structs.h`)

A comunicação entre os módulos é feita pelas structs e constantes combinadas pelo grupo em `include/structs.h` (`OP_*` para os tipos de instrução, `EST_*` para os 5 estágios, `SLOT_*` para o estado de cada posição da tabela e `HAZARD_*` para os tipos de hazard). Os vetores usam tamanhos fixos para deixar o controle de memória mais simples.

| Estrutura            | Para que serve                                                                      | Campos principais                                                                                                                                                          |
| :------------------- | :---------------------------------------------------------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `Instrucao`          | Guarda os dados de cada instrução lida do .asm                                      | `indice`, `id` (`"I1"`, `"I2"`...), `linha_arquivo`, `opcode`, `destino`, `origens[2]`, `num_origens`, `rotulo_alvo`, `indice_alvo`, `texto_original`                      |
| `Rotulo`             | Guarda o nome de um rótulo e a posição da instrução de destino                      | `nome`, `indice_instrucao`                                                                                                                                                 |
| `Programa`           | Junta todas as instruções e rótulos do arquivo (saída do parser)                    | `nome_arquivo`, `instrucoes[]`, `total_instrucoes`, `rotulos[]`, `total_rotulos`                                                                                           |
| `SlotEstagio`        | Guarda o que há naquele estágio naquele ciclo                                       | `status` (`VAZIO`, `NORMAL`, `ESPERA`, `BOLHA`, `DESCARTE`), `indice_inst`, `obs`                                                                                          |
| `RegistroCiclo`      | Guarda os 5 estágios (`IF`, `ID`, `EX`, `MEM`, `WB`) de um ciclo                    | `ciclo`, `estagios[5]`                                                                                                                                                     |
| `EventoHazard`       | Guarda as informações de cada hazard                                                | `tipo`, `ciclo_inicio`, `ind_produtora`, `idx_dependente`, `registrador`, `ciclos_espera`, `instrucoes_descartadas`                                                        |
| `ResultadoSimulacao` | Junta a tabela de ciclos, a lista de hazards e os totais finais p gerar o relatório | `ciclos[]`, `total_ciclos`, `hazards[]`, `total_hazards`, `inst_concluidas`, `inst_descartadas`, `total_stalls`, `stalls_raw`, `stalls_load_use`, `total_bolhas_ex`, `cpi` |

---

## 4. Funcionamento do Analisador (`src/interpretador.c`)

[completar dps]

---

## 5. Simulação do Pipeline e Detecção de Hazards (`src/pipeline.c`)

[completar dps]

---

## 6. Relatório, Execução Principal e Testes (`src/relatorio.c` e `src/main.c`)

### Programa principal (`src/main.c`)
- Checa se o usuário passou o caminho do asm direto no terminal. Se não passou, pede o caminho usando `fgets` e tira a quebra de linha.
- Chama carregar_programa() para ler o arquivo. Se der erro mostra aviso e fecha o programa.
- Chama `simular_pipeline` para rodar a simulação e `gerar_relatorio` para mostrar na tela e salvar em relatorio_simulacao.txt.

### Geração do relatório (`src/relatorio.c`)
- `texto_celula()`: monta o texto de cada posição da tabela de acordo com o status do estágio usando `strcpy` e `strcat`.
- `completar_espacos()`: completa com espaços no final da string até 15 caracteres (usando `strlen`) para as colunas da tabela ficarem alinhadas tanto no terminal quanto no arquivo `.txt`.
- `gerar_relatorio()`: imprime primeiro todas as 4 seções exigidas no terminal (`printf`) e depois abre `relatorio_simulacao.txt` no modo `"w"` com `fopen` e grava as mesmas informações dentro do arquivo (`fprintf`):
  1. Dados gerais (arquivo analisado, total de instruções, concluídas, descartadas e total de ciclos).
  2. Tabela de execução nos 5 estágios (`IF`, `ID`, `EX`, `MEM`, `WB`).
  3. Detalhamento dos hazards (tipo, qual ciclo, instrução produtora/dependente, reg, ciclos de espera / descarte).
  4. Estatísticas de desempenho e CPI médio (`Total de ciclos / Instruções concluídas`).

### Testes e Validação

Até o momento o módulo de relatório foi testado de forma isolada com `make test-relatorio`, usando os dados prontos do caso oficial em `tests/dados_teste.h`, confirmando a formatação no terminal e a criação do arquivo `relatorio_simulacao.txt`.

#### Resultados na Integração — Caso Oficial (`programa_teste_pipeline_mips.asm`)

*(conferir após juntar `interpretador.c` e `pipeline.c` se os valores abaixo batem com a execução real)*

| Métrica | Valor Esperado (PDF) | Valor Obtido |
| :--- | :---: | :---: |
| **Instruções identificadas** | `11` |  |
| **Instruções concluídas** | `9` |  |
| **Instruções descartadas** | `2` |  |
| **Total de ciclos** | `19` |  |
| **Ciclos de espera (stalls)** | `4` (`2` RAW + `2` Load-Use) |  |
| **Bolhas inseridas em EX** | `4` |  |
| **Hazards detectados** | `3` (`1` RAW, `1` Load-Use, `1` Control) |  |
| **CPI médio** | `2.11` | 2.11 |

#### Casos Extras Preparados (`tests/casos/`)

Arquivos `.asm` criados para testar situações diferentes quando o programa estiver integrado:

- `erro_instrucao.asm`: testa instrução fora do conjunto permitido (`AND` na linha 6) — resultado: [completar dps]
- `raw_1_stall.asm`: testa dependência RAW com uma instrução independente no meio (1 stall) — resultado: [completar dps]
- `sw_hazard.asm`: testa dependência envolvendo `SW` (tanto no valor gravado quanto no registrador base) — resultado: [completar dps]
- `beq_final.asm`: testa `BEQ` perto do final do arquivo (só 1 instrução para descartar) — resultado: [completar dps]
- `zero_reg.asm`: testa escrita/leitura em `$zero` e `$0` (não deve gerar stall) — resultado: [completar dps]
