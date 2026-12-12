#ifndef TIPOS_H
#define TIPOS_H

#include <stddef.h>
#include <stdint.h>

#define MIPS_MAX_INSTRUCOES 256
#define MIPS_TAMANHO_ROTULO 32
#define MIPS_NUM_REGISTRADORES 32

typedef enum {
    MIPS_NOP,
    MIPS_ADD,
    MIPS_SUB,
    MIPS_ADDI,
    MIPS_LW,
    MIPS_SW,
    MIPS_BEQ,
    MIPS_BNE,
    MIPS_J
} Opcode;

typedef struct {
    Opcode opcode;
    uint8_t rd;
    uint8_t rs;
    uint8_t rt;
    int32_t imediato;
    char rotulo[MIPS_TAMANHO_ROTULO];
} Instrucao;

typedef struct {
    Instrucao instrucoes[MIPS_MAX_INSTRUCOES];
    size_t quantidade;
} Programa;

typedef struct {
    uint64_t ciclos;
    uint64_t instrucoes_executadas;
    uint64_t stalls;
    uint64_t desvios;
    uint32_t registradores[MIPS_NUM_REGISTRADORES];
} ResultadoSimulacao;

#endif
