//Aqui são as bibliotecas padrão do c
#include <ctype.h>
#include <stdio.h>
#include <string.h>
//Aqui inclui o .h
#include "interpretador.h"

#define tamanho_buffer_linha 512
//copia o texto de um canto para o outro
static void copiador_texto(char *onde_copia_vai,size_t tamanho, const char *onde_copia) {
    size_t i = 0;
    if (tamanho == 0) {
        return;
    }
    while (onde_copia[i]!='\0' && i + 1 < tamanho) {
        onde_copia_vai[i]= onde_copia[i];
        i++;
    }
    onde_copia_vai[i] = '\0';
}

//Tira espaço em branco e \n \r o qualquer coisa do tipo
static char *limpador_pontas(char *texto){
    size_t limpando;
    while (*texto !='\0'&& isspace((unsigned char)*texto)) {
        texto++;
    }
    limpando = strlen(texto);
    while (limpando>0 &&isspace((unsigned char)texto[limpando - 1])) {
        texto[limpando - 1] = '\0';
        limpando--;
    }
    return texto;

}
//Transforma em maiusculo
static void conversor_maiusculas(char *texto){
    int i;
    //Transformamos tanto o texto em maiusculo 
    for(i=0;texto[i]!='\0';i++){ 
        texto[i] = (char)toupper((unsigned char)texto[i]);
    }
}
//converte em minusculo
static void conversor_minusculas(char *texto){
    int i;
    //Transformamos tanto o texto em minusculo 
    for(i=0;texto[i]!='\0'; i++){ 
        texto[i] = (char)tolower((unsigned char)texto[i]);
    }
}
//proucura rotulo apontando pra instrução
static int buscar_rotulo(const Programa *prog,const char *nome){
    int i;
    for (i = 0; i < prog->total_rotulos; i++) {
        if (strcmp(prog->rotulos[i].nome, nome) == 0) {
            return prog->rotulos[i].indice_instrucao;
        }
    }
    return -1;
}
//cadastra rotulo apontando para uma instrução
static int registrar_rotulo(Programa *prog,const char *nome, int linha){
    int i;
    if (nome[0]=='\0') {
        fprintf(stderr, "erro na linha %d: sem rotulo.\n", linha);
        return -1;
    }
    for (i = 0; nome[i]!='\0';i++) {
        if (isspace((unsigned char)nome[i]) || nome[i] == ',') {
            fprintf(stderr, "erro na linha %d: sem rotulo '%s'.\n", linha, nome);
            return -1;
        }
    }
    if (buscar_rotulo(prog,nome) != -1) {
        fprintf(stderr, "erro na linha %d: replica de rotulo encontrada '%s'.\n", linha, nome);
        return -1;
    }
    if (prog->total_rotulos >=MAX_ROTULOS) {
        fprintf(stderr, "erro na linha %d: limite de rotulos (%d) excedido.\n",
                linha,MAX_ROTULOS);
        return -1;
    }
    copiador_texto(prog->rotulos[prog->total_rotulos].nome, MAX_LABEL_LEN, nome);
    prog->rotulos[prog->total_rotulos].indice_instrucao = prog->total_instrucoes;
    prog->total_rotulos++;
    return 0;
}
//identifica o opcode, traduzindo mnemonicos em comandos
static int identificar_opcode(const char *sigla_comando){
    if (strcmp(sigla_comando,"ADD")== 0) 
        return OP_ADD;
    if (strcmp(sigla_comando, "SUB")==0) 
        return OP_SUB;
    if (strcmp(sigla_comando,"LW")==0) 
        return OP_LW;
    if (strcmp(sigla_comando,"SW")== 0) 
        return OP_SW;
    if (strcmp(sigla_comando, "BEQ")==0) 
        return OP_BEQ;
    return OP_INVALIDA;
}
//valida o registrador
static int validar_registrador(const char *puro, char *destino, int linha){
    char buf[MAX_LABEL_LEN];
    char *limpo;
    int i;
    copiador_texto(buf, sizeof(buf), puro);
    limpo = limpador_pontas(buf);
    if (limpo[0] != '$' || limpo[1] == '\0') {
        fprintf(stderr, "erro na linha %d: registrador não valido '%s'\n", linha, limpo);
        return -1;
    }
    for (i = 1; limpo[i] != '\0'; i++) {
        if (!isalnum((unsigned char)limpo[i])) {
            fprintf(stderr, "erro na linha %d: registrador invalido '%s'.\n", linha, limpo);
            return -1;
        }
    }
    conversor_minusculas(limpo);
    copiador_texto(destino, MAX_REG_LEN, limpo);
    return 0;
}
//
static int extrair_base_memoria(const char *puro,char *registrador_base,int linha){
char buf[MAX_LABEL_LEN];
    char *limpo;
    char *abre;
    char *fecha;
    char *pos_fecha;
    char *offset_str;
    int i;
    copiador_texto(buf, sizeof(buf), puro);
    limpo = limpador_pontas(buf);
    abre = strchr(limpo, '(');
    fecha = (abre!= NULL) ? strchr(abre + 1, ')') : NULL;
    if (abre ==NULL || fecha==NULL) {
        fprintf(stderr, "erro na linha %d: operando de memoria estranho , não foi possivel validar'%s' (esperado offset($reg)).\n",
                linha,limpo);
        return -1;
    }
    pos_fecha = limpador_pontas(fecha + 1);
    if (pos_fecha[0]!= '\0') {
        fprintf(stderr, "erro na linha %d: caracteres esquisitos apos ')' em '%s'.\n",
                linha, limpo);
        return -1;
    }
    *abre = '\0';
    *fecha = '\0';
    offset_str = limpador_pontas(limpo);
    if (offset_str[0]!='\0') {
        i = (offset_str[0]== '-' || offset_str[0] =='+') ? 1 : 0;
        if (offset_str[i] == '\0') {
            fprintf(stderr, "erro na linha %d: não foi possivel o deslocamento '%s'.\n", linha, offset_str);
            return -1;
        }
        for (; offset_str[i]!= '\0';i++) {
            if (!isdigit((unsigned char)offset_str[i])) {
                fprintf(stderr, "erro na linha %d: não foi possivel deslocar '%s'\n", linha, offset_str);
                return -1;
            }
        }
    }
    return validar_registrador(abre + 1, registrador_base, linha);
}
//
static int dividisor_operandos(const char *oq_restou, char ops[][MAX_LABEL_LEN], int max_operados, int linha){
    int count = 0;
    const char *p=oq_restou;
    while (*p!= '\0') {
        const char *virg =strchr(p,',');
        char temp[MAX_LABEL_LEN];
        char *limpo;
        size_t n;
        if (count>=max_operados) {
            fprintf(stderr, "erro na linha %d: operandos demais.\n", linha);
            return -1;
        }
        if (virg== NULL) {
            copiador_texto(temp,sizeof(temp), p);
            p +=strlen(p);
        } else {
            n=(size_t)(virg- p);
            if (n>=sizeof(temp)) {
                n =sizeof(temp) - 1;
            }
            memcpy(temp,p, n);
            temp[n] = '\0';
            p = virg +1;
            if (*p == '\0') {
                fprintf(stderr,"erro na linha %d: virgula sobrando no final da instrucao.\n", linha);
                return -1;
            }
        }
        limpo = limpador_pontas(temp);
        if (limpo[0]=='\0') {
            fprintf(stderr, "erro na linha %d: operando vazio.\n", linha);
            return -1;
        }
        copiador_texto(ops[count], MAX_LABEL_LEN, limpo);
        count++;
    }

    return count;
}



int carregar_programa(const char *caminho_arquivo,Programa *prog){
    FILE *fp;
    char linha_buffer[tamanho_buffer_linha];
    int numero_linha=0;
    int i;
    if (caminho_arquivo==NULL || prog==NULL) {
        fprintf(stderr,"error: parametros não reconhecidos para carregar_programa\n");
        return -1;
    }
    memset(prog, 0, sizeof(*prog));
    copiador_texto(prog->nome_arquivo, sizeof(prog->nome_arquivo), caminho_arquivo);
    fp = fopen(caminho_arquivo, "r");
    if (fp == NULL) {
        fprintf(stderr, "erro: impossivel abrir o arquivo '%s'.\n", caminho_arquivo);
        return -1;
    }

    //aqui a gente faz tipo uma higienização, com tabelas de rotulos e extrai instruções
    while (fgets(linha_buffer, sizeof(linha_buffer), fp) != NULL) {
        char *comentario;
        char *p;
        char mnemonico[MAX_LABEL_LEN];
        char ops[4][MAX_LABEL_LEN];
        int opcode;
        int n_ops;
        size_t k;
        Instrucao *inst;
        numero_linha++;
        //tiro qualquer comentario que tiver dentro do arquivo
        comentario = strchr(linha_buffer, '#');
        if (comentario!=NULL) {
            *comentario = '\0';
        }
        p =limpador_pontas(linha_buffer);
        if (*p == '\0') {
            continue;
        }
        //passa em branco nas linhas que tem o . de .text (não faz diferença pra gente)
        if (*p == '.') {
            continue;
        }
        //extrai rotulos
        while (*p != '\0') {
            char *scan = p;
            while (*scan != '\0'&&!isspace((unsigned char)*scan) &&
                *scan!=',' && *scan !=':') {
                scan++;
            }
            if (*scan==':') {
                char nome_rot[MAX_LABEL_LEN];
                size_t tam_rot = (size_t)(scan-p);
                if (tam_rot >= sizeof(nome_rot)) {
                    tam_rot = sizeof(nome_rot)- 1;
                }
                memcpy(nome_rot, p, tam_rot);
                nome_rot[tam_rot] = '\0';
                if (registrar_rotulo(prog, nome_rot, numero_linha) != 0) {
                    fclose(fp);
                    return -1;
                }
                p = limpador_pontas(scan + 1);
            } else {
                break;
            }
        }
        //linhas com rotulos
        if (*p == '\0') {
            continue;
        }
        //cajo tenha alguma diretiva pos rotulo
        if (*p== '.') {
            continue;
        }
        if (prog->total_instrucoes>= MAX_INSTRUCOES) {
            fprintf(stderr, "error na linha %d: maximo de instrucoes (%d) ultrapassado\n",
                    numero_linha, MAX_INSTRUCOES);
            fclose(fp);
            return -1;
        }
        // extra os comandos em assembly
        k = 0;
        while (p[k] !='\0' && !isspace((unsigned char)p[k])&& p[k] !=',') {
            if (k + 1 < sizeof(mnemonico)) {
                mnemonico[k] = p[k];
            }
            k++;
        }
        mnemonico[(k<sizeof(mnemonico)) ? k : (sizeof(mnemonico)- 1)]='\0';
        {
            char mnem_norm[MAX_LABEL_LEN];
            copiador_texto(mnem_norm, sizeof(mnem_norm), mnemonico);
            conversor_maiusculas(mnem_norm);
            opcode = identificar_opcode(mnem_norm);
        }
        if (opcode ==OP_INVALIDA) {
            fprintf(stderr, "erro na linha %d: instrucao sem suporte '%s'.\n",
                    numero_linha, mnemonico);
            fclose(fp);
            return -1;
        }
        inst= &prog->instrucoes[prog->total_instrucoes];
        memset(inst, 0,sizeof(*inst));
        inst->indice = prog->total_instrucoes;
        snprintf(inst->id, sizeof(inst->id),"I%d", inst->indice + 1);
        inst->linha_arquivo = numero_linha;
        inst->opcode = opcode;
        inst->indice_alvo = -1;
        copiador_texto(inst->texto_original, sizeof(inst->texto_original), p);
        p = limpador_pontas(p+ k);
        n_ops = dividisor_operandos(p,ops, 4, numero_linha);
        if (n_ops < 0) {
            fclose(fp);
            return -1;
        }
        switch (opcode) {
            case OP_ADD:
            case OP_SUB:
                if (n_ops!=3) {
                    fprintf(stderr, "erro na linha %d: %s exige 3 operandos ($rd, $rs, $rt).\n",
                            numero_linha, mnemonico);
                    fclose(fp);
                    return -1;
                }
                if (validar_registrador(ops[0], inst->destino, numero_linha)!= 0 || validar_registrador(ops[1], inst->origens[0], numero_linha) != 0|| validar_registrador(ops[2], inst->origens[1], numero_linha) != 0) {
                    fclose(fp);
                    return -1;
                }
                inst->num_origens = 2;
                break;
            case OP_LW:
                if (n_ops!=2) {
                    fprintf(stderr, "erro na linha %d: LW exige 2 operandos ($rt, offset($rs)).\n",numero_linha);
                    fclose(fp);
                    return -1;
                }
                if (validar_registrador(ops[0], inst->destino, numero_linha)!= 0 ||extrair_base_memoria(ops[1], inst->origens[0], numero_linha) != 0) {
                    fclose(fp);
                    return -1;
                }
                inst->num_origens = 1;
                break;
            case OP_SW:
                if (n_ops != 2) {
                    fprintf(stderr, "error na linha %d: sw exige 2 operandos ($rt, offset($rs))\n", numero_linha);
                    fclose(fp);
                    return -1;
                }
                if (validar_registrador(ops[0], inst->origens[0],numero_linha)!= 0 ||extrair_base_memoria(ops[1], inst->origens[1], numero_linha) != 0) {
                    fclose(fp);
                    return -1;
                }
                inst->destino[0] = '\0';
                inst->num_origens = 2;
                break;
            case OP_BEQ:
                if (n_ops!=3) {
                    fprintf(stderr, "erro na linha %d: BEQ exige 3 operandos ($rs, $rt, ROTULO)\n",
                            numero_linha);
                    fclose(fp);
                    return -1;
                }
                if (validar_registrador(ops[0], inst->origens[0], numero_linha) != 0 ||
                    validar_registrador(ops[1], inst->origens[1], numero_linha) != 0) {
                    fclose(fp);
                    return -1;
                }
                if (ops[2][0] == '$' || strchr(ops[2], ' ') != NULL) {
                    fprintf(stderr, "Erro na linha %d: rotulo alvo invalido '%s' em BEQ.\n",
                            numero_linha, ops[2]);
                    fclose(fp);
                    return -1;
                }
                inst->destino[0] = '\0';
                inst->num_origens = 2;
                copiador_texto(inst->rotulo_alvo, sizeof(inst->rotulo_alvo), ops[2]);
                break;
            default:
                fclose(fp);
                return -1;
        }
        prog->total_instrucoes++;
    }
    fclose(fp);
    //resolucao rotulos alvos das intrucoes BEQ 
    for (i =0;i<prog->total_instrucoes;i++) {
        Instrucao *inst = &prog->instrucoes[i];
        if (inst->opcode == OP_BEQ) {
            int alvo= buscar_rotulo(prog, inst->rotulo_alvo);
            if (alvo<0) {
                fprintf(stderr,"erro na linha %d: rotulo de destino '%s' nao encontrado\n",
                        inst->linha_arquivo, inst->rotulo_alvo);
                return -1;
            }
            inst->indice_alvo = alvo;
        }
    }
    return 0;
}