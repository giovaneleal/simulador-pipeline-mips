#include <stdio.h>
#include "relatorio.h"
#include "dados_teste.h"

int main () {
    Programa prog;
    ResultadoSimulacao res;

    //carrega os dados prontos do caso oficial p testar sem precisar dos outros modulos
    dados_programa_oficial (&prog);
    dados_resultado_oficial (&res);

    if (gerar_relatorio (&prog, &res, "relatorio_simulacao.txt") != 0){
        printf ("Erro ao gerar o relatorio :( \n");
        return 1;
    }

    FILE *teste = fopen ("relatorio_simulacao.txt", "r");
    if ( teste == NULL) {
        printf ("Nao encontrou o arquivo relatorio_simulacao.txt\n");
        return 1;
    }
    fclose (teste);

    printf ("Teste do relatorio funcionou!\n");
    return 0;
}