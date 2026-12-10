#include "parser.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void limpar_espacos(char *s){
    char *inicio = s;

    while (*inicio && isspace((unsigned char)*inicio)) {

        inicio++;
    }
    if (inicio!= s) {
        memmove(s, inicio, strlen(inicio) + 1);
    }
    size_t len = strlen(s);

    while (len > 0 && isspace((unsigned char)s [len - 1])) {
        s[--len] = '\0';
    }
}


static void para_maiusculo(char *s){
    for(; *s; s++) {
        *s = (char)toupper((unsigned char)*s);
    }
}


static void extrair_reg_memoria(const char *operando, char *reg_out){
    const char *abre = strchr(operando, '(');

    const char *fecha = strchr(operando, ')');

    if (!abre || !fecha || fecha <= abre+1) {
        reg_out[0] = '\0';
        return;
    }

    size_t n = (size_t)(fecha - abre -1);

    if (n >= MAX_REG) n = MAX_REG -1;

    strncpy(reg_out, abre + 1, n);
    reg_out[n] = '\0';
    limpar_espacos(reg_out);

}


int buscar_indice_rotulo(const Programa *prog, const char *nome) {
    for (int i = 0; i < prog->qtd_rotulos; i++) {
        if (strcmp(prog->rotulos[i].nome, nome) == 0) {
            return prog->rotulos[i].indice_instrucao;
        }
    }
    return -1;
}

int carregar_programa(const char *caminho_arquivo, Programa *prog){
    FILE *f = fopen(caminho_arquivo, "r");

    if(!f) {
        fprintf(stderr, "Erro ao abrir arquivo: %s\n", caminho_arquivo);
        return 0;
    }

    memset(prog, 0, sizeof(Programa));

    strncpy(prog->nome_arquivo, caminho_arquivo, sizeof(prog->nome_arquivo) - 1);

    char linha[256];

    int num_linha = 0;

    while (fgets(linha, sizeof(linha), f)) {
        num_linha++;

        char *coment = strchr(linha, '#');

        if (coment) *coment = '\0';

        limpar_espacos(linha);

        if (linha[0] == '\0' || linha [0] == '.') continue;

        char *dois_pontos = strchr(linha, ':');
        while (dois_pontos) {
            *dois_pontos = '\0';

            char nome_rotulo[64];
            strncpy(nome_rotulo, linha, sizeof(nome_rotulo) - 1);
            nome_rotulo[sizeof(nome_rotulo) - 1] = '\0';
            limpar_espacos(nome_rotulo);

            if (nome_rotulo[0] != '\0' && prog->qtd_rotulos < MAX_ROTULOS) {
                Rotulo *r = &prog->rotulos[prog->qtd_rotulos++];
                strncpy(r->nome, nome_rotulo, sizeof(r->nome) - 1);
                r->indice_instrucao = prog->qtd_instrucoes;
            }

            memmove(linha, dois_pontos +1, strlen(dois_pontos + 1) + 1);
            limpar_espacos(linha);
            dois_pontos = strchr(linha, ':');
        }

        if (linha[0] == '\0') continue;
        
        if (prog->qtd_instrucoes >= MAX_INSTRUCOES) {
            fprintf(stderr, "Limite maximo de instrucoes atingido.\n");
            fclose(f);
            return 0;
        }

        Instrucao *inst = &prog->instrucoes[prog->qtd_instrucoes];
        memset(inst, 0, sizeof(Instrucao));
        snprintf(inst->id, sizeof(inst->id), "I%d", prog->qtd_instrucoes +1);
        inst->linha_arquivo = num_linha;
        strncpy(inst->texto_original, linha, MAX_TEXTO - 1);

        char op[16] = {0};

        char resto[240] = {0};

        if (sscanf(linha, "%15s %239[^\n]", op, resto) < 1) continue;
        
        para_maiusculo(op);

        char *tok1 = strtok(resto, ",");
        char *tok2 = strtok(NULL, ",");
        char *tok3 = strtok(NULL, ",");

        if (tok1) limpar_espacos(tok1);
        if (tok2) limpar_espacos(tok2);
        if (tok3) limpar_espacos(tok3);

        if (strcmp(op, "ADD") == 0 || strcmp(op, "SUB") == 0) {
            if (!tok1 || !tok2 || !tok3) {
            fprintf(stderr, "Erro de sintaxe na linha %d: %s\n", num_linha, inst->texto_original);

            fclose(f);

            return 0;
            }

        inst->tipo = (strcmp(op, "ADD") == 0) ? OP_ADD : OP_SUB;
        strncpy(inst->rd, tok1, MAX_REG -1);
        strncpy(inst->rs1, tok2, MAX_REG -1);
        strncpy(inst->rs2, tok3, MAX_REG -1);                 
        } else if (strcmp(op, "LW") == 0) {
            if (!tok1 || !tok2) {
                fprintf(stderr, "Erro de sintaxe na linha %d: %s\n", num_linha, inst->texto_original);
                fclose(f);
                return 0;
            }
            inst->tipo = OP_LW;
            strncpy(inst->rd, tok1, MAX_REG -1);
            extrair_reg_memoria(tok2, inst->rs1);
        } else if (strcmp(op, "SW") == 0) {
            if (!tok1 || !tok2) {
            fprintf(stderr, "Erro de sintaxe na linha %d: %s\n", num_linha, inst->texto_original);
            fclose(f);
            return 0;
        }

        inst->tipo = OP_SW;
        strncpy(inst->rs1, tok1, MAX_REG -1);
        extrair_reg_memoria(tok2, inst->rs2);
} else if (strcmp(op, "BEQ") == 0) {
    if (!tok1 || !tok2 || !tok3) {
        fprintf(stderr, "Erro de sintaxe na linha %d: %s\n", num_linha, inst->texto_original);
        fclose(f);
        return 0;
    }
    inst->tipo = OP_BEQ;
    strncpy(inst->rs1, tok1, MAX_REG - 1);
    strncpy(inst->rs2, tok2, MAX_REG - 1);
    strncpy(inst->rotulo_destino, tok3, sizeof(inst->rotulo_destino) - 1);
} else {
    fprintf(stderr, "Instrucao nao suportada na linha %d: %s\n", num_linha, op);
    fclose(f);
    return 0;
}

    prog->qtd_instrucoes++;
} 

fclose(f);

return 1;

}

