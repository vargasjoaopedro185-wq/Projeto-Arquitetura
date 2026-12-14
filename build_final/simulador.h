#ifndef SIMULADOR_H
#define SIMULADOR_H

#include <stdio.h>
#include "tipos.h"

void simular(const Programa *prog, ResultadoSimulacao *res);
void cuspir(FILE *out, const Programa *prog, const ResultadoSimulacao *res);
int espalhar(const Programa *prog, const ResultadoSimulacao *res, const char *caminho);

#endif
