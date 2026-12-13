#include <stdio.h>
#include <string.h>
#include "structs.h"
#include "interpretador.h"
#include "pipeline.h"
#include "relatorio.h"

int main (int argc, char *argv[]) {
    char nome_arq[256];
    Programa prog;
    ResultadoSimulacao res;

    //ve se o arquivo foi passado pelo terminal, senao pede p digitar
    if (argc >= 2){
        strncpy (nome_arq, argv[1], sizeof (nome_arq) - 1);
        nome_arq[sizeof (nome_arq) - 1] = '\0';
    }
    else {
        printf ("------ SIMULADOR DE PIPELINE MIPS ------\n");
        printf ("Digite o caminho do arquivo .asm: \n");
        if (fgets (nome_arq, sizeof (nome_arq), stdin) == NULL){
            printf ("Erro ao ler o nome do arquivo.\n");
            return 1;
        }
        nome_arq[strcspn (nome_arq, "\r\n")] = '\0'; //remove a quebra de linha do fgets
    }

    //chama o interpretador p ler e guardar as instrucoes
    if (carregar_programa (nome_arq, &prog) != 0){
        printf ("Simulacao interrompida por erro na leitura do arquivo.\n");
        return 1;
    }

    //chama o simulador do pipeline
    simular_pipeline (&prog, &res);

    //gera o relatorio na tela e no arquivo txt
    if (gerar_relatorio (&prog, &res, "relatorio_simulacao.txt") != 0) return 1;

    printf ("Programa finalizado.\n");
    return 0;
}