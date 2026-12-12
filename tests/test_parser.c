#include "mock_dados.h"
#include "parser.h"

int main(void)
{
    Programa programa = mock_programa_vazio();
    return programa.quantidade == 0 ? 0 : 1;
}
