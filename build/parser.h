#ifndef PARSER_H
#define PARSER_H

#include "tipos.h"

int carregar_programa(const char *caminho_arquivo, Programa *prog);
int buscar_indice_rotulo(const Programa *prog, const char *nome);

#endif