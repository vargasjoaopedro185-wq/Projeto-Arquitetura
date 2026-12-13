#ifndef SIMULADOR_H
#define SIMULADOR_H

#include <stdio.h>
#include "tipos.h"

void simular(const Programa *prog, ResultadoSimulacao *res);
void gerar_relatorio(const Programa *prog, const ResultadoSimulacao *res, FILE *saida);

#endif
