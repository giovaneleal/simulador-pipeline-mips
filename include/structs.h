#ifndef STRUCTS_H
#define STRUCTS_H

#define MAX_INSTRUCOES 256
#define MAX_ROTULOS    128 // ex. main, ALVO etc
#define MAX_CICLOS     1000
#define MAX_HAZARDS    256
#define MAX_REG_LEN    16 // tam máximo da string de um registrador
#define MAX_LABEL_LEN  64
#define MAX_TEXTO_LEN  128

// opcodes suportados 
#define OP_INVALIDA -1
#define OP_ADD       0
#define OP_SUB       1
#define OP_LW        2
#define OP_SW        3
#define OP_BEQ       4

// indices dos 5 estagios (vetor estagios[5]) do pipeline
#define EST_IF  0   // instruction fetch
#define EST_ID  1   // instruction decode
#define EST_EX  2   // execute
#define EST_MEM 3   // memory access
#define EST_WB  4   // write back

// status de cada celula na tabela ciclo a ciclo
#define SLOT_VAZIO    0
#define SLOT_NORMAL   1     // executando
#define SLOT_ESPERA   2     // mesmo q stall
#define SLOT_BOLHA    3
#define SLOT_DESCARTE 4

// tipos de hazard
#define HAZARD_RAW      0   // data hazard (read after write)
#define HAZARD_LOAD_USE 1   // apos LW
#define HAZARD_CONTROL  2   // BEQ q causa descarte (pois só estamos usando valores iguais)

typedef struct {
    int indice; // posicao em Programa.instrucoes
    char id[16];    // I1, I2, I3 etc pro relatório
    int linha_arquivo; // numero da linha no .asm em si
    int opcode;
    char destino[MAX_REG_LEN];
    int num_origens;    // quantos registradores lidos (max de 2, como em char origens[2])
    char origens[2][MAX_REG_LEN];
    char rotulo_alvo[MAX_LABEL_LEN]; // acho q só usaremos em BEQ
    int indice_alvo;
    char texto_original[MAX_TEXTO_LEN]; // pega linha por linha da instrucao
} Instrucao;

typedef struct {
    char nome[MAX_LABEL_LEN];   // tiraremos os dois-pontos
    int indice_instrucao;       // a próxima instrução valida do rotulo
} Rotulo;

typedef struct {
    char nome_arquivo[256];     // caminho/nome.asm
    Instrucao instrucoes[MAX_INSTRUCOES];
    Rotulo rotulos[MAX_ROTULOS];
    int total_instrucoes;
    int total_rotulos;
} Programa;

typedef struct {
    int status;     // vazio, normal, espera, bolha ou descarte
    int indice_inst;
    char obs[32];   /* dps a gente ve se usa mesmo */
} SlotEstagio;

typedef struct {
    int ciclo;
    SlotEstagio estagios[5];
} RegistroCiclo;

typedef struct {
    int tipo;   // 0-RAW , 1-LOAD_USE, 2-control
    int ciclo_inicio;
    int ind_produtora;  // q produz o dado necessário
    int ind_dependente; // q consome (-1 quando for control)
    char registrador[MAX_REG_LEN]; // reg em hazard ("" quando control)
    int ciclos_espera;          // 0 em control
    int instrucoes_descartadas; // 0 em data e em load-use
} EventoHazard;

typedef struct { // saida da minha parte e entrada da parte da Isabella
    RegistroCiclo ciclos[MAX_CICLOS];   // historico p tabela pipelinica
    int total_ciclos;                   // 19 no caso dado
    int inst_concluidas;
    EventoHazard hazards[MAX_HAZARDS];  // lista
    int total_hazards;                  // qtde
    int inst_descartadas;       // por desvios
    int total_stalls;
    int stalls_raw;             // stalls vidos de RAW
    int stalls_load_use;        // stalls vindos de load-use
    int total_bolhas_ex;        // injetadas por stalls de dados
    int total_raw;          // qtde de eventos
    int total_load_use;     // qtde de eventos
    int total_control;      // qtde de eventos
    double cpi;         // 19/9 no caso dado
} ResultadoSimulacao;

#endif