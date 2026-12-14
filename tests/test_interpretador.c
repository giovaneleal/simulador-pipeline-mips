#include <stdio.h>
#include <string.h>
#include "interpretador.h"

int main(void) {
    Programa prog;
    int erros = 0;

    printf("Testando interpretador no arquivo oficial...\n");
    if (carregar_programa("tests/casos/programa_teste_pipeline_mips.asm", &prog) != 0) {
        printf("FALHOU: nao conseguiu carregar o arquivo oficial.\n");
        return 1;
    }

    if (prog.total_instrucoes != 11) {
        printf("FALHOU: esperado 11 instrucoes, leu %d\n", prog.total_instrucoes);
        erros++;
    }

    // confere I1 (SW), I6 (LW) e I8 (BEQ -> ALVO = indice 10)
    if (prog.instrucoes[0].opcode != OP_SW || prog.instrucoes[0].destino[0] != '\0' ||
        strcmp(prog.instrucoes[0].origens[0], "$t8") != 0 || strcmp(prog.instrucoes[0].origens[1], "$s0") != 0) {
        printf("FALHOU: I1 (SW) parseada errado.\n");
        erros++;
    }

    if (prog.instrucoes[5].opcode != OP_LW || strcmp(prog.instrucoes[5].destino, "$t5") != 0 ||
        strcmp(prog.instrucoes[5].origens[0], "$s0") != 0 || prog.instrucoes[5].num_origens != 1) {
        printf("FALHOU: I6 (LW) parseada errado.\n");
        erros++;
    }

    if (prog.instrucoes[7].opcode != OP_BEQ || prog.instrucoes[7].indice_alvo != 10) {
        printf("FALHOU: I8 (BEQ) alvo esperado 10, deu %d\n", prog.instrucoes[7].indice_alvo);
        erros++;
    }

    // imprime todas p conferencia visual rapida
    for (int i = 0; i < prog.total_instrucoes; i++) {
        Instrucao *in = &prog.instrucoes[i];
        printf("%s (L%d): op=%d | dest='%s' | orig='%s','%s' | alvo='%s'(%d)\n",
               in->id, in->linha_arquivo, in->opcode, in->destino,
               in->origens[0], in->origens[1], in->rotulo_alvo, in->indice_alvo);
    }

    // testa arquivo com instrucao invalida (deve retornar -1)
    printf("\nTestando erro em instrucao invalida (mensagem de erro abaixo e esperada):\n");
    Programa prog_err;
    if (carregar_programa("tests/casos/erro_instrucao.asm", &prog_err) == 0) {
        printf("FALHOU: deveria ter rejeitado instrucao invalida.\n");
        erros++;
    }

    if (erros == 0) {
        printf("\nOK: todos os testes do interpretador passaram!\n");
        return 0;
    }
    return 1;
}