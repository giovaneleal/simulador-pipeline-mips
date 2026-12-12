#include "mock_dados.h"
#include "relatorio.h"

int main(void)
{
    Programa programa = mock_programa_caso_oficial();
    ResultadoSimulacao resultado = mock_resultado_vazio();
    return programa.quantidade == 5 && resultado.stalls == 0 ? 0 : 1;
}
