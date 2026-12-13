#include <stdio.h>
#include <string.h>
#include "relatorio.h"

//monta o texto que vai aparecer em cada espaco da tabela (IF, ID, EX, MEM, WB)
void texto_celula (Programa *prog, SlotEstagio *slot, char *texto){
// se der tempo, aprender e trocar por sprintf ou ate snprintf

    if (slot->status == SLOT_VAZIO){
        strcpy (texto, "-");
        return ;
    }

    if (slot->status == SLOT_BOLHA){
        strcpy (texto, "BOLHA");
        return ;
    }

    if (slot->status == SLOT_ESPERA){
        strcpy (texto, prog->instrucoes[slot->indice_inst].id);
        strcat (texto, " (ESPERA)");
        return ;
    }

    if (slot->status == SLOT_DESCARTE){
        strcpy (texto, prog->instrucoes[slot->indice_inst].id);
        strcat (texto, " (DESCARTE)");
        return ;
    }

    //se nao for nenhum dos acima, e execucao normal
    if (slot->obs[0] != '\0'){
        strcpy (texto, prog->instrucoes[slot->indice_inst].id);
        strcat (texto, " (");
        strcat (texto, slot->obs);
        strcat (texto, ")");
    }
    else {
        strcpy (texto, prog->instrucoes[slot->indice_inst].id);
    }
}

// espacos no final da string p alinhar  colunas da tabela
void completar_espacos (char *texto, int tam){
    int len = strlen (texto);
    for (int i = len; i < tam; i++){
        texto[i] = ' ';
    }
    if (len < tam){
        texto[tam] = '\0';
    }
}

int gerar_relatorio (Programa *prog, ResultadoSimulacao *res, char *arquivo_saida){

    //parte 1: imprime tudo no terminal primeiro
    printf ("\n------ RELATORIO DE SIMULACAO - PIPELINE MIPS ------\n\n");

    printf ("----- 1. Informacoes Gerais -----\n");
    printf ("Arquivo analisado: %s\n", prog->nome_arquivo);
    printf ("Instrucoes identificadas: %d\n", prog->total_instrucoes);
    printf ("Instrucoes concluidas: %d\n", res->inst_concluidas);
    printf ("Instrucoes descartadas: %d\n", res->inst_descartadas);
    printf ("Total de ciclos: %d\n\n", res->total_ciclos);

    printf ("----- 2. Tabela de Execucao do Pipeline -----\n");
    printf ("Ciclo | IF              | ID              | EX              | MEM             | WB\n");
    printf ("---------------------------------------------------------------------------------------------\n");

    //aq vai percorrer cada ciclo p imprimir a linha inteira da tabela
    for (int i = 0; i < res->total_ciclos; i++){
        char col_if[64], col_id[64], col_ex[64], col_mem[64], col_wb[64];

        texto_celula (prog, &res->ciclos[i].estagios[EST_IF], col_if);
        texto_celula (prog, &res->ciclos[i].estagios[EST_ID], col_id);
        texto_celula (prog, &res->ciclos[i].estagios[EST_EX], col_ex);
        texto_celula (prog, &res->ciclos[i].estagios[EST_MEM], col_mem);
        texto_celula (prog, &res->ciclos[i].estagios[EST_WB], col_wb);

        completar_espacos (col_if, 15);
        completar_espacos (col_id, 15);
        completar_espacos (col_ex, 15);
        completar_espacos (col_mem, 15);

        if (res->ciclos[i].ciclo < 10){
            printf ("%d     | %s | %s | %s | %s | %s\n",
                    res->ciclos[i].ciclo, col_if, col_id, col_ex, col_mem, col_wb);
        }
        else if (res->ciclos[i].ciclo < 100){
            printf ("%d    | %s | %s | %s | %s | %s\n",
                    res->ciclos[i].ciclo, col_if, col_id, col_ex, col_mem, col_wb);
        }
        else {
            printf ("%d   | %s | %s | %s | %s | %s\n",
                    res->ciclos[i].ciclo, col_if, col_id, col_ex, col_mem, col_wb);
        }
    }
    printf ("---------------------------------------------------------------------------------------------\n\n");

    printf ("----- 3. Detalhamento dos Hazards -----\n");
    if (res->total_hazards ==0){
        printf ("Nenhum hazard encontrado na simulacao.\n\n");
    }

    if (res->total_hazards > 0){
        for (int i = 0; i < res->total_hazards; i++){
            EventoHazard h = res->hazards[i];
            Instrucao prod = prog->instrucoes[h.ind_produtora];

            if (h.tipo == HAZARD_RAW){
                Instrucao dep = prog->instrucoes[h.ind_dependente];
                printf ("%d - Data Hazard (RAW) no ciclo %d\n", i + 1, h.ciclo_inicio);
                printf ("    Instrucao produtora: %s (%s)\n", prod.id, prod.texto_original);
                printf ("    Instrucao dependente: %s (%s)\n", dep.id, dep.texto_original);
                printf ("    Registrador: %s | Ciclos de espera: %d | Bolhas em EX: %d\n",
                        h.registrador, h.ciclos_espera, h.ciclos_espera);
            }

            if (h.tipo == HAZARD_LOAD_USE){
                Instrucao dep = prog->instrucoes[h.ind_dependente];
                printf ("%d - Load-Use Hazard no ciclo %d\n", i + 1, h.ciclo_inicio);
                printf ("    Instrucao produtora: %s (%s)\n", prod.id, prod.texto_original);
                printf ("    Instrucao dependente: %s (%s)\n", dep.id, dep.texto_original);
                printf ("    Registrador: %s | Ciclos de espera: %d | Bolhas em EX: %d\n",
                        h.registrador, h.ciclos_espera, h.ciclos_espera);
            }

            if (h.tipo == HAZARD_CONTROL){
                printf ("%d - Control Hazard (Desvio) no ciclo %d\n", i + 1, h.ciclo_inicio);
                printf ("    Instrucao responsavel: %s (%s)\n", prod.id, prod.texto_original);
                printf ("    Destino: %s | Ciclos de espera: %d | Instrucoes descartadas: %d\n",
                        prod.rotulo_alvo, h.ciclos_espera, h.instrucoes_descartadas);
            }
        }
        printf ("\n");
    }

    printf ("----- 4. Estatisticas de Desempenho -----\n");
    printf ("Total de instrucoes concluidas: %d\n", res->inst_concluidas);
    printf ("Total de ciclos: %d\n", res->total_ciclos);
    printf ("Total de ciclos de espera (stalls): %d (%d RAW + %d Load-Use)\n", res->total_stalls, res->stalls_raw, res->stalls_load_use);
    printf ("Total de bolhas inseridas em EX: %d\n", res->total_bolhas_ex);
    printf ("Total de instrucoes descartadas: %d\n", res->inst_descartadas);
    printf ("Total de hazards: %d (%d RAW, %d Load-Use, %d Control)\n", res->total_hazards, res->total_raw, res->total_load_use, res->total_control);
    printf ("CPI medio: %.2f\n", res->cpi);


    //parte 2: agora abre o arquivo .txt e grava a mesma coisa la dentro
    FILE *arq;
    arq = fopen (arquivo_saida, "w");

        if ( arq == NULL) {
            printf ("Erro ao criar o arquivo de relatorio!\n");
            return -1;
        }

    fprintf (arq, "------ RELATORIO DE SIMULACAO - PIPELINE MIPS ------\n\n");

    fprintf (arq, "----- 1. Informacoes Gerais -----\n");
    fprintf (arq, "Arquivo analisado: %s\n", prog->nome_arquivo);
    fprintf (arq, "Instrucoes identificadas: %d\n", prog->total_instrucoes);
    fprintf (arq, "Instrucoes concluidas: %d\n", res->inst_concluidas);
    fprintf (arq, "Instrucoes descartadas: %d\n", res->inst_descartadas);
    fprintf (arq, "Total de ciclos: %d\n\n", res->total_ciclos);
    fprintf (arq, "----- 2. Tabela de Execucao do Pipeline -----\n");
    fprintf (arq, "Ciclo | IF              | ID              | EX              | MEM             | WB\n");
    fprintf (arq, "---------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < res->total_ciclos; i++){
        char col_if[64], col_id[64], col_ex[64], col_mem[64], col_wb[64];

        texto_celula (prog, &res->ciclos[i].estagios[EST_IF], col_if);
        texto_celula (prog, &res->ciclos[i].estagios[EST_ID], col_id);
        texto_celula (prog, &res->ciclos[i].estagios[EST_EX], col_ex);
        texto_celula (prog, &res->ciclos[i].estagios[EST_MEM], col_mem);
        texto_celula (prog, &res->ciclos[i].estagios[EST_WB], col_wb);

        completar_espacos (col_if, 15);
        completar_espacos (col_id, 15);
        completar_espacos (col_ex, 15);
        completar_espacos (col_mem, 15);

        if (res->ciclos[i].ciclo < 10)
            fprintf (arq, "%d     | %s | %s | %s | %s | %s\n",
                     res->ciclos[i].ciclo, col_if, col_id, col_ex, col_mem, col_wb);
        else if (res->ciclos[i].ciclo < 100){
            fprintf (arq, "%d    | %s | %s | %s | %s | %s\n",
                     res->ciclos[i].ciclo, col_if, col_id, col_ex, col_mem, col_wb);
        }
        else {
            fprintf (arq, "%d   | %s | %s | %s | %s | %s\n",
                     res->ciclos[i].ciclo, col_if, col_id, col_ex, col_mem, col_wb);
        }
    }
    fprintf (arq, "---------------------------------------------------------------------------------------------\n\n");

    fprintf (arq, "----- 3. Detalhamento dos Hazards -----\n");
    if (res->total_hazards ==0){
        fprintf (arq, "Nenhum hazard encontrado na simulacao.\n\n");
    }

    if (res->total_hazards > 0){
        for (int i = 0; i < res->total_hazards; i++){
            EventoHazard h = res->hazards[i];
            Instrucao prod = prog->instrucoes[h.ind_produtora];

            if (h.tipo == HAZARD_RAW){
                Instrucao dep = prog->instrucoes[h.ind_dependente];
                fprintf (arq, "%d - Data Hazard (RAW) no ciclo %d\n", i + 1, h.ciclo_inicio);
                fprintf (arq, "    Instrucao produtora: %s (%s)\n", prod.id, prod.texto_original);
                fprintf (arq, "    Instrucao dependente: %s (%s)\n", dep.id, dep.texto_original);
                fprintf (arq, "    Registrador: %s | Ciclos de espera: %d | Bolhas em EX: %d\n", h.registrador, h.ciclos_espera, h.ciclos_espera);
            }

            if (h.tipo == HAZARD_LOAD_USE){
                Instrucao dep = prog->instrucoes[h.ind_dependente];
                fprintf (arq, "%d - Load-Use Hazard no ciclo %d\n", i + 1, h.ciclo_inicio);
                fprintf (arq, "    Instrucao produtora: %s (%s)\n", prod.id, prod.texto_original);
                fprintf (arq, "    Instrucao dependente: %s (%s)\n", dep.id, dep.texto_original);
                fprintf (arq, "    Registrador: %s | Ciclos de espera: %d | Bolhas em EX: %d\n", h.registrador, h.ciclos_espera, h.ciclos_espera);
            }

            if (h.tipo == HAZARD_CONTROL){
                fprintf (arq, "%d - Control Hazard (Desvio) no ciclo %d\n", i + 1, h.ciclo_inicio);
                fprintf (arq, "    Instrucao responsavel: %s (%s)\n", prod.id, prod.texto_original);
                fprintf (arq, "    Destino: %s | Ciclos de espera: %d | Instrucoes descartadas: %d\n", prod.rotulo_alvo, h.ciclos_espera, h.instrucoes_descartadas);
            }
        }
        fprintf (arq, "\n");
    }

    fprintf (arq, "----- 4. Estatisticas de Desempenho -----\n");
    fprintf (arq, "Total de instrucoes concluidas: %d\n", res->inst_concluidas);
    fprintf (arq, "Total de ciclos: %d\n", res->total_ciclos);
    fprintf (arq, "Total de ciclos de espera (stalls): %d (%d RAW + %d Load-Use)\n", res->total_stalls, res->stalls_raw, res->stalls_load_use);
    fprintf (arq, "Total de bolhas inseridas em EX: %d\n", res->total_bolhas_ex);
    fprintf (arq, "Total de instrucoes descartadas: %d\n", res->inst_descartadas);
    fprintf (arq, "Total de hazards: %d (%d RAW, %d Load-Use, %d Control)\n", res->total_hazards, res->total_raw, res->total_load_use, res->total_control);
    fprintf (arq, "CPI medio: %.2f\n", res->cpi);

    fclose (arq); //fecha o arquivo p salvar direitinho no disco
    printf ("\nRelatorio salvo no arquivo %s\n", arquivo_saida);

    return 0;
}