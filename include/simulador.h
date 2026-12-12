#ifndef SIMULADOR_H
#define SIMULADOR_H

#include "tipos.h"

#include <stddef.h>

int simulador_executar(const Programa *programa,
                       ResultadoSimulacao *resultado,
                       char *erro, size_t tamanho_erro);

#endif
