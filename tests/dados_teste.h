/* NÃO INCLUIR ISTO NA ENTREGA FINAL
   grande parte do código nem é meu*/
#ifndef DADOS_TESTE_H
#define DADOS_TESTE_H

#include <string.h>
#include "structs.h"

// montar uma Instrucao sem o .asm
void preencher_inst(Instrucao *inst, int idx, char *id, int linha, int op, char *dest, char *o1, char *o2, int n_orig, char *alvo, int ind_alvo, char *texto) 
{
    inst->indice = idx;
    strcpy(inst->id, id);
    inst->linha_arquivo = linha;
    inst->opcode = op;
    strcpy(inst->destino, dest);
    strcpy(inst->origens[0], o1);
    strcpy(inst->origens[1], o2);
    inst->num_origens = n_orig;
    strcpy(inst->rotulo_alvo, alvo);
    inst->indice_alvo = ind_alvo;
    strcpy(inst->texto_original, texto);
}

// p eu testar sem o interpretador
void dados_programa_oficial(Programa *p) {
    strcpy(p->nome_arquivo, "programa_teste_pipeline_mips.asm");
    p->total_instrucoes = 11;
    p->total_rotulos = 2;

    preencher_inst(&p->instrucoes[0],  0,  "I1",  4,  OP_SW,  "",    "$t8",   "$s0",   2, "",     -1, "SW $t8, 0($s0)");
    preencher_inst(&p->instrucoes[1],  1,  "I2",  5,  OP_ADD, "$t0", "$t1",   "$t2",   2, "",     -1, "ADD $t0, $t1,$t2");
    preencher_inst(&p->instrucoes[2],  2,  "I3",  6,  OP_SUB, "$s1", "$s2",   "$s3",   2, "",     -1, "SUB $s1, $s2,$s3");
    preencher_inst(&p->instrucoes[3],  3,  "I4",  7,  OP_ADD, "$t9", "$s4",   "$s5",   2, "",     -1, "ADD $t9, $s4,$s5");
    preencher_inst(&p->instrucoes[4],  4,  "I5",  8,  OP_SUB, "$t6", "$t9",   "$t7",   2, "",     -1, "SUB $t6, $t9,$t7");
    preencher_inst(&p->instrucoes[5],  5,  "I6",  9,  OP_LW,  "$t5", "$s0",   "",      1, "",     -1, "LW $t5, 4($s0)");
    preencher_inst(&p->instrucoes[6],  6,  "I7",  10, OP_ADD, "$t7", "$t5",   "$t8",   2, "",     -1, "ADD $t7, $t5,$t8");
    preencher_inst(&p->instrucoes[7],  7,  "I8",  11, OP_BEQ, "",    "$zero", "$zero", 2, "ALVO", 10, "BEQ $zero,$zero, ALVO");
    preencher_inst(&p->instrucoes[8],  8,  "I9",  12, OP_ADD, "$s4", "$s5",   "$s6",   2, "",     -1, "ADD $s4, $s5,$s6");
    preencher_inst(&p->instrucoes[9],  9,  "I10", 13, OP_SUB, "$s7", "$s4",   "$s5",   2, "",     -1, "SUB $s7, $s4,$s5");
    preencher_inst(&p->instrucoes[10], 10, "I11", 15, OP_ADD, "$a0", "$a1",   "$a2",   2, "",     -1, "ADD $a0, $a1,$a2");

    strcpy(p->rotulos[0].nome, "main");
    p->rotulos[0].indice_instrucao = 0;
    strcpy(p->rotulos[1].nome, "ALVO");
    p->rotulos[1].indice_instrucao = 10;
}

// preencher uma celula especifica
void set_slot_teste(ResultadoSimulacao *r, int ciclo, int estagio, int status, int ind_inst, char *obs) {
    SlotEstagio *s = &r->ciclos[ciclo - 1].estagios[estagio];
    s->status = status;
    s->indice_inst = ind_inst;
    if (obs != NULL)
        strcpy(s->obs, obs);
    else
        s->obs[0] = '\0';
}

// preenche um evento de hazard no mock da Isabella
void set_hazard_teste(EventoHazard *h, int tipo, int ciclo, int prod, int dep, char *reg, int espera, int desc) {
    h->tipo = tipo;
    h->ciclo_inicio = ciclo;
    h->ind_produtora = prod;
    h->ind_dependente = dep;
    strcpy(h->registrador, reg);
    h->ciclos_espera = espera;
    h->instrucoes_descartadas = desc;
}

// monta o resultado esperado (gabarito do PDF) p Isabella testar o relatorio
void dados_resultado_oficial(ResultadoSimulacao *r) {
    r->total_ciclos = 19;
    r->total_hazards = 3;
    r->inst_concluidas = 9;
    r->inst_descartadas = 2;
    r->total_stalls = 4;
    r->stalls_raw = 2;
    r->stalls_load_use = 2;
    r->total_bolhas_ex = 4;
    r->total_raw = 1;
    r->total_load_use = 1;
    r->total_control = 1;
    r->cpi = 19.0 / 9.0;

    for (int i = 0; i < r->total_ciclos; i++) {
        r->ciclos[i].ciclo = i + 1;
        for (int e = 0; e < 5; e++) {
            r->ciclos[i].estagios[e].status = SLOT_VAZIO;
            r->ciclos[i].estagios[e].indice_inst = -1;
            r->ciclos[i].estagios[e].obs[0] = '\0';
        }
    }

    set_slot_teste(r, 1,  EST_IF,  SLOT_NORMAL,   0, NULL);

    set_slot_teste(r, 2,  EST_IF,  SLOT_NORMAL,   1, NULL);
    set_slot_teste(r, 2,  EST_ID,  SLOT_NORMAL,   0, NULL);

    set_slot_teste(r, 3,  EST_IF,  SLOT_NORMAL,   2, NULL);
    set_slot_teste(r, 3,  EST_ID,  SLOT_NORMAL,   1, NULL);
    set_slot_teste(r, 3,  EST_EX,  SLOT_NORMAL,   0, NULL);

    set_slot_teste(r, 4,  EST_IF,  SLOT_NORMAL,   3, NULL);
    set_slot_teste(r, 4,  EST_ID,  SLOT_NORMAL,   2, NULL);
    set_slot_teste(r, 4,  EST_EX,  SLOT_NORMAL,   1, NULL);
    set_slot_teste(r, 4,  EST_MEM, SLOT_NORMAL,   0, NULL);

    set_slot_teste(r, 5,  EST_IF,  SLOT_NORMAL,   4, NULL);
    set_slot_teste(r, 5,  EST_ID,  SLOT_NORMAL,   3, NULL);
    set_slot_teste(r, 5,  EST_EX,  SLOT_NORMAL,   2, NULL);
    set_slot_teste(r, 5,  EST_MEM, SLOT_NORMAL,   1, NULL);
    set_slot_teste(r, 5,  EST_WB,  SLOT_NORMAL,   0, NULL);

    set_slot_teste(r, 6,  EST_IF,  SLOT_ESPERA,   5, NULL);
    set_slot_teste(r, 6,  EST_ID,  SLOT_ESPERA,   4, NULL);
    set_slot_teste(r, 6,  EST_EX,  SLOT_NORMAL,   3, NULL);
    set_slot_teste(r, 6,  EST_MEM, SLOT_NORMAL,   2, NULL);
    set_slot_teste(r, 6,  EST_WB,  SLOT_NORMAL,   1, NULL);

    set_slot_teste(r, 7,  EST_IF,  SLOT_ESPERA,   5, NULL);
    set_slot_teste(r, 7,  EST_ID,  SLOT_ESPERA,   4, NULL);
    set_slot_teste(r, 7,  EST_EX,  SLOT_BOLHA,   -1, NULL);
    set_slot_teste(r, 7,  EST_MEM, SLOT_NORMAL,   3, NULL);
    set_slot_teste(r, 7,  EST_WB,  SLOT_NORMAL,   2, NULL);

    set_slot_teste(r, 8,  EST_IF,  SLOT_NORMAL,   5, NULL);
    set_slot_teste(r, 8,  EST_ID,  SLOT_NORMAL,   4, "le $t9");
    set_slot_teste(r, 8,  EST_EX,  SLOT_BOLHA,   -1, NULL);
    set_slot_teste(r, 8,  EST_WB,  SLOT_NORMAL,   3, NULL);

    set_slot_teste(r, 9,  EST_IF,  SLOT_NORMAL,   6, NULL);
    set_slot_teste(r, 9,  EST_ID,  SLOT_NORMAL,   5, NULL);
    set_slot_teste(r, 9,  EST_EX,  SLOT_NORMAL,   4, NULL);

    set_slot_teste(r, 10, EST_IF,  SLOT_ESPERA,   7, NULL);
    set_slot_teste(r, 10, EST_ID,  SLOT_ESPERA,   6, NULL);
    set_slot_teste(r, 10, EST_EX,  SLOT_NORMAL,   5, NULL);
    set_slot_teste(r, 10, EST_MEM, SLOT_NORMAL,   4, NULL);

    set_slot_teste(r, 11, EST_IF,  SLOT_ESPERA,   7, NULL);
    set_slot_teste(r, 11, EST_ID,  SLOT_ESPERA,   6, NULL);
    set_slot_teste(r, 11, EST_EX,  SLOT_BOLHA,   -1, NULL);
    set_slot_teste(r, 11, EST_MEM, SLOT_NORMAL,   5, NULL);
    set_slot_teste(r, 11, EST_WB,  SLOT_NORMAL,   4, NULL);

    set_slot_teste(r, 12, EST_IF,  SLOT_NORMAL,   7, NULL);
    set_slot_teste(r, 12, EST_ID,  SLOT_NORMAL,   6, "le $t5");
    set_slot_teste(r, 12, EST_EX,  SLOT_BOLHA,   -1, NULL);
    set_slot_teste(r, 12, EST_WB,  SLOT_NORMAL,   5, NULL);

    set_slot_teste(r, 13, EST_IF,  SLOT_NORMAL,   8, NULL);
    set_slot_teste(r, 13, EST_ID,  SLOT_NORMAL,   7, NULL);
    set_slot_teste(r, 13, EST_EX,  SLOT_NORMAL,   6, NULL);

    set_slot_teste(r, 14, EST_IF,  SLOT_DESCARTE, 9, NULL);
    set_slot_teste(r, 14, EST_ID,  SLOT_DESCARTE, 8, NULL);
    set_slot_teste(r, 14, EST_EX,  SLOT_NORMAL,   7, NULL);
    set_slot_teste(r, 14, EST_MEM, SLOT_NORMAL,   6, NULL);

    set_slot_teste(r, 15, EST_IF,  SLOT_NORMAL,  10, NULL);
    set_slot_teste(r, 15, EST_MEM, SLOT_NORMAL,   7, NULL);
    set_slot_teste(r, 15, EST_WB,  SLOT_NORMAL,   6, NULL);

    set_slot_teste(r, 16, EST_ID,  SLOT_NORMAL,  10, NULL);
    set_slot_teste(r, 16, EST_WB,  SLOT_NORMAL,   7, NULL);

    set_slot_teste(r, 17, EST_EX,  SLOT_NORMAL,  10, NULL);
    set_slot_teste(r, 18, EST_MEM, SLOT_NORMAL,  10, NULL);
    set_slot_teste(r, 19, EST_WB,  SLOT_NORMAL,  10, NULL);

    set_hazard_teste(&r->hazards[0], HAZARD_RAW,      6,  3,  4, "$t9", 2, 0);
    set_hazard_teste(&r->hazards[1], HAZARD_LOAD_USE, 10, 5,  6, "$t5", 2, 0);
    set_hazard_teste(&r->hazards[2], HAZARD_CONTROL,  14, 7, -1, "",    0, 2);
}

#endif