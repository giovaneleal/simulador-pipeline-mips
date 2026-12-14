//bibliotecaspadrao
#include <assert.h>
#include <stdio.h>
#include <string.h>
//arquivos.h
#include "interpretador.h"
#include "dados_teste.h"

static void impressor_programa(const Programa *p) {
    int i;
    printf("Arquivo:%s, instrucoes: %d, rotulos: %d\n",
    p->nome_arquivo, p->total_instrucoes, p->total_rotulos);
    for (i = 0; i < p->total_instrucoes; i++) {
        const Instrucao *in = &p->instrucoes[i];
        printf("[%2d] %-3s (L%2d) op=%d dest=%-5s orig=(%-5s, %-5s) n=%d alvo=%-5s (%d)\n",
        in->indice, in->id, in->linha_arquivo, in->opcode,
        in->destino[0]?in->destino:"-",
        in->num_origens>0 ? in->origens[0]: "-",
        in->num_origens> 1? in->origens[1]: "-",
        in->num_origens,
        in->rotulo_alvo[0]?in->rotulo_alvo: "-",
        in->indice_alvo);
    }
}

static void testador_de_caso(void) {
    Programa lido;
    Programa esperado;
    int i;
    int achou_principal = 0;
    int achou_alvo = 0;
    printf("testando programa_teste_pipeline_mips.asm\n");
    assert(carregar_programa("tests/casos/programa_teste_pipeline_mips.asm", &lido) == 0);
    impressor_programa(&lido);
    memset(&esperado, 0, sizeof(esperado));
    dados_programa_oficial(&esperado);
    assert(lido.total_instrucoes == esperado.total_instrucoes);
    for (i = 0; i<esperado.total_instrucoes;i++) {
        assert(lido.instrucoes[i].indice ==esperado.instrucoes[i].indice);
        assert(strcmp(lido.instrucoes[i].id, esperado.instrucoes[i].id)==0);
        assert(lido.instrucoes[i].linha_arquivo== esperado.instrucoes[i].linha_arquivo);
        assert(lido.instrucoes[i].opcode ==esperado.instrucoes[i].opcode);
        assert(strcmp(lido.instrucoes[i].destino,esperado.instrucoes[i].destino) == 0);
        assert(lido.instrucoes[i].num_origens == esperado.instrucoes[i].num_origens);
        assert(strcmp(lido.instrucoes[i].origens[0], esperado.instrucoes[i].origens[0])== 0);
        assert(strcmp(lido.instrucoes[i].origens[1],esperado.instrucoes[i].origens[1])== 0);
        assert(strcmp(lido.instrucoes[i].rotulo_alvo, esperado.instrucoes[i].rotulo_alvo) ==0);
        assert(lido.instrucoes[i].indice_alvo== esperado.instrucoes[i].indice_alvo);
    }
    for (i = 0; i < lido.total_rotulos; i++) {
        if (strcmp(lido.rotulos[i].nome, "main")==0 && lido.rotulos[i].indice_instrucao==0) {
            achou_principal =1;
        }
        if (strcmp(lido.rotulos[i].nome, "ALVO") ==0 && lido.rotulos[i].indice_instrucao== 10) {
            achou_alvo = 1;
        }
    }
    assert(achou_principal == 1) ;
    assert(achou_alvo ==1);
    printf("tudo certo pois bateu com dados_teste.h!\n");
}
static void testador_casos_de_borda(void) {
    const char *arq_valido = "tmp_teste_borda_valido.asm";
    const char *arq_invalido = "tmp_teste_borda_invalido.asm";
    const char *arq_rotulo = "tmp_teste_borda_rotulo.asm";
    FILE *fp;
    Programa p;
    printf("teste 2: variacoes de carcteres com mais e menos (minusculas, CRLF, espacos)\n");
    fp = fopen(arq_valido, "w");
    assert(fp != NULL);
    fprintf(fp,".text\r\n""#comentario\r\n""INICIO:\r\n""add $T0, $t1 , $t2 # comentario na linha\r\n""lw  $s1, 8 ( $s0 )\r\n""sw  $s1, -4($sp)\r\n""beq $ZERO, $zero, FIM\r\n""FIM:\r\n"" sub $t3, $t4, $t5\r\n");
    fclose(fp);
    assert(carregar_programa(arq_valido, &p)== 0);
    assert(p.total_instrucoes==5);
    assert(p.instrucoes[0].opcode ==OP_ADD && strcmp(p.instrucoes[0].destino, "$t0") ==0);
    assert(p.instrucoes[1].opcode == OP_LW && strcmp(p.instrucoes[1].origens[0], "$s0") ==0);
    assert(p.instrucoes[2].opcode ==OP_SW && p.instrucoes[2].destino[0] == '\0' &&
           strcmp(p.instrucoes[2].origens[1],"$sp")== 0);
    assert(p.instrucoes[3].opcode ==OP_BEQ && p.instrucoes[3].indice_alvo == 4);
    remove(arq_valido);
    printf("teste com diversificação de letras aprovado\n\n");
    printf("teste 3: instrucao nao esquisita(esperado erro na linha 4) \n");
    fp = fopen(arq_invalido,"w");
    assert(fp !=NULL);
    fprintf(fp,".text\n""main:\n""ADD $t0, $t1, $t2\n""MUL $t3, $t0, $t4\n");
    fclose(fp);
    assert(carregar_programa(arq_invalido, &p) == -1);
    remove(arq_invalido);
    printf("rejeito, então passou\n\n");

    printf("teste 4 : rotulo inexistente no BEQ \n");
    fp = fopen(arq_rotulo, "w");
    assert(fp!=NULL);
    fprintf(fp, "BEQ $zero, $zero, NAO_EXISTE\n");
    fclose(fp);

    assert(carregar_programa(arq_rotulo, &p) == -1);
    remove(arq_rotulo);
    printf("rotulo esquisito rejeitado tambem, aprovado\n\n");
}
int main(void) {
    testador_de_caso();
    testador_casos_de_borda();
    printf("todos os teste foram um sucesso\n");
    return 0;
}
