#ifndef RELATORIO_H
#define RELATORIO_H

#include "tipos.h"

#include <stdio.h>

void relatorio_imprimir(FILE *saida, const Programa *programa,
                        const ResultadoSimulacao *resultado);

#endif
