#ifndef PARSER_H
#define PARSER_H

#include "tipos.h"

#include <stddef.h>

int parser_ler_arquivo(const char *caminho, Programa *programa,
                       char *erro, size_t tamanho_erro);

#endif
