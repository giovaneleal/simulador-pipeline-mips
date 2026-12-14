#include <stdio.h>
#include <string.h>
#include "pipeline.h"
#include "dados_teste.h"

// compara o resultado da simulacao c o valor esperado (retorna 1 se der erro)
int checar_valor (char *campo, int obtido, int esperado) {
    if (obtido != esperado) {
        printf("\tErro em '%s': ideal %d, obtido %d\n", campo, esperado, obtido);
        return 1;
    }
    return 0;
}

int main () {
    Programa prog;
    ResultadoSimulacao res;
    int qtd_erros = 0;

    printf("Testando a pipeline no caso inicial (dados_teste.h)..\n\n");
    dados_programa_oficial (&prog);
    simular_pipeline (&prog, &res);

    // confere os totais gerais da simulacao
    qtd_erros += checar_valor("total_ciclos", res.total_ciclos, 19);
    qtd_erros += checar_valor("inst_concluidas", res.inst_concluidas, 9);
    qtd_erros += checar_valor("inst_descartadas", res.inst_descartadas, 2);
    qtd_erros += checar_valor("total_stalls", res.total_stalls, 4);
    qtd_erros += checar_valor("stalls_raw", res.stalls_raw, 2);
    qtd_erros += checar_valor("stalls_load_use", res.stalls_load_use, 2);
    qtd_erros += checar_valor("total_bolhas_ex", res.total_bolhas_ex, 4);
    qtd_erros += checar_valor("total_hazards", res.total_hazards, 3);
    qtd_erros += checar_valor("total_raw", res.total_raw, 1);
    qtd_erros += checar_valor("total_load_use", res.total_load_use, 1);
    qtd_erros += checar_valor("total_control", res.total_control, 1);

    // checa alguns ciclos especificos da tabela (ciclo 1 fica no ind 0)
    qtd_erros += checar_valor("C6 IF espera", res.ciclos[5].estagios[EST_IF].status, SLOT_ESPERA);
    qtd_erros += checar_valor("C6 ID espera", res.ciclos[5].estagios[EST_ID].status, SLOT_ESPERA);
    qtd_erros += checar_valor("C7 EX bolha", res.ciclos[6].estagios[EST_EX].status, SLOT_BOLHA);
    qtd_erros += checar_valor("C8 EX bolha", res.ciclos[7].estagios[EST_EX].status, SLOT_BOLHA);
    qtd_erros += checar_valor("C8 MEM vazio", res.ciclos[7].estagios[EST_MEM].status, SLOT_VAZIO);
    qtd_erros += checar_valor("C14 IF descarte", res.ciclos[13].estagios[EST_IF].status, SLOT_DESCARTE);
    qtd_erros += checar_valor("C14 ID descarte", res.ciclos[13].estagios[EST_ID].status, SLOT_DESCARTE);
    qtd_erros += checar_valor("C15 IF I11", res.ciclos[14].estagios[EST_IF].indice_inst, 10);
    qtd_erros += checar_valor("C19 WB I11", res.ciclos[18].estagios[EST_WB].indice_inst, 10);

    // teste extra 1, dependência [a distancia 2 (tem q gerar só 1 stall)
    Programa prog_dist2;
    ResultadoSimulacao res_dist2;
    strcpy(prog_dist2.nome_arquivo, "teste_dist2.asm");
    prog_dist2.total_instrucoes = 3;
    prog_dist2.total_rotulos = 0;
    preencher_inst(&prog_dist2.instrucoes[0], 0, "I1", 1, OP_ADD, "$t0", "$t1", "$t2", 2, "", -1, "ADD $t0, $t1, $t2");
    preencher_inst(&prog_dist2.instrucoes[1], 1, "I2", 2, OP_ADD, "$t3", "$t4", "$t5", 2, "", -1, "ADD $t3, $t4, $t5");
    preencher_inst(&prog_dist2.instrucoes[2], 2, "I3", 3, OP_SUB, "$t6", "$t0", "$t7", 2, "", -1, "SUB $t6, $t0, $t7");
    simular_pipeline (&prog_dist2, &res_dist2);
    qtd_erros += checar_valor("dist2 stalls", res_dist2.total_stalls, 1);
    qtd_erros += checar_valor("dist2 ciclos", res_dist2.total_ciclos, 8);

    // teste extra 2: escrita no $zero nao pode gerar hazard nem stall
    Programa prog_zero;
    ResultadoSimulacao res_zero;
    strcpy(prog_zero.nome_arquivo, "teste_zero.asm");
    prog_zero.total_instrucoes = 2;
    prog_zero.total_rotulos = 0;
    preencher_inst(&prog_zero.instrucoes[0], 0, "I1", 1, OP_ADD, "$zero", "$t1", "$t2", 2, "", -1, "ADD $zero, $t1, $t2");
    preencher_inst(&prog_zero.instrucoes[1], 1, "I2", 2, OP_SUB, "$t3", "$zero", "$t4", 2, "", -1, "SUB $t3, $zero, $t4");

    simular_pipeline (&prog_zero, &res_zero);
    qtd_erros += checar_valor("zero stalls", res_zero.total_stalls, 0);
    qtd_erros += checar_valor("zero hazards", res_zero.total_hazards, 0);

    if (qtd_erros == 0) {
        printf("Todos os testes do pipeline passaram! (CPI oficial = %f)\n", res.cpi);
        return 0;
    }
    
    printf("Teste finalizado com %d erro(s).\n", qtd_erros);

    return 1;
}