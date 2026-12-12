# Documento técnico — Simulador de pipeline MIPS

## Organização do projeto

- `include/tipos.h` define o contrato de dados compartilhado entre os módulos.
- `include/parser.h` e `src/parser.c` pertencem ao módulo de leitura do assembly.
- `include/simulador.h` e `src/simulador.c` pertencem ao módulo de simulação.
- `include/relatorio.h` e `src/relatorio.c` pertencem ao módulo de relatório.
- `src/main.c` é o ponto de entrada e será responsável pela orquestração da CLI.
- `tests/` contém verificações isoladas dos contratos e os dados compartilhados.

## Contratos entre módulos

O parser preenche um `Programa` definido em `tipos.h`; o simulador recebe esse
programa e produz um `ResultadoSimulacao`; o relatório recebe ambos para exibir
os resultados. Os cabeçalhos públicos são o ponto de integração entre os
integrantes, e `tipos.h` deve ser acordado antes do desenvolvimento paralelo.

## Escopo inicial

O arquivo em `tests/casos/programa_teste_pipeline_mips.asm` é o caso de
referência para desenvolver e integrar os módulos. A implementação das
instruções, das regras de pipeline e do formato final do relatório deve ser
definida e documentada pelo grupo.
