#ifndef MOCK_DADOS_H
#define MOCK_DADOS_H

#include "tipos.h"

static inline Programa mock_programa_vazio(void)
{
    Programa programa = {0};
    return programa;
}

static inline Programa mock_programa_caso_oficial(void)
{
    Programa programa = {0};
    programa.instrucoes[0] = (Instrucao){.opcode = MIPS_ADDI, .rt = 8, .imediato = 5};
    programa.instrucoes[1] = (Instrucao){.opcode = MIPS_ADDI, .rt = 9, .imediato = 3};
    programa.instrucoes[2] = (Instrucao){.opcode = MIPS_ADD, .rd = 10, .rs = 8, .rt = 9};
    programa.instrucoes[3] = (Instrucao){.opcode = MIPS_SW, .rt = 10};
    programa.instrucoes[4] = (Instrucao){.opcode = MIPS_LW, .rt = 11};
    programa.quantidade = 5;
    return programa;
}

static inline ResultadoSimulacao mock_resultado_vazio(void)
{
    ResultadoSimulacao resultado = {0};
    return resultado;
}

#endif
