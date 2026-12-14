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

A leitura e interpretação do arquivo `.asm` é feita em **duas passagens** dentro de `carregar_programa`, para conseguir resolver desvios que apontam para rótulos declarados mais para frente no arquivo:

- **Limpeza e higienização da linha:** lê o arquivo linha por linha com `fgets`, contando o número real da linha para mensagens de erro. Corta comentários a partir de `#`, tira espaços e quebras de linha das pontas (`limpador_pontas`) e ignora linhas vazias e diretivas que começam com `.` (como `.text` e `.globl`).
- **Mapeamento de rótulos:** identifica rótulos terminados em `:` no início da linha (tanto isolados como `ALVO:` quanto antes de uma instrução como `I1: SW ...`) e cadastra cada um em `rotulos[]` com `registrar_rotulo`, guardando o índice da próxima instrução válida e recusando rótulos duplicados ou inválidos.
- **Identificação da instrução e operandos:** separa o mnemônico, converte para maiúsculas e valida com `identificar_opcode` contra o conjunto permitido (`ADD`, `SUB`, `LW`, `SW`, `BEQ`). Se encontrar qualquer instrução fora disso, imprime erro no `stderr` indicando a instrução e a linha e interrompe a execução. Depois usa `dividisor_operandos`, `validar_registrador` (normalizando para minúsculas) e `extrair_base_memoria` (extraindo o registrador-base de `offset($rs)`) para preencher destino, origens e rótulo alvo:
  - `ADD` e `SUB`: 3 operandos — destino `rd`, origens `rs` e `rt`.
  - `LW`: 2 operandos — destino `rt`, origem `rs` (base).
  - `SW`: 2 operandos — sem destino, origens `rt` e `rs` (base).
  - `BEQ`: 3 operandos — sem destino, origens `rs` e `rt`, e nome do `rotulo_alvo`.
- **Resolução dos desvios (2ª passagem):** ao terminar a leitura do arquivo, percorre as instruções carregadas e usa `buscar_rotulo` para trocar o `rotulo_alvo` de cada `BEQ` pelo `indice_alvo` correspondente (ou retorna erro caso o rótulo não exista).

---

## 5. Simulação do Pipeline e Detecção de Hazards (`src/pipeline.c`)

A simulação ciclo a ciclo acontece em `simular_pipeline`, usando um `pc` lógico (índice no vetor `instrucoes[]`) e um vetor `atual[5]` representando os estágios `IF`, `ID`, `EX`, `MEM` e `WB`. O laço roda enquanto ainda houver instruções para buscar ou enquanto `pipeline_vazio` indicar algum estágio ocupado (respeitando o limite `MAX_CICLOS`).

### Regras implementadas
- **Execução em ordem e sem forwarding:** dependências de dados ficam em espera até o produtor chegar em `WB`.
- **Leitura em `ID` junto com escrita em `WB`:** quando a produtora alcança `WB` no mesmo ciclo, o registrador já fica liberado para `ID` ler (marcando `"le <reg>"` em `obs`) e avançar sem novo stall.
- **Registrador zero e contagem de concluídas:** `eh_reg_zero` ignora destino vazio (`SW`/`BEQ`) e `$zero`/`$0` para não gerar falsos stalls. `SW` e `BEQ` contam como concluídas ao passar por `WB`; instruções descartadas não contam.

### Ordem de verificação em cada ciclo
1. **Busca (`IF`):** se o ciclo anterior não teve stall (!stall_anterior) e ainda há instruções no vetor, carrega instrucoes[pc] em `IF` e incrementa `pc`.
2. **Conclusão (`WB`):** se há instrução `SLOT_NORMAL` em `WB`, incrementa `inst_concluidas`.
3. **Desvio em `EX` (Control Hazard):** verificado antes de `ID`, pois um desvio tomado prevalece sobre qualquer stall. Se `EX` tem um `BEQ` com origens iguais (como `BEQ $zero, $zero, ALVO`), marca as instruções válidas em `ID` e `IF` como `SLOT_DESCARTE`, soma em `inst_descartadas`, registra o evento `HAZARD_CONTROL` e altera `pc` para `indice_alvo`.
4. **Dependências em `ID` (RAW e Load-Use):** se não houve flush, compara os registradores lidos em `ID` (`instrucao_le_reg`) com o destino de `EX` (prioridade por ser mais recente) e depois de `MEM`. Havendo conflito:
   - Marca `ID` e `IF` como `SLOT_ESPERA`, incrementa `total_stalls` e `total_bolhas_ex` e injeta `SLOT_BOLHA` em `EX` no ciclo seguinte.
   - Se a produtora for um `LW` em `EX`, classifica como `HAZARD_LOAD_USE`; nos demais casos, como `HAZARD_RAW`.
   - `registrar_hazard_dados` agrupa ciclos de espera consecutivos do mesmo par `(produtora, dependente, registrador)` em um único `EventoHazard`, evitando duplicar a contagem de `RAW` e `Load-Use`.
1. **Avanço dos estágios:** salva o estado do ciclo em `res->ciclos[]` e move os estágios de trás para frente (`MEM -> WB`, `EX -> MEM`, descartando bolhas ao sair de `EX` e aplicando flush, stall ou avanço normal em `EX`, `ID` e `IF` com `limpar_slot`). No final, calcula `cpi = total_ciclos / inst_concluidas`.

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