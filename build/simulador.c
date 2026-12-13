#include "simulador.h"
#include "parser.h"
#include <string.h>

#define VAZIO -1
#define BOLHA -2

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

static void celula(char *dst, const Programa *prog, int i, const char *extra)
{
    if (i == BOLHA) strcpy(dst, "BOLHA");
    else if (i < 0) strcpy(dst, "-");
    else if (extra[0]) snprintf(dst, 32, "%s (%s)", prog->instrucoes[i].id, extra);
    else snprintf(dst, 32, "%s", prog->instrucoes[i].id);
}

void simular(const Programa *prog, ResultadoSimulacao *res)
{
    int fi, id, ex, mem, wb, pc;
    int n = 0, h = -1, ult_id = -1;
    int flush, stall, alvo;
    char ult_reg[MAX_REG] = "";
    char e_if[32], e_id[32];
    Conf c;
    LinhaCiclo *l;
    RegistroHazard *hz;

    memset(res, 0, sizeof(*res));
    if (prog->qtd_instrucoes == 0) return;

    fi = 0; pc = 1;
    id = ex = mem = wb = VAZIO;

    while (n < MAX_CICLOS)
    {
        if (fi < 0 && id < 0 && ex < 0 && mem < 0 && wb < 0) break;

        e_if[0] = 0; e_id[0] = 0;

        flush = (ex >= 0 && prog->instrucoes[ex].tipo == OP_BEQ);
        c = conflito(prog, id, ex, mem);
        stall = (!flush && c.p != -1);

        if (flush) {
            if (fi >= 0) { strcpy(e_if, "DESCARTE"); res->instr_descartadas++; }
            if (id >= 0) { strcpy(e_id, "DESCARTE"); res->instr_descartadas++; }
        }
        else if (stall) {
            strcpy(e_if, "ESPERA");
            strcpy(e_id, "ESPERA");

            if (id != ult_id) {
                ult_id = id;
                strcpy(ult_reg, c.reg);
                h = -1;
                if (res->qtd_hazards < MAX_HAZARDS) {
                    h = res->qtd_hazards++;
                    hz = &res->hazards[h];
                    hz->tipo = classifica(prog, id, c.p);
                    strcpy(hz->instr_produtora, prog->instrucoes[c.p].id);
                    strcpy(hz->instr_dependente, prog->instrucoes[id].id);
                    strcpy(hz->registrador, c.reg);
                    hz->ciclo_espera = 0;
                }
            }
            if (h >= 0) res->hazards[h].ciclo_espera++;
            res->total_esperas++;
            res->total_bolhas_ex++;
        }
        else if (id >= 0 && id == ult_id) {
            snprintf(e_id, sizeof(e_id), "LÊ %s", ult_reg);
        }

        l = &res->linhas[n];
        l->ciclo = n + 1;
        celula(l->est_if,  prog, fi,  e_if);
        celula(l->est_id,  prog, id,  e_id);
        celula(l->est_ex,  prog, ex,  "");
        celula(l->est_mem, prog, mem, "");
        celula(l->est_wb,  prog, wb,  "");

        if (wb >= 0) res->instr_concluidas++;

        if (flush) {
            alvo = buscar_indice_rotulo(prog, prog->instrucoes[ex].rotulo_destino);
            wb = mem;
            mem = ex;
            ex = VAZIO;
            id = VAZIO;
            if (alvo < 0) { fi = VAZIO; pc = prog->qtd_instrucoes; }
            else { fi = alvo; pc = alvo + 1; }
        }
        else if (stall) {
            wb = mem;
            mem = (ex < 0) ? VAZIO : ex;
            ex = BOLHA;
        }
        else {
            wb = mem;
            mem = (ex < 0) ? VAZIO : ex;
            ex = id;
            id = fi;
            if (pc < prog->qtd_instrucoes) fi = pc++;
            else fi = VAZIO;
        }

        n++;
    }

    res->total_ciclos = n;
}
