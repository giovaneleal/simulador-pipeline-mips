#include <stdio.h>
#include <string.h>
#include "pipeline.h"

void limpar_slot (SlotEstagio *s) {
    s->status = SLOT_VAZIO;
    s->indice_inst = -1;    // -1 é para ind inexistente
    s->obs[0] = '\0';       // obs é a observação (ex: "le $t9")
}

int pipeline_vazio(SlotEstagio est[5]) {
    for (int i=0 ; i<5 ; i++) // verifica IF, ID, EX, MEM, WB
        if (est[i].status != SLOT_VAZIO) return 0; // sinaliza p continuar se ainda tiver slot ocupado
    return 1;                   // manda encerrar loop principal
}

int eh_reg_zero (char *reg) { // return 1 se reg for 0; return 0 se for reg modificavel
    if (reg[0] == '\0')     // SW e BEQ deixam nulo (nao escrevem no reg)
        return 1;
    if (strcmp(reg, "$zero") == 0   ||   strcmp(reg, "$0") == 0)    // nunca gera dependencia RAW!
        return 1;
    return 0;
}

int instrucao_le_reg(Instrucao *inst, char *reg) { // checar se inst usa 'reg' como algum de seus reg parametros
    if (eh_reg_zero (reg))                   // VOLTAR DPS DO TESTE p ver se precisa de redundancia
        return 0;
    for (int i=0 ; i < inst->num_origens; i++) {
        if (strcmp (inst->origens[i], reg) == 0) // return 1 se algum dos reg origem for igual a 'reg'
            return 1;                           // se tiver dependencia
    }
    return 0;
}

void registrar_hazard_dados(ResultadoSimulacao *res, int tipo, int ciclo, int prod, int dep, char *reg) {
    // agrupar stalls seguidos do mesmo par num evento só
    for (int i = res->total_hazards - 1 ; i>=0 ; i--) { // busca tras p frente se o hazard ja foi aberto no anterior
        EventoHazard *h = &res->hazards[i];        // ponteiro p evento ora em analise
        if (h->tipo != HAZARD_CONTROL  &&  h->ind_produtora == prod  &&  h->ind_dependente == dep  &&  strcmp (h->registrador, reg) == 0  &&  h->ciclo_inicio + h->ciclos_espera == ciclo) 
        { // caso de mesmo dependente e mesmo reg em ciclos seguidos
            h->ciclos_espera++;
            if (h->tipo == HAZARD_LOAD_USE) res->stalls_load_use++; // caso autoexplicativo
            else res->stalls_raw++;                                 // caso de RAW comum
            return;
        }
    }

    if (res->total_hazards < MAX_HAZARDS) { // primeira vez que aparece
        EventoHazard *novo = &res->hazards[res->total_hazards]; // ponteiro p proxima vaga do vetor
        novo->tipo = tipo;
        novo->ciclo_inicio = ciclo;
        novo->ind_produtora = prod;
        novo->ind_dependente = dep;
        strcpy (novo->registrador, reg); // grava qual é o registrador
        novo->ciclos_espera = 1;
        novo->instrucoes_descartadas = 0;
        res->total_hazards++;
    }

    if (tipo == HAZARD_LOAD_USE) {
        res->total_load_use++;
        res->stalls_load_use++;
    } else {
        res->total_raw++;
        res->stalls_raw++;
    }
}

void simular_pipeline(Programa *prog, ResultadoSimulacao *res) {
    res->total_ciclos = 0;
    res->total_hazards = 0;
    res->inst_concluidas = 0;
    res->inst_descartadas = 0;
    res->total_stalls = 0;
    res->stalls_raw = 0;
    res->stalls_load_use = 0;
    res->total_bolhas_ex = 0;
    res->total_raw = 0;
    res->total_load_use = 0;
    res->total_control = 0;
    res->cpi = 0.0;

    SlotEstagio atual[5];
    for (int i=0 ; i<5 ; i++)   limpar_slot(&atual[i]);

    int pc = 0;
    int stall_anterior = 0;

    while (((pc >= 0  &&  pc<prog->total_instrucoes) || !pipeline_vazio (atual))  &&  res->total_ciclos < MAX_CICLOS) {
        int ciclo = res->total_ciclos + 1;

        // puxa a prox instrucao p IF se nao veio travado de stall
        if (!stall_anterior  &&  pc >= 0  &&  pc<prog->total_instrucoes) {
            atual[EST_IF].status = SLOT_NORMAL;
            atual[EST_IF].indice_inst = pc;
            atual[EST_IF].obs[0] = '\0';
            pc++;
        }

        // instrucao q chegou em WB termina nesse ciclo (e ja libera o reg p ID)
        if (atual[EST_WB].status == SLOT_NORMAL)
            res->inst_concluidas++;

        int deu_flush = 0;
        int deu_stall = 0;

        // checa BEQ em EX primeiro pq o desvio ganha de stall em ID
        if (atual[EST_EX].status == SLOT_NORMAL) {
            Instrucao *inst_ex = &prog->instrucoes[atual[EST_EX].indice_inst];
            if (inst_ex->opcode == OP_BEQ  &&  (strcmp(inst_ex->origens[0], inst_ex->origens[1]) == 0   ||   (eh_reg_zero(inst_ex->origens[0]) && eh_reg_zero(inst_ex->origens[1])))) {
                deu_flush = 1;
                int descartadas = 0;

                if (atual[EST_ID].status == SLOT_NORMAL) {
                    atual[EST_ID].status = SLOT_DESCARTE;
                    descartadas++;
                }
                if (atual[EST_IF].status == SLOT_NORMAL) {
                    atual[EST_IF].status = SLOT_DESCARTE;
                    descartadas++;
                }

                res->inst_descartadas += descartadas;

                // registra o hazard de controle qnd o BEQ toma em EX
                if (res->total_hazards < MAX_HAZARDS) {
                    EventoHazard *novo = &res->hazards[res->total_hazards];
                    novo->tipo = HAZARD_CONTROL;
                    novo->ciclo_inicio = ciclo;
                    novo->ind_produtora = atual[EST_EX].indice_inst;
                    novo->ind_dependente = -1;
                    novo->registrador[0] = '\0';
                    novo->ciclos_espera = 0;
                    novo->instrucoes_descartadas = descartadas;
                    res->total_hazards++;
                }
                res->total_control++;

                pc = inst_ex->indice_alvo;
            }
        }

        // se nao teve flush, olha se ID tem dependencia c EX (prioridade) ou c MEM
        if (!deu_flush  &&  atual[EST_ID].status == SLOT_NORMAL) {
            Instrucao *inst_id = &prog->instrucoes[atual[EST_ID].indice_inst];
            int ind_prod = -1;
            int est_prod = -1;
            char reg[MAX_REG_LEN];

            // olha EX primeiro pq eh a produtora mais recente, dps MEM
            if (atual[EST_EX].status == SLOT_NORMAL) {
                Instrucao *p = &prog->instrucoes[atual[EST_EX].indice_inst];
                if (!eh_reg_zero(p->destino) && instrucao_le_reg(inst_id, p->destino)) {
                    ind_prod = atual[EST_EX].indice_inst;
                    est_prod = EST_EX;
                    strcpy (reg, p->destino);
                }
            }
            if (ind_prod == -1  &&  atual[EST_MEM].status == SLOT_NORMAL) {
                Instrucao *p = &prog->instrucoes[atual[EST_MEM].indice_inst];
                if (!eh_reg_zero(p->destino)  &&  instrucao_le_reg(inst_id, p->destino)) {
                    ind_prod = atual[EST_MEM].indice_inst;
                    est_prod = EST_MEM;
                    strcpy (reg, p->destino);
                }
            }

            if (ind_prod != -1) {
                deu_stall = 1;
                atual[EST_ID].status = SLOT_ESPERA;
                if (atual[EST_IF].status == SLOT_NORMAL)
                    atual[EST_IF].status = SLOT_ESPERA;

                int tipo = HAZARD_RAW;
                if (prog->instrucoes[ind_prod].opcode == OP_LW  &&  est_prod == EST_EX)
                    tipo = HAZARD_LOAD_USE;

                registrar_hazard_dados (res, tipo, ciclo, ind_prod, atual[EST_ID].indice_inst, reg);
                res->total_stalls++;
                res->total_bolhas_ex++;
            } else if (atual[EST_WB].status == SLOT_NORMAL) {
                // anota na obs qnd ID le o reg que WB acabou de gravar no mesmo ciclo
                Instrucao *inst_wb = &prog->instrucoes[atual[EST_WB].indice_inst];
                if (!eh_reg_zero (inst_wb->destino)  &&  instrucao_le_reg (inst_id, inst_wb->destino)) {
                    sprintf (atual[EST_ID].obs, "le %s", inst_wb->destino);
                }
            }
        }

        // printf("ciclo %d: pc=%d stall=%d flush=%d\n", ciclo, pc, deu_stall, deu_flush);

        // salva esse ciclo no historico p relatorio
        RegistroCiclo *reg_c = &res->ciclos[res->total_ciclos];
        reg_c->ciclo = ciclo;
        for (int i=0 ; i<5 ; i++)
            reg_c->estagios[i] = atual[i];
        res->total_ciclos++;

        // passa os estagios pro prox ciclo (de tras p frente)
        if (atual[EST_MEM].status==SLOT_NORMAL) { // MEM -> WB
            atual[EST_WB] = atual[EST_MEM];
            atual[EST_WB].obs[0] = '\0';
        } else {
            limpar_slot(&atual[EST_WB]);
        }

        // EX -> MEM (se EX tinha BOLHA, em MEM fica vazio igual no PDF)
        if (atual[EST_EX].status == SLOT_NORMAL) {
            atual[EST_MEM] = atual[EST_EX];
            atual[EST_MEM].obs[0] = '\0';
        } else {
            limpar_slot(&atual[EST_MEM]);
        }

        if (deu_flush) {
            limpar_slot (&atual[EST_EX]);
            limpar_slot (&atual[EST_ID]);
            limpar_slot (&atual[EST_IF]);
            stall_anterior = 0;
        } else if (deu_stall) {
            // bota BOLHA em EX e mantem ID e IF parados
            atual[EST_EX].status = SLOT_BOLHA;
            atual[EST_EX].indice_inst = -1;
            atual[EST_EX].obs[0] = '\0';

            atual[EST_ID].status = SLOT_NORMAL;
            atual[EST_ID].obs[0] = '\0';

            if (atual[EST_IF].indice_inst >= 0) {
                atual[EST_IF].status = SLOT_NORMAL;
                atual[EST_IF].obs[0] = '\0';
            } else {
                limpar_slot (&atual[EST_IF]);
            }
            stall_anterior = 1;
        } else {
            // avanca normal
            if (atual[EST_ID].status == SLOT_NORMAL) {
                atual[EST_EX] = atual[EST_ID];
                atual[EST_EX].obs[0] = '\0';
            } else
                limpar_slot (&atual[EST_EX]);
            if (atual[EST_IF].status == SLOT_NORMAL) {
                atual[EST_ID] = atual[EST_IF];
                atual[EST_ID].obs[0] = '\0';
            } else {
                limpar_slot (&atual[EST_ID]);
            }

            limpar_slot (&atual[EST_IF]);
            stall_anterior = 0;
        }
    }

    if (res->inst_concluidas > 0)
        res->cpi = (double)res->total_ciclos / (double)res->inst_concluidas;
}