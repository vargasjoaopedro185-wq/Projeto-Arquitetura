#include "simulador.h"
#include "parser.h"
#include <string.h>
#include <stdio.h>

#define NADA -1
#define FURO -2

typedef struct {
    int quem;
    char nome[MAX_REG];
} Briga;

static int zerado(const char *r){
    if(strcmp(r,"$ZERO")==0) return 1;
    if(strcmp(r,"$0")==0) return 1;
    return 0;
}

static int escreve(const Instrucao *ins)
{
    if(ins->tipo==OP_ADD) return 1;
    if(ins->tipo==OP_SUB) return 1;
    if(ins->tipo == OP_LW)
        return 1;
    else
        return 0;
}

static int espia(const Instrucao *ins,const char *r){
    if(r[0]==0) return 0;
    if(strcmp(ins->rs1,r)==0) return 1;
    if(strcmp(ins->rs2,r)==0) return 1;
    return 0;
}

static Briga treta(const Programa *prog,int deco,int exe,int memo)
{
    Briga b;
    int q,k;
    const Instrucao *a;
    const Instrucao *z;
    b.quem=-1;
    b.nome[0]=0;
    if(deco<0) return b;
    a=&prog->instrucoes[deco];
    for(k=0;k<2;k++){
        if(k==0) q=exe; else q=memo;
        if(q<0) continue;
        z=&prog->instrucoes[q];
        if(escreve(z)==0) continue;
        if(zerado(z->rd)) continue;
        if(espia(a,z->rd)){
            b.quem=q;
            strncpy(b.nome,z->rd,MAX_REG-1);
            b.nome[MAX_REG-1]=0;
            return b;
        }
    }
    return b;
}

static TipoHazard batizar(const Programa *prog,int deco,int q){
    if(prog->instrucoes[q].tipo==OP_LW){
        if(q==deco-1){
            return HAZARD_LOAD_USE;
        }
    }
    return HAZARD_RAW;
}

static void pintar(char *dst,const Programa *prog,int i,const char *nota)
{
    if(i==FURO){ strcpy(dst,"BOLHA"); }
    else if(i<0){ strcpy(dst,"-"); }
    else {
        if(nota[0]!=0) snprintf(dst,32,"%s (%s)",prog->instrucoes[i].id,nota);
        else snprintf(dst,32,"%s",prog->instrucoes[i].id);
    }
}

void simular(const Programa *prog, ResultadoSimulacao *res)
{
    int busca,deco,exe,memo,volta,prox;
    int cicl=0,atual=-1,parado=-1;
    int limpa,trava,pulo,novo,tmp;
    char preso[MAX_REG]="";
    char recado[32],aviso[32];
    Briga b;
    LinhaCiclo *linha;
    RegistroHazard *haz;

    memset(res,0,sizeof(*res));
    if(prog->qtd_instrucoes==0) return;

    busca=0;
    prox=1;
    deco=NADA;
    exe=NADA;
    memo=NADA;
    volta=NADA;

    while(1)
    {
        if(cicl>=MAX_CICLOS) break;
        if(busca<0 && deco<0 && exe<0 && memo<0 && volta<0) break;

        recado[0]=0;
        aviso[0]=0;

        limpa=0;
        if(exe>=0){
            if(prog->instrucoes[exe].tipo==OP_BEQ) limpa=1;
        }
        b=treta(prog,deco,exe,memo);
        trava=0;
        if(limpa==0 && b.quem!=-1) trava=1;

        /* desvio tomado: joga fora o que ja tinha entrado */
        if(limpa==1){
            if(busca>=0){
                strcpy(recado,"DESCARTE");
                res->instr_descartadas=res->instr_descartadas+1;
            }
            if(deco>=0){
                strcpy(aviso,"DESCARTE");
                res->instr_descartadas=res->instr_descartadas+1;
            }

            if(res->qtd_hazards<MAX_HAZARDS){
                novo=res->qtd_hazards;
                res->qtd_hazards=res->qtd_hazards+1;
                haz=&res->hazards[novo];
                haz->tipo=HAZARD_CONTROL;
                strcpy(haz->instr_produtora,prog->instrucoes[exe].id);
                if(deco>=0 && busca>=0){
                    snprintf(haz->instr_dependente,sizeof(haz->instr_dependente),"%.6s,%.6s",prog->instrucoes[deco].id,prog->instrucoes[busca].id);
                }
                else if(deco>=0){
                    snprintf(haz->instr_dependente,sizeof(haz->instr_dependente),"%.6s",prog->instrucoes[deco].id);
                }
                else if(busca>=0){
                    snprintf(haz->instr_dependente,sizeof(haz->instr_dependente),"%.6s",prog->instrucoes[busca].id);
                }
                else{
                    strcpy(haz->instr_dependente,"-");
                }
                strcpy(haz->registrador,"-");
                haz->ciclo_espera=0;
            }
        }
        else if(trava==1){
            strcpy(recado,"ESPERA");
            strcpy(aviso,"ESPERA");

            if(deco!=parado){
                parado=deco;
                strcpy(preso,b.nome);
                atual=-1;
                if(res->qtd_hazards<MAX_HAZARDS){
                    atual=res->qtd_hazards;
                    res->qtd_hazards++;
                    haz=&res->hazards[atual];
                    haz->tipo=batizar(prog,deco,b.quem);
                    strcpy(haz->instr_produtora,prog->instrucoes[b.quem].id);
                    strcpy(haz->instr_dependente,prog->instrucoes[deco].id);
                    strcpy(haz->registrador,b.nome);
                    haz->ciclo_espera=0;
                }
            }
            if(atual>=0) res->hazards[atual].ciclo_espera=res->hazards[atual].ciclo_espera+1;
            res->total_esperas++;
            res->total_bolhas_ex=res->total_bolhas_ex+1;
        }
        else if(deco>=0 && deco==parado){
            snprintf(aviso,sizeof(aviso),"LE %s",preso);
        }

        linha=&res->linhas[cicl];
        linha->ciclo=cicl+1;
        pintar(linha->est_if,prog,busca,recado);
        pintar(linha->est_id,prog,deco,aviso);
        pintar(linha->est_ex,prog,exe,"");
        pintar(linha->est_mem,prog,memo,"");
        pintar(linha->est_wb,prog,volta,"");

        if(volta>=0) res->instr_concluidas++;

        /* empurra todo mundo uma casinha pra frente */
        if(limpa==1){
            pulo=buscar_indice_rotulo(prog,prog->instrucoes[exe].rotulo_destino);
            volta=memo;
            memo=exe;
            exe=NADA;
            deco=NADA;
            if(pulo<0){
                busca=NADA;
                prox=prog->qtd_instrucoes;
            }
            else{
                busca=pulo;
                prox=pulo+1;
            }
        }
        else if(trava==1){
            volta=memo;
            if(exe<0) memo=NADA; else memo=exe;
            exe=FURO;
        }
        else{
            volta=memo;
            if(exe<0) memo=NADA; else memo=exe;
            exe=deco;
            deco=busca;
            if(prox<prog->qtd_instrucoes){
                tmp=prox;
                prox=prox+1;
                busca=tmp;
            }
            else busca=NADA;
        }

        cicl=cicl+1;
    }

    res->total_ciclos=cicl;
}


static const char *apelido(TipoHazard t)
{
    if(t==HAZARD_RAW) return "Data Hazard (RAW)";
    if(t==HAZARD_LOAD_USE) return "Load-Use Hazard";
    if(t==HAZARD_CONTROL) return "Control Hazard";
    return "Desconhecido";
}

void cuspir(FILE *out, const Programa *prog, const ResultadoSimulacao *res)
{
    int i,j,raw=0,carga=0;
    double cpi=0.0;

    for(i=0;i<res->qtd_hazards;i++){
        if(res->hazards[i].tipo==HAZARD_RAW) raw=raw+res->hazards[i].ciclo_espera;
        if(res->hazards[i].tipo==HAZARD_LOAD_USE) carga=carga+res->hazards[i].ciclo_espera;
    }
    if(res->instr_concluidas>0) cpi=(double)res->total_ciclos/res->instr_concluidas;

    fprintf(out, "==============================================================\n");
    fprintf(out, "        RELATORIO DE SIMULACAO - PIPELINE MIPS\n");
    fprintf(out, "==============================================================\n\n");

    fprintf(out, "MODELO UTILIZADO\n");
    fprintf(out, "  Pipeline de 5 estagios (IF, ID, EX, MEM, WB), em ordem\n");
    fprintf(out, "  Sem forwarding; dependencias resolvidas por espera ate WB\n");
    fprintf(out, "  Leitura em ID permitida no mesmo ciclo do WB\n");
    fprintf(out, "  Desvio resolvido em EX; desvio tomado descarta IF e ID\n\n");

    fprintf(out, "INFORMACOES GERAIS\n");
    fprintf(out, "  Arquivo analisado.........: %s\n", prog->nome_arquivo);
    fprintf(out, "  Instrucoes identificadas..: %d\n", prog->qtd_instrucoes);
    fprintf(out, "  Instrucoes concluidas.....: %d\n", res->instr_concluidas);
    fprintf(out, "  Instrucoes descartadas....: %d\n", res->instr_descartadas);
    fprintf(out, "  Total de ciclos...........: %d\n\n", res->total_ciclos);

    fprintf(out, "TABELA DE EXECUCAO DO PIPELINE\n");
    fprintf(out, "%-6s | %-16s | %-16s | %-8s | %-5s | %-5s\n","Ciclo", "IF", "ID", "EX", "MEM", "WB");
    fprintf(out, "-------+------------------+------------------+----------+-------+------\n");
    for(j=0;j<res->total_ciclos;j++){
        const LinhaCiclo *lin=&res->linhas[j];
        fprintf(out, "%-6d | %-16s | %-16s | %-8s | %-5s | %-5s\n",lin->ciclo, lin->est_if, lin->est_id, lin->est_ex, lin->est_mem, lin->est_wb);
    }
    fprintf(out, "\nLegenda: ESPERA = instrucao parada | BOLHA = EX sem instrucao valida\n");
    fprintf(out, "         DESCARTE = instrucao removida apos desvio tomado | - = estagio vazio\n\n");

    fprintf(out, "DETALHAMENTO DOS HAZARDS\n");
    if(res->qtd_hazards==0){
        fprintf(out, "  Nenhum hazard encontrado.\n");
    }
    else{
        fprintf(out, "%-19s | %-10s | %-12s | %-11s | %s\n","Tipo", "Produtora", "Dependente", "Registrador", "Ciclos de espera");
        fprintf(out, "--------------------+------------+--------------+-------------+-----------------\n");
        for(i=0;i<res->qtd_hazards;i++){
            const RegistroHazard *hh=&res->hazards[i];
            fprintf(out, "%-19s | %-10s | %-12s | %-11s | %d\n",apelido(hh->tipo), hh->instr_produtora, hh->instr_dependente,hh->registrador, hh->ciclo_espera);
        }
    }
    fprintf(out, "  (Control Hazard: Dependente = instrucoes descartadas pelo desvio)\n");
    fprintf(out, "  (Structural Hazard: fora do escopo; memorias separadas)\n\n");

    fprintf(out, "ESTATISTICAS DE DESEMPENHO\n");
    fprintf(out, "  Instrucoes concluidas.....: %d\n", res->instr_concluidas);
    fprintf(out, "  Total de ciclos...........: %d\n", res->total_ciclos);
    fprintf(out, "  Ciclos de espera (stalls).: %d (RAW: %d, Load-Use: %d)\n",res->total_esperas, raw, carga);
    fprintf(out, "  Bolhas inseridas em EX....: %d\n", res->total_bolhas_ex);
    fprintf(out, "  Instrucoes descartadas....: %d\n", res->instr_descartadas);
    if(res->instr_concluidas>0){
        fprintf(out, "  CPI = %d / %d = %.2f\n", res->total_ciclos, res->instr_concluidas, cpi);
    }
    else{
        fprintf(out, "  CPI = indefinido (nenhuma instrucao concluida)\n");
    }
    if(res->total_ciclos>=MAX_CICLOS) fprintf(out, "\nAVISO: limite de %d ciclos atingido; simulacao interrompida.\n", MAX_CICLOS);
}

int espalhar(const Programa *prog, const ResultadoSimulacao *res, const char *caminho)
{
    FILE *fp;

    cuspir(stdout,prog,res);

    fp=fopen(caminho,"w");
    if(fp==NULL){
        fprintf(stderr, "Erro ao criar o arquivo de relatorio: %s\n", caminho);
        return 0;
    }
    cuspir(fp,prog,res);
    fclose(fp);
    printf("\nRelatorio salvo em: %s\n", caminho);
    /* eu me perdi, então adicionei comentários, espero que me ajude */
    /* não ajudou */
    return 1;
}
