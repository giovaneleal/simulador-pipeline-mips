#ifndef INTERPRETADOR_H
#define INTERPRETADOR_H

#include "structs.h"

/*
* Essa função é responsavel por ler, "deixa legivel para o C", além de validar um arquivo assembly MIPS
*caminho_arquivo é o ponteiro que indica onde o arquivo está
*prog é um ponteiro que vai ser usaqdo para preencher a struct programa
*retorno: 0 em caso de sucesso e -1 em caso de erro
*/

int carregar_programa(const char *caminho_arquivo, Programa *prog);


#endif