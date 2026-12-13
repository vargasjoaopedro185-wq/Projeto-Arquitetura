#include "parser.h"
#include <stdio.h>
#include <string.h>

static const char *nome_operacao(TipoOp tipo) {
    switch (tipo) {
        case OP_ADD: return "ADD";
        case OP_SUB: return "SUB";
        case OP_LW:  return "LW";
        case OP_SW:  return "SW";
        case OP_BEQ: return "BEQ";
        default:     return "DESCONHECIDA";
    }
}

static void remover_quebra_linha(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

static void imprimir_programa(const Programa *prog) {
    printf("Arquivo: %s\n", prog->nome_arquivo);
    printf("Instrucoes carregadas: %d\n", prog->qtd_instrucoes);
    printf("Rotulos encontrados: %d\n", prog->qtd_rotulos);

    if (prog->qtd_rotulos > 0) {
        printf("\n--- Rotulos ---\n");
        for (int i = 0; i < prog->qtd_rotulos; i++) {
            printf("  %s -> indice %d\n",
                   prog->rotulos[i].nome,
                   prog->rotulos[i].indice_instrucao);
        }
    }

    printf("\n--- Instrucoes ---\n");
    for (int i = 0; i < prog->qtd_instrucoes; i++) {
        const Instrucao *inst = &prog->instrucoes[i];
        printf("[%s] (linha %d) %-3s | rd=%-4s rs1=%-4s rs2=%-4s destino=%-10s | %s\n",
               inst->id,
               inst->linha_arquivo,
               nome_operacao(inst->tipo),
               inst->rd[0] ? inst->rd : "-",
               inst->rs1[0] ? inst->rs1 : "-",
               inst->rs2[0] ? inst->rs2 : "-",
               inst->rotulo_destino[0] ? inst->rotulo_destino : "-",
               inst->texto_original);
    }
}

int main(int argc, char *argv[]) {
    char caminho[256] = {0};

    if (argc >= 2) {
        strncpy(caminho, argv[1], sizeof(caminho) - 1);
    } else {
        printf("Informe o caminho do arquivo Assembly (.asm): ");
        if (!fgets(caminho, sizeof(caminho), stdin)) {
            fprintf(stderr, "Erro ao ler o caminho do arquivo.\n");
            return 1;
        }
        remover_quebra_linha(caminho);
    }

    if (caminho[0] == '\0') {
        fprintf(stderr, "Nenhum arquivo informado.\n");
        return 1;
    }

    Programa prog;
    if (!carregar_programa(caminho, &prog)) {
        fprintf(stderr, "Falha ao carregar o programa.\n");
        return 1;
        static ResultadoSimulacao res;
simular(&prog, &res);
gerar_relatorio(&prog, &res, stdout);

FILE *f = fopen("relatorio_simulacao.txt", "w");
if (f) { gerar_relatorio(&prog, &res, f); fclose(f); }
    }

    imprimir_programa(&prog);
    return 0;
}
