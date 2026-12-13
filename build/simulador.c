#include "simulador.h"
#include <string.h>

typedef struct {
    int p;
    char reg[MAX_REG];
} Conf;

static int e_zero(const char *r){
    return !strcmp(r,"$ZERO") || !strcmp(r, "$0");
}

static int escreve(const Instrucao *i)
{
    if (i->tipo == OP_ADD || i->tipo == OP_SUB) return 1;
    if(i->tipo==OP_LW) return 1;
    return 0;
}

static int le(const Instrucao *i, const char *r) {
    if (r[0]=='\0') return 0;
    return (!strcmp(i->rs1, r) || !strcmp(i->rs2, r));
}

static Conf conflito(const Programa *prog, int id, int ex, int mem)
{
    Conf c;
    int cand[2], n, p;
    const Instrucao *dep, *prod;

    c.p = -1;
    c.reg[0] = 0;
    if (id < 0) return c;

    dep = &prog->instrucoes[id];
    cand[0] = ex; cand[1] = mem;

    for (n = 0; n < 2; n++) {
        p = cand[n];
        if (p < 0) continue;
        prod = &prog->instrucoes[p];

        if (!escreve(prod)) continue;
        if (e_zero(prod->rd)) continue;

        if (le(dep, prod->rd)) {
            c.p = p;
            strncpy(c.reg, prod->rd, MAX_REG - 1);
            c.reg[MAX_REG - 1] = 0;
            return c;
        }
    }
    return c;
}

static TipoHazard classifica(const Programa *prog, int id, int p){
    if (prog->instrucoes[p].tipo == OP_LW && p == id - 1)
        return HAZARD_LOAD_USE;
    return HAZARD_RAW;
}
