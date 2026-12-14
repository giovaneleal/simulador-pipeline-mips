#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "interpretador.h"

void copiar_texto(char *dest, char *orig, int tam_max) {
    int i = 0;
    while (orig[i] != '\0' && i < tam_max - 1) {
        dest[i] = orig[i];
        i++;
    }
    dest[i] = '\0';
}

void limpar_espacos(char *str) {
    str[strcspn(str, "\r\n")] = '\0';

    int inicio = 0;
    while (str[inicio] != '\0' && isspace((unsigned char)str[inicio]))
        inicio++;

    if (str[inicio] == '\0') {
        str[0] = '\0';
        return;
    }

    int fim = (int)strlen(str) - 1;
    while (fim > inicio && isspace((unsigned char)str[fim]))
        fim--;

    int j = 0;
    for (int i = inicio; i <= fim; i++) {
        str[j] = str[i];
        j++;
    }
    str[j] = '\0';
}

void maiuscular(char *origem, char *destino) {
    int i = 0;
    while (origem[i] != '\0') {
        destino[i] = (char)toupper((unsigned char)origem[i]);
        i++;
    }
    destino[i] = '\0';
}

void minuscular_reg(char *origem, char *destino) {
    int i = 0;
    while (origem[i] != '\0') {
        destino[i] = (char)tolower((unsigned char)origem[i]);
        i++;
    }
    destino[i] = '\0';
}

int identificar_opcode(char *op_str) {
    char op_upper[32];
    maiuscular(op_str, op_upper);

    // não sei se era p aceitar AND, da página 12 do PDF, então segui o enunciado e não incluí no conjuto
    if (strcmp(op_upper, "ADD") == 0)
        return OP_ADD;
    if (strcmp(op_upper, "SUB") == 0)
        return OP_SUB;
    if (strcmp(op_upper, "LW") == 0)
        return OP_LW;
    if (strcmp(op_upper, "SW") == 0)
        return OP_SW;
    if (strcmp(op_upper, "BEQ") == 0)
        return OP_BEQ;

    return OP_INVALIDA;
}

void trocar_virgulas(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == ',')
            str[i] = ' ';
    }
}

// pega o registrador base que fica dentro dos parenteses em LW/SW, ex: 4($s0) -> $s0
int extrair_base_memoria(char *trecho, char *reg_base) {
    char *abre = strchr(trecho, '(');
    if (abre == NULL)
        return 0;

    char *fecha = strchr(abre + 1, ')');
    if (fecha == NULL)
        return 0;

    int j = 0;
    for (char *p = abre + 1; p < fecha && j < MAX_REG_LEN - 1; p++) {
        if (!isspace((unsigned char)*p)) {
            reg_base[j] = *p;
            j++;
        }
    }
    reg_base[j] = '\0';

    if (reg_base[0] == '\0')
        return 0;
    return 1;
}

int registrar_rotulo(Programa *prog, char *nome, int ind_inst) {
    if (prog->total_rotulos >= MAX_ROTULOS) {
        fprintf(stderr, "Erro: limite maximo de rotulos atingido.\n");
        return -1;
    }
    copiar_texto(prog->rotulos[prog->total_rotulos].nome, nome, MAX_LABEL_LEN);
    prog->rotulos[prog->total_rotulos].indice_instrucao = ind_inst;
    prog->total_rotulos++;
    return 0;
}

int buscar_rotulo(Programa *prog, char *nome) {
    for (int i = 0 ; i < prog->total_rotulos ; i++) {
        if (strcmp(prog->rotulos[i].nome, nome) == 0)
            return prog->rotulos[i].indice_instrucao;
    }
    return -1;
}

// tira um rotulo do inicio da linha se houver (retorna 1 se achou, 0 se nao)
int extrair_rotulo_inicio(char *linha, char *rotulo_out) {
    int i = 0;
    while (linha[i] != '\0' && !isspace((unsigned char)linha[i]) && linha[i] != ':') {
        i++;
    }

    if (i > 0 && linha[i] == ':') {
        int tam = i;
        if (tam >= MAX_LABEL_LEN)
            tam = MAX_LABEL_LEN - 1;
        for (int k = 0; k < tam; k++)
            rotulo_out[k] = linha[k];
        rotulo_out[tam] = '\0';

        // puxa o resto da linha p o inicio
        int pos = i + 1;
        int j = 0;
        while (linha[pos] != '\0') {
            linha[j] = linha[pos];
            j++;
            pos++;
        }
        linha[j] = '\0';
        limpar_espacos(linha);
        return 1;
    }

    return 0;
}

int carregar_programa(char *caminho, Programa *prog) {
    FILE *fp = fopen(caminho, "r");
    if (fp == NULL) {
        fprintf(stderr, "Erro: nao foi possivel abrir o arquivo '%s'.\n", caminho);
        return -1;
    }

    copiar_texto(prog->nome_arquivo, caminho, 256);
    prog->total_instrucoes = 0;
    prog->total_rotulos = 0;

    char linha[256];
    int num_linha = 0;

    // 1a passagem: le instrucoes e guarda todos os rotulos encontrados
    while (fgets(linha, sizeof(linha), fp) != NULL) {
        num_linha++;

        // corta comentario a partir de '#'
        char *coment = strchr(linha, '#');
        if (coment != NULL)
            *coment = '\0';

        limpar_espacos(linha);

        if (linha[0] == '\0')
            continue;

        // ignora diretivas tipo .text, .globl, .data
        if (linha[0] == '.')
            continue;

        // trata um ou mais rotulos na mesma linha (ex: main: ou I1: SW ... ou ALVO: I4: ADD ...)
        char rotulo[MAX_LABEL_LEN];
        while (extrair_rotulo_inicio(linha, rotulo)) {
            if (registrar_rotulo(prog, rotulo, prog->total_instrucoes) < 0) {
                fclose(fp);
                return -1;
            }
        }

        // se era rotulo sozinho na linha (ex: ALVO:), ja acabou essa linha
        if (linha[0] == '\0')
            continue;

        if (prog->total_instrucoes >= MAX_INSTRUCOES) {
            fprintf(stderr, "Erro: limite maximo de instrucoes (%d) atingido.\n", MAX_INSTRUCOES);
            fclose(fp);
            return -1;
        }

        // separa o mnemonico (opcode) do resto dos operandos
        char op_str[32];
        int pos = 0;
        while (linha[pos] != '\0' && !isspace((unsigned char)linha[pos]) && pos < 31) {
            op_str[pos] = linha[pos];
            pos++;
        }
        op_str[pos] = '\0';

        int opcode = identificar_opcode(op_str);
        if (opcode == OP_INVALIDA) {
            fprintf(stderr, "Erro na linha %d: instrucao '%s' nao suportada.\n", num_linha, op_str);
            fclose(fp);
            return -1;
        }

        Instrucao inst;
        inst.indice = prog->total_instrucoes;
        sprintf(inst.id, "I%d", prog->total_instrucoes + 1);
        inst.linha_arquivo = num_linha;
        inst.opcode = opcode;
        inst.destino[0] = '\0';
        inst.origens[0][0] = '\0';
        inst.origens[1][0] = '\0';
        inst.num_origens = 0;
        inst.rotulo_alvo[0] = '\0';
        inst.indice_alvo = -1;
        copiar_texto(inst.texto_original, linha, MAX_TEXTO_LEN);

        char resto[256];
        copiar_texto(resto, linha + pos, 256);
        limpar_espacos(resto);

        char r1[MAX_REG_LEN], r2[MAX_REG_LEN], r3[MAX_REG_LEN];
        char alvo[MAX_LABEL_LEN];

        if (opcode == OP_ADD || opcode == OP_SUB) {
            trocar_virgulas(resto);
            if (sscanf(resto, "%15s %15s %15s", r1, r2, r3) != 3) {
                fprintf(stderr, "Erro na linha %d: operandos invalidos em '%s'.\n", num_linha, linha);
                fclose(fp);
                return -1;
            }
            minuscular_reg(r1, inst.destino);
            minuscular_reg(r2, inst.origens[0]);
            minuscular_reg(r3, inst.origens[1]);
            inst.num_origens = 2;
        }
        else if (opcode == OP_LW || opcode == OP_SW) {
            trocar_virgulas(resto);
            if (sscanf(resto, "%15s", r1) != 1 || !extrair_base_memoria(resto, r2)) {
                fprintf(stderr, "Erro na linha %d: operandos invalidos em '%s'.\n", num_linha, linha);
                fclose(fp);
                return -1;
            }
            if (opcode == OP_LW) {
                minuscular_reg(r1, inst.destino);
                minuscular_reg(r2, inst.origens[0]);
                inst.num_origens = 1;
            } else {
                // SW nao escreve em registrador, so le rt e o registrador-base rs
                minuscular_reg(r1, inst.origens[0]);
                minuscular_reg(r2, inst.origens[1]);
                inst.num_origens = 2;
            }
        }
        else if (opcode == OP_BEQ) {
            trocar_virgulas(resto);
            if (sscanf(resto, "%15s %15s %63s", r1, r2, alvo) != 3) {
                fprintf(stderr, "Erro na linha %d: operandos invalidos em '%s'.\n", num_linha, linha);
                fclose(fp);
                return -1;
            }
            minuscular_reg(r1, inst.origens[0]);
            minuscular_reg(r2, inst.origens[1]);
            inst.num_origens = 2;
            copiar_texto(inst.rotulo_alvo, alvo, MAX_LABEL_LEN);
        }

        prog->instrucoes[prog->total_instrucoes] = inst;
        prog->total_instrucoes++;
    }

    fclose(fp);

    // 2a passagem: resolve o indice de destino dos BEQs (inclusive saltos p frente)
    for (int i = 0; i < prog->total_instrucoes; i++) {
        if (prog->instrucoes[i].opcode == OP_BEQ) {
            int ind_alvo = buscar_rotulo(prog, prog->instrucoes[i].rotulo_alvo);
            if (ind_alvo < 0) {
                fprintf(stderr, "Erro na linha %d: rotulo '%s' nao encontrado.\n",
                        prog->instrucoes[i].linha_arquivo, prog->instrucoes[i].rotulo_alvo);
                return -1;
            }
            prog->instrucoes[i].indice_alvo = ind_alvo;
        }
    }

    return 0;
}