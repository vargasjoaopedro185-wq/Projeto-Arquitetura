#include "parser.h"
#include "simulador.h"
#include <stdio.h>
#include <string.h>

static Programa prog;
static ResultadoSimulacao res;

static void remover_quebra_linha(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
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

    if (!carregar_programa(caminho, &prog)) {
        fprintf(stderr, "Falha ao carregar o programa.\n");
        return 1;
    }

    simular(&prog, &res);

    if (!espalhar(&prog, &res, "relatorio_simulacao.txt")) {
        return 1;
    }
    return 0;
}
