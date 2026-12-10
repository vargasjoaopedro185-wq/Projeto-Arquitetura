#define MAX_INSTRUCOES 256
#define MAX_ROTULOS 64
#define MAX_HAZARDS 256
#define MAX_CICLOS 1000
#define MAX_TEXTO 128
#define MAX_REG 16


    typedef enum {
        OP_ADD, OP_SUB, OP_LW, OP_SW, OP_BEQ
    } TipoOp;

    typedef enum {
        HAZARD_RAW, HAZARD_LOAD_USE, HAZARD_CONTROL
    } TipoHazard;

    typedef struct {
        char id[16];
        TipoOp tipo;

        char rd[MAX_REG];

        char rs1[MAX_REG];

        char rs2[MAX_REG];

        char rotulo_destino[64];

        int linha_arquivo;

        char texto_original[MAX_TEXTO];
    } Instrucao;

    typedef struct {
        TipoHazard tipo;
        char instr_produtora[16];
        char instr_dependente[16];
        char registrador[MAX_REG];
        int ciclo_espera;
    } RegistroHazard;

    typedef struct {
        int ciclo;
        char est_if[32];
        char est_id[32];
        char est_ex[32];
        char est_mem[32];
        char est_wb[32];
    } LinhaCiclo;

    typedef struct {
        char nome_arquivo[256];
        Instrucao instrucoes[MAX_INSTRUCOES];
        int qtd_instrucoes;
        Rotulo rotulos[MAX_ROTULOS];
        int qtd_rotulos;
    } Programa;

    typedef struct {
        LinhaCiclo linhas [MAX_CICLOS];
        int total_ciclos;
        RegistroHazard hazards[MAX_HAZARDS];
        int qtd_hazards;
        int instr_concluidas;
        int total_esperas;
        int total_bolhas_ex;
        int instr_descartadas;
    } ResultadoSimulacao;