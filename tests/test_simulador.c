#include "mock_dados.h"
#include "simulador.h"

int main(void)
{
    Programa programa = mock_programa_caso_oficial();
    ResultadoSimulacao resultado = mock_resultado_vazio();
    return programa.quantidade == 5 && programa.instrucoes[2].opcode == MIPS_ADD &&
                   resultado.ciclos == 0 && resultado.instrucoes_executadas == 0
               ? 0 : 1;
}
